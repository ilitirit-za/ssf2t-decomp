/**
 *    Name:        objects/stage/stage_prop_67.cpp
 *    Description: the stage object of type 0x67: a tile animation that plays once, after a delay its variant sets
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05C3C4), called by the stage objects' loop: wait, play, free. 'unused' not read, the loop's
   zero word (the original's D0). 'tile_offset' the tile offset the tile animation leaves (the original's D1).
   'tile_columns' the column count the tile animation leaves (the original's D3). 'tile_rows' the row count the tile
   animation leaves (the original's D4). */
void stage_prop_67::step(uint32_t unused, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;
	uint32_t jump_word = tile_offset;
	set_low_word(jump_word, stage_prop_67_step_table[state / 2u]);

	cycles(40);
	switch (state)
	{
	case WAIT:
		wait(jump_word, blit_count, tile_columns, tile_rows);
		break;
	case PLAY:
		play(jump_word, blit_count, tile_columns, tile_rows);
		break;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(stage_prop_67_step_table_ADDRESS + (int16_t)jump_word);
	}
	tile_offset = jump_word;
}

/* Waits by its substate: sets its delay, then counts it down. 'tile_offset' the tile offset the tile animation
   leaves (the original's D1). 'tile_columns' the column count the tile animation leaves (the original's D3).
   'tile_rows' the row count the tile animation leaves (the original's D4). */
void stage_prop_67::wait(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t substate = object->substate;
	uint32_t jump_word = tile_offset;
	set_low_word(jump_word, stage_prop_67_step_state_0_table[substate / 2u]);

	cycles(40);
	switch (substate)
	{
	case SET_DELAY:
		set_delay();
		break;
	case DELAY:
		delay(jump_word, blit_count, tile_columns, tile_rows);
		break;
	default:
		invalid_jump(stage_prop_67_step_state_0_table_ADDRESS + (int16_t)jump_word);
	}
	tile_offset = jump_word;
}

/* Takes its variant's delay (stage_prop_67_set_delay_data) as its timer word (timer, timer_b). */
void stage_prop_67::set_delay(void)
{
	object->substate += 2u;
	const uint32_t delay = stage_prop_67_set_delay_data[(uint8_t)(object->variant * 2u) / 2u];
	object->timer = (uint8_t)(delay >> 8u);
	object->timer_b = (uint8_t)delay;
	cycles(70);
}

/* Counts its delay down; then plays the tile animation its variant picks (stage_prop_67_delay_data_2).
   'tile_columns' the column count the tile animation leaves (the original's D3). 'tile_rows' the row count the tile
   animation leaves (the original's D4). */
void stage_prop_67::delay(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t timer = ((uint32_t)object->timer << 8u) | object->timer_b;
	const uint32_t timer_left = timer - 1u;
	object->timer = (uint8_t)(timer_left >> 8u);
	object->timer_b = (uint8_t)timer_left;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}

	tile_columns = 0; tile_rows = 0;
	object->state += 2u;
	object->substate = 0u;
	cycles(62);
	tile_anim_pick(object->variant, stage_prop_67_delay_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Animates its tiles; at the animation's end (a negative frame), it is freed (state FREE). 'tile_offset' the tile
   offset the tile animation leaves (the original's D1). 'tile_columns' the column count the tile animation leaves
   (the original's D3). 'tile_rows' the row count the tile animation leaves (the original's D4). */
void stage_prop_67::play(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles(18);
	tile_anim_tick(object, tile_offset, count, tile_columns, tile_rows);
	const uint8_t frame_high = (uint8_t)(object->anim_frame >> 8u);
	cycles((int8_t)frame_high >= 0 ? 22 : 20);
	if ((int8_t)frame_high < 0)
	{
		object->state += 2u;
		cycles(16);
	}
	cycles(16);
}
