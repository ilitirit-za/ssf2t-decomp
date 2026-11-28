/* Unit tests of the netplay sessions on the fake game: two rollback peers over the in-memory network under various
   conditions (both must end up with the states of the game run on the real inputs), the prediction limit, timeouts,
   leaving, desync detection, mismatched peers, the attachments each sends the other; the sync test session; the local
   session */
#define CHECK_MAIN
#include "check.h"
#include "support/fake_game.h"

#include "netplay/memory_transport.h"
#include "netplay/session.h"

#include <algorithm>

using namespace netplay;
using namespace std::chrono_literals;

namespace
{

// player p's input when their peer's frame is 'at': changes every few frames, differently per player
void input_of(int player, frame at, uint8_t out[2])
{
	const uint32_t step = uint32_t(at / (3 + player * 2));
	const uint32_t mixed = (step * 2654435761u) ^ uint32_t(player * 0x9E3779B9u);
	out[0] = uint8_t(mixed >> 8);
	out[1] = uint8_t(mixed >> 20);
}

// the checksum log of the game run alone on what each player's inputs really were (after the input delay)
std::map<frame, uint64_t> reference(int frames, int delay)
{
	fake_game alone;
	for (frame at = 0; at < frames; at++)
	{
		uint8_t inputs[4] = {};
		if (at >= delay)
		{
			input_of(0, at - delay, inputs);
			input_of(1, at - delay, inputs + 2);
		}
		alone.advance(inputs, false);
	}
	return alone.log;
}

struct pair_run
{
	memory_network network{ 11 };
	fake_game games[2];
	std::unique_ptr<transport> ends[2];
	std::unique_ptr<session> sessions[2];
	std::vector<event> events[2];
	time_point now{};
	bool paused[2] = { false, false };

	explicit pair_run(link_conditions conditions, settings base = {}, uint32_t game_ids[2] = nullptr,
		const std::vector<uint8_t> *attachments = nullptr)
	{
		network.set_conditions(conditions);
		const char *names[2] = { "host", "guest" };
		for (int side = 0; side < 2; side++)
		{
			ends[side] = network.endpoint(names[side]);
			settings setup = base;
			setup.local_player = side;
			if (game_ids)
				setup.game_id = game_ids[side];
			if (attachments)
				setup.attachment = attachments[side];
			sessions[side] = make_session(engine::rollback, setup, games[side], ends[side].get(),
				peer{ side == 0 ? "" : "host" });    // (the host learns the guest's address from its first datagram)
		}
	}

	// runs both peers frame by frame (a frame of time each) until both have run 'frames' frames or time runs out
	void run(int frames, int most_ticks = 20000)
	{
		for (int tick = 0; tick < most_ticks; tick++)
		{
			now += std::chrono::microseconds(16767);
			network.set_time(now);
			bool done = true;
			for (int side = 0; side < 2; side++)
			{
				if (paused[side])
					continue;
				session &each = *sessions[side];
				each.poll(now);
				for (const event &got : each.take_events())
					events[side].push_back(got);
				uint8_t input[2];
				input_of(side, each.stats().current, input);
				each.advance(input);
				if (each.stats().current < frames)
					done = false;
			}
			if (done)
				break;
		}
	}

	bool had(int side, event_kind kind) const
	{
		return std::any_of(events[side].begin(), events[side].end(), [kind](const event &e) { return e.kind == kind; });
	}

	// each side's frames that every input is confirmed for match the game run alone
	void check_against_reference(int frames, int delay)
	{
		const auto expected = reference(frames + 16, delay);
		for (int side = 0; side < 2; side++)
		{
			const frame confirmed = sessions[side]->stats().confirmed;
			CHECK(confirmed >= frames - 16);
			int compared = 0;
			for (frame at = 0; at <= confirmed && at < sessions[side]->stats().current; at++)
			{
				if (games[side].log[at] != expected.at(at))
				{
					CHECK_EQ(games[side].log[at], expected.at(at));
					return;
				}
				compared++;
			}
			CHECK(compared > 0);
		}
	}
};

} // namespace

TEST(peers_connect_and_run_in_step_on_a_perfect_network)
{
	settings setup;
	setup.input_delay = 2;
	pair_run run({ 0ms, 0ms, 0, 0 }, setup);
	run.run(600);
	CHECK(run.had(0, event_kind::connected));
	CHECK(run.had(1, event_kind::connected));
	CHECK(!run.had(0, event_kind::desynchronized) && !run.had(1, event_kind::desynchronized));
	CHECK_EQ(run.sessions[0]->stats().rollbacks, 0);
	run.check_against_reference(600, 2);
}

TEST(peers_roll_back_under_latency_and_agree)
{
	settings setup;
	setup.input_delay = 0;
	pair_run run({ 60ms, 20ms, 0, 0 }, setup);
	run.run(1200);
	CHECK(run.sessions[0]->stats().rollbacks > 0);
	CHECK(run.games[0].replays > 0);
	CHECK(!run.had(0, event_kind::desynchronized) && !run.had(1, event_kind::desynchronized));
	run.check_against_reference(1200, 0);
}

TEST(peers_agree_through_loss_repeats_and_reordering)
{
	settings setup;
	setup.input_delay = 1;
	pair_run run({ 40ms, 40ms, 0.2, 0.1 }, setup);
	run.run(1500);
	CHECK(run.network.lost() > 0);
	CHECK(!run.had(0, event_kind::desynchronized) && !run.had(1, event_kind::desynchronized));
	run.check_against_reference(1500, 1);
}

TEST(attachments_cross_both_ways_through_loss)
{
	// (several chunks one way, nothing the other: an empty attachment comes as such)
	std::vector<uint8_t> attachments[2];
	for (size_t index = 0; index < 5321; index++)
		attachments[0].push_back(uint8_t(index * 7 + 3));
	pair_run run({ 40ms, 40ms, 0.2, 0.1 }, settings{}, nullptr, attachments);
	run.run(300);
	for (int side = 0; side < 2; side++)
	{
		const std::vector<uint8_t> *got = run.sessions[side]->peer_attachment();
		CHECK(got != nullptr);
		if (got)
			CHECK(*got == attachments[1 - side]);
	}
	run.check_against_reference(300, settings{}.input_delay);
}

TEST(a_peer_never_predicts_past_the_limit)
{
	settings setup;
	setup.input_delay = 0;
	setup.max_prediction = 8;
	pair_run run({ 0ms, 0ms, 0, 0 }, setup);
	run.run(100);
	run.paused[1] = true;    // the guest stops
	run.run(400, 200);
	const statistics host = run.sessions[0]->stats();
	CHECK(host.current - host.confirmed <= setup.max_prediction + 1);
	CHECK(host.stalls > 0);
}

TEST(a_silent_peer_is_interrupted_then_disconnected)
{
	settings setup;
	setup.interrupt_timeout = 500ms;
	setup.disconnect_timeout = 2000ms;
	pair_run run({ 0ms, 0ms, 0, 0 }, setup);
	run.run(60);
	run.paused[1] = true;
	run.run(100000, 200);    // a little over three seconds
	CHECK(run.had(0, event_kind::interrupted));
	CHECK(run.had(0, event_kind::disconnected));
}

TEST(leaving_tells_the_peer)
{
	pair_run run({ 10ms, 0ms, 0, 0 });
	run.run(60);
	run.sessions[1]->leave();
	run.run(100000, 30);
	CHECK(run.had(0, event_kind::disconnected));
}

TEST(a_peer_that_runs_differently_is_a_desync)
{
	settings setup;
	setup.checksum_interval = 10;
	pair_run run({ 20ms, 0ms, 0, 0 }, setup);
	run.games[1].diverge_from = 200;
	run.run(400);
	CHECK(run.had(0, event_kind::desynchronized) || run.had(1, event_kind::desynchronized));
}

TEST(peers_of_different_games_do_not_connect)
{
	uint32_t ids[2] = { 1, 2 };
	pair_run run({ 0ms, 0ms, 0, 0 }, settings{}, ids);
	run.run(100, 300);
	CHECK(!run.had(0, event_kind::connected));
	CHECK(!run.had(1, event_kind::connected));
	CHECK_EQ(run.sessions[0]->stats().current, 0);
}

TEST(a_peer_far_ahead_waits_for_the_other)
{
	settings setup;
	setup.input_delay = 2;
	pair_run run({ 30ms, 0ms, 0, 0 }, setup);
	run.run(100);
	run.paused[1] = true;    // the guest falls behind for a while (but not long enough to drop)
	run.run(100000, 20);
	run.paused[1] = false;
	run.run(1500);
	const int gap = std::abs(run.sessions[0]->stats().current - run.sessions[1]->stats().current);
	CHECK(gap <= 4);
	CHECK(!run.had(0, event_kind::desynchronized) && !run.had(1, event_kind::desynchronized));
}

TEST(the_sync_test_passes_a_deterministic_game)
{
	fake_game played;
	settings setup;
	auto test = make_session(engine::sync_test, setup, played, nullptr, peer{});
	for (frame at = 0; at < 300; at++)
	{
		uint8_t inputs[4];
		input_of(0, at, inputs);
		input_of(1, at, inputs + 2);
		CHECK(test->advance(inputs) == advance_result::ran);
	}
	CHECK(test->take_events().empty());
	CHECK(test->stats().rollbacks > 0);
	CHECK_EQ(played.log, reference(300, 0));
}

TEST(the_sync_test_catches_a_state_that_does_not_load)
{
	fake_game played;
	played.broken_load = true;
	auto test = make_session(engine::sync_test, settings{}, played, nullptr, peer{});
	bool caught = false;
	for (frame at = 0; at < 50 && !caught; at++)
	{
		uint8_t inputs[4] = { uint8_t(at), 0, uint8_t(at * 3), 0 };
		test->advance(inputs);
		for (const event &got : test->take_events())
			caught |= got.kind == event_kind::desynchronized;
	}
	CHECK(caught);
}

TEST(the_local_session_runs_every_frame)
{
	fake_game played;
	auto alone = make_session(engine::local, settings{}, played, nullptr, peer{});
	uint8_t inputs[4] = {};
	for (int index = 0; index < 10; index++)
		CHECK(alone->advance(inputs) == advance_result::ran);
	CHECK_EQ(played.state.frame, 10);
}

TEST(the_hosts_options_are_the_sessions)
{
	settings setup;
	pair_run run({ 10ms, 0ms, 0, 0 }, setup);
	// (each side's own options differ; both sessions take player 0's)
	run.sessions[0].reset();
	run.sessions[1].reset();
	settings host = setup, guest = setup;
	host.local_player = 0;
	host.options = 0x1234;
	guest.local_player = 1;
	guest.options = 0x9999;
	run.sessions[0] = make_session(engine::rollback, host, run.games[0], run.ends[0].get(), peer{ "" });
	run.sessions[1] = make_session(engine::rollback, guest, run.games[1], run.ends[1].get(), peer{ "host" });
	run.run(30);
	CHECK(run.had(1, event_kind::connected));
	CHECK_EQ(run.sessions[0]->options(), 0x1234u);
	CHECK_EQ(run.sessions[1]->options(), 0x1234u);
}

TEST(round_trips_are_kept_for_their_average_and_maximum)
{
	settings setup;
	setup.input_delay = 4;
	pair_run run({ 30ms, 20ms, 0, 0 }, setup);
	run.run(60 * 60 * 9, 60 * 60 * 9);    // nine minutes: over a hundred probes, five seconds apart
	const statistics host = run.sessions[0]->stats();
	CHECK_EQ(host.round_trip_samples, 100);
	CHECK(host.round_trip_ms >= 60 && host.round_trip_ms <= 100 + 17 * 2);
	CHECK(host.round_trip_average_ms >= 60 && host.round_trip_average_ms <= host.round_trip_max_ms);
	CHECK(host.round_trip_max_ms >= host.round_trip_ms);
}
