/**
 *    Name:        objects/stage/honda_stage_0a.cpp
 *    Description: the object of type 0x0A (class 0x08): a piece of E. Honda's stage, which waits for the win
 *                 pose, starts two objects of the 0x0A list and animates its tiles
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02C240), called by the class-0x08 object loop: the wait for the win pose, the
   animation, and free. 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the
   state table's entry, then the word its handler leaves (the original's D1). 'kept_pointer' the pointer kept across
   the sound request (the original's A4). */
void honda_stage_0a::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | honda_stage_0a_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		init(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case ANIMATE:
		/* (the original's own copy of tile_anim_tick_keep_count) */
		tile_anim_tick_keep_count(object, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(honda_stage_0a_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Waits for the win pose; then moves on to ANIMATE, starts two objects of the 0x0A list (active, type 0,
   variants 0xE and 0xF: the second only if the first had a free slot) and picks its tile animation
   (honda_stage_0a_init_data_2). A4 the last object, as the original leaves A4. 'list_object' the last class-0x0A
   object allocated (the original's A4). */
void honda_stage_0a::init(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &list_object)
{
	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun == 0u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	cycles(34);
	uint32_t found = 0;
	bool none_free = false;
	found = objA_alloc(list_object, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		mem_write8(list_object, 1u);
		mem_write8(list_object + 0x20u, 0u);
		mem_write8(list_object + 0x21u, 0xEu);
		cycles(66);
		found = objA_alloc(list_object, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			mem_write8(list_object, 1u);
			mem_write8(list_object + 0x20u, 0u);
			mem_write8(list_object + 0x21u, 0xFu);
			cycles(48);
		}
	}
	cycles(18);
	/* (the animation by the low byte of the D0 objA_alloc leaves, as the original's: not by variant) */
	tile_anim_pick((uint8_t)found, honda_stage_0a_init_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}
