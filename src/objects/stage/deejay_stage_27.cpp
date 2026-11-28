/**
 *    Name:        objects/stage/deejay_stage_27.cpp
 *    Description: the object of type 0x27 (class 0x08): a piece of Dee Jay's stage, which animates its tiles
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x059EEE), called by the class-0x08 object loop: the start, the animation, and free.
   'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry,
   then the word its handler leaves (the original's D1). */
void deejay_stage_27::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, deejay_stage_27_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case ANIMATE:
		animate(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(deejay_stage_27_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Starts its tile animation by variant (deejay_stage_27_data), through the table by variant: variants 0 and
   1 as blanka_stage_08's start (the original's copy of it), variants 2 to 4 with list index 1 as well (the
   original's copy of obj_tile_anim_pick_1, with this table). 'tile_offset' the variant table's entry, then the tile
   offset the start leaves (the original's D1). */
void deejay_stage_27::init(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(tile_offset, deejay_stage_27_step_state_0_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
	case 2:
		scenery_shared(object).start_tile_anim(deejay_stage_27_data_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
		return;
	case 4:
	case 6:
	case 8:
		deejay_stage_27_obj_tile_anim_pick_1(tile_offset, blit_count, tile_columns, tile_rows);
		return;
	default:
		invalid_jump(deejay_stage_27_step_state_0_table_ADDRESS + (int16_t)tile_offset);
	}
}

/* Animates its tiles (through a table by variant whose five entries all lead to the same code; the
   original's own copy of tile_anim_tick_keep_count). 'tile_offset' the variant table's entry, then the tile offset the
   tile animation leaves (the original's D1). 'tile_columns' the tile columns the tile animation leaves (the
   original's D3). 'tile_rows' the tile rows the tile animation leaves (the original's D4). */
void deejay_stage_27::animate(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(tile_offset, deejay_stage_27_step_state_2_table[variant_x2 / 2u]);
	cycles(44);
	if (variant_x2 > 8u)
		invalid_jump(deejay_stage_27_step_state_2_table_ADDRESS + (int16_t)tile_offset);
	tile_anim_tick_keep_count(object, tile_offset, count, tile_columns, tile_rows);
}
