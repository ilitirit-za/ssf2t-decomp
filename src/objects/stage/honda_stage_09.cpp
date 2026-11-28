/**
 *    Name:        objects/stage/honda_stage_09.cpp
 *    Description: the object of type 0x09 (class 0x08): a piece of E. Honda's stage, which animates at random
 *                 times, blits its tiles by frame, and on a frame of its animation spawns drops
 *                 (honda_stage_0e) about it
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02BEB4), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). 'blit_count' low word: the drop spawn's count, then the tile blit's count (the
   original's D2). 'tile_columns' low word: the drop spawn's word, then the tile blit's columns (the original's D3).
   'tile_rows' the tile animation's rows (the original's D4). 'kept_pointer' the last drop spawned, as the original
   leaves it (the original's A4). */
void honda_stage_09::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, honda_stage_09_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		break;
	case RUN:
		run(dispatch_word, blit_count, tile_columns, tile_rows, kept_pointer);
		break;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(honda_stage_09_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN on list 6, its flags and frame cleared, with its animation (honda_stage_09_anim_record). */
void honda_stage_09::init(void)
{
	object->state += 2u;
	object->list_index = 6u;
	my.flags = 0u;
	my.child_flag = 0u;
	my.frame_count = 0u;
	cycles(90);
	anim::install_resolved(rom_pointer(honda_stage_09_anim_record_ADDRESS), object);
}

/* RUN by its substate (a random wait, the wait, the animation); then spawns its drops by frame
   (spawn_by_frame). A new frame (the animation frame's low four bits) is kept and flagged; on the frame after
   it, the flag cleared, blits the frame's tiles (honda_stage_09_step_state_2_data: offsets from it, 0x15
   wide, 1 high); then the class dispatch. 'dispatch_word' the substate table's entry, then the word its handler
   leaves (the original's D1). 'blit_count' low word: the drop spawn's count, then the tile blit's count (the
   original's D2). 'tile_columns' low word: the drop spawn's word, then the tile blit's columns (the original's D3).
   'tile_rows' the tile blit's rows (the original's D4). 'drop_addr' the last drop spawned (the original's A4). */
void honda_stage_09::run(uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &drop_addr)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, honda_stage_09_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case SET_WAIT:
		set_wait();
		break;
	case WAIT:
		wait();
		break;
	case ANIMATE:
		animate();
		break;
	default:
		invalid_jump(honda_stage_09_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(18);
	spawn_by_frame(blit_count, tile_columns, drop_addr);
	const uint16_t frame = object->anim_frame & 0xFu;
	const uint16_t last_frame = my.frame_count;
	cycles((frame == last_frame) ? 42 : 40);
	if (frame == last_frame)
	{
		cycles((my.flags == 0u) ? 22 : 20);
		if (my.flags != 0u)
		{
			my.flags = 0u;
			const uint32_t tiles = honda_stage_09_step_state_2_data_ADDRESS + (int16_t)TABLE16(honda_stage_09_step_state_2_data, (uint32_t)(int16_t)my.frame_count);
			tile_columns = 0x15u;
			tile_rows = 1u;
			cycles(96);
			tile_blit_test(tiles, dispatch_word, blit_count, tile_columns, tile_rows);
		}
		cycles(10);
	}
	else
	{
		my.frame_count = frame;
		my.flags = 1u;
		cycles(38);
	}
	dispatch_word = obj_class_dispatch(dispatch_word);
}

/* Moves on to WAIT with a random wait (honda_stage_09_set_wait_data). */
void honda_stage_09::set_wait(void)
{
	uint32_t ignored = 0;
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(ignored, zero);
	object->timer = honda_stage_09_set_wait_data[random & 7u];
	cycles(46);
}

/* Counts its wait down; at its end, moves on to ANIMATE for 0x32 frames. */
void honda_stage_09::wait(void)
{
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		object->timer = 0x32u;
		cycles(32);
	}
	cycles(16);
}

/* Animates for its time; at its end, back to SET_WAIT with its animation from the start
   (honda_stage_09_anim_record). */
void honda_stage_09::animate(void)
{
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		uint32_t ignored = 0, ignored_2 = 0;

		cycles(10);
		anim::advance(object, ignored, ignored_2);
		return;
	}
	object->substate = SET_WAIT;
	cycles(34);
	anim::install_resolved(rom_pointer(honda_stage_09_anim_record_ADDRESS), object);
}

/* When its animation reaches frame 6 (the frame's low four bits; child_flag kept while it lasts), spawns up to ten
   drops (type 0x0E) where it is, each at random (the bits of 0xAAAA the random number picks) and moved by its place
   in honda_stage_09_spawn_by_frame_data and _data_2; it stops when no slot is free. 'drop_count' low word: the drop
   loop's count left (the original's D2). 'spawn_word' low word: the frame, random mask and place offset the spawn
   leaves (the original's D3). 'drop_addr' the last drop spawned (the original's A4). */
void honda_stage_09::spawn_by_frame(uint32_t &drop_count, uint32_t &spawn_word, uint32_t &drop_addr)
{
	uint16_t count = (uint16_t)drop_count;
	uint32_t work = spawn_word;
	set_low_word(work, object->anim_frame);

	work = work & ~0xFFF0u;
	const bool at_6 = (uint16_t)work == 6u;
	cycles((my.child_flag != 0u) ? 42 : 44);
	if (my.child_flag != 0u)
	{
		cycles(at_6 ? 18 : 16);
		if (at_6)
			cycles(16);
		else
		{
			my.child_flag = 0u;
			cycles(32);
		}
	}
	else
	{
		cycles(!at_6 ? 18 : 16);
		if (!at_6)
			cycles(16);
		else
		{
			my.child_flag = 1u;
			count = 9u;
			cycles(24);
			do
			{
				uint32_t ignored = 0, ignored_2 = 0;
				bool zero = false;

				cycles(18);
				const uint32_t random = rng(ignored, zero);
				set_low_word(work, 0xAAAAu);
				const uint32_t bit = shl32(1u, (int)(random & 0xFu));
				cycles((work & bit) == 0u ? 32 : 30);
				if ((work & bit) != 0u)
				{
					cycles(18);
					obj8_alloc(ignored_2, drop_addr, zero);
					cycles(zero ? 10 : 8);
					if (zero)
						break;
					const ram_ptr<struct object> drop = pointer_to(drop_addr);
					drop->active = 1u;
					drop->obj_type = OBJ_HONDA_STAGE_0E;
					drop->pos_x = object->pos_x;
					drop->pos_y = object->pos_y;
					drop->unk0e = object->unk0e;
					set_low_word(work, count);
					set_low_word(work, work * 2u);
					drop->pos_x += honda_stage_09_spawn_by_frame_data[(int16_t)work / 2];
					drop->pos_y += honda_stage_09_spawn_by_frame_data_2[(int16_t)work / 2];
					cycles(160);
				}
				count--;
				cycles((count != 0xFFFFu) ? 10 : 14);
			} while (count != 0xFFFFu);
			cycles(16);
		}
	}
	set_low_word(drop_count, count);
	set_low_word(spawn_word, work);
}
