/**
 *    Name:        objects/stage/stage_obj_1c.cpp
 *    Description: the stage object of type 0x1C: a piece thrown up that falls and bounces on a random floor for
 *                 0x50 frames (variants below 5 at random speeds, the others higher at set ones)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02FF72), called by the stage objects' loop with its slot's count: start, run, free.
   'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry,
   then the word its handler leaves (the original's D1). */
uint32_t stage_obj_1c::step(uint32_t loop_word, uint32_t dispatch_word, uint8_t count)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_obj_1c_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		return start(dispatch_word);
	case RUN:
		return run(dispatch_word, count);
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(stage_obj_1c_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Takes palette 0x1E with a sub_step, 0x1B as variant 5 or 6. Variants below 5 draw in list 6 on 6 draws of 16
   (the bits of 0x9249); the others rise, in list 6 with a spawn parameter. Starts its variant's animation. 'work'
   the random taps, then the draw mask, handed back (the original's D1). */
uint32_t stage_obj_1c::start(uint32_t work)
{
	object->state += 2u;
	cycles((object->sub_step == 0u) ? 38 : 36);
	if (object->sub_step != 0u)
	{
		object->palette_override = 1u;
		object->palette = 0x1Eu;
		cycles(32);
	}
	cycles((object->variant == 5u) ? 26 : 24);
	if (object->variant == 5u)
	{
		object->palette_override = 1u;
		object->palette = 0x1Bu;
		cycles(32);
	}
	else
	{
		cycles((object->variant != 6u) ? 26 : 24);
		if (object->variant == 6u)
		{
			object->palette_override = 1u;
			object->palette = 0x1Bu;
			cycles(32);
		}
	}
	my.cleared = 0u;
	my.rising = 0u;
	cycles((object->variant < 5u) ? 62 : 60);
	if (object->variant < 5u)
	{
		bool zero = false;
		cycles(18);
		const uint32_t random = rng(work, zero);
		set_low_word(work, 0x9249u);
		const uint32_t draw = shl32(1u, (int)(random & 0xFu));
		cycles((work & draw) == 0u ? 32 : 30);
		if ((work & draw) != 0u)
		{
			object->list_index = 6u;
			cycles(16);
		}
	}
	else
	{
		my.rising = 1u;
		cycles((object->spawn_param == 0u) ? 38 : 36);
		if (object->spawn_param != 0u)
		{
			cycles(10);
			object->list_index = 6u;
			cycles(16);
		}
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(stage_obj_1c_init_anim_table_ADDRESS), object);
	return work;
}

/* Runs by its substate (launch, bounce); drawn while on screen on every other frame, by the frame number and
   its slot's count. 'dispatch_word' the substate table's entry, then the word launch, bounce or the drawing leaves
   (the original's D1). */
uint32_t stage_obj_1c::run(uint32_t dispatch_word, uint8_t count)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, stage_obj_1c_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case LAUNCH:
		dispatch_word = launch(dispatch_word);
		break;
	case BOUNCE:
		dispatch_word = bounce(dispatch_word);
		break;
	default:
		invalid_jump(stage_obj_1c_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	const uint16_t odd = (uint8_t)(frame_number + count) & 1u;
	cycles((odd != 0u) ? 34 : 32);
	if (odd != 0u)
	{
		cycles(16);
		return dispatch_word;
	}
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Throws itself up. Not rising: at a random speed (stage_obj_1c_launch_data, _vel_y) from a random
   step off its place (_random_data, _data_2). Rising: at 0x300 across and 0x580 up as variant 5, else 0x200 and
   0x400; with a spawn parameter, faster (0x400 and 0x680 as variant 5, else 0x300 and 0x500). Its floor is a
   random height (_top_y) plus 0x28; with a step_index of 0 it goes the other way. Falls (accel_y 0x40) for
   0x50 frames. 'work' the random taps and the offsets added, handed back (the original's D1). */
uint32_t stage_obj_1c::launch(uint32_t work)
{
	uint32_t random = 0;
	bool zero = false;

	object->substate += 2u;
	cycles((my.rising == 0u) ? 38 : 36);
	if (my.rising == 0u)
	{
		cycles(18);
		random = rng(work, zero);
		object->vel_x = stage_obj_1c_launch_data[(random & 0xEu) / 2u];
		cycles(48);
		random = rng(work, zero);
		object->vel_y = stage_obj_1c_step_state_2_start_vel_y[(random & 0xEu) / 2u];
		cycles(48);
		random = rng(work, zero);
		set_low_word(work, stage_obj_1c_step_state_2_start_random_data[(random & 0xEu) / 2u]);
		object->pos_x += work;
		cycles(56);
		random = rng(work, zero);
		set_low_word(work, stage_obj_1c_launch_data_2[(random & 0xEu) / 2u]);
		object->pos_y += work;
		cycles(38);
	}
	else
	{
		object->vel_x = 0x300u;
		object->vel_y = 0x580u;
		cycles((object->variant == 5u) ? 58 : 56);
		if (object->variant != 5u)
		{
			object->vel_x = 0x200u;
			object->vel_y = 0x400u;
			cycles(32);
		}
		cycles((object->spawn_param == 0u) ? 22 : 20);
		if (object->spawn_param != 0u)
		{
			object->vel_x = 0x400u;
			object->vel_y = 0x680u;
			cycles((object->variant == 5u) ? 58 : 56);
			if (object->variant != 5u)
			{
				object->vel_x = 0x300u;
				object->vel_y = 0x500u;
				cycles(42);
			}
		}
	}
	cycles(18);
	random = rng(work, zero);
	my.top_y = stage_obj_1c_step_state_2_start_top_y[(random & 0xEu) / 2u];
	my.top_y += 0x28u;
	cycles((object->step_index != 0u) ? 72 : 70);
	if (object->step_index == 0u)
	{
		object->vel_x = 0u - object->vel_x;
		object->facing ^= 1u;
		cycles(36);
	}
	object->accel_x = 0u;
	object->accel_y = 0x40u;
	object->timer = 0u;
	object->timer_b = 0x50u;
	cycles(64);
	return work;
}

/* Counts down its 0x50 frames (timer and timer_b as one word), then is freed (state FREE). Moves; falling to
   its floor or below, it is put on it and bounces at a random speed (stage_obj_1c_step_state_2_sub_2_data).
   'rng_taps' the random taps, handed back (the original's D1). */
uint32_t stage_obj_1c::bounce(uint32_t rng_taps)
{
	const uint16_t frames = ((uint32_t)object->timer << 8u) | object->timer_b;
	const uint32_t frames_left = frames - 1u;
	object->timer = (uint8_t)(frames_left >> 8u);
	object->timer_b = (uint8_t)frames_left;
	cycles((frames != 1u) ? 30 : 28);
	if (frames == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(18);
	apply_friction(object);
	cycles(((int16_t)object->vel_y >= 0) ? 22 : 20);
	if ((int16_t)object->vel_y >= 0)
	{
		cycles(16);
		return rng_taps;
	}
	cycles(10);
	const uint16_t pos_y = (uint16_t)object->pos_y;
	cycles((my.top_y < pos_y) ? 34 : 32);
	if (pos_y <= my.top_y)
	{
		bool zero = false;
		cycles(18);
		const uint32_t random = rng(rng_taps, zero);
		object->vel_y = stage_obj_1c_step_state_2_sub_2_data[(random & 0xEu) / 2u];
		object->pos_y = my.top_y;
		cycles(50);
	}
	cycles(16);
	return rng_taps;
}
