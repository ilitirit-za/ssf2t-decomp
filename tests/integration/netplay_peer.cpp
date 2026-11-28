/**
 *    Name:        netplay_peer.cpp
 *    Description: integration test aid: the game as one netplay peer, headless, its player's inputs from a control
 *                 script, over UDP (with a bad network on demand) or alone as the reference; it writes the state
 *                 hash of every frame confirmed on both sides
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    Usage: netplay_peer --rom FOLDER --script FILE --frames N --log FILE (--reference | --player P --port PORT
 *           --peer ADDRESS) [--delay D] [--latency MS] [--jitter MS] [--loss SHARE] [--duplicate SHARE] [--seed S]
 *           [--timeout SECONDS]
 *    A peer gives, at each of its frames, its player's input as the script has it at that frame; the input plays
 *    D frames later (the session's input delay). The reference runs the game alone with both players' inputs D frames
 *    late, as the two peers together should. Each writes "FRAME HASH" for frames 0 .. N-1; the CTest compares the
 *    three (netplay_two_peers.cmake). Exits 1 on a desync, a disconnection or the timeout.
 */
#include "cps2/machine.h"
#include "cps2/pads.h"
#include "cps2/script.h"
#include "csound.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/netplay_game.h"
#include "game/runner.h"
#include "game/state.h"
#include "game/video.h"
#include "sound/board.h"

#include "netplay/conditioned_transport.h"
#include "netplay/session.h"
#include "netplay/udp_transport.h"

#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace
{

void (*g_sound_reset)(bool) = nullptr;

void sound_sync()
{
	cs_run_until(cps2_board.cycles);
}

void sound_reset_at_once(bool held)
{
	g_sound_reset(held);
	if (!held && cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE) >= 8000000)
		std::exit(3);
}

// both players' controls for every frame of the script, read once ahead (a script is read once: it keeps its place);
// it changes the board's inputs, which here are the game's state, so it plays on a copy of them
void script_pads(cps2_script *script, int frames, std::vector<uint16_t> pads[2])
{
	pads[0].assign(size_t(frames) + 1, 0);
	pads[1].assign(size_t(frames) + 1, 0);
	const uint16_t keep[3] = { cps2_board.in0, cps2_board.in1, cps2_board.in2 };
	cps2_board.in0 = cps2_board.in1 = cps2_board.in2 = CPS2_IN_IDLE;
	for (int frame = 0; frame <= frames; frame++)
	{
		cps2_script_apply(script, uint64_t(frame));
		for (int player = 0; player < 2; player++)
			pads[player][size_t(frame)] = cps2_pad_from_inputs(player, cps2_board.in0, cps2_board.in1, cps2_board.in2);
	}
	cps2_board.in0 = keep[0];
	cps2_board.in1 = keep[1];
	cps2_board.in2 = keep[2];
}

} // namespace

int main(int argc, char **argv)
{
	std::string rom = "rom", script_path, log_path, peer_address;
	int frames = 600, player = 0, delay = 2, port = 0, timeout = 120;
	bool reference = false;
	netplay::link_conditions conditions;
	uint32_t seed = 1;
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		const bool has_value = index + 1 < argc;
		if (argument == "--rom" && has_value) rom = argv[++index];
		else if (argument == "--script" && has_value) script_path = argv[++index];
		else if (argument == "--frames" && has_value) frames = std::atoi(argv[++index]);
		else if (argument == "--log" && has_value) log_path = argv[++index];
		else if (argument == "--reference") reference = true;
		else if (argument == "--player" && has_value) player = std::atoi(argv[++index]);
		else if (argument == "--port" && has_value) port = std::atoi(argv[++index]);
		else if (argument == "--peer" && has_value) peer_address = argv[++index];
		else if (argument == "--delay" && has_value) delay = std::atoi(argv[++index]);
		else if (argument == "--latency" && has_value) conditions.latency = std::chrono::milliseconds(std::atoi(argv[++index]));
		else if (argument == "--jitter" && has_value) conditions.jitter = std::chrono::milliseconds(std::atoi(argv[++index]));
		else if (argument == "--loss" && has_value) conditions.loss = std::atof(argv[++index]);
		else if (argument == "--duplicate" && has_value) conditions.duplicate = std::atof(argv[++index]);
		else if (argument == "--seed" && has_value) seed = uint32_t(std::strtoul(argv[++index], nullptr, 10));
		else if (argument == "--timeout" && has_value) timeout = std::atoi(argv[++index]);
		else
		{
			std::fprintf(stderr, "Usage: netplay_peer --rom FOLDER --script FILE --frames N --log FILE (--reference | "
				"--player P --port PORT --peer ADDRESS) [--delay D] [--latency MS] [--jitter MS] [--loss SHARE] "
				"[--duplicate SHARE] [--seed S] [--timeout SECONDS]\n");
			return 1;
		}
	}
	if (const char *problem = game_rom_set_load(rom.c_str()))
	{
		std::fprintf(stderr, "The ROM set in %s cannot be read: %s\n", rom.c_str(), problem);
		return 1;
	}
	char error[256];
	cps2_script *script = cps2_script_load(script_path.c_str(), error, sizeof(error));
	if (!script)
	{
		std::fprintf(stderr, "%s\n", error);
		return 1;
	}
	cps2_board.eeprom_instant = true;
	cps2_reset();
	cps2_state_hash_skip(GAME_STATE_SKIPS, GAME_STATE_SKIP_COUNT);
	cps2_state_hash_unread(game_state_unread);
	sound_board_choose(SOUND_SEQUENCER);
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	g_sound_reset = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	video_attach();
	game_runner_start(1);
	if (!game_state_supported())
	{
		std::fprintf(stderr, "No save states on this platform\n");
		return 2;
	}

	ssf2t_netplay_game game;
	game.keep_log = true;
	netplay::settings setup;
	setup.input_size = ssf2t_netplay_game::input_size;
	setup.input_delay = delay;
	setup.local_player = player;
	setup.game_id = 0x53463254u;    // "SF2T"
	std::unique_ptr<netplay::udp_transport> socket;
	std::unique_ptr<netplay::conditioned_transport> conditioned;
	std::unique_ptr<netplay::session> session;
	std::vector<uint16_t> pads[2];
	if (reference)
	{
		session = netplay::make_session(netplay::engine::local, setup, game, nullptr, netplay::peer{});
		script_pads(script, frames, pads);
	}
	else
	{
		std::string problem;
		socket = netplay::udp_transport::open(uint16_t(port), problem);
		if (!socket)
		{
			std::fprintf(stderr, "%s\n", problem.c_str());
			return 1;
		}
		conditioned = std::make_unique<netplay::conditioned_transport>(*socket, conditions, seed + uint32_t(player));
		session = netplay::make_session(netplay::engine::rollback, setup, game, conditioned.get(),
			netplay::peer{ peer_address });
		script_pads(script, frames, pads);
	}

	const auto started = std::chrono::steady_clock::now();
	const auto frame_time = std::chrono::microseconds(16767);
	auto next = started;
	int status = 0;
	// (the peers run until both have confirmed every frame asked for, then a second more for the last checksums)
	while (true)
	{
		const auto now = std::chrono::steady_clock::now();
		if (now - started > std::chrono::seconds(timeout))
		{
			std::fprintf(stderr, "player %d: timed out at frame %d\n", player, session->stats().current);
			status = 1;
			break;
		}
		session->poll(now);
		for (const netplay::event &got : session->take_events())
			if (got.kind == netplay::event_kind::desynchronized || got.kind == netplay::event_kind::disconnected)
			{
				std::fprintf(stderr, "player %d: %s at frame %d (%s)\n", player,
					got.kind == netplay::event_kind::desynchronized ? "desync" : "disconnected", got.at,
					got.detail.c_str());
				status = got.kind == netplay::event_kind::desynchronized ? 1 : status;
				if (got.kind == netplay::event_kind::desynchronized)
					goto done;
			}
		const netplay::statistics stats = session->stats();
		if (stats.confirmed >= frames + delay + 1)
			break;
		const int at = std::min(stats.current, frames);
		if (reference)
		{
			uint8_t inputs[4] = {};
			if (stats.current >= delay)
			{
				const uint16_t p0 = pads[0][size_t(std::min(stats.current - delay, frames))];
				const uint16_t p1 = pads[1][size_t(std::min(stats.current - delay, frames))];
				inputs[0] = uint8_t(p0);
				inputs[1] = uint8_t(p0 >> 8);
				inputs[2] = uint8_t(p1);
				inputs[3] = uint8_t(p1 >> 8);
			}
			session->advance(inputs);
			continue;    // (alone: no pace to keep)
		}
		const uint16_t pad = pads[player][size_t(at)];
		const uint8_t input[2] = { uint8_t(pad), uint8_t(pad >> 8) };
		session->advance(input);
		next += frame_time;
		std::this_thread::sleep_until(next);
	}
	// a little longer on the network, for the peer's last confirmations and checksums
	if (!reference)
	{
		const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(1);
		while (std::chrono::steady_clock::now() < until)
		{
			session->poll(std::chrono::steady_clock::now());
			conditioned->poll();
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	}
done:
	{
		FILE *out = std::fopen(log_path.c_str(), "w");
		for (int frame = 0; frame < frames && out; frame++)
			std::fprintf(out, "%d %016" PRIx64 "\n", frame, game.log[frame]);
		if (out)
			std::fclose(out);
	}
	const netplay::statistics stats = session->stats();
	// (to stderr: the test runs the two peers as a pipeline, whose first stdout is the second's stdin)
	std::fprintf(stderr, "player %d: frames %d confirmed %d rollbacks %d (frames %d) stalls %d rtt %.1f ms sent %" PRIu64
		" received %" PRIu64 "\n", reference ? -1 : player, stats.current, stats.confirmed, stats.rollbacks,
		stats.frames_rolled_back, stats.stalls, stats.round_trip_ms, stats.packets_sent, stats.packets_received);
	session->leave();
	cps2_script_free(script);
	return status;
}
