/**
 *    Name:        akuma_choice.cpp
 *    Description: integration test of Akuma on the character select screen (ports/sdl2/akuma_choice.h) on the game
 *                 through the netplay adapter: allowed, and not allowed by a netplay host, under rollbacks
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    Usage: akuma_choice --rom FOLDER
 *    Four runs from the board's power-on, both players in, player 1 choosing: the cursor to M. Bison, Right onto
 *    Akuma's place and Light Punch there (the window's way, ports/sdl2/akuma_place.h), and the game's own code (the
 *    cursor held on Ryu, T. Hawk, Guile, Cammy and Ryu, then Start and the three punches together); each with Akuma
 *    allowed and with the host's options not allowing him (akuma_choice_state.banned). Allowed, player 1 must be
 *    Akuma either way, and his place must be in the game's picture (its border, right of M. Bison's cell); not
 *    allowed, he must not be, Right from M. Bison must have wrapped to Ken as the game has it, and there must be no
 *    place in the picture. Player 2 chooses once player 1 has. The players press from
 *    the game's state and the frame alone, and every tenth frame the four frames after it are played again from a
 *    saved state (the rule's with the game's) and must end with the same checksums. Exits 1 at the first failure.
 */
#include "cps2/machine.h"
#include "cps2/pads.h"
#include "csound.h"
#include "game.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/netplay_game.h"
#include "game/runner.h"
#include "game/state.h"
#include "game/video.h"
#include "sound/board.h"

#include "../../ports/sdl2/board_io.h"
#include "../../ports/sdl2/akuma_choice.h"
#include "../../ports/sdl2/akuma_place.h"
#include "../../ports/sdl2/palette_choice.h"

#include <cstdio>
#include <cstdlib>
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
	if (!held)
		cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE);
}

constexpr uint32_t player_character = 0x391, player_akuma = 0x3BD, code_state = 0x0A2, code_step = 0x0A0;
constexpr uint8_t char_ryu = 0, char_guile = 3, char_ken = 4, char_bison = 8, char_cammy = 0xC, char_hawk = 0xD;
// the code's characters by its step (select.akuma_code_step / 2)
constexpr uint8_t code_characters[5] = { char_ryu, char_hawk, char_guile, char_cammy, char_ryu };

// the port's state as the test keeps it: the rules' (saved with the game's, as a match keeps it)
struct kept
{
	palette_choice_state palettes;
	akuma_choice_state akuma;
};
kept state;

enum way { PLACE, GAME_CODE };

// The cursor's place on the select grid (the game's own table: two rows of 8)
int place_of(uint8_t character)
{
	return select_cursor_from_character_data[character];
}

// A press now and then (a press lasts 3 frames of every 'period')
bool pressing(uint32_t frame, uint32_t period, uint32_t at = 0)
{
	return (frame + period - at) % period < 3;
}

// The test's players, from the game's state and the frame alone
void players(way how, uint32_t frame, uint16_t pads[2])
{
	pads[0] = pads[1] = 0;
	if (ram8(RAM_PLAYERS_IN_PLAY) != 3 || ram8(RAM_DEMO_INPUT_MODE))
	{
		// (the joins: both Starts, now and then)
		if (frame % 16 < 6)
			pads[0] = pads[1] = CPS2_PAD_START;
		return;
	}
	if (ram8(RAM_SELECT_STATE) != 2)
		return;
	const uint32_t one = RAM_PLAYER(0);
	if (ram8(one + PLAYER_SELECT_CHOSEN))
	{
		// player 1 has chosen: player 2 chooses the cursor's character; the game's code chosen (state 2), player 1
		// presses the three punches together while its confirm timer runs
		if (!ram8(RAM_PLAYER(1) + PLAYER_SELECT_CHOSEN) && pressing(frame, 30))
			pads[1] = CPS2_PAD_LP;
		if (how == GAME_CODE && ram8(one + code_state) == 2 && pressing(frame, 10))
			pads[0] = CPS2_PAD_LP | CPS2_PAD_MP | CPS2_PAD_HP;
		return;
	}
	const uint8_t on = ram8(one + player_character);
	if (how == PLACE)
	{
		// to M. Bison, then Right: on Akuma's place, Light Punch chooses him; not allowed, Right wraps to Ken, whom
		// Light Punch chooses
		if (state.akuma.phase[0] == AKUMA_CHOICE_ARMED || on == char_ken)
			pads[0] = pressing(frame, 30, 15) ? CPS2_PAD_LP : 0;
		else if (on == char_bison)
			pads[0] = pressing(frame, 30) ? CPS2_PAD_RIGHT : 0;
		else
		{
			const int here = place_of(on), there = place_of(char_bison);
			const uint16_t direction = here % 8 < there % 8 ? CPS2_PAD_RIGHT : here / 8 < there / 8 ? CPS2_PAD_DOWN
				: CPS2_PAD_UP;
			pads[0] = pressing(frame, 12) ? direction : 0;
		}
		return;
	}
	// the game's code: to its step's character and held there; armed, Start; chosen, the three punches together
	const uint8_t armed = ram8(one + code_state), step = ram8(one + code_step) / 2;
	if (armed == 1)
		pads[0] = pressing(frame, 20) ? CPS2_PAD_START : 0;
	else if (step < 5 && on != code_characters[step])
	{
		// (by columns, then rows; never Left on Ryu, which is the window's way to Akuma)
		const int here = place_of(on), there = place_of(code_characters[step]);
		uint16_t direction = here % 8 < there % 8 ? CPS2_PAD_RIGHT : here % 8 > there % 8 ? CPS2_PAD_LEFT
			: here / 8 < there / 8 ? CPS2_PAD_DOWN : CPS2_PAD_UP;
		if (on == char_ryu && direction == CPS2_PAD_LEFT)
			direction = here / 8 == 0 ? CPS2_PAD_DOWN : CPS2_PAD_UP;
		pads[0] = pressing(frame, 12) ? direction : 0;
	}
	else if (step >= 5)
		pads[0] = pressing(frame, 20) ? CPS2_PAD_START : 0;    // (the code done but not armed: not allowed)
}

void setup(const std::string &rom)
{
	if (const char *problem = game_rom_set_load(rom.c_str()))
	{
		std::fprintf(stderr, "The ROM set in %s cannot be read: %s\n", rom.c_str(), problem);
		std::exit(1);
	}
	cps2_board.eeprom_instant = true;
	cps2_state_hash_skip(GAME_STATE_SKIPS, GAME_STATE_SKIP_COUNT);
	cps2_state_hash_unread(game_state_unread);
	sound_board_choose(SOUND_SEQUENCER);
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	g_sound_reset = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	video_attach();
}

// Whether Akuma's place is in the last frame's picture: its border, right of M. Bison's cell, the grid's grey
bool place_shown()
{
	const uint32_t pixel = video_frame()[size_t(200) * VIDEO_WIDTH + 320];
	return pixel == 0xCCCCCCu;
}

// One run from the power-on: whether player 1 ends up Akuma (and his character, and whether his place was seen in the
// picture while player 1 chose), or -1 on a failure
int run(way how, bool banned, uint8_t &chosen, bool &shown)
{
	cps2_reset();
	game_runner_start(1);
	ssf2t_netplay_game game;
	palette_choice_start(&state.palettes);
	akuma_choice_start(&state.akuma);
	state.akuma.banned = banned ? 1 : 0;
	akuma_choice_use(&state.akuma);
	akuma_place_enable(true);
	shown = false;
	game.port_state = &state;
	game.port_state_size = sizeof(state);
	game.before_frame = [](game_inputs &inputs) {
		// (free play, as the window's modes write it)
		set_ram8(RAM_FREE_PLAY, 1);
		set_ram8(RAM_REGION8_OPTION, COINAGE_FREE_PLAY);
		palette_choice_frame(&state.palettes, &inputs);
		akuma_choice_frame(&state.akuma, &inputs);
	};
	std::vector<uint8_t> saved;
	for (uint32_t frame = 0; frame < 6000; frame++)
	{
		uint16_t pads[2];
		if (frame % 10 == 0 && frame > 0)
		{
			game.save(saved);
			uint64_t sums[4];
			for (int ahead = 0; ahead < 4; ahead++)
			{
				players(how, frame + (uint32_t)ahead, pads);
				const uint8_t bytes[4] = { uint8_t(pads[0]), uint8_t(pads[0] >> 8), uint8_t(pads[1]), uint8_t(pads[1] >> 8) };
				game.advance(bytes, false);
				sums[ahead] = game.checksum();
			}
			game.load(saved);
			for (int ahead = 0; ahead < 4; ahead++)
			{
				players(how, frame + (uint32_t)ahead, pads);
				const uint8_t bytes[4] = { uint8_t(pads[0]), uint8_t(pads[0] >> 8), uint8_t(pads[1]), uint8_t(pads[1] >> 8) };
				game.advance(bytes, true);
				if (game.checksum() != sums[ahead])
				{
					std::fprintf(stderr, "frame %u played again ends otherwise\n", frame + ahead);
					return -1;
				}
			}
			game.load(saved);
		}
		players(how, frame, pads);
		const uint8_t bytes[4] = { uint8_t(pads[0]), uint8_t(pads[0] >> 8), uint8_t(pads[1]), uint8_t(pads[1] >> 8) };
		game.advance(bytes, false);
		if (ram8(RAM_SELECT_STATE) == 2 && !ram8(RAM_PLAYER(0) + PLAYER_SELECT_CHOSEN) && place_shown())
			shown = true;
		if (ram8(RAM_SELECT_STATE) == 2 && ram8(RAM_PLAYER(0) + PLAYER_SELECT_CHOSEN)
			&& ram8(RAM_PLAYER(1) + PLAYER_SELECT_CHOSEN))
		{
			// (both chosen: the confirm timer, and the code's last part, are over a few frames on)
			for (uint32_t more = 1; more <= 90; more++)
			{
				players(how, frame + more, pads);
				const uint8_t again[4] = { uint8_t(pads[0]), uint8_t(pads[0] >> 8), uint8_t(pads[1]), uint8_t(pads[1] >> 8) };
				game.advance(again, false);
			}
			chosen = ram8(RAM_PLAYER(0) + player_character);
			std::printf("    chosen by frame %u\n", frame);
			return ram8(RAM_PLAYER(0) + player_akuma) != 0;
		}
	}
	std::fprintf(stderr, "no choice made in 6000 frames (player 1 on %02X, code state %u step %u)\n",
		ram8(RAM_PLAYER(0) + player_character), ram8(RAM_PLAYER(0) + code_state), ram8(RAM_PLAYER(0) + code_step));
	return -1;
}

} // namespace

int main(int argc, char **argv)
{
	std::string rom = "rom";
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		if (argument == "--rom" && index + 1 < argc)
			rom = argv[++index];
		else
		{
			std::fprintf(stderr, "Usage: akuma_choice --rom FOLDER\n");
			return 1;
		}
	}
	setup(rom);
	if (!game_state_supported())
	{
		std::fprintf(stderr, "No save states on this platform\n");
		return 2;
	}
	int failures = 0;
	const struct
	{
		way how;
		bool banned;
		const char *name;
	} cases[] = {
		{ PLACE, false, "his place, Akuma allowed" },
		{ PLACE, true, "his place, Akuma not allowed" },
		{ GAME_CODE, false, "the game's code, Akuma allowed" },
		{ GAME_CODE, true, "the game's code, Akuma not allowed" },
	};
	for (const auto &each : cases)
	{
		std::printf("%s\n", each.name);
		uint8_t chosen = 0xFF;
		bool shown = false;
		const int akuma = run(each.how, each.banned, chosen, shown);
		const bool good = akuma >= 0 && (akuma != 0) == !each.banned && shown == !each.banned
			&& !(each.how == PLACE && each.banned && chosen != char_ken);
		std::printf("    player 1 %s, character %02X, his place %s: %s\n", akuma > 0 ? "Akuma" : "not Akuma", chosen,
			shown ? "shown" : "not shown", good ? "as it should be" : "WRONG");
		failures += good ? 0 : 1;
	}
	std::printf(failures ? "FAILED\n" : "PASSED\n");
	return failures ? 1 : 0;
}
