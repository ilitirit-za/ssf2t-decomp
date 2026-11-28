/**
 *    Name:        objects/linked/linked_result_8c.cpp
 *    Description: the linked game's object of type 0x8C: the announcer's calls, timed: variant 0 (board 0
 *                 only) the human winner's (and, after the last match, two more); the others the two players'
 *                 characters and a call between them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06AC26), called by the object loop: the non-zero variants by the table 0x06ACB4;
   variant 0 frees itself on board 1, and on board 0 runs by the table 0x06AC40. 'loop_word' the object loop's
   cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its handler
   leaves (the original's D1). */
void linked_result_8c::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		const uint16_t state = object->state;

		set_low_word(dispatch_word, linked_result_8c_step_state_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case FIRST:
			versus_first(dispatch_word, sound_pan, third, kept_pointer);
			return;
		case SECOND:
			versus_call(dispatch_word, sound_pan, third, kept_pointer);
			return;
		case THIRD:
			versus_second(dispatch_word, sound_pan, third, kept_pointer);
			return;
		case FREE:
		case FREE_8:
			free();
			return;
		default:
			invalid_jump(linked_result_8c_step_state_table_ADDRESS + (int16_t)dispatch_word);
		}
	}
	else
	{
		cycles((link_board_id != 0u) ? 22 : 24);
		if (link_board_id != 0u)
		{
			free();
			return;
		}

		const uint16_t state = object->state;

		set_low_word(dispatch_word, linked_result_8c_step_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case FIRST:
			winner_first(dispatch_word, sound_pan, third, kept_pointer);
			return;
		case SECOND:
			winner_second(dispatch_word, sound_pan, third, kept_pointer);
			return;
		case THIRD:
			winner_third(dispatch_word, sound_pan, third, kept_pointer);
			return;
		case FREE:
		case FREE_8:
			free();
			return;
		default:
			invalid_jump(linked_result_8c_step_table_ADDRESS + (int16_t)dispatch_word);
		}
	}
}

/* Counts its timer (timer and timer_b, one 16-bit count) down, and hands back its count before. The
   original has this in each of its waits. */
uint16_t linked_result_8c::count_down(void)
{
	const uint16_t timer = (((uint32_t)object->timer << 8u) | object->timer_b);
	const uint32_t less = timer - 1u;
	object->timer = (uint8_t)(less >> 8u);
	object->timer_b = (uint8_t)less;
	return timer;
}

/* The round's winner (player 1 when round_winner is 1, else player 2) a human: calls 0x1E2, and after the
   last match (linked_last_match) moves on to wait 0x6E frames. Otherwise it frees itself. 'sound_id' the call word posted (the original's D1). 'sound_pan' the sound
   request's pan (the original's D2). 'third' the sound request's third word (the original's D3). 'kept_pointer' the
   pointer kept across the sound request (the original's A4). */
void linked_result_8c::winner_first(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	ram_ptr<struct player> winner = players[PLAYER_1];
	cycles((round_winner == 1u) ? 34 : 32);
	if (round_winner != 1u)
	{
		winner = players[PLAYER_2];
		cycles(8);
	}
	cycles((winner->human_controlled == 0u) ? 22 : 24);
	if (winner->human_controlled == 0u)
	{
		free();
		return;
	}
	set_low_word(sound_id, 0x1E2u);
	cycles(26);
	sound_post(sound_id, sound_pan, third, kept_pointer);
	cycles((linked_last_match == 0u) ? 22 : 24);
	if (linked_last_match == 0u)
	{
		free();
		return;
	}
	object->state += 2u;
	object->timer = 0u;
	object->timer_b = 0x6Eu;
	cycles(48);
}

/* At its wait's end calls 0xB1, and moves on to wait 0x3C frames. 'sound_id' the call word posted (the original's
   D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third word (the
   original's D3). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void linked_result_8c::winner_second(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t timer = count_down();
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->timer = 0u;
	object->timer_b = 0x3Cu;
	set_low_word(sound_id, 0xB1u);
	cycles(50);
	sound_post(sound_id, sound_pan, third, kept_pointer);
}

/* At its wait's end calls 0x1E4, and moves on to its end. 'sound_id' the call word posted (the original's D1).
   'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third word (the original's
   D3). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void linked_result_8c::winner_third(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t timer = count_down();
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	set_low_word(sound_id, 0x1E4u);
	cycles(34);
	sound_post(sound_id, sound_pan, third, kept_pointer);
}

/* Moves on to wait 0x37 frames and calls player 1's character (the region's table, panned fixed). 'sound_id' the
   character's call word posted (the original's D1). */
void linked_result_8c::versus_first(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->timer = 0u;
	object->timer_b = 0x37u;
	const uint16_t character_x2 = (uint16_t)(players[PLAYER_1]->character * 2u);
	uint32_t calls = linked_result_8c_data_ADDRESS;
	cycles((region == 0u) ? 78 : 76);
	if (region != 0u)
	{
		calls = linked_result_8c_data_2_ADDRESS;
		cycles(8);
	}
	set_low_word(sound_id, DATA16(calls + character_x2));
	cycles(24);
	sound_req_pan_fixed(sound_id, sound_pan, third, kept_pointer);
}

/* At its wait's end calls 0x1E3 (centred), and moves on to wait 0x32 frames. 'sound_id' the call word posted (the
   original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third word
   (the original's D3). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void linked_result_8c::versus_call(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t timer = count_down();
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->timer = 0u;
	object->timer_b = 0x32u;
	set_low_word(sound_id, 0x1E3u);
	cycles(50);
	sound_req_centred_1000(sound_id, sound_pan, third, kept_pointer);
}

/* At its wait's end calls player 2's character (the region's table, centred), and moves on to its end. 'sound_id'
   the character's call word posted (the original's D1). */
void linked_result_8c::versus_second(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t timer = count_down();
	cycles((timer != 1u) ? 26 : 28);
	if (timer == 1u)
	{
		object->state += 2u;
		const uint16_t character_x2 = (uint16_t)(players[PLAYER_2]->character * 2u);
		uint32_t calls = linked_result_8c_data_ADDRESS;
		cycles((region == 0u) ? 62 : 60);
		if (region != 0u)
		{
			calls = linked_result_8c_data_2_ADDRESS;
			cycles(8);
		}
		set_low_word(sound_id, DATA16(calls + character_x2));
		cycles(24);
		sound_req_centred(sound_id, sound_pan, third, kept_pointer);
		return;
	}
	cycles(16);
}

/* Posts the call 'sound_id' (sound_req_save first), panned 0x71010 at 0xC0. 'sound_id' the call to post (the
   original's D1). 'pan_left' the pan the post leaves, 0x71010 (the original's D2). 'third' the sound request's third
   word, 0xC0 in its low word (the original's D3). 'kept_pointer' what sound_req_post hands back (the original's
   A4). */
void linked_result_8c::sound_post(uint32_t sound_id, uint32_t &pan_left, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(18);
	sound_req_save(sound_id, pan_left, third, 0u, kept_pointer);
	const uint32_t sound_pan = 0x71010u;
	set_low_word(third, 0xC0u);
	cycles(30);
	kept_pointer = sound_req_post(sound_id, sound_pan, third, kept_pointer);
	pan_left = sound_pan;
}

/* Frees it: both tables' end (0x06AD7A). */
void linked_result_8c::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
