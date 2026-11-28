/**
 *    Name:        select_time.cpp
 *    Description: integration test of the select screen's clock (game/select_time.h): a control script that takes a
 *                 credit and starts, and then leaves the character select alone, played until the clock runs out;
 *                 the clock must start where the setting says and the choice must end a step a 0x3C frames later
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    Usage: select_time --rom FOLDER --script FILE [--frames N] [--long]
 *    --long runs it with the longer clock (game_select_time_long), which starts at 60 rather than the game's 25.
 *    The clock (char_select_timer, two BCD digits) and select_time_up are read out of the work RAM at each frame's
 *    end: the frame the clock is set, and the frame the choice is over. The game takes one off the clock each 0x3C
 *    frames and ends the choice on the step that would take it below 00, so the end must come (digits + 1) * 0x3C
 *    frames after the start, and two more: the clock is set by the select's set-up step, whose frame and the one
 *    after it pass before the choice's own step first ticks it. Exits 1 with what it found where it does not.
 */
#include "cps2/machine.h"
#include "cps2/script.h"
#include "csound.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/program.h"
#include "game/runner.h"
#include "game/select_time.h"
#include "game/video.h"
#include "sound/board.h"

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace
{

/* The work RAM the select screen keeps its clock in (src/ram.h's, which needs the game's own
   headers around it) */
constexpr uint32_t CLOCK_ADDRESS = 0xFFE1D2u, TIME_UP_ADDRESS = 0xFFE1D4u;
/* The frames between the set-up step that sets the clock and the choice's step that first ticks it */
constexpr uint64_t FIRST_TICK = 2u;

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

/* A byte of the work RAM as the game left it */
uint8_t work_ram(uint32_t address)
{
	return *cps2_work_ram_byte(address);
}

} // namespace

int main(int argc, char **argv)
{
	std::string rom = "rom", script_path;
	uint64_t frames = 0;
	bool longer = false;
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
		else if (argument == "--long")
			longer = true;
		else
		{
			std::fprintf(stderr, "Usage: select_time --rom FOLDER --script FILE [--frames N] [--long]\n");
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
	game_select_time_long = longer ? 1 : 0;

	// the board as the headless checker sets it up, on the sequencer
	cps2_board.eeprom_instant = true;
	cps2_reset();
	sound_board_choose(SOUND_SEQUENCER);
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	g_sound_reset = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	video_attach();
	game_runner_start(1);

	uint64_t started = 0, ended = 0;
	unsigned clock = 0;
	for (uint64_t frame = 1; frame <= frames && !ended; frame++)
	{
		cps2_script_apply(script, frame - 1);
		const game_inputs inputs = { cps2_board.in0, cps2_board.in1, cps2_board.in2 };

		game_runner_frame(&inputs);
		const uint8_t now = work_ram(CLOCK_ADDRESS);
		if (!started && now != 0u)
		{
			started = frame;
			clock = now;
		}
		if (started && work_ram(TIME_UP_ADDRESS) != 0u)
			ended = frame;
	}
	cps2_script_free(script);
	if (!started || !ended)
	{
		std::fprintf(stderr, "the clock %s in %" PRIu64 " frames\n", started ? "does not run out" : "never starts",
			frames);
		return 1;
	}

	// the clock's own digits say how long it must take: a step each 0x3C frames, and the step below 00 ends it
	const unsigned digits = (clock >> 4) * 10u + (clock & 15u), wanted_clock = longer ? 0x60u : 0x25u;
	const uint64_t taken = ended - started, wanted = (digits + 1) * 0x3C + FIRST_TICK;
	std::printf("the clock starts at %02x on frame %" PRIu64 " and the choice is over on frame %" PRIu64
		" (%" PRIu64 " frames, %.1f seconds at 59.64 a second)\n", clock, started, ended, taken, double(taken) / 59.64);
	if (clock != wanted_clock)
	{
		std::fprintf(stderr, "the clock starts at %02x, not %02x\n", clock, wanted_clock);
		return 1;
	}
	if (taken != wanted)
	{
		std::fprintf(stderr, "the choice is over %" PRIu64 " frames after the clock starts, not %" PRIu64 "\n", taken,
			wanted);
		return 1;
	}
	return 0;
}
