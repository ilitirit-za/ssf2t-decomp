/**
 *    Name:        objects/stage/chun_stage_15.cpp
 *    Description: the object of type 0x15 (class 0x08): a piece of Chun-Li's stage, which animates its tiles
 *                 (variants 0 to 3 changing their animation at the win pose) with its sounds: variant 2's at
 *                 random on its animation's frames, and 0x19B once at the win pose
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02E15A), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). 'kept_pointer' the pointer the steps keep as scratch, handed back (the
   original's A4). */
void chun_stage_15::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | chun_stage_15_step_table[state / 2u];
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
		invalid_jump(chun_stage_15_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN on its variant's list (chun_stage_15_init_data) and picks its tile animation by variant
   (chun_stage_15_init_data_2). */
void chun_stage_15::init(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->state += 2u;
	const uint16_t variant = object->variant;
	object->list_index = chun_stage_15_init_data[variant];
	cycles(68);
	tile_anim_pick((uint8_t)variant, chun_stage_15_init_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Variants 0 to 3, when the win pose begins (once: substate 2), pick their win animation by variant
   (chun_stage_15_run_data_2); otherwise it plays its sounds and animates its tiles. 'tile_offset' the tile offset
   the tile animation leaves, the sound request's id on the way (the original's D1). 'blit_count' the blit count the
   tile animation leaves, the sound request's pan on the way (the original's D2). 'kept_pointer' the pointer kept
   across the sound request (the original's A4). */
void chun_stage_15::run(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	cycles((object->variant >= 4u) ? 26 : 24);
	if (object->variant < 4u)
	{
		cycles((object->substate != 0u) ? 22 : 20);
		if (object->substate == 0u)
		{
			cycles((win_pose_begun == 0u) ? 22 : 20);
			if (win_pose_begun != 0u)
			{
				object->substate += 2u;
				cycles(46);
				tile_anim_pick(object->variant, chun_stage_15_run_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
				return;
			}
		}
	}
	cycles(18);
	sounds(tile_offset, blit_count, tile_columns, kept_pointer);
	tile_anim_tick_keep_count(object, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Variant 2's sounds: before the win pose, its animation's (anim_sound); at the win pose, once (substate 4),
   the sound 0x19B. 'third' the sound request's third longword (the original's D3). 'kept_pointer' the pointer kept
   across the sound request (the original's A4). */
void chun_stage_15::sounds(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles((object->variant != 2u) ? 26 : 24);
	if (object->variant == 2u)
	{
		cycles((win_pose_begun == 0u) ? 22 : 20);
		if (win_pose_begun == 0u)
		{
			anim_sound(sound_id, sound_pan, third, kept_pointer);
			return;
		}
		cycles((object->substate == 4u) ? 26 : 24);
		if (object->substate != 4u)
		{
			uint32_t ignored = 0;

			object->substate = 4u;
			cycles(34);
			sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
			third = 3u;
			cycles(42);
			sound_req_post(0x19Bu, 0x1400u, third, kept_pointer);
			cycles(10);
			sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
			return;
		}
	}
	cycles(16);
}

/* On a frame of its animation that is marked (positive), requests the sound 0x19C at random (the bits of
   0x801440 the random number picks) and clears the frame's mark. 'sound_id' the generator's taps, kept across the
   sound request (the original's D1). 'third' the sound request's third longword (the original's D3). 'kept_pointer'
   the pointer kept across the sound request (the original's A4). */
void chun_stage_15::anim_sound(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles((int16_t)object->anim_frame <= 0 ? 22 : 20);
	if ((int16_t)object->anim_frame > 0)
	{
		uint32_t ignored = 0, random = 0;
		bool zero = false;

		cycles(18);
		random = rng(sound_id, zero);
		third = 0x801440u;
		const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
		cycles((0x801440u & bit) == 0u ? 36 : 34);
		if ((0x801440u & bit) != 0u)
		{
			cycles(18);
			sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
			cycles(42);
			sound_req_post(0x19Cu, 0x1000u, 0u, kept_pointer);
			cycles(18);
			sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
			object->anim_frame = 0u;
			cycles(16);
		}
	}
	cycles(16);
}
