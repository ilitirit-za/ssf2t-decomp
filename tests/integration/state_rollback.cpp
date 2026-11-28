/**
 *    Name:        state_rollback.cpp
 *    Description: integration test of the game's save states (game/state.h) under rollback: a control script played
 *                 through with, every few frames, the state of some frames back loaded and those frames played again;
 *                 each frame played again must end in the state, the picture and the sound it ended in the first time
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    Usage: state_rollback --rom FOLDER --script FILE [--frames N] [--depth K] [--every N] [--hashes FILE]
 *                          [--cycle-timing | --cycle-timing-fine]
 *    --depth: how many frames back a rollback goes (8 by default, past what netplay predicts); --every: how often
 *    (every frame by default). --hashes writes "FRAME HASH" a frame as ssf2t_game_headless_sequencer --hashes does,
 *    for comparing the run with rollbacks with one without them (CTest's state_rollback_matches_plain). Exits 1 at the
 *    first frame played again that ends otherwise, with what differs.
 */
#include "cps2/machine.h"
#include "cps2/script.h"
#include "csound.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/program.h"
#include "game/runner.h"
#include "game/state.h"
#include "game/video.h"
#include "sound/board.h"

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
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
	{
		std::fprintf(stderr, "The Z80, let go, does not get through its start-up\n");
		std::exit(3);
	}
}

struct frame_record
{
	game_inputs inputs;
	uint64_t state, sound, picture;
};

frame_record measured(const game_inputs &inputs)
{
	return { inputs, cps2_state_hash(), cs_frame_samples_hash(), video_frame_hash() };
}

} // namespace

int main(int argc, char **argv)
{
	std::string rom = "rom", script_path, hashes_path;
	uint64_t frames = 0;
	unsigned depth = 8, every = 1;
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		const bool has_value = index + 1 < argc;
		if (argument == "--rom" && has_value)
			rom = argv[++index];
		else if (argument == "--script" && has_value)
			script_path = argv[++index];
		else if (argument == "--frames" && has_value)
			frames = std::strtoull(argv[++index], nullptr, 10);
		else if (argument == "--depth" && has_value)
			depth = unsigned(std::strtoul(argv[++index], nullptr, 10));
		else if (argument == "--every" && has_value)
			every = unsigned(std::strtoul(argv[++index], nullptr, 10));
		else if (argument == "--hashes" && has_value)
			hashes_path = argv[++index];
		else if (argument == "--cycle-timing")
			program_cycle_timing(1);    // (the 68000's own time, game/program.h: its clock is saved with the rest)
		else if (argument == "--cycle-timing-fine")
			program_cycle_timing(2);    // (and a frame may end inside a task: the task is saved too)
		else
		{
			std::fprintf(stderr, "Usage: state_rollback --rom FOLDER --script FILE [--frames N] [--depth K] [--every N]"
				" [--hashes FILE] [--cycle-timing | --cycle-timing-fine]\n");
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
	if (!frames)
		frames = cps2_script_frames(script);
	if (!depth || !every)
	{
		std::fprintf(stderr, "--depth and --every are 1 or more\n");
		return 1;
	}

	// the board as the headless checker sets it up, on the sequencer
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
	if (!game_state_supported())
	{
		std::fprintf(stderr, "No save states on this platform\n");
		return 2;
	}
	game_runner_start(1);

	FILE *hashes = hashes_path.empty() ? nullptr : std::fopen(hashes_path.c_str(), "w");
	std::vector<frame_record> records(frames + 1);
	std::vector<std::vector<unsigned char>> states(depth + 1);    // by frame % (depth + 1): the state at its end
	size_t biggest = 0;
	uint64_t rollbacks = 0, replayed = 0;
	for (uint64_t frame = 1; frame <= frames; frame++)
	{
		// the frame's inputs: the script's, as it sets the board's (it changes only what it says)
		cps2_script_apply(script, frame - 1);
		const game_inputs inputs = { cps2_board.in0, cps2_board.in1, cps2_board.in2 };
		game_runner_frame(&inputs);
		records[frame] = measured(inputs);
		if (hashes)
			std::fprintf(hashes, "%" PRIu64 " %016" PRIx64 "\n", frame, records[frame].state);
		std::vector<unsigned char> &state = states[frame % (depth + 1)];
		state.resize(game_state_save(nullptr, 0));
		game_state_save(state.data(), state.size());
		biggest = state.size() > biggest ? state.size() : biggest;

		// a rollback: the state at the end of frame - depth, and the frames after it played again
		if (frame > depth && frame % every == 0)
		{
			game_state_load(states[(frame - depth) % (depth + 1)].data());
			for (uint64_t again = frame - depth + 1; again <= frame; again++)
			{
				game_runner_frame(&records[again].inputs);
				const frame_record now = measured(records[again].inputs);
				if (now.state != records[again].state || now.sound != records[again].sound
					|| now.picture != records[again].picture)
				{
					std::fprintf(stderr, "frame %" PRIu64 " played again after a rollback from frame %" PRIu64
						" ends otherwise: state %016" PRIx64 "/%016" PRIx64 ", sound %016" PRIx64 "/%016" PRIx64
						", picture %016" PRIx64 "/%016" PRIx64 "\n", again, frame, now.state, records[again].state,
						now.sound, records[again].sound, now.picture, records[again].picture);
					return 1;
				}
				replayed++;
			}
			rollbacks++;
			// (the state at the frame's end again, as the frames played again left it)
			state.resize(game_state_save(nullptr, 0));
			game_state_save(state.data(), state.size());
		}
	}
	if (hashes)
		std::fclose(hashes);
	cps2_script_free(script);
	std::printf("frames %" PRIu64 ", rollbacks %" PRIu64 ", frames played again %" PRIu64 ", largest state %zu bytes\n",
		frames, rollbacks, replayed, biggest);
	return 0;
}
