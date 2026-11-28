/**
 *    Name:        room.cpp
 *    Description: the room (netplay/room.h): the host's authority (members, pairs, the queue, matches, the input
 *                 log it feeds spectators) and every member's part (joining, probing its pairs, playing, watching)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    The host's game runs both: its host_core, and a member_core for itself (member 0) that speaks to the host_core
 *    through two queues in memory instead of the socket. So the host plays, spectates and probes its pairs exactly as
 *    any member does. Everything else goes over the socket's room side, every datagram tagged with the room's secret
 *    (room_protocol.h). Retries are by repetition: a request goes again until its answer (or something that implies
 *    it, like a roster) comes. Each member's attachment (room_config::attachment) goes to the host in chunks, the host's
 *    own member's too, and the host passes each one it has whole to every other member, until each acknowledges it.
 */
#include "netplay/room.h"

#include "netplay/endpoint.h"

#include <algorithm>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <set>

namespace netplay::rooms
{

namespace
{

constexpr uint8_t host_member = 0;
const address local_address = "(local)";
constexpr auto end_resend = std::chrono::milliseconds(150);
constexpr auto report_resend = std::chrono::milliseconds(1000);
constexpr auto start_resend = std::chrono::milliseconds(200);
constexpr auto result_resend = std::chrono::milliseconds(300);
constexpr auto result_grace = std::chrono::milliseconds(3000);
constexpr auto feed_resend = std::chrono::milliseconds(200);
constexpr auto introduce_resend = std::chrono::milliseconds(500);

using pair_key_t = std::pair<uint8_t, uint8_t>;
pair_key_t ordered(uint8_t a, uint8_t b) { return a < b ? pair_key_t(a, b) : pair_key_t(b, a); }

std::string host_part(const address &where)
{
	const auto parsed = parse_endpoint(where);
	if (parsed)
		return ip_text(*parsed);
	const size_t colon = where.rfind(':');
	return colon == std::string::npos ? where : where.substr(0, colon);
}

void add_unique(std::vector<address> &list, const address &each)
{
	if (!each.empty() && each != local_address && std::find(list.begin(), list.end(), each) == list.end())
		list.push_back(each);
}

uint32_t mix_game_id(uint32_t game_id, uint32_t match_id)
{
	// (each match's sessions differ by game id: a handshake of an earlier match's is never taken for this one's)
	return game_id ^ (match_id * 0x9E3779B1u);
}

} // namespace

// ---- the host's authority ----

class host_core
{
public:
	using wire_fn = std::function<void(const address &, const message &)>;

	host_core(const room_config &config, std::vector<address> candidates, wire_fn wire, std::deque<message> &to_local)
		: config(config), own_candidates(std::move(candidates)), wire(std::move(wire)), to_local(to_local)
	{
		// the host's own member
		member_rec self;
		self.id = host_member;
		self.name = config.name;
		self.flags = uint8_t(flag_host | (config.spectator_only ? flag_spectator_only : 0));
		self.nat = config.nat;
		self.local = true;
		self.token = random_u64();
		members[host_member] = self;
		if (!config.spectator_only)
			queue.push_back(host_member);
	}

	uint64_t local_token() const { return members.at(host_member).token; }
	void receive(const address &from, const message &got, time_point now);
	void poll(time_point now);
	void close();
	void kick(uint8_t id, time_point now);
	pair_state pair(uint8_t a, uint8_t b) const
	{
		if (a == b)
			return pair_state::self;
		const auto found = pairs.find(ordered(a, b));
		return found == pairs.end() ? pair_state::unknown : found->second.state;
	}
	uint32_t started() const { return next_match_id - 1; }
	void hold(bool held) { holding = held; }

private:
	struct member_rec
	{
		uint8_t id = 0;
		std::string name;
		uint8_t flags = 0;
		nat_kind nat = nat_kind::unknown;
		address where;
		std::vector<address> candidates;
		uint64_t token = 0, nonce = 0;
		time_point heard{};
		bool local = false;
		uint16_t wins = 0;
		attachment_receiver upload;                    // its attachment, as it comes
		std::map<uint8_t, attachment_sender> relays;   // the others' attachments, to it, by whose
	};
	struct pair_rec
	{
		pair_state state = pair_state::probing;
		uint64_t key = 0;
		time_point introduced{}, last_sent{};
		bool failed_report[2] = { false, false };
		bool notified = false;
		std::string why;
	};
	struct watcher
	{
		frame fed = no_frame, checksums_acked = no_frame;
		bool acked = false;
		time_point last_sent{};
		frame last_sent_end = no_frame;
	};
	struct match_rec
	{
		uint32_t id = 0;
		uint8_t players[2] = { no_member, no_member };
		bool acked[2] = { false, false };
		bool ended = false;
		time_point started{}, last_start_sent{}, ended_at{}, last_end_sent{};
		std::optional<outcome> results[2];
		frame result_frames[2] = { 0, 0 };
		time_point first_result{};
		std::vector<uint8_t> log;
		uint8_t frame_bytes = 0;
		std::map<frame, uint64_t> checksums;
		bool mismatch_noticed = false;
		std::map<uint8_t, watcher> watchers;
		frame final_frame = no_frame;
		int end_sends = 0;
		message end;
		frame log_end() const { return frame_bytes ? frame(log.size() / frame_bytes) - 1 : no_frame; }
	};

	void send(member_rec &to, message sent)
	{
		sent.token = to.token;
		if (to.local)
			to_local.push_back(std::move(sent));
		else
			wire(to.where, sent);
	}
	void send_all(const message &sent)
	{
		for (auto &[id, each] : members)
			send(each, sent);
	}
	std::vector<address> candidates_of(const member_rec &rec) const
	{
		std::vector<address> list;
		if (rec.local)
			for (const address &each : own_candidates)
				add_unique(list, each);
		else
		{
			add_unique(list, rec.where);
			for (const address &each : rec.candidates)
				add_unique(list, each);
		}
		if (list.size() > max_candidates)
			list.resize(max_candidates);
		return list;
	}
	bool eligible(const member_rec &rec) const { return !(rec.flags & flag_spectator_only); }
	void changed() { dirty = true; }
	void join(const address &from, const message &got, time_point now);
	void introduce(uint8_t a, uint8_t b, time_point now);
	void send_introductions(uint8_t a, uint8_t b, pair_rec &each, time_point now);
	void remove(uint8_t id, const std::string &why, time_point now);
	void send_roster();
	void notice(notice_code code, uint8_t a, uint8_t b, const std::string &text);
	void choose_next(time_point now);
	void start_match(uint8_t first, uint8_t second, time_point now);
	void stream(member_rec &from, const message &got, time_point now);
	void decide(match_rec &match, time_point now);
	void end_match(match_rec &match, int winner_side, outcome how, const std::string &text, time_point now);
	void feed(match_rec &match, uint8_t id, watcher &each, time_point now, bool fresh);
	void relay_attachments(time_point now);
	std::string member_name(uint8_t id) const
	{
		const auto found = members.find(id);
		return found == members.end() ? "member " + std::to_string(id) : found->second.name;
	}
	std::string unplayable_reason(uint8_t a, uint8_t b) const;

	room_config config;
	std::vector<address> own_candidates;
	wire_fn wire;
	std::deque<message> &to_local;
	std::map<uint8_t, member_rec> members;
	std::map<pair_key_t, pair_rec> pairs;
	std::vector<uint8_t> queue;
	uint8_t champion = no_member;
	int champion_side = 0;
	std::map<uint32_t, match_rec> matches;
	uint32_t current = 0, next_match_id = 1, revision = 1;
	std::set<std::string> banned;
	time_point last_roster{}, next_match_at{};
	bool dirty = true, is_closed = false, holding = false;
};

void host_core::receive(const address &from, const message &got, time_point now)
{
	if (is_closed)
		return;
	if (got.type == kind::join)
	{
		join(from, got, now);
		return;
	}
	const auto found = members.find(got.member);
	if (found == members.end() || found->second.token != got.token)
		return;
	member_rec &rec = found->second;
	if (rec.local != (from == local_address))
		return;
	if (!rec.local && from != rec.where)
		rec.where = from;    // (its NAT moved it: the token says it is the same member)
	rec.heard = now;
	switch (got.type)
	{
	case kind::heartbeat:
		break;
	case kind::leave:
		remove(rec.id, "left", now);
		break;
	case kind::pair_report:
	{
		const auto pair_found = pairs.find(ordered(rec.id, got.other));
		if (pair_found == pairs.end() || pair_found->second.state != pair_state::probing)
			break;
		pair_rec &each = pair_found->second;
		if (pair_state(got.reason) == pair_state::direct)
		{
			each.state = pair_state::direct;
			changed();
		}
		else if (pair_state(got.reason) == pair_state::failed)
		{
			each.failed_report[rec.id < got.other ? 0 : 1] = true;
			if (each.failed_report[0] && each.failed_report[1])
			{
				each.state = pair_state::failed;
				each.why = "their probes did not get through";
				changed();
			}
		}
		break;
	}
	case kind::match_ack:
	{
		const auto match = matches.find(got.match_id);
		if (match == matches.end())
			break;
		for (int side = 0; side < 2; side++)
			if (match->second.players[side] == rec.id)
				match->second.acked[side] = true;
		break;
	}
	case kind::stream:
		stream(rec, got, now);
		break;
	case kind::feed_ack:
	{
		const auto match = matches.find(got.match_id);
		if (match == matches.end())
			break;
		const auto viewer = match->second.watchers.find(rec.id);
		if (viewer == match->second.watchers.end())
			break;
		viewer->second.acked = true;
		viewer->second.fed = std::max(viewer->second.fed, got.inputs_through);
		viewer->second.checksums_acked = std::max(viewer->second.checksums_acked, got.checksums_through);
		break;
	}
	case kind::match_result:
	{
		const auto match = matches.find(got.match_id);
		if (match == matches.end() || match->second.ended)
			break;
		for (int side = 0; side < 2; side++)
			if (match->second.players[side] == rec.id && !match->second.results[side])
			{
				match->second.results[side] = outcome(got.reason);
				match->second.result_frames[side] = got.frames;
				if (!match->second.results[1 - side])
					match->second.first_result = now;
			}
		decide(match->second, now);
		break;
	}
	case kind::desync_report:
		notice(notice_code::desync, rec.id, no_member, rec.name + "'s view of match " + std::to_string(got.match_id)
			+ " went out of step at frame " + std::to_string(got.frames));
		break;
	case kind::attachment:
	{
		attachment_piece piece;
		piece.total = got.total;
		piece.offset = got.offset;
		piece.bytes = got.blob;
		if (got.other != rec.id || !rec.upload.take(piece))
			break;
		message ack;
		ack.type = kind::attachment_ack;
		ack.member = host_member;
		ack.other = rec.id;
		ack.offset = rec.upload.through();
		send(rec, ack);
		break;
	}
	case kind::attachment_ack:
	{
		const auto relay = rec.relays.find(got.other);
		if (relay != rec.relays.end())
			relay->second.acknowledged(got.offset);
		break;
	}
	default:
		break;
	}
}

// Each member's whole attachment to every other member, a window of chunks at a time until acknowledged
void host_core::relay_attachments(time_point now)
{
	for (auto &[to_id, to] : members)
		for (auto &[owner_id, owner] : members)
		{
			const std::vector<uint8_t> *bytes = owner.upload.bytes();
			if (owner_id == to_id || !bytes)
				continue;
			auto relay = to.relays.find(owner_id);
			if (relay == to.relays.end())
				relay = to.relays.emplace(owner_id, attachment_sender(*bytes)).first;
			for (const attachment_piece &piece : relay->second.due(now))
			{
				message sent;
				sent.type = kind::attachment;
				sent.member = host_member;
				sent.other = owner_id;
				sent.total = piece.total;
				sent.offset = piece.offset;
				sent.blob = piece.bytes;
				send(to, sent);
			}
		}
}

void host_core::join(const address &from, const message &got, time_point now)
{
	message answer;
	answer.nonce = got.nonce;
	auto refuse = [&](refusal why) {
		answer.type = kind::refuse;
		answer.reason = uint8_t(why);
		wire(from, answer);
	};
	if (got.game_id != config.game_id)
		return refuse(refusal::wrong_game);
	if (banned.count(host_part(from)))
		return refuse(refusal::banned);
	for (auto &[id, each] : members)
		if (!each.local && each.nonce == got.nonce)
		{
			// (a join again: the welcome was lost)
			each.where = from;
			each.heard = now;
			answer.type = kind::welcome;
			answer.member = id;
			answer.options = config.options;
			answer.name = config.name;
			send(each, answer);
			return;
		}
	if (members.size() >= config.capacity)
		return refuse(refusal::full);
	uint8_t id = 1;
	while (members.count(id) && id < 254)
		id++;
	if (members.count(id))
		return refuse(refusal::full);
	member_rec rec;
	rec.id = id;
	rec.name = got.name.empty() ? "player " + std::to_string(id) : got.name;
	rec.flags = uint8_t(got.flags & flag_spectator_only);
	rec.nat = nat_kind(got.nat <= uint8_t(nat_kind::symmetric) ? got.nat : 0);
	rec.where = from;
	rec.candidates = got.candidates;
	rec.token = random_u64();
	rec.nonce = got.nonce;
	rec.heard = now;
	member_rec &kept = members[id] = rec;
	answer.type = kind::welcome;
	answer.member = id;
	answer.options = config.options;
	answer.name = config.name;
	send(kept, answer);
	if (eligible(kept))
		queue.push_back(id);
	for (auto &[other, each] : members)
		if (other != id)
			introduce(id, other, now);
	changed();
}

void host_core::introduce(uint8_t a, uint8_t b, time_point now)
{
	pair_rec made;
	made.key = random_u64();
	made.introduced = now;
	send_introductions(a, b, pairs[ordered(a, b)] = made, now);
}

void host_core::send_introductions(uint8_t a, uint8_t b, pair_rec &each, time_point now)
{
	each.last_sent = now;
	// (both at once: each side's probes open its NAT toward the other's while the other's are on their way)
	for (const auto &[to, other] : { std::make_pair(a, b), std::make_pair(b, a) })
	{
		message sent;
		sent.type = kind::introduce;
		sent.other = other;
		sent.pair_key = each.key;
		sent.candidates = candidates_of(members[other]);
		send(members[to], sent);
	}
}

void host_core::remove(uint8_t id, const std::string &why, time_point now)
{
	const auto found = members.find(id);
	if (found == members.end() || found->second.local)
		return;
	queue.erase(std::remove(queue.begin(), queue.end(), id), queue.end());
	if (champion == id)
		champion = no_member;
	for (auto each = pairs.begin(); each != pairs.end();)
		each = each->first.first == id || each->first.second == id ? pairs.erase(each) : std::next(each);
	if (current)
	{
		match_rec &match = matches[current];
		for (int side = 0; side < 2; side++)
			if (match.players[side] == id)
				end_match(match, 1 - side, outcome::opponent_left, found->second.name + " " + why, now);
	}
	for (auto &[match_id, match] : matches)
		match.watchers.erase(id);
	members.erase(found);
	for (auto &[other_id, other] : members)
		other.relays.erase(id);
	changed();
}

void host_core::kick(uint8_t id, time_point now)
{
	const auto found = members.find(id);
	if (found == members.end() || found->second.local)
		return;
	message sent;
	sent.type = kind::closed;
	sent.reason = uint8_t(close_reason::kicked);
	for (int times = 0; times < 3; times++)
		send(found->second, sent);
	banned.insert(host_part(found->second.where));
	remove(id, "was removed by the host", now);
}

void host_core::close()
{
	if (is_closed)
		return;
	message sent;
	sent.type = kind::closed;
	sent.reason = uint8_t(close_reason::host_left);
	for (int times = 0; times < 3; times++)
		for (auto &[id, each] : members)
			if (!each.local)
				send(each, sent);
	is_closed = true;
}

void host_core::notice(notice_code code, uint8_t a, uint8_t b, const std::string &text)
{
	message sent;
	sent.type = kind::notice;
	sent.reason = uint8_t(code);
	sent.member = a;
	sent.other = b;
	sent.text = text.substr(0, max_text);
	send_all(sent);
}

void host_core::send_roster()
{
	message sent;
	sent.type = kind::roster;
	sent.revision = revision;
	sent.champion = champion;
	sent.match_id = current;
	const match_rec *playing = current ? &matches[current] : nullptr;
	std::vector<uint8_t> ids;
	for (const auto &[id, each] : members)
	{
		member_entry entry;
		entry.id = id;
		entry.flags = each.flags;
		if (playing && (playing->players[0] == id || playing->players[1] == id))
			entry.flags |= flag_playing;
		entry.nat = uint8_t(each.nat);
		entry.wins = each.wins;
		entry.name = each.name;
		sent.members.push_back(entry);
		ids.push_back(id);
	}
	sent.queue = queue;
	for (size_t a = 0; a < ids.size(); a++)
		for (size_t b = a + 1; b < ids.size(); b++)
			sent.pairs.push_back(uint8_t(pair(ids[a], ids[b])));
	send_all(sent);
}

std::string host_core::unplayable_reason(uint8_t a, uint8_t b) const
{
	const auto found = pairs.find(ordered(a, b));
	std::string text = member_name(a) + " and " + member_name(b) + " cannot play each other: no direct connection";
	const auto ra = members.find(a), rb = members.find(b);
	if (ra != members.end() && rb != members.end())
		text += std::string(" (") + nat_kind_name(ra->second.nat) + " / " + nat_kind_name(rb->second.nat)
			+ (found != pairs.end() && !found->second.why.empty() ? ", " + found->second.why : "") + ")";
	return text;
}

void host_core::choose_next(time_point now)
{
	if (current || now < next_match_at || holding)
		return;
	// the champion, when it has a challenger it may ever play; else it steps down to the queue's end
	if (champion != no_member)
	{
		bool possible = false;
		for (const uint8_t each : queue)
			if (pair(champion, each) != pair_state::failed)
				possible = true;
		if (!possible && !queue.empty())
		{
			notice(notice_code::champion_steps_down, champion, no_member, "no one in the queue can connect to "
				+ member_name(champion) + ": the seat goes to the next pair");
			queue.push_back(champion);
			champion = no_member;
			changed();
		}
	}
	std::vector<uint8_t> order;
	if (champion != no_member)
		order.push_back(champion);
	order.insert(order.end(), queue.begin(), queue.end());
	for (size_t a = 0; a < order.size(); a++)
		for (size_t b = a + 1; b < order.size(); b++)
		{
			const pair_state state = pair(order[a], order[b]);
			if (state == pair_state::direct)
			{
				start_match(order[a], order[b], now);
				return;
			}
			if (state == pair_state::failed)
			{
				pair_rec &each = pairs[ordered(order[a], order[b])];
				if (!each.notified)
				{
					each.notified = true;
					notice(notice_code::pair_skipped, order[a], order[b], unplayable_reason(order[a], order[b]));
				}
				continue;
			}
			return;    // (still probing: its answer may decide the order)
		}
}

void host_core::start_match(uint8_t first, uint8_t second, time_point now)
{
	match_rec match;
	match.id = next_match_id++;
	// (the champion keeps its side; a new pair: the earlier in the queue is player 1)
	const int first_side = first == champion ? champion_side : 0;
	match.players[first_side] = first;
	match.players[1 - first_side] = second;
	match.started = now;
	queue.erase(std::remove(queue.begin(), queue.end(), first), queue.end());
	queue.erase(std::remove(queue.begin(), queue.end(), second), queue.end());
	for (auto &[id, each] : members)
		if (id != first && id != second)
			match.watchers[id];
	current = match.id;
	matches[match.id] = match;
	match_rec &kept = matches[match.id];
	kept.last_start_sent = now - start_resend;
	changed();
}

void host_core::stream(member_rec &from, const message &got, time_point now)
{
	const auto found = matches.find(got.match_id);
	if (found == matches.end())
		return;
	match_rec &match = found->second;
	int side = -1;
	for (int each = 0; each < 2; each++)
		if (match.players[each] == from.id)
			side = each;
	if (side < 0 || got.frame_bytes == 0)
		return;
	match.acked[side] = true;
	if (!match.frame_bytes)
		match.frame_bytes = got.frame_bytes;
	if (got.frame_bytes != match.frame_bytes)
		return;
	const size_t bytes = match.frame_bytes;
	const frame count = frame(got.inputs.size() / bytes);
	bool fresh = false;
	if (got.start <= match.log_end() + 1)
		for (frame index = 0; index < count; index++)
		{
			const frame at = got.start + index;
			const uint8_t *input = got.inputs.data() + size_t(index) * bytes;
			if (at <= match.log_end())
			{
				// (the other player's stream already gave this frame: both must agree)
				if (!std::equal(input, input + bytes, match.log.begin() + long(size_t(at) * bytes))
					&& !match.mismatch_noticed)
				{
					match.mismatch_noticed = true;
					notice(notice_code::desync, match.players[0], match.players[1], "the players' inputs of match "
						+ std::to_string(match.id) + " differ at frame " + std::to_string(at));
				}
				continue;
			}
			match.log.insert(match.log.end(), input, input + bytes);
			fresh = true;
		}
	for (const auto &[at, value] : got.checksums)
	{
		const auto known = match.checksums.find(at);
		if (known != match.checksums.end() && known->second != value && !match.mismatch_noticed)
		{
			match.mismatch_noticed = true;
			notice(notice_code::desync, match.players[0], match.players[1], "the players' games of match "
				+ std::to_string(match.id) + " differ at frame " + std::to_string(at));
		}
		if (known == match.checksums.end())
			fresh = true;
		match.checksums[at] = value;
	}
	message ack;
	ack.type = kind::stream_ack;
	ack.match_id = match.id;
	ack.inputs_through = match.log_end();
	ack.checksums_through = match.checksums.empty() ? no_frame : match.checksums.rbegin()->first;
	send(from, ack);
	if (fresh)
		for (auto &[id, each] : match.watchers)
			if (each.acked && members.count(id))
				feed(match, id, each, now, true);
}

void host_core::feed(match_rec &match, uint8_t id, watcher &each, time_point now, bool fresh)
{
	const frame end = match.log_end();
	const bool inputs_due = each.fed < end;
	const auto next_checksum = match.checksums.upper_bound(each.checksums_acked);
	const bool checksums_due = next_checksum != match.checksums.end();
	if (!inputs_due && !checksums_due)
		return;
	// (something new goes at once; what was sent and not acknowledged, again after feed_resend)
	if (!(fresh && end != each.last_sent_end) && now - each.last_sent < feed_resend)
		return;
	message sent;
	sent.type = kind::feed;
	sent.match_id = match.id;
	sent.start = each.fed + 1;
	sent.frame_bytes = match.frame_bytes;
	const frame count = std::min<frame>(end - each.fed, frame(max_stream_frames));
	if (count > 0)
		sent.inputs.assign(match.log.begin() + long(size_t(sent.start) * match.frame_bytes),
			match.log.begin() + long(size_t(sent.start + count) * match.frame_bytes));
	for (auto at = next_checksum; at != match.checksums.end() && sent.checksums.size() < max_checksums; ++at)
		sent.checksums.push_back(*at);
	send(members[id], sent);
	each.last_sent = now;
	each.last_sent_end = end;
}

void host_core::decide(match_rec &match, time_point now)
{
	if (match.ended)
		return;
	const auto &r = match.results;
	for (int side = 0; side < 2; side++)
		if (r[side] == outcome::opponent_left && r[1 - side] != outcome::opponent_left)
			return end_match(match, side, outcome::opponent_left, member_name(match.players[1 - side]) + " left", now);
	for (int side = 0; side < 2; side++)
		if (r[side] == outcome::no_connection)
		{
			pair_rec &each = pairs[ordered(match.players[0], match.players[1])];
			each.state = pair_state::failed;
			each.why = "their match could not connect";
			return end_match(match, -1, outcome::no_connection, unplayable_reason(match.players[0], match.players[1]),
				now);
		}
	for (int side = 0; side < 2; side++)
		if (r[side] == outcome::desync || r[side] == outcome::aborted)
			return end_match(match, -1, *r[side], outcome_text(*r[side]), now);
	if (r[0] && r[1])
	{
		if (*r[0] == *r[1] && (*r[0] == outcome::side0_won || *r[0] == outcome::side1_won))
			return end_match(match, *r[0] == outcome::side0_won ? 0 : 1, *r[0], outcome_text(*r[0]), now);
		return end_match(match, -1, outcome::aborted, "the players' results disagree", now);
	}
	for (int side = 0; side < 2; side++)
		if (r[side] && (*r[side] == outcome::side0_won || *r[side] == outcome::side1_won)
			&& now - match.first_result >= config.result_wait)
			return end_match(match, *r[side] == outcome::side0_won ? 0 : 1, *r[side], outcome_text(*r[side]), now);
}

void host_core::end_match(match_rec &match, int winner_side, outcome how, const std::string &text, time_point now)
{
	if (match.ended)
		return;
	match.ended = true;
	match.ended_at = now;
	frame frames = 0;
	for (int side = 0; side < 2; side++)
		if (match.results[side] && match.result_frames[side] > 0)
			frames = frames ? std::min(frames, match.result_frames[side]) : match.result_frames[side];
	match.final_frame = frames > 0 ? std::min(frames - 1, match.log_end()) : match.log_end();
	const uint8_t winner = winner_side >= 0 ? match.players[winner_side] : no_member;
	const uint8_t loser = winner_side >= 0 ? match.players[1 - winner_side] : no_member;
	// winner stays: the loser to the queue's end; with no winner, the champion stays and the other goes to the end
	auto requeue = [&](uint8_t id) {
		const auto rec = members.find(id);
		if (rec != members.end() && eligible(rec->second)
			&& std::find(queue.begin(), queue.end(), id) == queue.end() && id != champion)
			queue.push_back(id);
	};
	if (winner != no_member)
	{
		if (members.count(winner))
		{
			members[winner].wins++;
			if (champion != winner && champion != no_member)
				requeue(champion);
			champion = winner;
			champion_side = winner_side;
		}
		requeue(loser);
	}
	else
		for (int side = 0; side < 2; side++)
			if (match.players[side] != champion)
				requeue(match.players[side]);
	if (champion != no_member && !members.count(champion))
		champion = no_member;
	match.end.type = kind::match_end;
	match.end.match_id = match.id;
	match.end.winner = winner;
	match.end.loser = loser;
	match.end.reason = uint8_t(how);
	match.end.frames = match.final_frame;
	match.end.text = text;
	match.last_end_sent = now - end_resend;
	if (current == match.id)
		current = 0;
	next_match_at = now + config.intermission;
	changed();
}

void host_core::poll(time_point now)
{
	if (is_closed)
		return;
	relay_attachments(now);
	for (auto each = members.begin(); each != members.end();)
	{
		const uint8_t id = each->first;
		const bool gone = !each->second.local && now - each->second.heard > config.member_timeout;
		++each;
		if (gone)
			remove(id, "timed out", now);
	}
	for (auto &[key, each] : pairs)
		if (each.state == pair_state::probing && now - each.introduced > config.pair_timeout)
		{
			each.state = pair_state::failed;
			each.why = "no answer to their probes in time";
			changed();
		}
		// (again while the pair is unresolved: an introduction lost, or come before its member's welcome)
		else if (each.state == pair_state::probing && now - each.last_sent >= introduce_resend)
			send_introductions(key.first, key.second, each, now);
	if (current)
	{
		match_rec &match = matches[current];
		if (!match.acked[0] || !match.acked[1])
		{
			if (now - match.started > config.match_ack_timeout)
				end_match(match, -1, outcome::aborted, "a player did not answer the match's start", now);
			else if (now - match.last_start_sent >= start_resend)
			{
				for (int side = 0; side < 2; side++)
					if (!match.acked[side] && members.count(match.players[side]))
					{
						message sent;
						sent.type = kind::match_start;
						sent.match_id = match.id;
						sent.side = uint8_t(side);
						sent.other = match.players[1 - side];
						sent.options = config.options;
						sent.checksum_interval = config.checksum_interval;
						sent.candidates = candidates_of(members[match.players[1 - side]]);
						send(members[match.players[side]], sent);
					}
				match.last_start_sent = now;
			}
		}
		if (!match.ended)
			decide(match, now);
	}
	for (auto each = matches.begin(); each != matches.end();)
	{
		match_rec &match = each->second;
		for (auto viewer = match.watchers.begin(); viewer != match.watchers.end();)
		{
			if (!members.count(viewer->first))
			{
				viewer = match.watchers.erase(viewer);
				continue;
			}
			watcher &state = viewer->second;
			if (!state.acked && now - state.last_sent >= feed_resend && !match.ended)
			{
				message sent;
				sent.type = kind::match_watch;
				sent.match_id = match.id;
				sent.players[0] = match.players[0];
				sent.players[1] = match.players[1];
				sent.options = config.options;
				sent.checksum_interval = config.checksum_interval;
				send(members[viewer->first], sent);
				state.last_sent = now;
			}
			else if (state.acked)
				feed(match, viewer->first, state, now, false);
			const bool done = match.ended && state.fed >= match.final_frame;
			viewer = done ? match.watchers.erase(viewer) : std::next(viewer);
		}
		if (match.ended && match.end_sends < 3 && now - match.last_end_sent >= end_resend)
		{
			send_all(match.end);
			match.end_sends++;
			match.last_end_sent = now;
		}
		// (an ended match is kept while its spectators catch up, at most a minute)
		const bool finished = match.ended && match.end_sends >= 3
			&& (match.watchers.empty() || now - match.ended_at > std::chrono::seconds(60));
		each = finished ? matches.erase(each) : std::next(each);
	}
	choose_next(now);
	if (dirty || now - last_roster >= config.heartbeat)
	{
		if (dirty)
			revision++;
		dirty = false;
		send_roster();
		last_roster = now;
	}
}

// ---- a member's part ----

class member_core
{
public:
	using wire_fn = std::function<void(const address &, const message &)>;

	member_core(const room_config &config, std::vector<address> own, std::vector<address> host_candidates, wire_fn wire,
		std::deque<message> *to_host, std::vector<room_event> &events, mux_transport &mux)
		: config(config), own(std::move(own)), host_candidates(std::move(host_candidates)), wire(std::move(wire)),
		  to_host(to_host), events(events), mux(mux)
	{
		nonce = random_u64();
	}

	// The host's own member: in at once
	void join_locally(uint64_t local_token, time_point now)
	{
		state = phase::joined;
		id = host_member;
		token = local_token;
		heard_host = now;
		room_event made;
		made.kind = room_event_kind::joined;
		made.member = id;
		events.push_back(made);
	}

	void receive(const address &from, const message &got, time_point now);
	void receive_probe(const address &from, const message &got, time_point now);
	void poll(time_point now);
	void leave();

	uint8_t self() const { return id; }
	bool closed() const { return state == phase::closed; }
	std::vector<member_view> members() const;
	pair_state connectivity(uint8_t a, uint8_t b) const
	{
		if (a == b)
			return pair_state::self;
		const auto found = pairs.find(ordered(a, b));
		return found == pairs.end() ? pair_state::unknown : found->second;
	}
	const std::vector<uint8_t> &queue() const { return queue_; }
	uint8_t champion() const { return champion_; }
	uint32_t current_match() const { return match_id; }
	const std::vector<uint8_t> *attachment_of(uint8_t member) const
	{
		if (member == id)
			return &config.attachment;
		const auto found = attached.find(member);
		return found == attached.end() ? nullptr : found->second.bytes();
	}
	int round_trip(uint8_t member) const
	{
		const auto found = peers.find(member);
		return found == peers.end() || !found->second.answered ? -1 : int(found->second.rtt);
	}

	void attach(session *playing)
	{
		if (play)
			play->session_ = playing;
	}
	void attach(spectator_session *watching)
	{
		if (watch)
		{
			watch->spectator = watching;
			watch->pushed = no_frame;
			watch->checksums_pushed = 0;
			watch->finish_told = false;
		}
	}
	void report(outcome how, frame frames, time_point now)
	{
		if (!play || play->result)
			return;
		play->result = how;
		play->result_frames = frames;
		play->result_at = now;
		if (play->session_)
			play->session_->take_confirmed(play->pending);
	}

private:
	enum class phase { joining, joined, closed };
	struct peer_link
	{
		uint64_t key = 0;
		std::vector<address> candidates;
		pair_state state = pair_state::probing;
		address working;
		time_point introduced{}, last_probe{}, last_report{};
		uint16_t rtt = 0;
		bool answered = false;
	};
	struct local_match
	{
		uint32_t id = 0;
		int side = 0;
		uint8_t opponent = no_member;
		session *session_ = nullptr;
		confirmed_frames pending;          // taken from the session, not yet acknowledged by the host
		time_point last_stream{};
		std::optional<outcome> result;
		frame result_frames = 0;
		time_point result_at{}, last_result{};
		bool ended = false;
	};
	struct watch_state
	{
		uint32_t id = 0;
		std::vector<uint8_t> log;
		uint8_t frame_bytes = 0;
		std::vector<std::pair<frame, uint64_t>> checksums;
		frame checksums_through = no_frame;
		frame final_frame = no_frame;
		spectator_session *spectator = nullptr;
		frame pushed = no_frame;
		size_t checksums_pushed = 0;
		bool finish_told = false, desync_reported = false, ended = false;
		frame received() const { return frame_bytes ? frame(log.size() / frame_bytes) - 1 : no_frame; }
	};

	void send_host(message sent)
	{
		sent.member = id;
		sent.token = token;
		if (to_host)
			to_host->push_back(std::move(sent));
		else
			wire(host_address, sent);
	}
	void emit(room_event_kind kind, const std::string &text = {}, uint8_t member = no_member, uint8_t other = no_member)
	{
		room_event made;
		made.kind = kind;
		made.text = text;
		made.member = member;
		made.other = other;
		events.push_back(made);
	}
	void close(const std::string &why)
	{
		if (state == phase::closed)
			return;
		const bool joined = state == phase::joined;
		state = phase::closed;
		emit(joined ? room_event_kind::room_closed : room_event_kind::join_failed, why);
	}
	std::string name_of(uint8_t member) const
	{
		for (const member_entry &each : roster)
			if (each.id == member)
				return each.name;
		return "member " + std::to_string(member);
	}
	void apply_roster(const message &got, time_point now);
	void start_play(const message &got);
	void start_watch(const message &got);
	void push_to_spectator();
	void end_local(const message &got);

	room_config config;
	std::vector<address> own, host_candidates;
	wire_fn wire;
	std::deque<message> *to_host;
	std::vector<room_event> &events;
	mux_transport &mux;
	phase state = phase::joining;
	uint8_t id = no_member;
	uint64_t token = 0, nonce = 0;
	address host_address;
	time_point join_started{}, last_join{}, heard_host{}, last_heartbeat{};
	bool began = false;
	// the roster
	uint32_t revision = 0, match_id = 0;
	std::vector<member_entry> roster;
	std::vector<uint8_t> queue_;
	uint8_t champion_ = no_member;
	std::map<pair_key_t, pair_state> pairs;
	// pairs, the match played, the match watched
	std::map<uint8_t, peer_link> peers;
	std::optional<local_match> play;
	std::optional<watch_state> watch;
	uint32_t last_ended = 0;
	time_point now_{};
	// the attachments: this member's, to the host; the others', from it
	attachment_sender upload{ config.attachment };
	std::map<uint8_t, attachment_receiver> attached;
};

std::vector<member_view> member_core::members() const
{
	std::vector<member_view> list;
	for (const member_entry &each : roster)
	{
		member_view view;
		view.id = each.id;
		view.name = each.name;
		view.host = each.flags & flag_host;
		view.spectator_only = each.flags & flag_spectator_only;
		view.playing = each.flags & flag_playing;
		view.nat = nat_kind(each.nat);
		view.wins = each.wins;
		list.push_back(view);
	}
	return list;
}

void member_core::receive(const address &from, const message &got, time_point now)
{
	if (state == phase::closed)
		return;
	if (got.type == kind::welcome || got.type == kind::refuse)
	{
		if (state != phase::joining || got.nonce != nonce)
			return;
		if (got.type == kind::refuse)
		{
			close(std::string("the host refused: ") + refusal_text(refusal(got.reason)));
			return;
		}
		state = phase::joined;
		id = got.member;
		token = got.token;
		host_address = from;
		heard_host = now;
		last_heartbeat = now;
		emit(room_event_kind::joined, {}, id);
		return;
	}
	if (state != phase::joined || got.token != token || (to_host ? from != local_address : from != host_address))
		return;
	heard_host = now;
	switch (got.type)
	{
	case kind::roster:
		apply_roster(got, now);
		break;
	case kind::closed:
		close(close_reason(got.reason) == close_reason::kicked ? "the host removed you from the room"
			: "the host closed the room");
		break;
	case kind::introduce:
	{
		auto found = peers.find(got.other);
		if (found != peers.end() && found->second.key == got.pair_key)
			break;
		peer_link link;
		link.key = got.pair_key;
		// (the host as a peer: the address its datagrams come from, first)
		if (got.other == host_member && !to_host)
			add_unique(link.candidates, host_address);
		for (const address &each : got.candidates)
			add_unique(link.candidates, each);
		link.introduced = now;
		link.last_probe = now - config.probe_interval;
		peers[got.other] = link;
		break;
	}
	case kind::match_start:
		if (got.match_id > last_ended && (!play || play->id != got.match_id))
			start_play(got);
		if (play && play->id == got.match_id)
		{
			message ack;
			ack.type = kind::match_ack;
			ack.match_id = got.match_id;
			send_host(ack);
		}
		break;
	case kind::match_watch:
		if (got.match_id > last_ended && (!watch || watch->id != got.match_id))
			start_watch(got);
		if (watch && watch->id == got.match_id)
		{
			message ack;
			ack.type = kind::feed_ack;
			ack.match_id = got.match_id;
			ack.inputs_through = watch->received();
			ack.checksums_through = watch->checksums_through;
			send_host(ack);
		}
		break;
	case kind::stream_ack:
		if (play && play->id == got.match_id)
		{
			confirmed_frames &pending = play->pending;
			const size_t bytes = size_t(2 * config.input_size);
			if (!pending.inputs.empty() && got.inputs_through >= pending.first)
			{
				const size_t drop = std::min(pending.inputs.size() / bytes, size_t(got.inputs_through - pending.first + 1));
				pending.inputs.erase(pending.inputs.begin(), pending.inputs.begin() + long(drop * bytes));
				pending.first += frame(drop);
			}
			pending.checksums.erase(std::remove_if(pending.checksums.begin(), pending.checksums.end(),
				[&](const std::pair<frame, uint64_t> &each) { return each.first <= got.checksums_through; }),
				pending.checksums.end());
			if (pending.inputs.empty() && got.inputs_through >= pending.first)
				pending.first = got.inputs_through + 1;
		}
		break;
	case kind::feed:
		if (watch && watch->id == got.match_id && got.frame_bytes)
		{
			if (!watch->frame_bytes)
				watch->frame_bytes = got.frame_bytes;
			if (got.frame_bytes == watch->frame_bytes && got.start <= watch->received() + 1)
			{
				const size_t bytes = watch->frame_bytes;
				const frame count = frame(got.inputs.size() / bytes);
				for (frame index = 0; index < count; index++)
					if (got.start + index > watch->received())
						watch->log.insert(watch->log.end(), got.inputs.begin() + long(size_t(index) * bytes),
							got.inputs.begin() + long(size_t(index + 1) * bytes));
			}
			for (const auto &each : got.checksums)
				if (each.first > watch->checksums_through)
				{
					watch->checksums.push_back(each);
					watch->checksums_through = each.first;
				}
			message ack;
			ack.type = kind::feed_ack;
			ack.match_id = got.match_id;
			ack.inputs_through = watch->received();
			ack.checksums_through = watch->checksums_through;
			send_host(ack);
			push_to_spectator();
		}
		break;
	case kind::match_end:
		end_local(got);
		break;
	case kind::notice:
		emit(room_event_kind::notice, got.text, got.member, got.other);
		break;
	case kind::attachment:
	{
		attachment_piece piece;
		piece.total = got.total;
		piece.offset = got.offset;
		piece.bytes = got.blob;
		// (a first chunk again over a whole one, or of another size: a new member of that id, or its ack lost)
		attachment_receiver &into = attached[got.other];
		if (piece.offset == 0 && (into.complete() || !into.take(piece)))
		{
			into = attachment_receiver();
			into.take(piece);
		}
		else if (piece.offset != 0 && !into.take(piece))
			break;
		message ack;
		ack.type = kind::attachment_ack;
		ack.other = got.other;
		ack.offset = into.through();
		send_host(ack);
		break;
	}
	case kind::attachment_ack:
		if (got.other == id)
			upload.acknowledged(got.offset);
		break;
	default:
		break;
	}
}

void member_core::apply_roster(const message &got, time_point)
{
	// (the attachments of members gone)
	for (auto each = attached.begin(); each != attached.end();)
		each = std::none_of(got.members.begin(), got.members.end(),
			[&](const member_entry &entry) { return entry.id == each->first; }) ? attached.erase(each) : std::next(each);
	// what changed: members in and out, pairs, the queue
	std::map<uint8_t, std::string> before, after;
	for (const member_entry &each : roster)
		before[each.id] = each.name;
	for (const member_entry &each : got.members)
		after[each.id] = each.name;
	for (const auto &[member, name] : after)
		if (!before.count(member) && member != id)
		{
			room_event made;
			made.kind = room_event_kind::member_joined;
			made.member = member;
			made.name = name;
			events.push_back(made);
		}
	for (const auto &[member, name] : before)
		if (!after.count(member))
		{
			room_event made;
			made.kind = room_event_kind::member_left;
			made.member = member;
			made.name = name;
			events.push_back(made);
			peers.erase(member);
		}
	std::map<pair_key_t, pair_state> now_pairs;
	size_t index = 0;
	for (size_t a = 0; a < got.members.size(); a++)
		for (size_t b = a + 1; b < got.members.size(); b++, index++)
			if (index < got.pairs.size())
				now_pairs[ordered(got.members[a].id, got.members[b].id)] = pair_state(got.pairs[index]);
	for (const auto &[key, value] : now_pairs)
	{
		const auto old = pairs.find(key);
		if (old == pairs.end() || old->second != value)
		{
			room_event made;
			made.kind = room_event_kind::connectivity;
			made.member = key.first;
			made.other = key.second;
			made.pair = value;
			events.push_back(made);
		}
	}
	const bool queue_moved = got.queue != queue_ || got.champion != champion_;
	roster = got.members;
	pairs = now_pairs;
	queue_ = got.queue;
	champion_ = got.champion;
	revision = got.revision;
	match_id = got.match_id;
	if (queue_moved)
		emit(room_event_kind::queue_changed);
}

void member_core::start_play(const message &got)
{
	local_match made;
	made.id = got.match_id;
	made.side = got.side;
	made.opponent = got.other;
	play = made;
	// (nothing of an earlier session's on the socket)
	mux.flush(mux_transport::channel::session);
	room_event event;
	event.kind = room_event_kind::match_starting;
	match_info &info = event.match;
	info.id = got.match_id;
	info.side = got.side;
	info.players[got.side] = id;
	info.players[1 - got.side] = got.other;
	info.names[got.side] = name_of(id);
	info.names[1 - got.side] = name_of(got.other);
	info.setup.players = 2;
	info.setup.local_player = got.side;
	info.setup.input_size = config.input_size;
	info.setup.input_delay = config.input_delay;
	info.setup.options = got.options;
	info.setup.checksum_interval = got.checksum_interval;
	info.setup.game_id = mix_game_id(config.game_id, got.match_id);
	// the opponent: where its probes answered from, then the rest
	const auto known = peers.find(got.other);
	if (known != peers.end() && !known->second.working.empty())
		info.remote.candidates.push_back(known->second.working);
	for (const address &each : got.candidates)
		add_unique(info.remote.candidates, each);
	event.member = got.other;
	events.push_back(event);
}

void member_core::start_watch(const message &got)
{
	watch_state made;
	made.id = got.match_id;
	watch = made;
	room_event event;
	event.kind = room_event_kind::spectating;
	match_info &info = event.match;
	info.id = got.match_id;
	info.players[0] = got.players[0];
	info.players[1] = got.players[1];
	info.names[0] = name_of(got.players[0]);
	info.names[1] = name_of(got.players[1]);
	info.setup.players = 2;
	info.setup.input_size = config.input_size;
	info.setup.options = got.options;
	info.setup.checksum_interval = got.checksum_interval;
	info.setup.game_id = mix_game_id(config.game_id, got.match_id);
	events.push_back(event);
}

void member_core::push_to_spectator()
{
	if (!watch || !watch->spectator)
		return;
	watch_state &each = *watch;
	if (each.frame_bytes && each.received() > each.pushed)
	{
		const frame first = each.pushed + 1;
		each.spectator->feed(first, each.log.data() + size_t(first) * each.frame_bytes, size_t(each.received() - each.pushed));
		each.pushed = each.received();
	}
	for (; each.checksums_pushed < each.checksums.size(); each.checksums_pushed++)
		each.spectator->feed_checksum(each.checksums[each.checksums_pushed].first,
			each.checksums[each.checksums_pushed].second);
	if (each.final_frame != no_frame && !each.finish_told)
	{
		each.spectator->finish(each.final_frame);
		each.finish_told = true;
	}
	if (each.spectator->desynchronized() && !each.desync_reported)
	{
		each.desync_reported = true;
		message sent;
		sent.type = kind::desync_report;
		sent.match_id = each.id;
		sent.frames = each.spectator->stats().current;
		send_host(sent);
	}
}

void member_core::end_local(const message &got)
{
	if (got.match_id <= last_ended && !(watch && watch->id == got.match_id && watch->final_frame == no_frame))
		return;
	const bool mine = play && play->id == got.match_id;
	const bool watched = watch && watch->id == got.match_id;
	last_ended = std::max(last_ended, got.match_id);
	room_event event;
	event.kind = room_event_kind::match_ended;
	event.member = got.winner;
	event.other = got.loser;
	event.text = got.text.empty() ? outcome_text(outcome(got.reason)) : got.text;
	event.match.id = got.match_id;
	event.match.final_frame = got.frames;
	if (mine)
	{
		event.match.side = play->side;
		play.reset();
	}
	if (watched)
	{
		watch->final_frame = got.frames;
		watch->ended = true;
		push_to_spectator();
	}
	if (mine || watched || got.match_id)
		events.push_back(event);
}

void member_core::receive_probe(const address &from, const message &got, time_point now)
{
	if (state != phase::joined || got.other != id)
		return;
	const auto found = peers.find(got.member);
	if (found == peers.end() || found->second.key != got.pair_key)
		return;
	peer_link &link = found->second;
	if (got.type == kind::probe)
	{
		message reply;
		reply.type = kind::probe_reply;
		reply.pair_key = link.key;
		reply.member = id;
		reply.other = got.member;
		reply.probe_nonce = got.probe_nonce;
		wire(from, reply);
		return;
	}
	// (every answer, the keep-alive's too, gives the round trip as it is now)
	const uint32_t sent_ms = got.probe_nonce;
	const uint32_t now_ms = uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
	link.rtt = uint16_t(std::min<uint32_t>(now_ms - sent_ms, 65535));
	link.answered = true;
	if (link.state != pair_state::direct)
	{
		link.state = pair_state::direct;
		link.working = from;
		link.last_report = now - report_resend;
	}
}

void member_core::leave()
{
	if (state == phase::joined && !to_host)
	{
		message sent;
		sent.type = kind::leave;
		for (int times = 0; times < 3; times++)
			send_host(sent);
	}
	state = phase::closed;
}

void member_core::poll(time_point now)
{
	now_ = now;
	if (state == phase::closed)
		return;
	if (!began)
	{
		began = true;
		join_started = now;
		last_join = now - config.join_retry;
	}
	if (state == phase::joining)
	{
		if (now - join_started > config.join_timeout)
		{
			close("the host did not answer: it may have closed the room, or its router may need port mapping "
				"(UPnP, NAT-PMP or PCP) to let players in");
			return;
		}
		if (now - last_join >= config.join_retry)
		{
			message sent;
			sent.type = kind::join;
			sent.nonce = nonce;
			sent.game_id = config.game_id;
			sent.flags = config.spectator_only ? flag_spectator_only : 0;
			sent.nat = uint8_t(config.nat);
			sent.input_delay = config.input_delay;
			sent.name = config.name.substr(0, max_name);
			sent.candidates = own;
			if (sent.candidates.size() > max_candidates)
				sent.candidates.resize(max_candidates);
			for (const address &each : host_candidates)
				wire(each, sent);
			last_join = now;
		}
		return;
	}
	if (!to_host && now - heard_host > config.member_timeout)
	{
		close("the host is gone (nothing heard for " + std::to_string(config.member_timeout.count() / 1000) + " s)");
		return;
	}
	if (!to_host && now - last_heartbeat >= config.heartbeat)
	{
		message sent;
		sent.type = kind::heartbeat;
		send_host(sent);
		last_heartbeat = now;
	}
	// this member's attachment, to the host
	for (const attachment_piece &piece : upload.due(now))
	{
		message sent;
		sent.type = kind::attachment;
		sent.other = id;
		sent.total = piece.total;
		sent.offset = piece.offset;
		sent.blob = piece.bytes;
		send_host(sent);
	}
	// the pairs: probes to every candidate until one answers, then now and then to keep the way open
	const uint32_t now_ms = uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count());
	for (auto &[other, link] : peers)
	{
		if (link.state == pair_state::probing && now - link.introduced > config.probe_window)
		{
			link.state = pair_state::failed;
			link.last_report = now - report_resend;
		}
		const bool probing = link.state == pair_state::probing && now - link.last_probe >= config.probe_interval;
		const bool keeping = link.state == pair_state::direct && now - link.last_probe >= config.keep_alive;
		if (probing || keeping)
		{
			message probe;
			probe.type = kind::probe;
			probe.pair_key = link.key;
			probe.member = id;
			probe.other = other;
			probe.probe_nonce = now_ms;
			if (keeping)
				wire(link.working, probe);
			else
				for (const address &each : link.candidates)
					wire(each, probe);
			link.last_probe = now;
		}
		const pair_state known = connectivity(id, other);
		if (link.state != pair_state::probing && known != pair_state::direct && known != pair_state::failed
			&& now - link.last_report >= report_resend)
		{
			message report;
			report.type = kind::pair_report;
			report.other = other;
			report.reason = uint8_t(link.state);
			report.rtt_ms = link.rtt;
			report.via = link.working;
			send_host(report);
			link.last_report = now;
		}
	}
	// the match played: its confirmed frames to the host, then the result once the host has them
	if (play)
	{
		local_match &match = *play;
		if (match.session_)
			match.session_->take_confirmed(match.pending);
		confirmed_frames &pending = match.pending;
		const size_t bytes = size_t(2 * config.input_size);
		if ((!pending.inputs.empty() || !pending.checksums.empty()) && now - match.last_stream >= config.stream_interval)
		{
			message sent;
			sent.type = kind::stream;
			sent.match_id = match.id;
			sent.start = pending.first;
			sent.frame_bytes = uint8_t(bytes);
			const size_t count = std::min(pending.inputs.size() / bytes, max_stream_frames);
			sent.inputs.assign(pending.inputs.begin(), pending.inputs.begin() + long(count * bytes));
			for (size_t index = 0; index < pending.checksums.size() && index < max_checksums; index++)
				sent.checksums.push_back(pending.checksums[index]);
			send_host(sent);
			match.last_stream = now;
		}
		const bool streamed = pending.inputs.empty() && pending.first >= match.result_frames;
		if (match.result && (streamed || now - match.result_at >= result_grace) && now - match.last_result >= result_resend)
		{
			message sent;
			sent.type = kind::match_result;
			sent.match_id = match.id;
			sent.reason = uint8_t(*match.result);
			sent.frames = match.result_frames;
			send_host(sent);
			match.last_result = now;
		}
	}
	if (watch)
		push_to_spectator();
}

// ---- the room ----

room::room(mux_transport &mux, const room_config &config) : mux(mux), config(config) {}

room::~room() = default;

std::unique_ptr<room> room::host(mux_transport &mux, const room_config &config, std::vector<address> candidates)
{
	std::unique_ptr<room> made(new room(mux, config));
	made->invitation_.game_id = config.game_id;
	random_bytes(made->invitation_.secret.data(), made->invitation_.secret.size());
	made->invitation_.candidates = candidates;
	room *self = made.get();
	auto wire = [self](const address &to, const message &sent) {
		const std::vector<uint8_t> bytes = encode(sent, self->invitation_.secret);
		self->mux.room().send(to, bytes.data(), bytes.size());
	};
	made->host_ = std::make_unique<host_core>(config, candidates, wire, made->to_member);
	made->member_ = std::make_unique<member_core>(config, candidates, std::vector<address>{}, wire, &made->to_host,
		made->events, mux);
	return made;
}

std::unique_ptr<room> room::join(mux_transport &mux, const room_config &config, const invite &code,
	std::vector<address> candidates)
{
	std::unique_ptr<room> made(new room(mux, config));
	made->invitation_ = code;
	room *self = made.get();
	auto wire = [self](const address &to, const message &sent) {
		const std::vector<uint8_t> bytes = encode(sent, self->invitation_.secret);
		self->mux.room().send(to, bytes.data(), bytes.size());
	};
	made->member_ = std::make_unique<member_core>(config, candidates, code.candidates, wire, nullptr, made->events,
		mux);
	return made;
}

void room::pump_local()
{
	if (!host_)
		return;
	for (int rounds = 0; rounds < 64 && (!to_host.empty() || !to_member.empty()); rounds++)
	{
		while (!to_host.empty())
		{
			const message got = std::move(to_host.front());
			to_host.pop_front();
			host_->receive(local_address, got, now);
		}
		while (!to_member.empty())
		{
			const message got = std::move(to_member.front());
			to_member.pop_front();
			member_->receive(local_address, got, now);
		}
	}
}

void room::poll(time_point at)
{
	now = at;
	if (host_ && !started_locally)
	{
		started_locally = true;
		member_->join_locally(host_->local_token(), now);
	}
	address from;
	std::vector<uint8_t> data;
	while (mux.room().receive(from, data))
	{
		const auto got = decode(data.data(), data.size(), invitation_.secret);
		if (!got)
			continue;
		switch (got->type)
		{
		case kind::probe:
		case kind::probe_reply:
			member_->receive_probe(from, *got, now);
			break;
		case kind::join:
		case kind::heartbeat:
		case kind::leave:
		case kind::pair_report:
		case kind::match_ack:
		case kind::stream:
		case kind::feed_ack:
		case kind::match_result:
		case kind::desync_report:
			if (host_)
				host_->receive(from, *got, now);
			break;
		case kind::attachment:
		case kind::attachment_ack:
			// (both ways: to the host from a member, to a member from the host)
			if (host_)
				host_->receive(from, *got, now);
			else
				member_->receive(from, *got, now);
			break;
		default:
			if (!host_)
				member_->receive(from, *got, now);
			break;
		}
		pump_local();
	}
	if (host_)
		host_->poll(now);
	pump_local();
	member_->poll(now);
	pump_local();
}

std::vector<room_event> room::take_events()
{
	std::vector<room_event> taken;
	taken.swap(events);
	return taken;
}

uint8_t room::self() const { return member_->self(); }
bool room::closed() const { return host_ ? host_closed : member_->closed(); }

std::string room::invite_code() const
{
	invite made = invitation_;
	made.expires = unix_now() + uint64_t(config.invite_lifetime.count());
	return encode_invite(made);
}

std::vector<member_view> room::members() const { return member_->members(); }
pair_state room::connectivity(uint8_t a, uint8_t b) const { return member_->connectivity(a, b); }
std::vector<uint8_t> room::queue() const { return member_->queue(); }
uint8_t room::champion() const { return member_->champion(); }
uint32_t room::current_match() const { return member_->current_match(); }
const std::vector<uint8_t> *room::attachment_of(uint8_t member) const { return member_->attachment_of(member); }
int room::round_trip(uint8_t member) const { return member_->round_trip(member); }
void room::attach(session *playing) { member_->attach(playing); }
void room::attach(spectator_session *watching) { member_->attach(watching); }

void room::report_result(int winner_side, frame frames)
{
	member_->report(winner_side == 0 ? outcome::side0_won : outcome::side1_won, frames, now);
}

void room::report_problem(outcome why)
{
	member_->report(why, 0, now);
}

void room::hold_matches(bool held)
{
	if (host_)
		host_->hold(held);
}

void room::kick(uint8_t member)
{
	if (host_)
	{
		host_->kick(member, now);
		pump_local();
	}
}

void room::leave()
{
	if (host_)
	{
		host_->close();
		host_closed = true;
		member_->leave();
		return;
	}
	member_->leave();
}

pair_state room::host_pair(uint8_t a, uint8_t b) const
{
	return host_ ? host_->pair(a, b) : pair_state::unknown;
}

uint32_t room::matches_started() const
{
	return host_ ? host_->started() : 0;
}

} // namespace netplay::rooms
