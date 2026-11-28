/**
 *    Name:        objects/stage/guile_stage_00.cpp
 *    Description: the object of type 0x00 (class 0x08): a piece of Guile's stage, which animates its tiles
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x028502), called by the class-0x08 object loop: the start of its tile animation by
   variant (guile_stage_00_init_data_2), the animation, and free. 'loop_word' the object loop's cleared word, unused
   (the original's D0). 'dispatch_word' the state table's entry, then the word its handler leaves (the original's
   D1). */
void guile_stage_00::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | guile_stage_00_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		scenery_shared(object).start_tile_anim(guile_stage_00_init_data_2_ADDRESS, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case ANIMATE:
		tile_anim_tick_keep_count(object, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(guile_stage_00_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}
