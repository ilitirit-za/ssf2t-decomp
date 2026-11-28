/**
 *    Name:        objects/ending/ending_prop_63.cpp
 *    Description: the object of type 0x63 (class 0x08): an ending prop, a tile animation picked by its variant
 *                 and the ending's side
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x05DDA2: picks its tile
   animation, plays it, and frees its slot. 'loop_word' the object loop's word (0), unused (the original's D0).
   'tile_offset' the state table's word, then the tile offset its handler leaves (the original's D1). 'tile_columns'
   the tile animation's columns (the original's D3). 'tile_rows' the tile animation's rows (the original's D4). */
void ending_prop_63::step(uint32_t loop_word, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;
	uint32_t state_word = tile_offset;

	state_word = (state_word & ~0xFFFFu) | ending_prop_63_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		init(state_word, blit_count, tile_columns, tile_rows);
		break;
	case ANIMATE:
		ending_prop_63_tile_anim_tick_keep_count(state_word, blit_count, tile_columns, tile_rows);
		break;
	case FREE:
	case FREE_6:
		obj_free();
		break;
	default:
		invalid_jump(ending_prop_63_step_table_ADDRESS + (int16_t)state_word);
	}
	tile_offset = state_word;
}

/* Moves on and picks its tile animation by its variant, from the first side's table (0x05DDCC) or, for the
   ending's other side, the second's. 'tile_columns' the tile animation's columns the pick leaves (the original's
   D3). 'tile_rows' the tile animation's rows the pick leaves (the original's D4). */
void ending_prop_63::init(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->state += 2u;

	uint32_t anims = ending_prop_63_init_data_2_ADDRESS;
	cycles((ending_side == 0u) ? 58 : 56);
	if (ending_side != 0u)
	{
		anims = ending_prop_63_init_data_3_ADDRESS;
		cycles(8);
	}
	tile_columns = 0; tile_rows = 0;
	cycles(10);
	tile_anim_pick(object->variant, anims, tile_offset, blit_count, tile_columns, tile_rows);
}
