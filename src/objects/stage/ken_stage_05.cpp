/**
 *    Name:        objects/stage/ken_stage_05.cpp
 *    Description: the stage object of type 0x05: a tile animation of Ken's stage, chosen by its variant, which
 *                 takes another when the win pose begins
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02A06A), called by the stage objects' loop: start (the tile animation its variant picks
   from ken_stage_05_init_data_2), animate (the shared obj_wait_go_a), free. 'loop_word' the object loop's cleared
   word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its handler leaves (the
   original's D1). 'tile_columns' the tile animation's columns (the original's D3). 'tile_rows' the tile animation's
   rows (the original's D4). */
void ken_stage_05::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;
	uint32_t work = (dispatch_word & ~0xFFFFu) | ken_stage_05_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case START:
		stage_props(object).tiles_start(ken_stage_05_init_data_2_ADDRESS, work, blit_count, tile_columns, tile_rows);
		break;
	case ANIMATE:
		obj_wait_go_a(work, blit_count, tile_columns, tile_rows);
		break;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(ken_stage_05_step_table_ADDRESS + (int16_t)work);
	}
	dispatch_word = work;
}
