/**
 *    Name:        headless.cpp
 *    Description: the decompiled program on the board, with no window: a control script, and each frame's state
 *                 hash, to compare runs frame by frame
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    A development tool. Usage: ssf2t_game_headless [--frames N] [--script FILE] [--hashes FILE] [--reduced-frame-delay]
 *                               [--long-select-time] [--dsp-pan-width PERCENT] [--dsp-filter-off]
 *                               [--sound-hashes FILE] [--video-hashes FILE]
 *                               [--dump FRAME ... --dump-dir DIR] [--cycle-timing] [--rom FOLDER | --assets FOLDER]
 *    --cycle-timing runs the program with its own time (game/program.h);
 *    --cycle-timing-fine takes the board's lines at every cycles() charge too (the window's Arcade timing).
 *
 *    The 68000 program is the decompiled C (src/); the board is the runtime's (cps2/machine.h); the sound board is
 *    the decompiled sound program on one of the game's own boards (the build says which), which the program waits
 *    for as it starts: with frame timing the sound program, let out of reset, runs its start-up at once.
 */
#include "csound.h"

#include "cps2/machine.h"
#include "cps2/script.h"
#include "game/assets.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/audio_tweaks.h"
#include "game/frame_delay.h"
#include "game/select_time.h"
#include "game/program.h"
#include "game/video.h"
#ifdef SSF2T_SOUND_BOARD
#include "sound/board.h"    // (the build says which of the sound program's boards it runs on)
#endif

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

extern "C" void program_reset(void);

namespace {

uint64_t g_frames = 600;
cps2_script *g_script = nullptr;
std::ofstream g_hashes;
std::ofstream g_sound_hashes;    // "FRAME SAMPLES SHARED" a frame
std::ofstream g_video_hashes;    // "FRAME HASH" of the frame's pixels
std::set<uint64_t> g_dumps;
std::string g_dump_folder = ".";

// the work RAM at the end of a frame, in the order of its addresses 
void dump_frame(uint64_t frame)
{
	static uint8_t work_ram[CPS2_WORK_RAM_SIZE];
	for (uint32_t offset = 0; offset < CPS2_WORK_RAM_SIZE; offset++)
		work_ram[offset] = *cps2_work_ram_byte(CPS2_WORK_RAM + offset);
	std::ofstream out(g_dump_folder + "/" + std::to_string(frame) + "_work_ram.bin", std::ios::binary);
	out.write(reinterpret_cast<const char *>(work_ram), sizeof(work_ram));
	// (and the RAM the Z80 shares with the 68000 and its own, as a dump has them)
	std::ofstream sound(g_dump_folder + "/" + std::to_string(frame) + "_qsound_ram.bin", std::ios::binary);
	sound.write(reinterpret_cast<const char *>(cps2_board.qsound_ram), sizeof(cps2_board.qsound_ram));
}
void (*g_sound_reset)(bool) = nullptr;

void sound_sync()
{
	cs_run_until(cps2_board.cycles);
}

// the Z80, let go, does at once the start-up the 68000 waits for (frame timing)
void sound_reset_at_once(bool held)
{
	g_sound_reset(held);
	if (!held && cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE) >= 8000000)
	{
		std::cerr << "The Z80, let go, does not get through its start-up\n";
		std::exit(3);
	}
}

// VBLANK starts: the frame is drawn (game/video.h), before the board latches the next object list
void vblank_start()
{
	video_draw();
	char line[48];
	std::snprintf(line, sizeof(line), "%" PRIu64 " %016" PRIx64 "\n", cps2_board.frame + 1, video_frame_hash());
	g_video_hashes << line;
}

void frame_done()
{
	const uint64_t frame = cps2_board.frame;
	cps2_script_apply(g_script, frame);
	cs_end_frame(cps2_board.cycles);
	if (g_hashes.is_open())
	{
		char line[48];
		std::snprintf(line, sizeof(line), "%" PRIu64 " %016" PRIx64 "\n", frame, cps2_state_hash());
		g_hashes << line;
	}
	if (g_sound_hashes.is_open())
	{
		char line[64];
		std::snprintf(line, sizeof(line), "%" PRIu64 " %016" PRIx64 " %016" PRIx64 "\n", frame, cs_frame_samples_hash(),
			cs_state_hash());
		g_sound_hashes << line;
	}
	if (g_dumps.count(frame))
		dump_frame(frame);
	if (frame >= g_frames)
		program_stop();
}

} // namespace

int main(int argc, char **argv)
{
	std::string rom = "rom", assets, script_path, hashes_path, sound_hashes_path, video_hashes_path;
	bool frames_given = false;
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		const bool has_value = index + 1 < argc;
		if (argument == "--frames" && has_value)
		{
			g_frames = std::strtoull(argv[++index], nullptr, 10);
			frames_given = true;
		}
		else if (argument == "--script" && has_value)
			script_path = argv[++index];
		else if (argument == "--hashes" && has_value)
			hashes_path = argv[++index];
		else if (argument == "--sound-hashes" && has_value)
			sound_hashes_path = argv[++index];
		else if (argument == "--video-hashes" && has_value)
			video_hashes_path = argv[++index];
		else if (argument == "--dump" && has_value)
			while (index + 1 < argc && argv[index + 1][0] != '-')
				g_dumps.insert(std::strtoull(argv[++index], nullptr, 10));
		else if (argument == "--dump-dir" && has_value)
			g_dump_folder = argv[++index];
		else if (argument == "--rom" && has_value)
			rom = argv[++index];
		else if (argument == "--assets" && has_value)
			assets = argv[++index];
		else if (argument == "--reduced-frame-delay")
			game_frame_delay_reduced = 1;    /* (game/frame_delay.h) */
		else if (argument == "--long-select-time")
			game_select_time_long = 1;          /* (game/select_time.h) */
		/* (the window's DSP panel changes the chip's mixing the same way: game/audio_tweaks.h) */
		else if (argument == "--dsp-pan-width" && has_value)
		{
			game_audio.on = 1;
			game_audio.pan_width = std::atoi(argv[++index]);
		}
		else if (argument == "--dsp-filter-off")
		{
			game_audio.on = 1;
			game_audio.filter_off = 1;
		}
		else if (argument == "--cycle-timing")
			program_cycle_timing(1);
		else if (argument == "--cycle-timing-fine")
			program_cycle_timing(2);
		else
		{
			std::cerr << "Usage: ssf2t_game_headless [--frames N] [--script FILE] [--hashes FILE] [--sound-hashes FILE] [--video-hashes FILE] [--dump FRAME ... --dump-dir DIR] [--reduced-frame-delay] [--long-select-time] [--dsp-pan-width PERCENT] [--dsp-filter-off]"
				" [--cycle-timing | --cycle-timing-fine] [--rom FOLDER | --assets FOLDER]\n";
			return 1;
		}
	}
	if (const char *problem = assets.empty() ? game_rom_set_load(rom.c_str()) : game_assets_load(assets.c_str()))
	{
		std::cerr << (assets.empty() ? "The ROM set in " + rom : "The assets in " + assets) << " cannot be read: "
			<< problem << '\n';
		return 1;
	}
	if (!assets.empty() && game_assets_tables().tables)
		std::cerr << "tables:            " << game_assets_tables().tables << " read, " << game_assets_tables().changed
			<< " bytes of the program changed\n";
	cps2_board.eeprom_instant = true;
	cps2_reset();
	cps2_state_hash_skip(GAME_STATE_SKIPS, GAME_STATE_SKIP_COUNT);
	cps2_state_hash_unread(game_state_unread);
#ifdef SSF2T_SOUND_BOARD
	sound_board_choose(SSF2T_SOUND_BOARD);
#endif
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	g_sound_reset = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	if (!script_path.empty())
	{
		char error[256];
		g_script = cps2_script_load(script_path.c_str(), error, sizeof(error));
		if (!g_script)
		{
			std::cerr << error << '\n';
			return 1;
		}
		if (!frames_given && cps2_script_frames(g_script))
			g_frames = cps2_script_frames(g_script);
		cps2_script_apply(g_script, 0);
	}
	if (!hashes_path.empty())
		g_hashes.open(hashes_path);
	if (!sound_hashes_path.empty())
		g_sound_hashes.open(sound_hashes_path);
	if (!video_hashes_path.empty())
	{
		g_video_hashes.open(video_hashes_path);
		video_attach();
		program_vblank_start = vblank_start;
		program_raster_line = video_draw_to_line;
	}
	program_reset();
	program_frame_done = frame_done;
	program_run();
	std::cout << "frames:            " << cps2_board.frame << '\n'
		<< "interrupts:        " << program_interrupts() << '\n';
	cps2_script_free(g_script);
	return 0;
}
