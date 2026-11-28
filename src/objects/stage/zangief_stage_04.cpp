/**
 *    Name:        objects/stage/zangief_stage_04.cpp
 *    Description: the stage object of type 0x04: a tile animation of Zangief's stage (one of two by its variant),
 *                 which requests a sound when the win pose begins
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02A022), called by the stage objects' loop: start, animate, free. 'unused' not read, the
   loop's zero word (the original's D0). 'tile_offset' the tile offset the tile animation leaves (the original's D1).
   'tile_rows' the row count the tile animation leaves (the original's D4). */
void zangief_stage_04::step(uint32_t unused, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &third, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;
	uint32_t jump_word = (tile_offset & ~0xFFFFu) | zangief_stage_04_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case START:
		start(jump_word, blit_count, third, tile_rows);
		break;
	case ANIMATE:
		animate(jump_word, blit_count, third, tile_rows, kept_pointer);
		break;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(zangief_stage_04_step_table_ADDRESS + (int16_t)jump_word);
	}
	tile_offset = jump_word;
}

/* Shows the first frame of its tile animation: variant 0's or the others'. 'tile_columns' the column count the tile
   animation leaves (the original's D3). 'tile_rows' the row count the tile animation leaves (the original's D4). */
void zangief_stage_04::start(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->state += 2u;
	uint32_t anim_ptr = zangief_stage_04_init_anim_ptr_ADDRESS;
	cycles((object->variant == 0u) ? 46 : 44);
	if (object->variant != 0u)
	{
		anim_ptr = zangief_stage_04_init_anim_ptr_2_ADDRESS;
		cycles(8);
	}

	tile_columns = 0; tile_rows = 0;
	cycles(10);
	tile_anim_first_frame(anim_ptr, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Once the win pose has begun, requests sound 0x1A1 (sound_req_pan_fixed), once; animates its tiles. 'sound_id' the
   sound requested (0x1A1), then the tile offset the animation leaves (the original's D1). 'tile_rows' the row count
   the tile animation leaves (the original's D4). */
void zangief_stage_04::animate(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun != 0u)
	{
		cycles((object->substate != 0u) ? 22 : 20);
		if (object->substate == 0u)
		{
			set_low_word(sound_id, 0x1A1u);
			cycles(26);
			sound_req_pan_fixed(sound_id, sound_pan, third, kept_pointer);
			object->substate = 2u;
			cycles(16);
		}
	}

	cycles(10);
	tile_anim_tick(object, sound_id, sound_pan, third, tile_rows);
}
