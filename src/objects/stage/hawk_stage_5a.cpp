/**
 *    Name:        objects/stage/hawk_stage_5a.cpp
 *    Description: the object of type 0x5A (class 0x08): a piece of T.Hawk's stage, which animates its tiles.
 *                 Variant 0 requests the sound 0x1A1 at the win pose; variant 2 is the flock, which spawns its
 *                 six birds (hawk_stage_60), animates at random times and ends when the last has gone
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x057FF2), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void hawk_stage_5a::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, hawk_stage_5a_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case RUN:
		run(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(hawk_stage_5a_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The start, through a table by variant (0 to 13): the flock (variant 2) spawns its birds first; every
   variant starts its tile animation (hawk_stage_5a_init_data_2). 'dispatch_word' the variant table's entry, then the
   word its handler leaves (the original's D1). 'bird_addr' the last bird the flock allocates (the original's A4). */
void hawk_stage_5a::init(uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &bird_addr)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(dispatch_word, hawk_stage_5a_step_state_0_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 4:
		spawn_birds(dispatch_word, blit_count, tile_columns, tile_rows, bird_addr);
		return;
	case 0:
	case 2:
	case 6:
	case 8:
	case 10:
	case 12:
	case 14:
	case 16:
	case 18:
	case 20:
	case 22:
	case 24:
	case 26:
		scenery_shared(object).start_tile_anim(hawk_stage_5a_init_data_2_ADDRESS, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	default:
		invalid_jump(hawk_stage_5a_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The flock moves on to RUN and spawns its six birds (type 0x60, variant 0, plane 4, unk0e 0x50) at their places
   (hawk_stage_5a_step_state_0_variant_4_data, hawk_stage_5a_init_alloc_pos_y), each owned by it (its whole address in
   owner and owner_low) and counted in its counter; it stops when no slot is free. Then picks its tile animation
   (hawk_stage_5a_init_data_2). 'bird_addr' the last bird allocated (the original's A4). */
void hawk_stage_5a::spawn_birds(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &bird_addr)
{
	uint16_t count = 5u;
	uint16_t place_x2 = 0u;

	object->state += 2u;
	cycles(28);
	do
	{
		uint32_t ignored = 0;
		bool zero = false;

		cycles(18);
		obj8_alloc(ignored, bird_addr, zero);
		cycles(zero ? 10 : 8);
		if (zero)
			break;
		const ram_ptr<struct object> bird = pointer_to(bird_addr);
		bird->active = 1u;
		bird->obj_type = OBJ_HAWK_STAGE_60;
		bird->variant = 0u;
		bird->plane_sel = 4u;
		bird->unk0e = 0x50u;
		bird->pos_x = hawk_stage_5a_step_state_0_variant_4_data[place_x2 / 2u];
		bird->pos_y = hawk_stage_5a_init_alloc_pos_y[place_x2 / 2u];
		const uint32_t flock = address_of(object);
		bird->owner = (uint16_t)(flock >> 16u);
		bird->owner_low = (uint16_t)flock;
		my.counter++;
		place_x2 = (uint8_t)(place_x2 + 2u);
		count--;
		cycles((count != 0xFFFFu) ? 170 : 174);
	} while (count != 0xFFFFu);
	cycles(30);
	tile_anim_pick(object->variant, hawk_stage_5a_init_data_2_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* RUN, through a table by variant: variant 0 animates with its sound, the flock (variant 2) by its timer,
   the others animate their tiles (the original's own copy of tile_anim_tick_keep_count). 'dispatch_word' the variant
   table's entry, then the word its handler leaves (the original's D1). 'tile_columns' the tile animation's columns
   (the original's D3). 'tile_rows' the tile animation's rows (the original's D4). 'kept_pointer' the pointer kept
   across the sound request (the original's A4). */
void hawk_stage_5a::run(uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(dispatch_word, hawk_stage_5a_step_state_2_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
		animate_with_sound(dispatch_word, sound_pan, tile_columns, tile_rows, kept_pointer);
		return;
	case 4:
		flock(dispatch_word, sound_pan, tile_columns, tile_rows);
		return;
	case 2:
	case 6:
	case 8:
	case 10:
	case 12:
	case 14:
	case 16:
	case 18:
	case 20:
	case 22:
	case 24:
	case 26:
		tile_anim_tick_keep_count(object, dispatch_word, sound_pan, tile_columns, tile_rows);
		return;
	default:
		invalid_jump(hawk_stage_5a_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The flock counts its word timer down; while it lasts (more than 1, signed), moves on to FREE once its
   birds have all gone (counter 0); after it, animates its tiles, and on a marked frame (its low byte set,
   then cleared) sets a random time (hawk_stage_5a_step_state_2_variant_4_data). 'tile_columns' the tile animation's
   columns (the original's D3). 'tile_rows' the tile animation's rows (the original's D4). */
void hawk_stage_5a::flock(uint32_t &rng_taps, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t timer = scenery_shared(object).timer_word_count_down();

	cycles((int16_t)timer <= 1 ? 26 : 24);
	if ((int16_t)timer <= 1)
	{
		cycles(18);
		tile_anim_tick(object, rng_taps, count, tile_columns, tile_rows);
		cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
		if ((uint8_t)object->anim_frame != 0u)
		{
			bool zero = false;

			object->anim_frame &= 0xFF00u;
			cycles(34);
			const uint32_t random = rng(rng_taps, zero);
			scenery_shared(object).timer_word_set(hawk_stage_5a_step_state_2_variant_4_data[(random & 0xEu) / 2u]);
			cycles(30);
		}
	}
	else
	{
		cycles((my.counter != 0u) ? 22 : 20);
		if (my.counter == 0u)
		{
			object->state += 2u;
			cycles(26);
		}
	}
	cycles(16);
}

/* Variant 0: when the win pose begins, requests the sound 0x1A1 once (substate 2); animates its tiles. 'tile_offset'
   the tile animation's offset, kept across the sound request (the original's D1). 'tile_columns' the tile
   animation's columns (the original's D3). 'tile_rows' the tile animation's rows (the original's D4). 'kept_pointer'
   the pointer kept across the sound request (the original's A4). */
void hawk_stage_5a::animate_with_sound(uint32_t &tile_offset, uint32_t &sound_pan, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun != 0u)
	{
		cycles((object->substate != 0u) ? 22 : 20);
		if (object->substate == 0u)
		{
			object->substate += 2u;
			cycles(34);
			scenery_shared(object).win_pose_sound(0x1A1u, false, tile_offset, sound_pan, tile_columns, kept_pointer);
		}
	}
	tile_anim_tick_keep_count(object, tile_offset, sound_pan, tile_columns, tile_rows);
}
