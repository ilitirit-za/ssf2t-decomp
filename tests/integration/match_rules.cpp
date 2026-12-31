/**
 *    Name:        match_rules.cpp
 *    Description: integration test of an online match's own rules (ports/sdl2/match_rules.h) on the game through the
 *                 netplay adapter: matches played to their end one after another, under rollbacks
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Usage: match_rules --rom FOLDER [--matches N] [--pictures DIR]
 *    --pictures: every tenth frame from a match decided to the next one's first round, as DIR/FRAME.ppm (to look at)
 *    Both players join and choose (Light Punch on the cursor's character); in a round player 1 walks in punching and
 *    player 2's life is put at its last point now and then, so that rounds end quickly. Player 2 holds Start through
 *    a second in the second match, rounds or not, (the choice again after it) and player 1 holds it and then presses Select (taken
 *    back). Checked: after each match the next one's first round within 260 frames, both players in, the same
 *    characters, a stage none of the last three; after the second, the character choice with nothing chosen and
 *    both players human. Every tenth frame the four frames after it are played again from a saved state (the rules'
 *    state with the game's) and must end with the same checksums. Exits 1 at the first failure.
 */
#include "cps2/machine.h"
#include "cps2/pads.h"
#include "csound.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/netplay_game.h"
#include "game/runner.h"
#include "game/state.h"
#include "game/video.h"
#include "sound/board.h"

#include "../../ports/sdl2/board_io.h"
#include "../../ports/sdl2/match_rules.h"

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
	if (!held)
		cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE);
}

constexpr uint32_t player_character = 0x391, player_human = 0x38E, player_life = 0x2A;

// the port's state as the test keeps it: the rules', and the test's own count of the matches decided
struct kept
{
	match_rules_state rules;
	uint8_t matches;
	uint8_t phase;    // the rules' phase as the last frame began (they move on within the game's steps)
};
kept state;

// The test's players, from the game's state and the frame alone
void players(uint32_t frame, uint16_t pads[2])
{
	const uint16_t gamestate = ram16(RAM_CURR_GAMESTATE);
	const uint8_t in_play = ram8(RAM_PLAYERS_IN_PLAY);

	pads[0] = pads[1] = 0;
	if (in_play != 3 || ram8(RAM_DEMO_INPUT_MODE))
	{
		// (the joins: both Starts, now and then)
		if (frame % 16 < 6)
			pads[0] = pads[1] = CPS2_PAD_START;
		return;
	}
	if (ram8(RAM_SELECT_STATE) == 2 && frame % 30 < 4)
		pads[0] = pads[1] = CPS2_PAD_LP;
	if (gamestate == 0x0A)
		pads[0] = CPS2_PAD_RIGHT | (frame % 25 < 4 ? CPS2_PAD_HP : 0);
	if (state.matches == 1)
	{
		// (through the second match, rounds or not: player 2 asks for the choice; player 1 asks, then takes it back)
		const uint32_t at = frame % 400;
		if (at >= 100 && at < 170)
			pads[1] |= CPS2_PAD_START;
		if (at >= 200 && at < 270)
			pads[0] |= CPS2_PAD_START;
		if (at >= 300 && at < 304)
			pads[0] |= CPS2_PAD_COIN;
	}
}

int failures = 0;

void write_picture(const std::string &folder, uint32_t frame)
{
	const std::string path = folder + "/" + std::to_string(frame) + ".ppm";
	FILE *file = std::fopen(path.c_str(), "wb");
	if (!file)
		return;
	std::fprintf(file, "P6 %d %d 255\n", VIDEO_WIDTH, VIDEO_HEIGHT);
	const uint32_t *pixels = video_frame();
	for (int at = 0; at < VIDEO_WIDTH * VIDEO_HEIGHT; at++)
	{
		const uint8_t rgb[3] = { uint8_t(pixels[at] >> 16), uint8_t(pixels[at] >> 8), uint8_t(pixels[at]) };
		std::fwrite(rgb, 1, 3, file);
	}
	std::fclose(file);
}

#define EXPECT(condition, ...) \
	do \
	{ \
		if (!(condition)) \
		{ \
			std::fprintf(stderr, "frame %u: ", frame); \
			std::fprintf(stderr, __VA_ARGS__); \
			std::fprintf(stderr, "\n"); \
			failures++; \
		} \
	} while (0)

} // namespace

int main(int argc, char **argv)
{
	std::string rom = "rom", pictures;
	int matches_wanted = 6;
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		if (argument == "--rom" && index + 1 < argc)
			rom = argv[++index];
		else if (argument == "--pictures" && index + 1 < argc)
			pictures = argv[++index];
		else if (argument == "--matches" && index + 1 < argc)
			matches_wanted = std::atoi(argv[++index]);
		else
		{
			std::fprintf(stderr, "Usage: match_rules --rom FOLDER [--matches N] [--pictures DIR]\n");
			return 1;
		}
	}
	if (const char *problem = game_rom_set_load(rom.c_str()))
	{
		std::fprintf(stderr, "The ROM set in %s cannot be read: %s\n", rom.c_str(), problem);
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
	if (!game_state_supported())
	{
		std::fprintf(stderr, "No save states on this platform\n");
		return 2;
	}
	game_runner_start(1);

	ssf2t_netplay_game game;
	match_rules_start(&state.rules, MATCH_RULES_REVISION);
	match_rules_hook(&state.rules);    // (revision 1's rules at every step)
	state.matches = 0;
	state.phase = MATCH_RULES_FIGHTING;
	game.port_state = &state;
	game.port_state_size = sizeof(state);
	game.before_frame = [](game_inputs &inputs) {
		// (free play, as the window's modes write it)
		set_ram8(RAM_FREE_PLAY, 1);
		set_ram8(RAM_REGION8_OPTION, COINAGE_FREE_PLAY);
		// (a match decided in the last frame's steps)
		if (state.phase == MATCH_RULES_FIGHTING && state.rules.phase != MATCH_RULES_FIGHTING)
			state.matches++;
		match_rules_frame(&state.rules, &inputs);
		state.phase = state.rules.phase;
		// (player 2's life at its last point now and then in a round)
		if (ram16(RAM_CURR_GAMESTATE) == 0x0A && cps2_board.frame % 120 == 0)
			set_ram16(RAM_PLAYER(1) + player_life, 0xFFFF);
	};

	// what a match left, to check the next one by
	uint8_t characters[2] = { 0, 0 };
	int recent[3] = { -1, -1, -1 };
	uint32_t decided_at = 0;
	int played = -1;
	bool select_seen = false, fighting = false;
	uint32_t select_seen_at = 0;
	int matches_checked = 0, rollbacks = 0;
	std::vector<uint8_t> saved;
	const uint32_t limit = 4000u + 3000u * (uint32_t)matches_wanted;
	uint32_t frame = 0;
	for (; frame < limit && state.matches < matches_wanted; frame++)
	{
		uint16_t pads[2];
		const uint8_t phase = state.rules.phase;
		const uint8_t matches = state.matches;

		// a rollback now and then: the next four frames run, then run again from here
		if (frame % 10 == 0 && frame > 0)
		{
			game.save(saved);
			uint64_t sums[4];
			for (int ahead = 0; ahead < 4; ahead++)
			{
				players(frame + (uint32_t)ahead, pads);
				const uint8_t bytes[4] = { uint8_t(pads[0]), uint8_t(pads[0] >> 8), uint8_t(pads[1]), uint8_t(pads[1] >> 8) };
				game.advance(bytes, false);
				sums[ahead] = game.checksum();
			}
			game.load(saved);
			for (int ahead = 0; ahead < 4; ahead++)
			{
				players(frame + (uint32_t)ahead, pads);
				const uint8_t bytes[4] = { uint8_t(pads[0]), uint8_t(pads[0] >> 8), uint8_t(pads[1]), uint8_t(pads[1] >> 8) };
				game.advance(bytes, true);
				if (game.checksum() != sums[ahead])
				{
					std::fprintf(stderr, "frame %u played again ends otherwise\n", frame + ahead);
					return 1;
				}
			}
			game.load(saved);
			rollbacks++;
		}
		players(frame, pads);
		const uint8_t bytes[4] = { uint8_t(pads[0]), uint8_t(pads[0] >> 8), uint8_t(pads[1]), uint8_t(pads[1] >> 8) };
		const uint16_t gamestate_before = ram16(RAM_CURR_GAMESTATE);
		if (gamestate_before == 0x0A && ram8(RAM_PLAYERS_IN_PLAY) == 3)
		{
			for (int player = 0; player < 2; player++)
				characters[player] = ram8(RAM_PLAYER(player) + player_character);
			played = ram16(RAM_STAGE_NUMBER) & 0x0F;    // (the stage fought on: the rematch sets the next's at once)
		}
		game.advance(bytes, false);

		if (!pictures.empty() && state.matches > 0 && !fighting && (frame - decided_at) % 10 == 0)
			write_picture(pictures, frame);
		if (state.matches != matches)
		{
			// a match decided: the stage it was on is the latest of the recent ones
			decided_at = frame;
			fighting = false;
			if (recent[0] != played && recent[1] != played && recent[2] != played)
			{
				recent[2] = recent[1];
				recent[1] = recent[0];
				recent[0] = played;
			}
			std::printf("frame %u: match %d decided on stage %d (%s), characters %02X %02X\n", frame, state.matches,
				played, state.rules.phase == MATCH_RULES_SELECT ? "choice again" : "rematch", characters[0],
				characters[1]);
			EXPECT((state.matches == 2) == (state.rules.phase == MATCH_RULES_SELECT),
				"the choice again after the second match alone");
			EXPECT(state.rules.wants_select[0] == 0 && state.rules.wants_select[1] == 0, "the requests kept");
		}
		if (state.matches == 1 && matches == 1 && frame % 400 == 180)
			EXPECT(state.rules.wants_select[1] == 1, "player 2's Start held does not ask for the choice");
		if (state.matches == 1 && matches == 1 && frame % 400 == 280)
			EXPECT(state.rules.wants_select[0] == 1, "player 1's Start held does not ask for the choice");
		if (state.matches == 1 && matches == 1 && frame % 400 == 310)
			EXPECT(state.rules.wants_select[0] == 0, "player 1's Select does not take the request back");
		if (phase == MATCH_RULES_SELECT && ram8(RAM_SELECT_STATE) == 2 && !select_seen)
		{
			select_seen = true;
			select_seen_at = frame;
			EXPECT(ram8(RAM_PLAYERS_IN_PLAY) == 3, "a player out on the choice");
			for (int player = 0; player < 2; player++)
			{
				EXPECT(ram8(RAM_PLAYER(player) + PLAYER_SELECT_CHOSEN) == 0, "player %d's choice made", player + 1);
				EXPECT(ram8(RAM_PLAYER(player) + player_human) != 0, "player %d not human", player + 1);
			}
		}
		// (revision 2: the choice entered again fades in all the way, not from the result's bright palette to dim)
		if (select_seen && frame == select_seen_at + 60)
		{
			uint32_t brightness = 0;
			for (int entry = 0; entry < CPS2_PALETTE_ENTRIES; entry++)
				brightness += cps2_board.palette[entry] >> 12;
			const double mean = (double)brightness / CPS2_PALETTE_ENTRIES;
			std::printf("frame %u: the choice's palette brightness %.2f (of 15)\n", frame, mean);
			EXPECT(mean > 8.0, "the choice entered again is dim (palette brightness %.2f)", mean);
		}
		if (state.matches > 0 && !fighting && ram16(RAM_CURR_GAMESTATE) == 0x0A)
		{
			// the next match's first round
			fighting = true;
			const int stage = ram16(RAM_STAGE_NUMBER) & 0x0F;
			std::printf("frame %u: match %d starts on stage %d after %u frames, characters %02X %02X\n", frame,
				state.matches + 1, stage, frame - decided_at, ram8(RAM_PLAYER(0) + player_character),
				ram8(RAM_PLAYER(1) + player_character));
			EXPECT(ram8(RAM_PLAYERS_IN_PLAY) == 3, "a player out");
			EXPECT(stage != recent[0] && stage != recent[1] && stage != recent[2], "stage %d among the last three", stage);
			for (int player = 0; player < 2; player++)
				EXPECT(ram8(RAM_PLAYER(player) + player_human) != 0, "player %d not human", player + 1);
			if (state.matches != 2)
			{
				EXPECT(frame - decided_at < 260, "the rematch took %u frames", frame - decided_at);
				for (int player = 0; player < 2; player++)
					EXPECT(ram8(RAM_PLAYER(player) + player_character) == characters[player],
						"player %d's character changed", player + 1);
			}
			matches_checked++;
		}
	}
	EXPECT(state.matches >= matches_wanted, "%d matches decided of %d", state.matches, matches_wanted);
	EXPECT(select_seen, "the choice again never came");
	std::printf("frames %u, matches %d, next matches checked %d, rollbacks %d, failures %d\n", frame, state.matches,
		matches_checked, rollbacks, failures);
	return failures ? 1 : 0;
}
