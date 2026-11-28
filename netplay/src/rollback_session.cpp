/**
 *    Name:        rollback_session.cpp
 *    Description: this library's rollback engine: one against one over a transport, each frame run on the local
 *                 player's input and a prediction of the other's, and run again from a saved state when the other's
 *                 real input says the prediction was wrong
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    The engine is GGPO's, written for this library:
 *    - the handshake: each peer sends sync requests until three have been answered; the requests carry the game, the
 *      players, the input size and the sender's player, which must agree with the receiver's settings; a peer given
 *      several candidate addresses sends its requests to all of them until the peer's handshake is heard from one;
 *    - inputs: a local input plays settings::input_delay frames after it is given (the first frames play on no input,
 *      on both peers alike); every poll sends the local inputs the peer has not acknowledged (at most 64), with the
 *      last of the peer's inputs this side has, so a lost datagram costs nothing but a later one;
 *    - prediction: a frame past the peer's last input runs on its last input again; when the real input differs, the
 *      state before the first wrong frame is loaded and the frames since run again (a rollback), before the next;
 *    - the game never runs more than settings::max_prediction frames past the peer's last input: it stalls there;
 *    - time sync: each side sends its frame and how far ahead it sees itself; the side ahead by more than a frame
 *      waits half the difference, a frame at a time, spread out (GGPO's frame advantage);
 *    - checksums: the state's checksum after every settings::checksum_interval-th frame, sent once the frame's inputs
 *      are confirmed on both sides; a peer's that differs is a desync;
 *    - round trips by probes every five seconds (the first as the session starts running), the last 100 kept for
 *      their average and maximum; nothing heard for interrupt_timeout is an interruption, for disconnect_timeout a
 *      disconnection; leave tells the peer at once;
 *    - the attachment (attachment.h): settings::attachment in chunks once the peer's handshake is heard, each sent
 *      again until acknowledged; the peer's put together as it comes (peer_attachment).
 */
#include "netplay/session.h"

#include "netplay/attachment.h"
#include "netplay/input_queue.h"
#include "netplay/protocol.h"

#include <algorithm>
#include <deque>
#include <numeric>
#include <cstring>
#include <map>
#include <random>

namespace netplay
{

namespace
{

constexpr auto sync_retry = std::chrono::milliseconds(100);
constexpr auto probe_interval = std::chrono::milliseconds(5000);    // (the round trip shown, and time sync's)
constexpr size_t round_trips_kept = 100;
constexpr auto keep_alive_interval = std::chrono::milliseconds(200);
constexpr auto inputs_resend = std::chrono::microseconds(15000);    // (a little under a frame)
constexpr int sync_round_trips = 3;
constexpr double frame_ms = 1000.0 / 59.64;    // (the board's rate: what a frame's worth of a round trip is)
constexpr int time_sync_every = 60;              // frames between time-sync decisions

uint32_t random_id()
{
	std::random_device device;
	uint32_t id = 0;
	while (id == 0)
		id = device();
	return id;
}

class rollback_session final : public session
{
public:
	rollback_session(const settings &setup, game &played, transport &network, const peer &remote)
		: setup(setup), played(played), network(network), remote(remote.where), id(random_id())
	{
		for (const address &each : remote.candidates)
			if (!each.empty() && each != this->remote
				&& std::find(candidates.begin(), candidates.end(), each) == candidates.end())
				candidates.push_back(each);
		if (!candidates.empty() && !this->remote.empty())
			candidates.insert(candidates.begin(), this->remote);
		if (this->remote.empty() && !candidates.empty())
			this->remote = candidates.front();
		for (int player = 0; player < setup.players; player++)
			queues.emplace_back(setup.input_size);
		// the frames before the input delay play on no input, on both peers
		const std::vector<uint8_t> nothing(size_t(setup.input_size), 0);
		for (frame at = 0; at < setup.input_delay; at++)
			local().confirm(at, nothing.data());
		inputs.resize(size_t(setup.players * setup.input_size));
	}

	void poll(time_point now) override;
	advance_result advance(const uint8_t *local_input) override;
	std::vector<event> take_events() override
	{
		std::vector<event> taken;
		taken.swap(events);
		return taken;
	}
	statistics stats() const override
	{
		statistics now = counters;
		now.current = current;
		now.confirmed = confirmed_all();
		return now;
	}
	uint32_t options() const override
	{
		return setup.local_player == 0 ? setup.options : peer_options;
	}
	bool take_confirmed(confirmed_frames &into) override
	{
		collect_confirmed();
		if (streamed_inputs.empty() && streamed_checksums.empty())
			return false;
		if (into.inputs.empty())
			into.first = streamed_first;
		into.inputs.insert(into.inputs.end(), streamed_inputs.begin(), streamed_inputs.end());
		into.checksums.insert(into.checksums.end(), streamed_checksums.begin(), streamed_checksums.end());
		streamed_inputs.clear();
		streamed_checksums.clear();
		streamed_first = streamed + 1;
		return true;
	}
	const std::vector<uint8_t> *peer_attachment() const override { return theirs_attached.bytes(); }
	void leave() override
	{
		if (state == phase::gone)
			return;
		for (int times = 0; times < 3; times++)
			send(simple(protocol::kind::leave));
		state = phase::gone;
	}

private:
	enum class phase { syncing, running, gone };

	input_queue &local() { return queues[size_t(setup.local_player)]; }
	input_queue &other() { return queues[size_t(1 - setup.local_player)]; }
	const input_queue &other() const { return queues[size_t(1 - setup.local_player)]; }
	frame confirmed_all() const
	{
		frame lowest = queues[0].last_confirmed();
		for (const input_queue &each : queues)
			lowest = std::min(lowest, each.last_confirmed());
		return lowest;
	}

	protocol::message simple(protocol::kind type) const
	{
		protocol::message made;
		made.type = type;
		made.session = id;
		return made;
	}
	void send(const protocol::message &sent)
	{
		if (remote.empty())
			return;
		const std::vector<uint8_t> bytes = protocol::encode(sent);
		network.send(remote, bytes.data(), bytes.size());
		counters.packets_sent++;
		last_sent = now;
	}
	void report(event_kind kind, frame at = no_frame, int frames = 0, std::string detail = {})
	{
		events.push_back({ kind, at, frames, std::move(detail) });
	}

	void receive(const address &from, const protocol::message &got);
	void collect_confirmed();
	void send_inputs();
	void send_sync_request();
	void run_frame(frame at, bool replaying);
	void roll_back();
	void finish_checksums();
	void time_sync();

	settings setup;
	game &played;
	transport &network;
	address remote;
	std::vector<address> candidates;    // (several: tried at once until the peer is heard from one; then remote alone)
	bool settled = false;               // the peer's handshake heard: remote is where it is
	uint32_t id, remote_id = 0, peer_options = 0;
	phase state = phase::syncing;
	time_point now{}, last_sent{}, last_heard{}, last_probe{}, last_sync{}, last_inputs_sent{};
	bool heard_anything = false, interrupted = false;
	uint32_t sync_nonce = 0;
	int sync_answered = 0;

	std::vector<input_queue> queues;
	std::vector<uint8_t> inputs;                      // a frame's inputs, every player's
	frame current = 0;                                // the next frame to run
	frame peer_acked = no_frame;                      // the last of our inputs the peer has
	frame peer_frame = 0;                             // the peer's frame, as it last said
	int peer_advantage = 0;                           // how far ahead the peer sees itself
	int waiting = 0;                                  // frames still to wait for time sync
	int since_wait = 0;                               // frames run since the last of them
	double local_average = 0, peer_average = 0;       // the frame advantages, averaged
	std::map<frame, std::vector<uint8_t>> states;     // the state at the start of each frame kept
	std::map<frame, uint64_t> pending_checksums;      // ours, not yet final
	std::map<frame, uint64_t> local_checksums, remote_checksums;
	bool desynchronized = false;
	frame streamed = no_frame, streamed_first = 0;    // the frames confirmed so far, taken from streamed_first on
	std::vector<uint8_t> streamed_inputs;
	std::vector<std::pair<frame, uint64_t>> streamed_checksums;
	statistics counters;
	std::deque<double> round_trips;                   // the last ones measured, at most round_trips_kept
	std::vector<event> events;
	attachment_sender attached{ setup.attachment };
	attachment_receiver theirs_attached;
};

void rollback_session::send_sync_request()
{
	protocol::message request = simple(protocol::kind::sync_request);
	// (the same nonce until it is answered: a round trip longer than the retry still completes)
	if (!sync_nonce)
		sync_nonce = random_id();
	request.nonce = sync_nonce;
	request.game_id = setup.game_id;
	request.options = setup.options;
	request.players = uint8_t(setup.players);
	request.input_size = uint8_t(setup.input_size);
	request.player = uint8_t(setup.local_player);
	if (!settled && candidates.size() > 1)
	{
		const std::vector<uint8_t> bytes = protocol::encode(request);
		for (const address &each : candidates)
		{
			network.send(each, bytes.data(), bytes.size());
			counters.packets_sent++;
		}
		last_sent = now;
	}
	else
		send(request);
	last_sync = now;
}

void rollback_session::poll(time_point at)
{
	now = at;
	address from;
	std::vector<uint8_t> datagram;
	while (network.receive(from, datagram))
	{
		const auto got = protocol::decode(datagram.data(), datagram.size(), setup.input_size);
		if (!got || state == phase::gone)
			continue;
		// (while connecting, the peer is whoever answers as the peer: the address it was given may name it otherwise,
		// a host name for the numbers its datagrams come from; once running, only that address)
		const bool handshake = got->type == protocol::kind::sync_request || got->type == protocol::kind::sync_reply;
		if (!remote.empty() && from != remote && !(state == phase::syncing && handshake))
			continue;
		receive(from, *got);
	}
	if (state == phase::gone)
		return;
	if (!heard_anything)
		last_heard = now;    // (the timeouts run from the first poll)
	heard_anything = true;
	const auto silent = now - last_heard;
	if (silent > setup.disconnect_timeout && state == phase::running)
	{
		state = phase::gone;
		report(event_kind::disconnected, current, 0, "nothing heard from the peer");
		return;
	}
	if (silent > setup.interrupt_timeout && !interrupted && state == phase::running)
	{
		interrupted = true;
		report(event_kind::interrupted, current);
	}
	// (the attachment, from the peer's handshake on)
	if (remote_id)
		for (const attachment_piece &piece : attached.due(now))
		{
			protocol::message chunk = simple(protocol::kind::attachment);
			chunk.total = piece.total;
			chunk.offset = piece.offset;
			chunk.blob = piece.bytes;
			send(chunk);
		}
	if (state == phase::syncing)
	{
		if (now - last_sync >= sync_retry)
			send_sync_request();
		return;
	}
	// (the inputs again for the peer at most once a frame's time: a port may poll more often than it advances, for
	// the round trip's precision and to hear inputs sooner, without sending more)
	if (now - last_inputs_sent >= inputs_resend)
		send_inputs();
	if (now - last_probe >= probe_interval)
	{
		protocol::message probe = simple(protocol::kind::quality);
		probe.timestamp = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count());
		send(probe);
		last_probe = now;
	}
	if (now - last_sent >= keep_alive_interval)
		send(simple(protocol::kind::keep_alive));
}

void rollback_session::receive(const address &from, const protocol::message &got)
{
	using protocol::kind;
	// (a datagram of the peer's earlier session, once its id is known, is no news)
	if (remote_id && got.session != remote_id && got.type != kind::sync_request)
		return;
	// (nor, before the peer's handshake, anything else: a session of an earlier match on the same socket)
	if (!remote_id && got.type != kind::sync_request && got.type != kind::sync_reply)
		return;
	last_heard = now;
	counters.packets_received++;
	if (interrupted)
	{
		interrupted = false;
		report(event_kind::resumed, current);
	}
	switch (got.type)
	{
	case kind::sync_request:
	{
		if (got.game_id != setup.game_id || got.players != setup.players || got.input_size != setup.input_size
			|| got.player == setup.local_player || got.player >= setup.players)
			return;    // (another game, or the same player: not this session's peer)
		// (the first address the peer is heard from wins: several candidates may lead to it, the LAN's first when
		// both are behind the same NAT, and switching to a later one would leave the peer answering to the other;
		// but a new session of the peer's, while this one still connects, is the peer now)
		if (remote.empty() || (state == phase::syncing && (!settled || got.session != remote_id)))
		{
			remote = from;
			settled = true;
		}
		if (remote_id && remote_id != got.session && state == phase::running)
			return;    // (a new session of the peer's while this one runs: this one goes on until it ends)
		remote_id = got.session;
		peer_options = got.options;
		protocol::message reply = simple(kind::sync_reply);
		reply.nonce = got.nonce;
		reply.options = setup.options;
		send(reply);
		break;
	}
	case kind::sync_reply:
		if (state == phase::syncing && got.nonce == sync_nonce && (!settled || from == remote))
		{
			remote = from;
			settled = true;
			remote_id = got.session;
			peer_options = got.options;
			sync_nonce = 0;
			if (++sync_answered >= sync_round_trips)
			{
				state = phase::running;
				report(event_kind::connected, current);
			}
			else
				send_sync_request();
		}
		break;
	case kind::inputs:
	{
		input_queue &theirs = other();
		const size_t count = got.input_bytes.size() / size_t(setup.input_size);
		for (size_t index = 0; index < count; index++)
			theirs.confirm(got.start + frame(index), got.input_bytes.data() + index * size_t(setup.input_size));
		peer_acked = std::max(peer_acked, got.ack);
		peer_frame = got.sender_frame;
		peer_advantage = got.advantage;
		break;
	}
	case kind::quality:
	{
		protocol::message reply = simple(kind::quality_reply);
		reply.timestamp = got.timestamp;
		send(reply);
		break;
	}
	case kind::quality_reply:
	{
		const auto sent = std::chrono::microseconds(got.timestamp);
		const auto elapsed = now.time_since_epoch() - sent;
		counters.round_trip_ms = std::chrono::duration<double, std::milli>(elapsed).count();
		round_trips.push_back(counters.round_trip_ms);
		if (round_trips.size() > round_trips_kept)
			round_trips.pop_front();
		counters.round_trip_samples = int(round_trips.size());
		counters.round_trip_max_ms = *std::max_element(round_trips.begin(), round_trips.end());
		counters.round_trip_average_ms = std::accumulate(round_trips.begin(), round_trips.end(), 0.0)
			/ double(round_trips.size());
		break;
	}
	case kind::checksum:
		remote_checksums[got.at] = got.value;
		break;
	case kind::attachment:
	{
		attachment_piece piece;
		piece.total = got.total;
		piece.offset = got.offset;
		piece.bytes = got.blob;
		if (theirs_attached.take(piece))
		{
			protocol::message ack = simple(kind::attachment_ack);
			ack.offset = theirs_attached.through();
			send(ack);
		}
		break;
	}
	case kind::attachment_ack:
		attached.acknowledged(got.offset);
		break;
	case kind::keep_alive:
		break;
	case kind::leave:
		state = phase::gone;
		report(event_kind::disconnected, current, 0, "the peer left");
		break;
	}
}

void rollback_session::collect_confirmed()
{
	const frame confirmed = confirmed_all();
	for (frame at = streamed + 1; at <= confirmed; at++)
	{
		for (const input_queue &each : queues)
		{
			const uint8_t *input = each.confirmed(at);
			if (!input)
				return;    // (gone already: cannot happen while collected before every forget)
			streamed_inputs.insert(streamed_inputs.end(), input, input + setup.input_size);
		}
		streamed = at;
	}
}

void rollback_session::send_inputs()
{
	const frame first = peer_acked + 1, last = local().last_confirmed();
	protocol::message sent = simple(protocol::kind::inputs);
	sent.ack = other().last_confirmed();
	sent.start = first;
	sent.sender_frame = current;
	sent.advantage = int8_t(std::clamp(counters.frame_advantage, -127, 127));
	sent.input_size = uint8_t(setup.input_size);
	for (frame at = first; at <= last && at < first + protocol::max_inputs_per_datagram; at++)
	{
		const uint8_t *input = local().confirmed(at);
		sent.input_bytes.insert(sent.input_bytes.end(), input, input + setup.input_size);
	}
	send(sent);
	last_inputs_sent = now;
}

void rollback_session::run_frame(frame at, bool replaying)
{
	std::vector<uint8_t> &saved = states[at];
	played.save(saved);
	for (int player = 0; player < setup.players; player++)
		std::memcpy(inputs.data() + size_t(player * setup.input_size), queues[size_t(player)].input_for(at),
			size_t(setup.input_size));
	played.advance(inputs.data(), replaying);
	if (setup.checksum_interval > 0 && at % setup.checksum_interval == 0)
		pending_checksums[at] = played.checksum();
}

void rollback_session::roll_back()
{
	frame first = no_frame;
	for (input_queue &each : queues)
		if (each.first_misprediction() != no_frame && (first == no_frame || each.first_misprediction() < first))
			first = each.first_misprediction();
	for (input_queue &each : queues)
		each.clear_misprediction();
	if (first == no_frame || first >= current)
		return;
	const auto saved = states.find(first);
	if (saved == states.end())
	{
		report(event_kind::desynchronized, first, 0, "no state to roll back to");
		return;
	}
	played.load(saved->second);
	for (frame at = first; at < current; at++)
		run_frame(at, true);
	counters.rollbacks++;
	counters.frames_rolled_back += int(current - first);
}

void rollback_session::finish_checksums()
{
	const frame confirmed = confirmed_all();
	while (!pending_checksums.empty() && pending_checksums.begin()->first <= confirmed
		&& pending_checksums.begin()->first < current)
	{
		const auto [at, value] = *pending_checksums.begin();
		pending_checksums.erase(pending_checksums.begin());
		local_checksums[at] = value;
		streamed_checksums.emplace_back(at, value);
		protocol::message sent = simple(protocol::kind::checksum);
		sent.at = at;
		sent.value = value;
		send(sent);
	}
	// (the peer's and ours for the same frame: compared once both are there)
	for (auto mine = local_checksums.begin(); mine != local_checksums.end();)
	{
		const auto theirs = remote_checksums.find(mine->first);
		if (theirs == remote_checksums.end())
		{
			++mine;
			continue;
		}
		if (theirs->second != mine->second && !desynchronized)
		{
			desynchronized = true;
			report(event_kind::desynchronized, mine->first, 0, "the peers' checksums differ");
		}
		remote_checksums.erase(theirs);
		mine = local_checksums.erase(mine);
	}
}

void rollback_session::time_sync()
{
	// how far ahead this side runs: its frame against the peer's, the peer's moved on by half the round trip
	const int half_trip = int(counters.round_trip_ms / 2.0 / frame_ms + 0.5);
	counters.frame_advantage = int(current - (peer_frame + half_trip));
	// (averaged over about a second on both sides: one frame's figure is mostly the jitter of the datagram it came in)
	local_average += (counters.frame_advantage - local_average) / 30.0;
	peer_average += (peer_advantage - peer_average) / 30.0;
	if (current % time_sync_every != 0 || waiting > 0)
		return;
	const int wait = int((local_average - peer_average) / 2.0);
	if (wait >= 1)
	{
		waiting = std::min(wait, setup.max_prediction);
		report(event_kind::time_sync, current, waiting);
	}
}

advance_result rollback_session::advance(const uint8_t *local_input)
{
	if (state != phase::running)
	{
		counters.stalls++;
		return advance_result::stalled;
	}
	// the local input, for the frame it plays in
	const frame plays_at = current + setup.input_delay;
	if (local().last_confirmed() < plays_at)
		local().confirm(plays_at, local_input);
	roll_back();
	finish_checksums();
	time_sync();
	if (current - other().last_confirmed() > setup.max_prediction)
	{
		counters.stalls++;
		return advance_result::stalled;
	}
	if (waiting > 0 && since_wait >= 4)
	{
		// (a frame of the wait, then at least four run: the peer catches up without a visible hitch)
		waiting--;
		since_wait = 0;
		counters.stalls++;
		return advance_result::stalled;
	}
	run_frame(current, false);
	current++;
	since_wait++;
	// (the frames confirmed, kept for take_confirmed before their inputs go)
	collect_confirmed();
	// (nothing rolls back past the peer's last input, so the states and inputs before it go)
	const frame keep = std::min(confirmed_all(), current - setup.max_prediction - 2);
	states.erase(states.begin(), states.lower_bound(keep));
	for (int player = 0; player < setup.players; player++)
		queues[size_t(player)].forget_before(player == setup.local_player
			? std::min(keep - 1, peer_acked + 1)    // (our inputs the peer has not acknowledged are sent again)
			: keep - 1);
	send_inputs();
	return advance_result::ran;
}

// ---- the other engines ----

// A determinism test: every frame, the state some frames back loaded and those frames run again, their checksums
// against the first run's
class sync_test_session final : public session
{
public:
	sync_test_session(const settings &setup, game &played) : setup(setup), played(played) {}

	void poll(time_point) override {}
	advance_result advance(const uint8_t *all_inputs) override
	{
		const size_t bytes = size_t(setup.players * setup.input_size);
		record &now = records[current];
		now.inputs.assign(all_inputs, all_inputs + bytes);
		played.save(now.state);
		played.advance(now.inputs.data(), false);
		now.checksum = played.checksum();
		current++;
		const frame depth = setup.max_prediction;
		if (current > depth)
		{
			const frame first = current - depth;
			played.load(records[first].state);
			for (frame at = first; at < current; at++)
			{
				played.advance(records[at].inputs.data(), true);
				if (played.checksum() != records[at].checksum && !failed)
				{
					failed = true;
					events.push_back({ event_kind::desynchronized, at, 0, "a frame run again ends otherwise" });
				}
			}
			counters.rollbacks++;
			counters.frames_rolled_back += int(depth);
			records.erase(records.begin(), records.lower_bound(first));
		}
		return advance_result::ran;
	}
	std::vector<event> take_events() override
	{
		std::vector<event> taken;
		taken.swap(events);
		return taken;
	}
	statistics stats() const override
	{
		statistics now = counters;
		now.current = now.confirmed = current;
		return now;
	}
	uint32_t options() const override { return setup.options; }
	void leave() override {}

private:
	struct record
	{
		std::vector<uint8_t> inputs, state;
		uint64_t checksum = 0;
	};
	settings setup;
	game &played;
	frame current = 0;
	std::map<frame, record> records;
	bool failed = false;
	statistics counters;
	std::vector<event> events;
};

// Offline: every player's input given, the frame run
class local_session final : public session
{
public:
	local_session(const settings &setup, game &played) : setup(setup), played(played) {}
	void poll(time_point) override {}
	advance_result advance(const uint8_t *all_inputs) override
	{
		played.advance(all_inputs, false);
		current++;
		return advance_result::ran;
	}
	std::vector<event> take_events() override { return {}; }
	statistics stats() const override
	{
		statistics now;
		now.current = now.confirmed = current;
		return now;
	}
	uint32_t options() const override { return setup.options; }
	void leave() override {}

private:
	settings setup;
	game &played;
	frame current = 0;
};

} // namespace

std::unique_ptr<session> make_session(engine kind, const settings &setup, game &played, transport *network,
	const peer &remote)
{
	switch (kind)
	{
	case engine::rollback:
		if (!network || setup.players != 2 || setup.local_player < 0 || setup.local_player > 1)
			return nullptr;
		return std::make_unique<rollback_session>(setup, played, *network, remote);
	case engine::sync_test:
		return std::make_unique<sync_test_session>(setup, played);
	case engine::local:
		return std::make_unique<local_session>(setup, played);
	}
	return nullptr;
}

} // namespace netplay
