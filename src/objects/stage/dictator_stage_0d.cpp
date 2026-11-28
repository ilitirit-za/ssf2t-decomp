/**
 *    Name:        objects/stage/dictator_stage_0d.cpp
 *    Description: the object of type 0x0D (class 0x08): a piece of the Dictator's stage, which animates its
 *                 tiles; variant 3 changes its animation when the stage's flag for it is set, the others at
 *                 the win pose, with the sound 0x1A2
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02CC4C), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void dictator_stage_0d::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | dictator_stage_0d_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		init(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case RUN:
		run(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(dictator_stage_0d_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN and picks its tile animation by variant (dictator_stage_0d_init_data_2); variant 3 with a
   step_index clears the stage's two flags first. */
void dictator_stage_0d::init(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->state += 2u;
	const uint8_t variant = object->variant;
	cycles((variant != 3u) ? 46 : 44);
	if (variant == 3u)
	{
		cycles((object->step_index == 0u) ? 22 : 20);
		if (object->step_index != 0u)
		{
			dictator_stage_0d_flags(0) = 0u;
			dictator_stage_0d_flags(1) = 0u;
			cycles(16);
		}
	}
	cycles(18);
	tile_anim_pick(variant, dictator_stage_0d_init_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Animates its tiles. Variant 3: once the stage's flag numbered by its step_index is set, moves on (substate
   2) to the animation of that number (dictator_stage_0d_run_data_3). The others: once the win pose begins,
   move on (substate 2), request the sound 0x1A2 and pick their win animation by variant
   (dictator_stage_0d_run_data_2). 'blit_count' the tile animation's blit count, the sound request's pan on the way
   (the original's D2). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void dictator_stage_0d::run(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	cycles((object->variant == 3u) ? 26 : 28);
	if (object->variant == 3u)
	{
		cycles((object->substate != 0u) ? 22 : 20);
		if (object->substate == 0u)
		{
			const uint16_t step_index = object->step_index;
			const uint8_t flag = dictator_stage_0d_flags(step_index);
			cycles((flag == 0u) ? 44 : 42);
			if (flag != 0u)
			{
				object->substate += 2u;
				cycles(34);
				tile_anim_pick((uint8_t)step_index, dictator_stage_0d_run_data_3_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
				return;
			}
		}
	}
	else
	{
		cycles((object->substate != 0u) ? 22 : 20);
		if (object->substate == 0u)
		{
			cycles((win_pose_begun == 0u) ? 22 : 20);
			if (win_pose_begun != 0u)
			{
				object->substate += 2u;
				cycles(34);
				scenery_shared(object).win_pose_sound(0x1A2u, false, tile_offset, blit_count, tile_columns, kept_pointer);
				cycles(30);
				tile_anim_pick(object->variant, dictator_stage_0d_run_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
				return;
			}
		}
	}
	cycles(10);
	tile_anim_tick(object, tile_offset, blit_count, tile_columns, tile_rows);
}
