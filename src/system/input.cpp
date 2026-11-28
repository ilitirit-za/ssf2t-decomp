/**
 *    Name:        system/input.cpp
 *    Description: the players' inputs of the frame: from the panel, or recorded and played back for the
 *                 demonstrations; mirrored by the side a player faces; the attack buttons' test
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A recorded input is a list of runs, each two words: the input word and the frames it lasts. The input
 *    word: bit 0 right, bit 1 left, bit 2 down, bit 3 up, 0x0070 the punches and 0x0700 the kicks.
 */
#include "game.h"

#include "game/input_hook.h"

/* The six attack buttons of an input word. */
static constexpr uint16_t INPUT_BUTTONS = 0x770u;

/* Advances both players' input pairs a frame (the current becomes the previous): in the demonstration
   mode played back from the recording (or, with debug switch A's bit 6, recorded from the panel), else
   from the panel; in the debug mode with switch B's bit 1 (and not switch A's bit 0) the previous inputs
   keep only their directions, so that a held button counts as pressed again. */
void input_distribute(void)
{
	players[0]->prev_input = players[0]->curr_input;
	players[1]->prev_input = players[1]->curr_input;
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 62 : 60);
	if (demo != 0u)
	{
		const uint8_t switches_a = debug_switches_a;
		cycles((switches_a & 0x40u) != 0u ? 26 : 24);
		if ((switches_a & 0x40u) != 0u)
		{
			cycles(18);
			input_record_step(players[0], p1_input, demo_input_p1, demo_record_end_p1);
			cycles(10);
			input_record_step(players[1], p2_input, demo_input_p2, demo_record_end_p2);
			return;
		}
		cycles(18);
		input_playback_step(players[0], demo_run_p1, demo_input_p1);
		cycles(10);
		input_playback_step(players[1], demo_run_p2, demo_input_p2);
		return;
	}
	uint16_t input_1 = p1_input, input_2 = p2_input;
	/* (a port's say in the step's inputs, game/input_hook.h) */
	if (game_input_hook)
	{
		game_input_hook(0, &input_1);
		game_input_hook(1, &input_2);
	}
	players[0]->curr_input = input_1;
	players[1]->curr_input = input_2;
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 62 : 60);
	if (debug != 0u)
	{
		const uint8_t switches_a = debug_switches_a;
		cycles((switches_a & 1u) != 0u ? 26 : 24);
		if ((switches_a & 1u) == 0u)
		{
			const uint8_t switches_b = debug_switches_b;
			cycles((switches_b & 2u) == 0u ? 26 : 24);
			if ((switches_b & 2u) != 0u)
			{
				players[0]->prev_input &= 0xFu;
				players[1]->prev_input &= 0xFu;
				cycles(40);
			}
		}
	}
	cycles(16);
}

/* Plays a player's recorded input back: counts its run ('run', demo_run_p1/_p2) down, and at the run's
   end gives the player the next run's input and length from the recording ('cursor', demo_input_p1/_p2),
   stepping over a run of length 0. The original has it twice: as this function for player 1, and inline
   in input_distribute for player 2. */
void input_playback_step(ram_ptr<struct player> player, uint16_t &run, uint32_t &cursor)
{
	const uint16_t frames_left = run;
	run = frames_left - 1u;
	cycles((frames_left != 1u) ? 26 : 24);
	if (frames_left != 1u)
	{
		cycles(16);
		return;
	}
	uint32_t at = cursor;
	const uint16_t length = mem_read16(at + 2u);
	cycles((length != 0u) ? 38 : 36);
	if (length == 0u)
	{
		at += 4u;
		cycles(8);
	}
	player->curr_input = mem_read16(at);
	run = mem_read16(at + 2u);
	cursor = at + 4u;
	cycles(64);
	cycles(16);
}

/* Records a player's input from the panel ('input', p1_input/p2_input), which it also gets: while the
   recording ('cursor', demo_input_p1/_p2) is short of its end ('end'), the run grows while the input is
   the same, and a new run starts when it changes or when its length would wrap past 0xFFFF. The original
   has it twice: as this function for player 1, and inline in input_distribute for player 2. */
void input_record_step(ram_ptr<struct player> player, uint16_t &input, uint32_t &cursor, uint32_t &end)
{
	const uint16_t now = input;
	player->curr_input = now;
	uint32_t at = cursor;
	const uint32_t limit = end;
	cycles((limit <= at) ? 76 : 74);
	if (limit <= at)
	{
		cycles(16);
		return;
	}
	const uint16_t recorded = mem_read16(at);
	cycles((now != recorded) ? 22 : 20);
	if (now != recorded)
	{
		at += 4u;
		cursor = at;
		mem_write16(at, now);
		mem_write16(at + 2u, 1u);
		cycles(52);
	}
	else
	{
		const uint16_t length = mem_read16(at + 2u) + 1u;
		mem_write16(at + 2u, length);
		cycles((length != 0u) ? 30 : 28);
		if (length == 0u)
		{
			mem_write16(at + 2u, mem_read16(at + 2u) - 1u);
			cycles(16);
			at += 4u;
			cursor = at;
			mem_write16(at, now);
			mem_write16(at + 2u, 1u);
			cycles(52);
			cycles(16);
			return;
		}
	}
	cycles(16);
}

/* Gives each player the input pair (current, previous) as seen facing right (curr_input_facing,
   prev_input_facing): mirrored (input_words_mirror) when the player is to the right of the other. D0
   player 2's pair (current in the high word); D1's low word player 2's x, or what the mirror leaves in
   it. 'p2_pair' player 2's input pair (current in the high word) (the original's D0). 'player2_x' player 2's x, or
   what the mirror leaves in it (the original's D1). */
void input_facing_mirror(uint32_t &p2_pair, uint32_t &player2_x)
{
	uint32_t ignored = 0;

	uint32_t pair = (((uint32_t)players[0]->curr_input << 16u) | players[0]->prev_input);
	const uint16_t p1_x = (uint16_t)players[0]->pos_x;
	const uint16_t p2_x = players[1]->pos_x;
	cycles((p2_x <= p1_x) ? 50 : 48);
	if (p1_x < p2_x)
	{
		cycles(18);
		ignored = input_words_mirror(pair);
	}
	players[0]->curr_input_facing = (uint16_t)(pair >> 16u);
	players[0]->prev_input_facing = (uint16_t)pair;
	pair = (((uint32_t)players[1]->curr_input << 16u) | players[1]->prev_input);
	player2_x = (uint16_t)players[1]->pos_x;
	const uint16_t other_x = players[0]->pos_x;
	cycles((other_x <= player2_x) ? 66 : 64);
	if (player2_x < other_x)
	{
		cycles(18);
		player2_x = input_words_mirror(pair);
	}
	players[1]->curr_input_facing = (uint16_t)(pair >> 16u);
	players[1]->prev_input_facing = (uint16_t)pair;
	cycles(32);
	p2_pair = pair;
}

/* Mirrors both input words of D0 (input_word_mirror twice, which leaves the halves where they were).
   D1's low word the second word as it was. 'word_before' the second input word as it was, in its low word (the
   original's D1). */
uint32_t input_words_mirror(uint32_t &input_pair)
{
	uint32_t word_before = 0;
	word_before = 0; uint32_t ignored = 0;

	cycles(18);
	input_word_mirror(input_pair, ignored);
	input_word_mirror(input_pair, word_before);
	return word_before;
}

/* Mirrors the input word in D0's low word: right and left (bits 0 and 1) swapped, and the bits 0xF880
   cleared; then swaps D0's halves. D1's low word the word as it was. 'input_pair' the input word, mirrored and its
   halves swapped (the original's D0). 'word_before' the input word as it was, in its low word (the original's D1). */
void input_word_mirror(uint32_t &input_pair, uint32_t &word_before)
{
	uint32_t pair = input_pair;
	const uint16_t word = (uint16_t)pair;

	pair = pair & ~0xF883u;
	cycles((word & 1u) == 0u ? 32 : 30);
	if ((word & 1u) != 0u)
	{
		pair = pair | 2u;
		cycles(8);
	}
	cycles((word & 2u) == 0u ? 20 : 18);
	if ((word & 2u) != 0u)
	{
		pair = pair | 1u;
		cycles(8);
	}
	pair = (pair << 16) | (pair >> 16);
	cycles(20);
	input_pair = pair;
	set_low_word(word_before, word);
}

/* Sets turbo_mode when either player has just pressed an attack button. Nothing calls it (an earlier
   form of input_any_button_held). */
void input_button_edge_detect_dead(void)
{
	const uint16_t pressed = ((~players[0]->prev_input & players[0]->curr_input) | (~players[1]->prev_input & players[1]->curr_input)) & INPUT_BUTTONS;
	cycles((pressed == 0u) ? 78 : 76);
	if (pressed == 0u)
	{
		cycles(16);
		return;
	}
	turbo_mode = 1u;
	cycles(32);
}

/* Sets turbo_mode when an attack button is held on the panel (either side), else leaves it. Returns D1
   with player 2's panel input in its low word. 'player2_input' player 2's panel input, in its low word (the
   original's D1). */
uint32_t input_any_button_held(uint32_t player2_input)
{
	const uint16_t p1 = p1_input;
	player2_input = (player2_input & ~0xFFFFu) | p2_input;
	cycles(34);
	const uint16_t held = (p1 | player2_input) & INPUT_BUTTONS;
	cycles((held == 0u) ? 22 : 20);
	if (held != 0u)
	{
		turbo_mode = 1u;
		cycles(16);
	}
	cycles(16);
	return player2_input;
}

/* Out of the demonstration mode: clears turbo_mode, then sets it when a player in play holds an attack
   button. D0 the buttons held, D1 player 2's input (0 when not in play); both as they came in the
   demonstration mode. 'buttons_held' the attack buttons held (the original's D0). 'player2_input' player 2's input
   (0 when not in play) (the original's D1). */
void input_any_button_held_paid(uint32_t &buttons_held, uint32_t &player2_input)
{
	uint32_t p2 = player2_input;

	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 22 : 20);
	if (demo == 0u)
	{
		turbo_mode = 0u;
		uint32_t inputs = 0u;
		const uint8_t in_play = players_in_play;
		cycles((in_play & 1u) == 0u ? 46 : 44);
		if ((in_play & 1u) != 0u)
		{
			inputs = players[0]->curr_input;
			cycles(12);
		}
		p2 = 0u;
		const uint8_t in_play_2 = players_in_play;
		cycles((in_play_2 & 2u) == 0u ? 30 : 28);
		if ((in_play_2 & 2u) != 0u)
		{
			p2 = players[1]->curr_input;
			cycles(12);
		}
		inputs = inputs | p2;
		const uint16_t held = inputs & INPUT_BUTTONS;
		buttons_held = held;
		cycles((held == 0u) ? 22 : 20);
		if (held != 0u)
		{
			turbo_mode = 1u;
			cycles(16);
		}
	}
	cycles(16);
	player2_input = p2;
}
