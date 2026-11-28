/**
 *    Name:        objects/stage/blanka_stage_08.cpp
 *    Description: the object of type 0x08 (class 0x08): a piece of Blanka's stage, which animates its tiles
 *                 and plays its win animation at the win pose; variant 5 animates at random times instead
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02B766), called by the class-0x08 object loop. Variant 5: a start, then its random
   animation; the others: the start of their tile animation (blanka_stage_08_init_data_2), then
   obj_wait_go_b (the win pose's animation and sound), then free. 'loop_word' the object loop's cleared word, unused
   (the original's D0). 'dispatch_word' the state table's entry, then the word its handler leaves (the original's
   D1). 'kept_pointer' the pointer the steps keep as scratch, handed back (the original's A4). */
void blanka_stage_08::step(uint16_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	cycles((object->variant == 5u) ? 26 : 28);
	if (object->variant == 5u)
	{
		set_low_word(dispatch_word, blanka_stage_08_state_dispatch_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case INIT:
			object->state += 2u;
			cycles(32);
			return;
		case RUN:
			animate_at_random(dispatch_word, blit_count, tile_columns, tile_rows);
			return;
		default:
			/* (the table leads states 4 and 6 to obj_types_07_08_free; nothing moves variant 5 past RUN) */
			invalid_jump(blanka_stage_08_state_dispatch_table_ADDRESS + (int16_t)dispatch_word);
		}
	}

	set_low_word(dispatch_word, blanka_stage_08_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		scenery_shared(object).start_tile_anim(blanka_stage_08_init_data_2_ADDRESS, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case RUN:
		obj_wait_go_b(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(blanka_stage_08_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 5's RUN by its substate: sets a random wait, waits, then animates. 'dispatch_word' the substate table's
   entry, then the word its handler leaves (the original's D1). */
void blanka_stage_08::animate_at_random(uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, blanka_stage_08_animate_at_random_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_WAIT:
		dispatch_word = set_wait(dispatch_word);
		return;
	case WAIT:
		wait(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case ANIMATE:
		animate(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	default:
		invalid_jump(blanka_stage_08_animate_at_random_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to WAIT with a random wait (blanka_stage_08_set_wait_data) in its word timer. 'rng_taps' the random
   number generator's taps, handed back (the original's D1). */
uint32_t blanka_stage_08::set_wait(uint32_t rng_taps)
{
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(rng_taps, zero);
	scenery_shared(object).timer_word_set(blanka_stage_08_set_wait_data[(random & 0x1Eu) / 2u]);
	cycles(46);
	return rng_taps;
}

/* Counts its wait down; at its end, moves on to ANIMATE with one of its tile animations at random
   (blanka_stage_08_anim_pick_data's sixteen, from blanka_stage_08_anim_pick_data_2). 'tile_offset' the generator's
   taps, then the tile offset the tile pick leaves (the original's D1). */
void blanka_stage_08::wait(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t timer = scenery_shared(object).timer_word_count_down();

	cycles((timer != 1u) ? 26 : 28);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	cycles(34);
	bool zero = false;
	const uint32_t random = rng(tile_offset, zero);
	cycles(40);
	tile_anim_pick(blanka_stage_08_anim_pick_data[random & 0xFu], blanka_stage_08_anim_pick_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Animates its tiles; at the animation's end, back to SET_WAIT. 'tile_offset' the tile offset the tile animation
   leaves (the original's D1). 'tile_columns' the tile columns the tile animation leaves (the original's D3).
   'tile_rows' the tile rows the tile animation leaves (the original's D4). */
void blanka_stage_08::animate(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles(18);
	tile_anim_tick(object, tile_offset, count, tile_columns, tile_rows);
	cycles((int16_t)object->anim_frame >= 0 ? 22 : 20);
	if ((int16_t)object->anim_frame < 0)
	{
		object->substate = SET_WAIT;
		cycles(16);
	}
	cycles(16);
}
