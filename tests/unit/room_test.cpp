/* Unit tests of the room (netplay/room.h, room_protocol.h, spectator.h) on the in-memory network: the protocol (every
   kind round trips; a wrong key, a changed byte, a short datagram refused); a small open room (joining, a full room,
   another build, winner-stays matches, spectators that see every frame as the players did, a player leaving
   mid-match, a kick, the host leaving); an 8-member room over simulated NATs of mixed kinds (the pairwise matrix as the
   NATs allow, pairs with no direct path skipped with a reason, matches between members connected directly through
   the host's introduction, never through the host); and a host behind a NAT that lets no one in */
#define CHECK_MAIN
#include "check.h"
#include "support/fake_game.h"

#include "netplay/memory_transport.h"
#include "netplay/mux_transport.h"
#include "netplay/nat_simulation.h"
#include "netplay/room.h"
#include "netplay/session.h"
#include "netplay/spectator.h"

#include <functional>
#include <set>

using namespace netplay;
using namespace netplay::rooms;
using namespace std::chrono_literals;

namespace
{

constexpr uint32_t game_code = 0x53463254u;

hash_key test_key()
{
	hash_key key;
	for (size_t index = 0; index < key.size(); index++)
		key[index] = uint8_t(index * 7 + 1);
	return key;
}

// Counts the session's datagrams that reach an endpoint (for "never through the host")
struct counting_transport final : transport
{
	explicit counting_transport(std::unique_ptr<transport> inner) : inner(std::move(inner)) {}
	void send(const address &to, const uint8_t *data, size_t size) override { inner->send(to, data, size); }
	bool receive(address &from, std::vector<uint8_t> &data) override
	{
		if (!inner->receive(from, data))
			return false;
		if (mux_transport::classify(data.data(), data.size()) == mux_transport::channel::session)
			session_datagrams++;
		return true;
	}
	std::unique_ptr<transport> inner;
	uint64_t session_datagrams = 0;
};

struct match_record
{
	uint32_t id = 0;
	uint8_t players[2] = { no_member, no_member };
	uint8_t winner = no_member;
	std::map<frame, uint64_t> log;    // a player's, frames 0 .. frames - 1
	int logs = 0, spectators_checked = 0, spectator_mismatches = 0;
	bool connected[2] = { false, false };
	uint64_t host_session_datagrams_at_start = 0;
};

struct node
{
	std::unique_ptr<counting_transport> end;
	std::unique_ptr<mux_transport> mux;
	std::unique_ptr<room> joined;
	fake_game game;
	std::unique_ptr<session> playing;
	std::unique_ptr<spectator_session> watching;
	match_info play_info, watch_info;
	bool reported = false;
	std::vector<room_event> seen;
};

struct world
{
	memory_network internet;
	std::vector<std::unique_ptr<simulated_nat>> nats;
	std::vector<node> nodes;
	time_point now{};
	int frames = 120;
	std::map<uint32_t, match_record> matches;
	std::vector<uint32_t> order;    // matches in the order they started
	std::vector<std::string> notices;
	// who wins: by default player 1 (side 0); a test may favour a member
	std::function<int(const match_info &)> winner = [](const match_info &) { return 0; };

	explicit world(uint32_t seed, size_t count) : internet(seed), nodes(count)
	{
		internet.set_conditions({ 15ms, 5ms, 0, 0 });
	}

	room_config config_for(const std::string &name) const
	{
		room_config config;
		config.name = name;
		config.game_id = game_code;
		return config;
	}
	void attach_end(size_t index, std::unique_ptr<transport> end)
	{
		nodes[index].end = std::make_unique<counting_transport>(std::move(end));
		nodes[index].mux = std::make_unique<mux_transport>(*nodes[index].end);
	}

	void handle(size_t index, const room_event &got)
	{
		node &each = nodes[index];
		each.seen.push_back(got);
		if (std::getenv("ROOM_DEBUG"))
			std::fprintf(stderr, "%lld node %zu event %d '%s' m%d o%d p%d\n", (long long)(now.time_since_epoch().count() / 1000000),
				index, int(got.kind), got.text.c_str(), got.member, got.other, int(got.pair));
		switch (got.kind)
		{
		case room_event_kind::match_starting:
		{
			CHECK(!each.watching || each.watching->finished());
			each.watching.reset();
			each.game = fake_game();
			each.play_info = got.match;
			each.reported = false;
			each.playing = make_session(engine::rollback, got.match.setup, each.game, &each.joined->session_transport(),
				got.match.remote);
			each.joined->attach(each.playing.get());
			match_record &record = matches[got.match.id];
			if (!record.id)
			{
				record.id = got.match.id;
				order.push_back(got.match.id);
				record.host_session_datagrams_at_start = nodes[0].end->session_datagrams;
			}
			record.players[got.match.side] = each.joined->self();
			break;
		}
		case room_event_kind::spectating:
			each.game = fake_game();
			each.watch_info = got.match;
			each.watching = std::make_unique<spectator_session>(got.match.setup, each.game);
			each.joined->attach(each.watching.get());
			break;
		case room_event_kind::match_ended:
			if (each.playing && each.play_info.id == got.match.id)
			{
				each.playing->leave();
				each.playing.reset();
				matches[got.match.id].winner = got.member;
			}
			break;
		case room_event_kind::notice:
			if (index == 0)
				notices.push_back(got.text);
			break;
		default:
			break;
		}
	}

	void step_node(size_t index, int step)
	{
		node &each = nodes[index];
		if (each.playing)
		{
			each.playing->poll(now);
			for (const event &got : each.playing->take_events())
			{
				CHECK(got.kind != event_kind::desynchronized);
				if (got.kind == event_kind::connected)
					matches[each.play_info.id].connected[each.play_info.side] = true;
			}
			const statistics stats = each.playing->stats();
			if (!each.reported)
			{
				if (stats.confirmed >= frames + each.play_info.setup.input_delay + 1)
				{
					match_record &record = matches[each.play_info.id];
					std::map<frame, uint64_t> log;
					for (frame at = 0; at < frames; at++)
						log[at] = each.game.log[at];
					if (record.logs++ == 0)
						record.log = log;
					else
						CHECK(record.log == log);
					each.reported = true;
					each.joined->report_result(winner(each.play_info), frames);
				}
				else
				{
					const uint8_t input[2] = { uint8_t(each.play_info.side * 16 + (step / 7) % 7 + each.play_info.id),
						uint8_t(stats.current & 3) };
					each.playing->advance(input);
				}
			}
		}
		if (each.watching && !each.watching->finished())
		{
			each.watching->advance(nullptr);
			for (const event &got : each.watching->take_events())
				CHECK(got.kind != event_kind::desynchronized);
			if (each.watching->finished())
			{
				match_record &record = matches[each.watch_info.id];
				record.spectators_checked++;
				for (frame at = 0; at < frames; at++)
					if (each.game.log[at] != record.log[at])
					{
						record.spectator_mismatches++;
						break;
					}
			}
		}
	}

	void tick(int step)
	{
		now += 10ms;
		internet.set_time(now);
		for (size_t index = 0; index < nodes.size(); index++)
		{
			if (!nodes[index].joined)
				continue;
			nodes[index].joined->poll(now);
			for (const room_event &got : nodes[index].joined->take_events())
				handle(index, got);
			step_node(index, step);
		}
	}
	void run(duration span)
	{
		static int step = 0;
		for (duration spent{}; spent < span; spent += 10ms)
			tick(step++);
	}
	void run_until(const std::function<bool()> &done, duration limit)
	{
		static int step = 0;
		for (duration spent{}; spent < limit && !done(); spent += 10ms)
			tick(step++);
	}
	bool saw(size_t index, room_event_kind kind) const
	{
		for (const room_event &each : nodes[index].seen)
			if (each.kind == kind)
				return true;
		return false;
	}
	std::string text_of(size_t index, room_event_kind kind) const
	{
		for (const room_event &each : nodes[index].seen)
			if (each.kind == kind)
				return each.text;
		return {};
	}
};

} // namespace

// ---- the protocol ----

TEST(every_kind_round_trips_and_forgeries_are_refused)
{
	const hash_key key = test_key();
	std::vector<message> samples;
	message m;
	m.type = kind::join;
	m.nonce = 0x1122334455667788ull;
	m.game_id = game_code;
	m.flags = flag_spectator_only;
	m.nat = uint8_t(nat_kind::cone);
	m.input_delay = 3;
	m.name = "Ryu";
	m.candidates = { "203.0.113.5:47744", "[2001:db8::1]:47744" };
	samples.push_back(m);
	m = {};
	m.type = kind::roster;
	m.token = 99;
	m.revision = 7;
	m.champion = 2;
	m.match_id = 4;
	m.members = { { 0, flag_host, 2, 3, "host" }, { 2, flag_playing, 4, 1, "Ken" }, { 5, 0, 0, 0, "Guile" } };
	m.queue = { 5, 0 };
	m.pairs = { 2, 3, 2 };
	samples.push_back(m);
	m = {};
	m.type = kind::stream;
	m.member = 3;
	m.token = 42;
	m.match_id = 9;
	m.start = 240;
	m.frame_bytes = 4;
	m.inputs.assign(4 * 120, 0x5A);
	m.checksums = { { 240, 0xDEADBEEFull }, { 270, 1 } };
	samples.push_back(m);
	m = {};
	m.type = kind::match_start;
	m.token = 1;
	m.match_id = 2;
	m.side = 1;
	m.other = 4;
	m.options = 0xABCD;
	m.checksum_interval = 30;
	m.candidates = { "198.51.100.4:1" };
	samples.push_back(m);
	m = {};
	m.type = kind::notice;
	m.token = 5;
	m.reason = uint8_t(notice_code::pair_skipped);
	m.member = 1;
	m.other = 2;
	m.text = "A and B cannot play each other";
	samples.push_back(m);
	for (const kind each : { kind::welcome, kind::refuse, kind::heartbeat, kind::leave, kind::closed, kind::introduce,
			 kind::probe, kind::probe_reply, kind::pair_report, kind::match_ack, kind::match_watch, kind::stream_ack,
			 kind::feed, kind::feed_ack, kind::match_result, kind::match_end, kind::desync_report })
	{
		message plain;
		plain.type = each;
		plain.member = 1;
		plain.token = 77;
		plain.match_id = 3;
		samples.push_back(plain);
	}
	for (const message &sent : samples)
	{
		const std::vector<uint8_t> bytes = encode(sent, key);
		CHECK(is_room(bytes.data(), bytes.size()));
		const auto got = decode(bytes.data(), bytes.size(), key);
		CHECK(got.has_value());
		if (!got)
		{
			std::fprintf(stderr, "  kind %d did not decode\n", int(sent.type));
			continue;
		}
		CHECK(got->type == sent.type);
		CHECK(encode(*got, key) == bytes);    // (every field came back)
		// another key, a changed byte anywhere, a byte short: refused
		hash_key other = key;
		other[0] ^= 1;
		CHECK(!decode(bytes.data(), bytes.size(), other));
		for (size_t at = 0; at < bytes.size(); at += 5)
		{
			std::vector<uint8_t> changed = bytes;
			changed[at] ^= 0x10;
			CHECK(!decode(changed.data(), changed.size(), key));
		}
		CHECK(!decode(bytes.data(), bytes.size() - 1, key));
	}
	// a roster's names, the join's candidates: over their limits refused at encode's end too (cut, not overflowing)
	message long_name;
	long_name.type = kind::join;
	long_name.name = std::string(200, 'x');
	const auto bytes = encode(long_name, key);
	const auto back = decode(bytes.data(), bytes.size(), key);
	CHECK(back && back->name.size() == max_name);
}

TEST(spectator_session_runs_behind_and_checks)
{
	settings setup;
	setup.checksum_interval = 10;
	fake_game reference, watched;
	spectator_session viewer(setup, watched, spectator_config{ 5 });
	std::vector<uint8_t> inputs;
	for (int at = 0; at < 40; at++)
	{
		const uint8_t frame_inputs[4] = { uint8_t(at), 1, uint8_t(at * 3), 2 };
		reference.advance(frame_inputs, false);
		inputs.insert(inputs.end(), frame_inputs, frame_inputs + 4);
	}
	// nothing fed: stalls; four frames: still buffering; then runs, one a call
	CHECK(viewer.advance(nullptr) == advance_result::stalled);
	CHECK(viewer.feed(0, inputs.data(), 4));
	CHECK(viewer.advance(nullptr) == advance_result::stalled);
	CHECK(viewer.feed(4, inputs.data() + 16, 6));
	CHECK(!viewer.feed(20, inputs.data() + 80, 1));    // (a gap)
	CHECK(viewer.advance(nullptr) == advance_result::ran);
	CHECK_EQ(viewer.stats().current, frame(1));
	viewer.feed_checksum(10, reference.log[10]);
	viewer.feed(10, inputs.data() + 40, 30);
	viewer.finish(39);
	for (int calls = 0; calls < 100 && !viewer.finished(); calls++)
		viewer.advance(nullptr);
	CHECK(viewer.finished());
	CHECK_EQ(viewer.stats().current, frame(40));
	for (int at = 0; at < 40; at++)
		CHECK_EQ(watched.log[at], reference.log[at]);
	CHECK(!viewer.desynchronized());
	// a checksum that differs: a desync event
	viewer.feed_checksum(20, reference.log[20] ^ 1);
	bool desync = false;
	for (const event &got : viewer.take_events())
		desync |= got.kind == event_kind::desynchronized;
	CHECK(desync && viewer.desynchronized());
}

// ---- a small open room ----

TEST(open_room_plays_winner_stays_with_spectators)
{
	world w(21, 4);
	for (size_t index = 0; index < 4; index++)
		w.attach_end(index, w.internet.endpoint("198.51.100." + std::to_string(10 + index) + ":47744"));
	w.nodes[0].joined = room::host(*w.nodes[0].mux, w.config_for("host"), { "198.51.100.10:47744" });
	invite code;
	invite_problem problem;
	CHECK(decode_invite(w.nodes[0].joined->invite_code(), game_code, unix_now(), code, problem));
	room_config spectator = w.config_for("watcher");
	spectator.spectator_only = true;
	// (one after another: their ids are their node's)
	w.nodes[1].joined = room::join(*w.nodes[1].mux, w.config_for("Ken"), code, { "198.51.100.11:47744" });
	w.run(100ms);
	w.nodes[2].joined = room::join(*w.nodes[2].mux, w.config_for("Guile"), code, { "198.51.100.12:47744" });
	w.run(100ms);
	w.nodes[3].joined = room::join(*w.nodes[3].mux, spectator, code, { "198.51.100.13:47744" });
	// the champion (player 1's side wins) plays everyone in turn
	w.run_until([&] { return w.order.size() >= 5; }, 60s);
	w.run(4s);
	CHECK(w.order.size() >= 5);
	for (size_t index = 0; index < 4; index++)
		CHECK(w.saw(index, room_event_kind::joined));
	CHECK_EQ(w.nodes[0].joined->members().size(), size_t(4));
	CHECK_EQ(w.nodes[3].joined->members().size(), size_t(4));
	for (uint8_t a = 0; a < 4; a++)
		for (uint8_t b = a + 1; b < 4; b++)
			CHECK(w.nodes[0].joined->host_pair(a, b) == pair_state::direct);
	std::printf("matches:");
	for (size_t index = 0; index < w.order.size(); index++)
	{
		const match_record &record = w.matches[w.order[index]];
		std::printf(" %u:%u-%u(%u)", record.id, record.players[0], record.players[1], record.winner);
		CHECK(record.players[0] != 3 && record.players[1] != 3);    // (the spectator never plays)
		if (index + 1 < w.order.size() && record.winner != no_member)
		{
			const match_record &next = w.matches[w.order[index + 1]];
			CHECK(next.players[0] == record.winner || next.players[1] == record.winner);    // (winner stays)
		}
		if (index + 1 < w.order.size())
		{
			CHECK(record.connected[0] && record.connected[1]);
			CHECK_EQ(record.logs, 2);
			// two watchers each match: the spectator and the one waiting
			CHECK_EQ(record.spectators_checked, 2);
			CHECK_EQ(record.spectator_mismatches, 0);
		}
	}
	std::printf("\n");
	// the first winner is player 1 of the first match (the host): it stays until it loses, which it never does here
	CHECK(!w.order.empty() && w.matches[w.order[0]].winner == 0);
	CHECK_EQ(w.nodes[2].joined->champion(), uint8_t(0));
}

TEST(every_members_attachment_reaches_every_other_member)
{
	world w(23, 3);
	w.internet.set_conditions({ 15ms, 10ms, 0.15, 0.05 });
	for (size_t index = 0; index < 3; index++)
		w.attach_end(index, w.internet.endpoint("198.51.100." + std::to_string(20 + index) + ":47744"));
	// (the host's several chunks, a member's none, another's one)
	std::vector<uint8_t> blobs[3];
	for (size_t index = 0; index < 3500; index++)
		blobs[0].push_back(uint8_t(index ^ 0x5A));
	blobs[2] = { 1, 2, 3, 4, 5 };
	room_config configs[3] = { w.config_for("host"), w.config_for("Ken"), w.config_for("Guile") };
	for (int index = 0; index < 3; index++)
		configs[index].attachment = blobs[index];
	w.nodes[0].joined = room::host(*w.nodes[0].mux, configs[0], { "198.51.100.20:47744" });
	invite code;
	invite_problem problem;
	CHECK(decode_invite(w.nodes[0].joined->invite_code(), game_code, unix_now(), code, problem));
	w.nodes[1].joined = room::join(*w.nodes[1].mux, configs[1], code, { "198.51.100.21:47744" });
	w.run(100ms);
	w.nodes[2].joined = room::join(*w.nodes[2].mux, configs[2], code, { "198.51.100.22:47744" });
	auto all_there = [&] {
		for (size_t to = 0; to < 3; to++)
			for (uint8_t from = 0; from < 3; from++)
			{
				const std::vector<uint8_t> *got = w.nodes[to].joined->attachment_of(from);
				if (!got || *got != blobs[from])
					return false;
			}
		return true;
	};
	w.run_until(all_there, 20s);
	CHECK(all_there());
}

TEST(room_refuses_full_and_other_builds_and_handles_leaving)
{
	world w(22, 5);
	w.frames = 3000;    // (a long match: one is under way when a player leaves)
	for (size_t index = 0; index < 5; index++)
		w.attach_end(index, w.internet.endpoint("198.51.100." + std::to_string(10 + index) + ":47744"));
	room_config host_config = w.config_for("host");
	host_config.capacity = 3;
	w.nodes[0].joined = room::host(*w.nodes[0].mux, host_config, { "198.51.100.10:47744" });
	const invite code = w.nodes[0].joined->invitation();
	w.nodes[1].joined = room::join(*w.nodes[1].mux, w.config_for("Ken"), code, {});
	w.run(500ms);
	w.nodes[2].joined = room::join(*w.nodes[2].mux, w.config_for("Guile"), code, {});
	w.run(500ms);
	w.nodes[3].joined = room::join(*w.nodes[3].mux, w.config_for("Blanka"), code, {});
	room_config other_build = w.config_for("Zangief");
	other_build.game_id = game_code + 1;
	w.nodes[4].joined = room::join(*w.nodes[4].mux, other_build, code, {});
	w.run(1s);
	CHECK(w.saw(3, room_event_kind::join_failed));
	CHECK(w.text_of(3, room_event_kind::join_failed).find("full") != std::string::npos);
	CHECK(w.text_of(4, room_event_kind::join_failed).find("another build") != std::string::npos);
	// a match is on (host against Ken); Ken leaves mid-match: the host wins it, and the room goes on
	w.run_until([&] { return w.nodes[1].playing != nullptr; }, 10s);
	CHECK(w.nodes[1].playing != nullptr);
	w.run(300ms);
	const uint32_t first = w.nodes[0].joined->current_match();
	CHECK(first != 0);
	w.nodes[1].joined->leave();
	w.nodes[1].playing.reset();
	w.run(1s);
	CHECK(w.matches[first].winner == 0 || w.matches[first].winner == 2);
	bool left = false;
	for (const room_event &each : w.nodes[2].seen)
		left |= each.kind == room_event_kind::member_left && each.member == 1;
	CHECK(left);
	// kicked: Guile is told and cannot come back from its address
	w.nodes[0].joined->kick(2);
	w.run(500ms);
	CHECK(w.saw(2, room_event_kind::room_closed));
	CHECK(w.text_of(2, room_event_kind::room_closed).find("removed") != std::string::npos);
	w.nodes[2].joined = room::join(*w.nodes[2].mux, w.config_for("Guile"), code, {});
	w.nodes[2].seen.clear();
	w.run(1s);
	CHECK(w.text_of(2, room_event_kind::join_failed).find("removed") != std::string::npos);
	// a new member, then the host leaves: it is told at once
	w.nodes[3].joined = room::join(*w.nodes[3].mux, w.config_for("Blanka"), code, {});
	w.nodes[3].seen.clear();
	w.run(1s);
	CHECK(w.saw(3, room_event_kind::joined));
	w.nodes[0].joined->leave();
	w.run(200ms);
	CHECK(w.saw(3, room_event_kind::room_closed));
	CHECK(w.text_of(3, room_event_kind::room_closed).find("closed the room") != std::string::npos);
	CHECK(w.nodes[3].joined->closed());
}

TEST(a_host_that_lets_no_one_in_is_reported)
{
	world w(23, 2);
	w.nats.push_back(std::make_unique<simulated_nat>(w.internet,
		nat_config{ nat_type::port_restricted_cone, "203.0.113.10", 30s, false, 40000 }));
	w.attach_end(0, w.nats[0]->host("192.168.1.2:47744"));
	w.attach_end(1, w.internet.endpoint("198.51.100.11:47744"));
	room_config host_config = w.config_for("host");
	// (its STUN address, say: the NAT's mapping toward a STUN server, which filters everyone else)
	w.nodes[0].end->send("198.51.100.200:3478", reinterpret_cast<const uint8_t *>("x"), 1);
	const address seen = w.nats[0]->mapped("192.168.1.2:47744", "198.51.100.200:3478");
	w.nodes[0].joined = room::host(*w.nodes[0].mux, host_config, { seen, "192.168.1.2:47744" });
	room_config member = w.config_for("Ken");
	member.join_timeout = 3s;
	w.nodes[1].joined = room::join(*w.nodes[1].mux, member, w.nodes[0].joined->invitation(), {});
	w.run(4s);
	CHECK(w.saw(1, room_event_kind::join_failed));
	CHECK(w.text_of(1, room_event_kind::join_failed).find("port mapping") != std::string::npos);
}

// ---- eight members behind NATs of every kind ----

namespace
{

enum class edge
{
	mapped,                   // a forwarded port (the router's port mapping)
	full_cone,
	restricted_cone,
	port_restricted_cone,
	symmetric
};

bool punches_through(edge a, edge b)
{
	auto by_port = [](edge kind) { return kind == edge::port_restricted_cone || kind == edge::symmetric; };
	return !((a == edge::symmetric && by_port(b)) || (b == edge::symmetric && by_port(a)));
}

const char *edge_name(edge kind)
{
	switch (kind)
	{
	case edge::mapped: return "mapped";
	case edge::full_cone: return "full cone";
	case edge::restricted_cone: return "restricted";
	case edge::port_restricted_cone: return "port-restr.";
	case edge::symmetric: return "symmetric";
	}
	return "?";
}

} // namespace

TEST(eight_members_behind_mixed_nats)
{
	// member: 0 host (port-restricted, its port mapped), 1 full cone, 2 restricted cone, 3 port-restricted, 4 and 5
	// symmetric (apart), 6 port-restricted behind the same NAT as 3, 7 port-restricted with its port mapped
	const edge kinds[8] = { edge::mapped, edge::full_cone, edge::restricted_cone, edge::port_restricted_cone,
		edge::symmetric, edge::symmetric, edge::port_restricted_cone, edge::mapped };
	world w(24, 8);
	w.frames = 90;
	std::vector<std::vector<address>> own(8);
	simulated_nat *shared = nullptr;
	for (size_t index = 0; index < 8; index++)
	{
		const edge kind = kinds[index];
		const nat_type type = kind == edge::full_cone ? nat_type::full_cone
			: kind == edge::restricted_cone ? nat_type::restricted_cone
			: kind == edge::symmetric ? nat_type::symmetric : nat_type::port_restricted_cone;
		simulated_nat *nat = nullptr;
		if (index == 6)
			nat = shared;
		else
		{
			w.nats.push_back(std::make_unique<simulated_nat>(w.internet, nat_config{ type,
				"203.0.113." + std::to_string(10 + index), 30s, false, uint16_t(40000 + 1000 * index) }));
			nat = w.nats.back().get();
			if (index == 3)
				shared = nat;
		}
		// (every LAN its own 192.168.1.2, but 6's, beside 3)
		const address lan = index == 6 ? "192.168.1.3:5000" : "192.168.1.2:5000";
		w.attach_end(index, nat->host(lan));
		if (kind == edge::mapped)
			own[index].push_back(nat->forward(47744, lan));
		own[index].push_back(lan);
	}
	// (member 4 wins whenever it plays: a symmetric champion, whose port-filtering challengers must be skipped)
	w.winner = [](const match_info &match) { return match.players[1] == 4 ? 1 : 0; };
	w.nodes[0].joined = room::host(*w.nodes[0].mux, w.config_for("host"), own[0]);
	const invite code = w.nodes[0].joined->invitation();
	for (size_t index = 1; index < 8; index++)
	{
		room_config config = w.config_for("m" + std::to_string(index));
		config.nat = kinds[index] == edge::mapped ? nat_kind::mapped
			: kinds[index] == edge::symmetric ? nat_kind::symmetric : nat_kind::cone;
		w.nodes[index].joined = room::join(*w.nodes[index].mux, config, code, own[index]);
		w.run(60ms);    // (one after another: their ids are their node's)
	}
	// every pair resolved
	auto resolved = [&] {
		for (uint8_t a = 0; a < 8; a++)
			for (uint8_t b = a + 1; b < 8; b++)
			{
				const pair_state state = w.nodes[0].joined->host_pair(a, b);
				if (state != pair_state::direct && state != pair_state::failed)
					return false;
			}
		return true;
	};
	w.run_until(resolved, 15s);
	CHECK(resolved());
	std::printf("pairwise connectivity (D direct, x none):\n            ");
	for (int b = 0; b < 8; b++)
		std::printf(" %d", b);
	std::printf("\n");
	int unplayable = 0;
	for (uint8_t a = 0; a < 8; a++)
	{
		std::printf("  %d %-11s", a, edge_name(kinds[a]));
		for (uint8_t b = 0; b < 8; b++)
		{
			if (a == b)
			{
				std::printf(" -");
				continue;
			}
			const bool expected = (a == 3 && b == 6) || (a == 6 && b == 3) || punches_through(kinds[a], kinds[b]);
			const pair_state got = w.nodes[0].joined->host_pair(a, b);
			CHECK(got == (expected ? pair_state::direct : pair_state::failed));
			if (got != (expected ? pair_state::direct : pair_state::failed))
				std::printf("?");
			std::printf(" %s", got == pair_state::direct ? "D" : "x");
			unplayable += a < b && got == pair_state::failed;
		}
		std::printf("\n");
	}
	CHECK_EQ(unplayable, 5);    // (4-3, 4-5, 4-6, 5-3, 5-6)
	// every member sees the same matrix (once the roster that says so has come)
	w.run(300ms);
	for (size_t index = 1; index < 8; index++)
		for (uint8_t a = 0; a < 8; a++)
			for (uint8_t b = a + 1; b < 8; b++)
			{
				CHECK(w.nodes[index].joined->connectivity(a, b) == w.nodes[0].joined->host_pair(a, b));
				if (w.nodes[index].joined->connectivity(a, b) != w.nodes[0].joined->host_pair(a, b))
					std::fprintf(stderr, "  member %zu sees %d-%d as %d\n", index, a, b,
						int(w.nodes[index].joined->connectivity(a, b)));
			}
	// the matches: until member 4 has been champion against every challenger it can play
	w.run_until([&] { return w.order.size() >= 9; }, 120s);
	w.run(3s);
	CHECK(w.order.size() >= 9);
	bool non_host_match = false;
	std::printf("matches:");
	for (size_t index = 0; index < w.order.size(); index++)
	{
		const match_record &record = w.matches[w.order[index]];
		std::printf(" %u-%u", record.players[0], record.players[1]);
		CHECK(w.nodes[0].joined->host_pair(record.players[0], record.players[1]) == pair_state::direct);
		if (index + 1 >= w.order.size())
			continue;
		CHECK(record.connected[0] && record.connected[1]);
		CHECK_EQ(record.spectators_checked, 6);
		CHECK_EQ(record.spectator_mismatches, 0);
		if (record.players[0] != 0 && record.players[1] != 0)
		{
			non_host_match = true;
			// (played directly: none of the session's datagrams reached the host)
			const match_record &next = w.matches[w.order[index + 1]];
			CHECK_EQ(next.host_session_datagrams_at_start, record.host_session_datagrams_at_start);
		}
	}
	std::printf("\n");
	CHECK(non_host_match);
	// the champion 4's challengers that filter by port were skipped, each with its reason said once
	int skipped = 0;
	for (const std::string &text : w.notices)
		if (text.find("cannot play each other") != std::string::npos)
		{
			skipped++;
			std::printf("  notice: %s\n", text.c_str());
		}
	CHECK(skipped >= 3);
	bool four_champion = false;
	for (const uint32_t id : w.order)
		four_champion |= w.matches[id].winner == 4;
	CHECK(four_champion);
}
