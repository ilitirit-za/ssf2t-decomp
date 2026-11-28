/**
 *    Name:        scenes/match_setup.cpp
 *    Description: the setting up of a match: its work reset, the mirror match's colours, the arcade
 *                 ladder and its stages, the computer's strength and difficulty, and the life fill
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"
#include "game/ladder.h"

/* The players' records, by the address the original reaches them at. */
static constexpr uint32_t PLAYER_1_RECORD = 0xFFFF844Eu, PLAYER_2_RECORD = 0xFFFF884Eu;

/* Clears `count_minus_1` + 1 longs of the work RAM from `address` (a DBRA loop, its cycles each turn). */
static void work_longs_clear(uint32_t address, uint16_t count_minus_1)
{
	const uint32_t zero = 0u;
	uint16_t count = count_minus_1;
	uint16_t left = 0;
	do
	{
		mem_write32(address, zero);
		left = count - 1u;
		count = left;
		address += 4u;
		cycles((left != 0xFFFFu) ? 22 : 26);
	} while (left != 0xFFFFu);
}

/* Clears the match work and both players' scores, then sets the match's difficulty (with D1 0). */
void match_work_reset_and_difficulty(void)
{
	cycles(18);
	match_work_scores_clear();
	cycles(10);
	difficulty_auto_adjust(0u);
}

/* Clears the match work (0x80 longs from 0xFF8C4E) and both players' two scores. */
void match_work_scores_clear(void)
{
	cycles(20);
	work_longs_clear(0xFFFF8C4Eu, 0x7Fu);
	players[0]->score = 0u;
	players[1]->score = 0u;
	players[0]->score_b = 0u;
	players[1]->score_b = 0u;
	cycles(80);
}

/* A match's start: clears both players' rounds won and saved characters, sets player_sides from who is
   or was human (bit 0 player 1, bit 1 player 2), commits the stage's character, picks the mirror match's
   colour, tells each player the other's character and clears the 0x20 longs at 0xFF8D4E. With the link
   on, sets the computer's strength from the difficulty row (with no players in play: 0x1F, and the
   computer frozen when a random bit (0 to 15) is set in 0x5555). 'work' left as the colour pick, rng and freeze
   mask leave it (the original's D1). 'stage_word' left holding the committed stage in its low byte, handed to the
   colour pick (the original's D2). */
uint32_t match_state_reset(uint32_t &stage_word)
{
	uint32_t work = 0;

	players[0]->rounds_won = 0u;
	players[1]->rounds_won = 0u;
	players[0]->restore_saved_char = 0u;
	players[1]->restore_saved_char = 0u;
	work = players[1]->human_controlled;
	work = work | players[1]->formerly_human;
	work = (uint8_t)(work * 2u);
	player_sides = (players[0]->human_controlled | players[0]->formerly_human) + work;
	cycles(142);
	stage_word = stage_commit(stage_word);
	cycles(18);
	mirror_match_colour_pick(work, stage_word);
	players[1]->opponent_character = players[0]->character;
	players[0]->opponent_character = players[1]->character;
	cycles(60);
	work_longs_clear(0xFFFF8D4Eu, 0x1Fu);
	cycles(10);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked == 0u)
		cycles(16);
	else
	{
		const uint16_t row_strength = mem_read16(difficulty_row_ptr + (uint16_t)(slot_round_8 * 2u));
		const uint8_t in_play = players_in_play;
		cycles((in_play == 0u) ? 72 : 70);
		if (in_play == 0u)
		{
			cpu_strength_level = 0x1Fu;
			ai_frozen = 0u;
			cycles(50);
			bool zero = false;
			uint32_t random = 0;
			random = rng(work, zero);
			set_low_word(work, 0x5555u);
			const uint32_t bit = shl32(1u, (int)(random & 0xFu));
			cycles((work & bit) == 0u ? 32 : 30);
			if ((work & bit) != 0u)
			{
				ai_frozen = 1u;
				cycles(16);
			}
			cycles(16);
		}
		else
		{
			cpu_strength_level = row_strength;
			cycles(28);
		}
	}
	return work;
}

/* In a one-player game (no link, no demo) gives the computer's player its colour: for
   M. Bison 0, for Akuma (char_akuma) 0xA, else a random one. On the human's character: M. Bison 1 when
   the human's is 0; Akuma 0xA (both Akuma: 0xB when the human has 0xA); else a random one other than
   the human's. 'taps_out' word whose low half receives the rng taps or the human's Akuma flag (the original's D1).
   'akuma_flags' word whose low byte receives both players' Akuma flag (the original's D2). */
void mirror_match_colour_pick(uint32_t &taps_out, uint32_t &akuma_flags)
{
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 24);
	if (linked != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
	{
		cycles(16);
		return;
	}
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 24);
	if (demo != 0u)
	{
		cycles(16);
		return;
	}
	/* the computer's player and the human's */
	ram_ptr<struct player> computer = pointer_to(PLAYER_1_RECORD);
	ram_ptr<struct player> human = pointer_to(PLAYER_2_RECORD);
	const uint8_t p1_human = players[0]->human_controlled | players[0]->formerly_human;
	cycles((p1_human == 0u) ? 50 : 48);
	if (p1_human != 0u)
	{
		const uint32_t swap = address_of(computer);
		computer = human;
		human = pointer_to(swap);
		cycles(6);
	}
	computer->colour = 0u;
	uint32_t colour = 0, rng_taps = 0;
	const uint8_t p2_character = players[1]->character;
	const uint8_t p1_character = players[0]->character;
	cycles((p2_character == p1_character) ? 50 : 52);
	if (p2_character == p1_character)
	{
		const uint8_t character = computer->character;
		cycles((character != CHAR_DICTATOR) ? 26 : 24);
		if (character == CHAR_DICTATOR)
		{
			const uint8_t human_colour = human->colour;
			cycles((human_colour != 0u) ? 22 : 24);
			if (human_colour != 0u)
			{
				cycles(16);
				return;
			}
			computer->colour = 1u;
			cycles(32);
			return;
		}
		const uint8_t computer_akuma = computer->char_akuma;
		const uint16_t human_akuma = human->char_akuma;
		const uint8_t either_akuma = computer_akuma | human_akuma;
		cycles((either_akuma != 0u) ? 42 : 40);
		if (either_akuma != 0u)
		{
			const uint8_t both_akuma = computer_akuma & human_akuma;
			cycles((both_akuma != 0u) ? 18 : 16);
			if (both_akuma != 0u)
			{
				computer->colour = 0xAu;
				const uint8_t human_colour = human->colour;
				cycles((0xAu != human_colour) ? 42 : 44);
				if (0xAu != human_colour)
				{
					cycles(16);
					set_low_word(taps_out, human_akuma);
					akuma_flags = (akuma_flags & 0xFFFFFF00u) | both_akuma;
					return;
				}
				computer->colour = 0xBu;
				cycles(16);
				cycles(16);
				set_low_word(taps_out, human_akuma);
				akuma_flags = (akuma_flags & 0xFFFFFF00u) | both_akuma;
				return;
			}
			const uint8_t akuma = computer->char_akuma;
			cycles((akuma == 0u) ? 22 : 20);
			if (akuma != 0u)
			{
				computer->colour = 0xAu;
				cycles(32);
				set_low_word(taps_out, human_akuma);
				akuma_flags = (akuma_flags & 0xFFFFFF00u) | both_akuma;
				return;
			}
		}
		uint8_t human_colour = 0;
		do
		{
			cycles(18);
			pick_computer_colour(colour, rng_taps);
			human_colour = human->colour;
			cycles((colour == human_colour) ? 22 : 20);
		} while (colour == human_colour);
		computer->colour = colour;
		cycles(28);
		set_low_word(taps_out, rng_taps);
		akuma_flags &= 0xFFFFFF00u;    /* (both_akuma or either_akuma, 0 on this path) */
		return;
	}
	const uint8_t character = computer->character;
	cycles((character == CHAR_DICTATOR) ? 26 : 28);
	if (character == CHAR_DICTATOR)
	{
		cycles(16);
		return;
	}
	const uint8_t akuma = computer->char_akuma;
	cycles((akuma == 0u) ? 22 : 20);
	if (akuma == 0u)
	{
		cycles(18);
		pick_computer_colour(colour, rng_taps);
		computer->colour = colour;
		cycles(28);
		set_low_word(taps_out, rng_taps);
		return;
	}
	computer->colour = 0xAu;
	cycles(32);
}

/* A random colour: pick_computer_colour_data at the random number plus the frame counter, 0 to 15. 'colour' the
   colour picked (the original's D0). 'rng_taps' the random generator's taps left (the original's D1). */
void pick_computer_colour(uint32_t &colour, uint32_t &rng_taps)
{
	bool zero = false;
	uint32_t random = 0; rng_taps = 0;

	cycles(18);
	random = rng(rng_taps, zero);
	random = (uint8_t)(random + frame_counter);
	random = random & 0xFu;
	colour = pick_computer_colour_data[random];
	cycles(50);
}

/* Takes the ladder's entry at ladder_index as the stage and moves the index on. */
void ladder_advance(void)
{
	stage_number = RAM16(background_ADDRESS + (uint32_t)(int16_t)(ladder_index * 2u));
	ladder_index++;
	cycles(78);
}

/* The next fight's stage (not in the demos): with the link on the next ladder entry; otherwise keeps the
   last stage, skips the ladder's negative entries, marks the final fight when the entry after
   it is 0x20, and at stage 8 after a player joined in takes the challenger's character as the stage. */
void ladder_walk_and_stage(void)
{
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 24);
	if (demo != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 20);
	if (linked != 0u)
	{
		ladder_advance();
		return;
	}
	stage_number_kept = stage_number;
	const uint32_t ladder = 0xFFFFE18Au;
	cycles(28);
	uint16_t entry_offset = 0;
	for (;;)
	{
		entry_offset = (uint16_t)(ladder_index * 2u);
		stage_number = RAM16(background_ADDRESS + (uint32_t)(int16_t)entry_offset);
		const uint16_t stage = stage_number;
		cycles((int16_t)stage >= 0 ? 60 : 58);
		if ((int16_t)stage >= 0)
			break;
		ladder_index++;
		cycles(26);
	}
	const uint16_t next_entry = mem_read16(ladder + 2u + (int16_t)entry_offset);
	cycles((next_entry != 0x20u) ? 32 : 30);
	if (next_entry == 0x20u)
	{
		ladder_final_fight = 1u;
		cycles(16);
	}
	const uint16_t stage = stage_number;
	cycles((stage != 8u) ? 26 : 24);
	if (stage == 8u)
	{
		const uint8_t joined = versus_joined;
		cycles((joined == 0u) ? 22 : 20);
		if (joined != 0u)
		{
			versus_joined = 0u;
			stage_select = players[1]->character;
			const uint8_t joined_index = joined_player_index;
			cycles((joined_index == 0u) ? 58 : 56);
			if (joined_index != 0u)
			{
				stage_select = players[0]->character;
				cycles(20);
			}
		}
	}
	cycles(16);
}

/* In a one-player game (no demo, no link) gives the computer's player the character of the chosen stage
   (stage_select); stage 8 sets up the boss instead (akuma::setup: Akuma or M. Bison). Hands back D2 with
   the stage in its low byte (unchanged when nothing is committed). */
uint32_t stage_commit(uint32_t character)
{
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 20);
	if (demo != 0u)
	{
		cycles(16);
		return character;
	}
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 20);
	if (linked != 0u)
	{
		cycles(16);
		return character;
	}
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 24);
	if (sides == 3u)
	{
		cycles(16);
		return character;
	}
	character = (character & ~0xFFu) | stage_select;
	const uint8_t stage = stage_select;
	cycles((stage == 8u) ? 38 : 36);
	if (stage == 8u)
	{
		akuma::setup();
		return character;
	}
	const uint8_t p1_human = players[0]->formerly_human | players[0]->human_controlled;
	cycles((p1_human == 0u) ? 34 : 32);
	if (p1_human != 0u)
	{
		players[1]->character = character;
		cycles(28);
		return character;
	}
	players[0]->character = character;
	cycles(12);
	cycles(16);
	return character;
}

/* The fight's setup: the players' strength levels, their life, the slow-down and frame skip off, the 0x20
   longs at 0xFF8DCE cleared, the difficulty's range and the stage's camera. 'camera_word' cleared, left as the
   difficulty range and camera load leave it (the original's D1). 'rounds_won' left as the strength level setting
   leaves it (the original's D2). */
uint32_t match_setup_difficulty_camera(uint32_t &rounds_won)
{
	uint32_t camera_word = 0;
	uint32_t range_scratch = 0, range_pointer = 0;
	camera_word = 0; uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	rounds_won = set_strength_level(rounds_won);
	cycles(18);
	players_life_fill();
	slowdown = 0u;
	frame_skip_count = 0u;
	frame_skip_reload = 0u;
	cycles(68);
	work_longs_clear(0xFFFF8DCEu, 0x1Fu);
	cycles(18);
	difficulty_range_set(range_scratch, camera_word, range_pointer);
	cycles(12);
	camera_word = stage_camera_load(camera_word);
	return camera_word;
}

/* Gives the players their strength levels (player+0x58) for the fight: 0x1F each in the demos; in a
   one-player game the human's player's from set_strength_level_character_data, its row the computer's
   character (row 0 when player 2 is the human: the original takes player 1's flags, 0, there), its
   column the human's character; with both human, both from the table at 0x003C96 by the two characters, and the player behind in
   rounds gets a random amount of set_strength_level_data more (to 0x1F). Hands back D2 with player 1's
   rounds won in its low byte on that path. */
uint32_t set_strength_level(uint32_t rounds_won)
{
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 20);
	if (demo != 0u)
	{
		players[0]->strength_level = 0x1Fu;
		players[1]->strength_level = 0x1Fu;
		cycles(48);
		return rounds_won;
	}
	const uint8_t sides = player_sides;
	cycles((sides != 3u) ? 26 : 28);
	if (sides != 3u)
	{
		ram_ptr<struct player> human = pointer_to(PLAYER_2_RECORD);
		const uint8_t p1_human = players[0]->formerly_human | players[0]->human_controlled;
		uint8_t row = p1_human;
		cycles((p1_human == 0u) ? 54 : 52);
		if (p1_human != 0u)
		{
			row = players[1]->character;
			human = pointer_to(PLAYER_1_RECORD);
			cycles(20);
		}
		human->strength_level = (int8_t)DATA8(set_strength_level_character_data_ADDRESS + (int16_t)((uint32_t)(int8_t)row << 4) + (int16_t)(int8_t)human->character);
		cycles(100);
		return rounds_won;
	}
	const uint32_t pair = 0x3C96u + (int16_t)((uint32_t)(int8_t)players[0]->character << 5) + (int16_t)((int8_t)players[1]->character * 2u);
	players[0]->strength_level = (int8_t)DATA8(pair);
	players[1]->strength_level = (int8_t)DATA8(pair + 1u);
	rounds_won = (rounds_won & ~0xFFu) | players[0]->rounds_won;
	const uint8_t p2_rounds_won = players[1]->rounds_won;
	cycles((uint8_t)rounds_won == p2_rounds_won ? 166 : 164);
	if ((uint8_t)rounds_won == p2_rounds_won)
	{
		cycles(16);
		return rounds_won;
	}
	bool zero = false;
	uint32_t random = 0, ignored = 0;
	cycles(18);
	random = rng(ignored, zero);
	random = random & 0x1Fu;
	const uint16_t extra = set_strength_level_data[random];
	/* (the player behind: player 1 when they have won none, else player 2) */
	ram_ptr<struct player> behind = pointer_to(PLAYER_1_RECORD);
	cycles((uint8_t)rounds_won == 0u ? 52 : 50);
	if ((uint8_t)rounds_won != 0u)
	{
		behind = pointer_to(PLAYER_2_RECORD);
		cycles(8);
	}
	behind->strength_level += extra;
	const uint16_t strength = behind->strength_level;
	cycles((strength < 0x20u) ? 42 : 40);
	if (strength >= 0x20u)
	{
		behind->strength_level = 0x1Fu;
		cycles(16);
	}
	cycles(16);
	return rounds_won;
}

/* Sets both players' life, its backup and the life bar to 0x90 (full). */
void players_life_fill(void)
{
	players[0]->life = 0x90u;
	players[0]->life_backup = 0x90u;
	players[1]->life = 0x90u;
	players[1]->life_backup = 0x90u;
	players[0]->life_hud = 0x90u;
	players[1]->life_hud = 0x90u;
	cycles(112);
}

/* Writes a long of the ladder into its byte copy (ladder_copy) at `offset`, high byte first. */
static void ladder_copy_long(uint32_t offset, uint32_t value)
{
	ladder_copy(offset) = (uint8_t)(value >> 24u);
	ladder_copy(offset + 1u) = (uint8_t)(value >> 16u);
	ladder_copy(offset + 2u) = (uint8_t)(value >> 8u);
	ladder_copy(offset + 3u) = (uint8_t)value;
}

/* Builds the arcade ladder (not in the demos; with the link on the short one, build_ladder_short): picks
   one of the ladder group's 16 orders at random (build_ladder_data), copies its eight longs from the
   records at 0x0E88F6 to the ladder at 0xFFE18A and to its byte copy, ends it with 0x20 and lets the
   starting stage setting move it (select::starting_stage). 'ladder_offset' the ladder group's record offset, left as
   the starting stage pick leaves it (the original's D2). */
void build_ladder(uint32_t &rng_taps, uint32_t &ladder_offset)
{

	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 24);
	if (demo != 0u)
		cycles(16);
	else
	{
		const uint8_t linked = net_link_active;
		cycles((linked != 0u) ? 22 : 24);
		if (linked != 0u)
			build_ladder_short(rng_taps, ladder_offset);
		else
		{
			stage_number = 0u;
			ladder_index = 0u;
			ladder_offset = ladder_group;
			ladder_offset = (uint16_t)(ladder_offset << 4);
			cycles(96);
			bool zero = false;
			uint32_t random = 0;
			random = rng(rng_taps, zero);
			random = random & 0xFu;
			const uint16_t order = build_ladder_data[ladder_offset + random];
			ladder_offset = (uint16_t)(ladder_offset << 4);
			uint32_t record = 0xE88F6u + (int16_t)ladder_offset + (uint16_t)((uint32_t)order << 5);
			ladder_record = record;
			const uint32_t backgrounds = DATA32(record);
			background(0) = (uint16_t)(backgrounds >> 16u);
			background(1) = (uint16_t)backgrounds;
			ladder_copy_long(0u, backgrounds);
			record += 4u;
			ladder_background = DATA32(record);
			ladder_copy_long(4u, DATA32(record));
			record += 4u;
			ladder_slot_0 = DATA32(record);
			ladder_copy_long(8u, DATA32(record));
			record += 4u;
			ladder_slot_1 = DATA32(record);
			ladder_copy_long(12u, DATA32(record));
			record += 4u;
			ladder_slot_2 = DATA32(record);
			ladder_copy_long(16u, DATA32(record));
			record += 4u;
			ladder_slot_3 = DATA32(record);
			ladder_copy_long(20u, DATA32(record));
			record += 4u;
			ladder_slot_4 = DATA32(record);
			ladder_copy_long(24u, DATA32(record));
			record += 4u;
			ladder_slot_5 = DATA32(record);
			ladder_copy_long(28u, DATA32(record));
			ladder_end = 0x20u;
			cycles(452);
			/* (a port's order, game/ladder.h: NULL but for the window's Arcade order option) */
			uint8_t opponents[8];
			if (game_ladder_hook && game_ladder_hook(ladder_group, opponents))
			{
				for (uint32_t entry = 0; entry < 8u; entry++)
				{
					background(entry) = opponents[entry];
					ladder_copy(2u * entry) = 0u;
					ladder_copy(2u * entry + 1u) = opponents[entry];
				}
				/* (the map's row of portraits reads the order from ladder_record: the byte copy now, which the
				   game never crosses off, in place of the prepared order's record) */
				ladder_record = 0xFFFFE396u;    /* (ladder_copy) */
			}
			ladder_offset = select::starting_stage(ladder_offset);
		}
	}
}

/* The linked game's ladder: on the link's first board (link_board_id 0), clears D2, the stage and the
   ladder index and sets the backgrounds by a random stage 0 to 31 (ladder_background_set; with the debug
   switch B 4 on, marked 0x80 for the training start). 'rng_taps' the random generator's taps left (the original's
   D1). 'cleared_word' cleared on the first board (the original's D2). */
void build_ladder_short(uint32_t &rng_taps, uint32_t &cleared_word)
{
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board == 0u)
	{
		cleared_word = 0u;
		stage_number = 0u;
		ladder_index = 0u;
		cycles(46);
		bool zero = false;
		uint32_t random = 0; rng_taps = 0;
		random = rng(rng_taps, zero);
		uint32_t stage = random & 0x1Fu;
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 30 : 28);
		if (debug != 0u)
		{
			const uint8_t switches = debug_switches_b;
			cycles((switches & 4u) == 0u ? 26 : 24);
			if ((switches & 4u) != 0u)
			{
				stage = stage | 0x80u;
				cycles(8);
				ladder_background_set((uint16_t)stage);
				return;
			}
		}
		ladder_background_set((uint16_t)stage);
		return;
	}
	cycles(16);
}

/* Sets the two backgrounds and ladder_background for the stage in `stage`'s low 5 bits (the records at
   0x0E8776 by ladder_background_set_data), kept in game_timer_d; with the debug mode on and its 0x80 mark,
   starts at ladder entry 2 and, with a positive linked_match_limit, counts the linked matches from it less
   one with slot round 2. Then walks the ladder to the stage. */
void ladder_background_set(uint16_t stage)
{
	game_timer_d = stage;
	stage &= 0x1Fu;
	const uint32_t record = 0xE8776u + (uint16_t)((uint32_t)ladder_background_set_data[stage] << 3);
	const uint32_t backgrounds = DATA32(record);
	background(0) = (uint16_t)(backgrounds >> 16u);
	background(1) = (uint16_t)backgrounds;
	ladder_background = DATA32(record + 4u);
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 140 : 142);
	if (debug != 0u)
	{
		const uint8_t mark = (uint8_t)game_timer_d;
		cycles((mark & 0x80u) == 0u ? 26 : 28);
		if ((mark & 0x80u) != 0u)
		{
			ladder_index = 2u;
			slot_pair_side = 0u;
			const uint8_t limit = linked_match_limit;
			const bool negative = limit >> 7;
			cycles((limit == 0u) ? 54 : 56);
			if (limit != 0u)
			{
				cycles(negative ? 10 : 12);
				if (!negative)
				{
					linked_match_count = limit - 1u;
					slot_round_8 = 2u;
					cycles(42);
					ladder_walk_and_stage();
					return;
				}
			}
		}
	}
	ladder_walk_and_stage();
}
