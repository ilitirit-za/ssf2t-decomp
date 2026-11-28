/**
 *    Name:        objects/stage/stage_prop_56.cpp
 *    Description: the stage object of type 0x56: tile animations by variant (one of eight at random that
 *                 flickers at random, ones that wait for the win pose, ones picked from a table)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05721A), called by the stage objects' loop: start (by variant), animate, free. 'loop_word'
   the object loop's cleared word, unused (the original's D0). 'kept_word' the loop's word scratch: the state
   handler's word, handed back (the original's D1). 'tile_columns' the loop's tile columns, handed on to the tile
   animation (the original's D3). 'tile_rows' the loop's tile rows, handed on to the tile animation (the original's
   D4). */
void stage_prop_56::step(uint32_t loop_word, uint32_t &kept_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;
	uint32_t dispatch_word = kept_word;
	set_low_word(dispatch_word, stage_prop_56_step_table[state / 2u]);

	cycles(40);
	switch (state)
	{
	case START:
		start(dispatch_word, blit_count, tile_columns, tile_rows);
		break;
	case ANIMATE:
		animate(dispatch_word, blit_count, tile_columns, tile_rows);
		break;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(stage_prop_56_step_table_ADDRESS + (int16_t)dispatch_word);
	}
	kept_word = dispatch_word;
}

/* Starts by its variant (the table at 0x05723C): variant 0 a random animation, 1 and 2 wait for the win pose,
   7 the shared obj_tile_anim_pick_1 (in list 1), the others the tile animation picked from
   stage_props_tiles_start_data_2. 'kept_word' the word the variant's start leaves, handed back (the original's
   D1). 'tile_columns' low word: the tile columns the start leaves (the original's D3). 'tile_rows' low word: the
   tile rows the start leaves (the original's D4). */
void stage_prop_56::start(uint32_t &kept_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);
	uint32_t dispatch_word = kept_word;
	set_low_word(dispatch_word, stage_prop_56_step_state_0_table[variant_x2 / 2u]);
	uint32_t columns = 0, rows = 0;

	cycles(44);
	switch (variant_x2)
	{
	case 6:
	case 8:
	case 10:
	case 12:
	case 16:
	case 18:
		stage_props(object).tiles_start(stage_props_tiles_start_data_2_ADDRESS, dispatch_word, blit_count, columns, rows);
		break;
	case 0:
		random_start(dispatch_word, blit_count, columns, rows);
		break;
	case 2:
	case 4:
		await_win(dispatch_word, blit_count, columns, rows);
		break;
	case 14:
		obj_tile_anim_pick_1(object, dispatch_word, blit_count, columns, rows);
		break;
	default:
		invalid_jump(stage_prop_56_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
	kept_word = dispatch_word;
	set_low_word(tile_columns, columns);
	set_low_word(tile_rows, rows);
}

/* Draws in list 1 and shows the first frame of a random one of eight tile animations (0x8 bytes apart from
   0x572E0). 'rng_taps' the random taps, then the tile offset the first frame leaves (the original's D1).
   'tile_columns' the tile columns the tile animation leaves (the original's D3). 'tile_rows' the tile rows the tile
   animation leaves (the original's D4). */
void stage_prop_56::random_start(uint32_t &rng_taps, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_columns = 0; tile_rows = 0;
	bool zero = false;

	object->state += 2u;
	object->list_index = 1u;
	cycles(74);
	const uint32_t random = rng(rng_taps, zero);
	cycles(30);
	tile_anim_first_frame(0x572E0u + (random & 0x38u), rng_taps, blit_count, tile_columns, tile_rows);
}

/* Starts the tile animation its variant picks (stage_props_tiles_start_data_2) every frame until the win
   pose has begun, then moves on with it. 'tile_columns' the tile columns the tile animation leaves (the original's
   D3). 'tile_rows' the tile rows the tile animation leaves (the original's D4). */
void stage_prop_56::await_win(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_columns = 0; tile_rows = 0;

	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun != 0u)
	{
		object->state += 2u;
		cycles(16);
	}
	cycles(30);
	tile_anim_pick(object->variant, stage_props_tiles_start_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Animates its tiles; a frame whose low byte is set lasts a random 0 to 3 frames longer, the byte cleared.
   'tile_columns' the tile columns the tile animation leaves (the original's D3). 'tile_rows' the tile rows the tile
   animation leaves (the original's D4). */
void stage_prop_56::animate(uint32_t &rng_taps, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		bool zero = false;
		cycles(18);
		const uint32_t random = rng(rng_taps, zero);
		object->anim_frames_left += random & 3u;
		object->anim_frame &= 0xFF00u;
		cycles(40);
	}
	cycles(10);
	tile_anim_tick(object, rng_taps, count, tile_columns, tile_rows);
}
