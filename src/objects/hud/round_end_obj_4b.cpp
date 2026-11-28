/**
 *    Name:        objects/hud/round_end_obj_4b.cpp
 *    Description: the object of type 0x4B: a round-end tile animation (variant 0 first fills a block of tiles'
 *                 attributes from its table)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05404A): init, its tile animation (object_methods::round_end_obj_4b_tile_anim_tick_keep_count)
   and its end (the code types 0x4A and 0x4B share). 'loop_word' the object loop's zeroed word, unused (the
   original's D0). 'tile_offset' the caller's word, handed back with the tile blit's map offset the handler leaves
   (the original's D1). 'tile_columns' the frame's columns of tiles the handler leaves (the original's D3).
   'tile_rows' the frame's rows of tiles the handler leaves (the original's D4). */
void round_end_obj_4b::step(uint32_t loop_word, uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;
	uint32_t jump_word = tile_offset;
	set_low_word(jump_word, round_end_obj_4b_step_table[state / 2u]);

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj_types_4a_4b_free();
		break;
	case INIT:
		init(jump_word, count, tile_columns, tile_rows);
		break;
	case ANIMATE:
		round_end_obj_4b_tile_anim_tick_keep_count(jump_word, count, tile_columns, tile_rows);
		break;
	default:
		invalid_jump(round_end_obj_4b_step_table_ADDRESS + (int16_t)jump_word);
	}
	tile_offset = jump_word;
}

/* Moves on to ANIMATE; variant 0 first writes 0x18 rows of four tiles' attributes (each row's from its
   table) from the tile address tile_slice_main gives for (8, 0x48); then shows its tile animation's first frame.
   'blit_count' the tile blit's count the first frame leaves (the original's D2). 'tile_columns' the frame's columns
   of tiles the first frame leaves (the original's D3). 'tile_rows' the frame's rows of tiles the first frame leaves
   (the original's D4). */
void round_end_obj_4b::init(uint32_t &p_count, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	uint32_t count = p_count;
	uint32_t blit_word = 0, columns = 0, rows = 0;

	object->state += 2u;
	object->list_index = 1u;
	cycles((object->variant != 0u) ? 54 : 52);
	if (object->variant != 0u)
		blit_word = blit_count;
	else
	{
		uint32_t ignored = 0;

		set_low_word(count, 0x48u);
		cycles(34);
		uint32_t row = tile_slice_main(8u, count, ignored);
		set_low_word(count, 0x17u);
		cycles(8);
		uint16_t rows_left = 0;
		do
		{
			uint32_t tile = row;
			blit_word = round_end_obj_4b_init_data[(uint8_t)(0x17u - count)];
			uint16_t tiles_left = 3u;
			cycles(42);
			do
			{
				io_write16(tile + 2u, blit_word);
				tiles_left--;
				tile += 4u;
				cycles((tiles_left != 0xFFFFu) ? 30 : 34);
			} while (tiles_left != 0xFFFFu);
			rows_left = (uint16_t)(count - 1u);
			set_low_word(count, rows_left);
			row += 0x40u;
			cycles((rows_left != 0xFFFFu) ? 22 : 26);
		} while (rows_left != 0xFFFFu);
	}
	cycles(18);
	tile_anim_first_frame(round_end_obj_4b_init_anim_ptr_ADDRESS, count, blit_word, columns, rows);
	p_count = count;
	set_low_word(blit_count, blit_word);
	set_low_word(tile_columns, columns);
	set_low_word(tile_rows, rows);
}
