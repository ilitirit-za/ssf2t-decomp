/**
 *    Name:        objects/stage/boxer_stage_06.cpp
 *    Description: the object of type 0x06 (class 0x08): a piece of the Boxer's stage, which animates its tiles
 *                 and plays its win animation at the win pose; variant 4 then throws out ten pieces (type
 *                 0x10) on a frame of its animation
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02A0CE), called by the class-0x08 object loop: the start of its tile animation by
   variant (boxer_stage_06_init_data_2), run, and free. 'loop_word' the object loop's cleared word, unused (the
   original's D0). 'dispatch_word' the state table's entry, then the word its handler leaves (the original's D1).
   'kept_pointer' the pointer the steps keep as scratch, handed back (the original's A4). */
void boxer_stage_06::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, boxer_stage_06_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		scenery_shared(object).start_tile_anim(boxer_stage_06_init_data_2_ADDRESS, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case RUN:
		run(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(boxer_stage_06_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Animates its tiles; when the win pose begins (once: substate 2), picks its win animation by variant
   (boxer_stage_06_run_data_2). After it, variant 4 steps by its step (SPAWN, SPAWNED) before each tick.
   'tile_offset' the step table's entry, then the tile offset the tile animation leaves (the original's D1).
   'last_piece' the last piece spawned, as the spawn leaves it (the original's A4). */
void boxer_stage_06::run(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &last_piece)
{
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		cycles((win_pose_begun == 0u) ? 22 : 20);
		if (win_pose_begun != 0u)
		{
			object->substate += 2u;
			cycles(46);
			tile_anim_pick(object->variant, boxer_stage_06_run_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
			return;
		}
	}
	else
	{
		cycles((object->variant == 4u) ? 26 : 28);
		if (object->variant == 4u)
		{
			const uint8_t step = object->step;

			set_low_word(tile_offset, boxer_stage_06_step_state_2_table[step / 2u]);
			cycles(48);
			switch (step)
			{
			case SPAWN:
				spawn(tile_offset, blit_count, last_piece);
				break;
			case SPAWNED:
				spawned();
				break;
			default:
				invalid_jump(boxer_stage_06_step_state_2_table_ADDRESS + (int16_t)tile_offset);
			}
		}
	}
	tile_anim_tick_keep_count(object, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Once its animation's frame is set, moves on to SPAWNED and throws out ten pieces (type 0x10, plane 4) from 0xD to
   its left and 0xB up, each a random 0 to 3 further right and up; it stops when no slot is free. 'rng_taps' low word:
   the generator's taps the spawn leaves (the original's D1). 'piece_count' low word: the pieces' count the loop
   leaves (the original's D2). 'last_piece' the last piece allocated (the original's A4). */
void boxer_stage_06::spawn(uint32_t &rng_taps, uint32_t &piece_count, uint32_t &last_piece)
{
	uint32_t taps = rng_taps;
	uint16_t count = (uint16_t)piece_count;

	cycles((object->anim_frame == 0u) ? 22 : 20);
	if (object->anim_frame != 0u)
	{
		object->step += 2u;
		count = 9u;
		cycles(24);
		do
		{
			uint32_t ignored = 0, ignored_2 = 0;
			bool zero = false;

			cycles(18);
			obj8_alloc(ignored, last_piece, zero);
			cycles(zero ? 10 : 8);
			if (zero)
				break;
			const ram_ptr<struct object> piece = pointer_to(last_piece);
			piece->active = 1u;
			piece->obj_type = OBJ_BOXER_STAGE_10;
			piece->plane_sel = 4u;
			piece->pos_x = object->pos_x;
			piece->pos_y = object->pos_y;
			piece->pos_x -= 0xDu;
			piece->pos_y += 0xBu;
			cycles(146);
			uint32_t random = rng(ignored_2, zero);
			piece->pos_x += random & 3u;
			cycles(42);
			random = rng(taps, zero);
			piece->pos_y += random & 3u;
			count--;
			cycles((count != 0xFFFFu) ? 34 : 38);
		} while (count != 0xFFFFu);
	}
	cycles(16);
	set_low_word(rng_taps, taps);
	set_low_word(piece_count, count);
}

/* Back to SPAWN once its animation's frame has no high byte. */
void boxer_stage_06::spawned(void)
{
	const uint8_t frame_high = (uint8_t)(object->anim_frame >> 8u);

	cycles((frame_high != 0u) ? 22 : 20);
	if (frame_high == 0u)
	{
		object->step = SPAWN;
		cycles(16);
	}
	cycles(16);
}
