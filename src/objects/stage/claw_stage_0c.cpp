/**
 *    Name:        objects/stage/claw_stage_0c.cpp
 *    Description: the object of type 0x0C (class 0x08): a piece of the Claw's stage, which animates its tiles
 *                 and, at the win pose, plays its win animation with the sound 0x1A2
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02C63E), called by the class-0x08 object loop: the start of its tile animation by
   variant (claw_stage_0c_init_data_2), run, and free. 'loop_word' the object loop's cleared word, unused (the
   original's D0). 'dispatch_word' the state table's entry, then the word its handler leaves (the original's D1).
   'kept_pointer' the pointer the steps keep as scratch, handed back (the original's A4). */
void claw_stage_0c::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | claw_stage_0c_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		scenery_shared(object).start_tile_anim(claw_stage_0c_init_data_2_ADDRESS, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case RUN:
		run(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(claw_stage_0c_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Animates its tiles; when the win pose begins (once: substate 2), picks its win animation by variant
   (claw_stage_0c_run_data_2) and requests the sound 0x1A2. 'blit_count' the blit count the tile animation leaves,
   the sound request's pan on the way (the original's D2). 'kept_pointer' the pointer kept across the sound request
   (the original's A4). */
void claw_stage_0c::run(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		cycles((win_pose_begun == 0u) ? 22 : 20);
		if (win_pose_begun != 0u)
		{
			object->substate += 2u;
			cycles(54);
			tile_anim_pick(object->variant, claw_stage_0c_run_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
			cycles(18);
			scenery_shared(object).win_pose_sound(0x1A2u, true, tile_offset, blit_count, tile_columns, kept_pointer);
			return;
		}
	}
	cycles(10);
	tile_anim_tick(object, tile_offset, blit_count, tile_columns, tile_rows);
}
