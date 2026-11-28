/**
 *    Name:        objects/stage/debris_17.cpp
 *    Description: the object of type 0x17 (class 0x08): a piece of debris, launched at random, which falls
 *                 under friction and bounces on its floor until its time runs out. The original packs it with
 *                 types 0x0F (boxer_stage_0f) and 0x10 (boxer_stage_10) into one region, 0x02D21E-0x02D600
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02D21E), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). */
uint32_t debris_17::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, debris_17_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return start();
	case RUN:
		return run(dispatch_word);
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(debris_17_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN with its animation by variant (debris_17_start_anim_table), clearing its last fall's time; on list
   6 unless the random number picks a set bit of 0x9249. Hands back the random taps' word (cleared first), its low
   word then 0x9249 (the original's D1). */
uint32_t debris_17::start(void)
{
	uint32_t rng_taps = 0;
	bool zero = false;

	object->state += 2u;
	my.bounce_timer &= 0xFFu;
	cycles(54);
	const uint32_t random = rng(rng_taps, zero);
	set_low_word(rng_taps, 0x9249u);
	const uint32_t bit = shl32(1u, (int)(random & 0xFu));
	cycles((rng_taps & bit) != 0u ? 32 : 30);
	if ((rng_taps & bit) == 0u)
	{
		object->list_index = 6u;
		cycles(16);
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(debris_17_start_anim_table_ADDRESS), object);
	return rng_taps;
}

/* RUN by its substate: the launch, the fall, the last fall; then the cull service, unless its last fall's
   time (bounce_timer's high byte) is odd. 'dispatch_word' the substate table's entry, then the word its handler
   leaves (the original's D1). */
uint32_t debris_17::run(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, debris_17_run_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case LAUNCH:
		dispatch_word = launch(dispatch_word);
		break;
	case FALL:
		dispatch_word = fall(dispatch_word);
		break;
	case LAST_FALL:
		dispatch_word = last_fall(dispatch_word);
		break;
	default:
		invalid_jump(debris_17_run_table_ADDRESS + (int16_t)dispatch_word);
	}
	const uint8_t last_fall_time = (uint8_t)(my.bounce_timer >> 8u);
	cycles((last_fall_time & 1u) != 0u ? 26 : 24);
	if ((last_fall_time & 1u) != 0u)
	{
		cycles(16);
		return dispatch_word;
	}
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Moves on to FALL for 0x32 frames with a random vel_x and vel_y, a random offset in x and in y, and a random
   floor (fall_speed: its table's, plus 0x28); accel_y 0x40. 'rng_taps' the random number generator's taps, handed
   back (the original's D1). */
uint32_t debris_17::launch(uint32_t rng_taps)
{
	uint32_t random = 0;
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	random = rng(rng_taps, zero);
	object->vel_x = debris_17_launch_data[(random & 0xEu) / 2u];
	cycles(48);
	random = rng(rng_taps, zero);
	object->vel_y = debris_17_launch_vel_y[(random & 0xEu) / 2u];
	cycles(48);
	random = rng(rng_taps, zero);
	set_low_word(rng_taps, debris_17_launch_random_data[(random & 0xEu) / 2u]);
	object->pos_x += rng_taps;
	cycles(56);
	random = rng(rng_taps, zero);
	set_low_word(rng_taps, debris_17_launch_data_2[(random & 0x1Eu) / 2u]);
	object->pos_y += rng_taps;
	cycles(56);
	random = rng(rng_taps, zero);
	my.fall_speed = debris_17_launch_fall_speed[(random & 0xEu) / 2u];
	my.fall_speed += 0x28u;
	object->accel_x = 0u;
	object->accel_y = 0x40u;
	object->timer = 0x32u;
	cycles(114);
	return rng_taps;
}

/* Falls (fall_and_bounce); when its timer runs out, moves on to LAST_FALL for 0x1E frames (bounce_timer's high
   byte). 'rng_taps' the random number generator's taps, handed back (the original's D1). */
uint32_t debris_17::fall(uint32_t rng_taps)
{
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		my.bounce_timer = (my.bounce_timer & 0xFFu) | 0x1E00u;
		cycles(32);
	}
	return fall_and_bounce(rng_taps);
}

/* Falls (fall_and_bounce); when its last fall's time runs out, moves on to FREE. 'rng_taps' the random number
   generator's taps, handed back (the original's D1). */
uint32_t debris_17::last_fall(uint32_t rng_taps)
{
	const uint8_t last_fall_time = (uint8_t)(my.bounce_timer >> 8u);

	my.bounce_timer = (my.bounce_timer & 0xFFu) | ((last_fall_time - 1u & 0xFFu) << 8u);
	cycles((last_fall_time != 1u) ? 26 : 24);
	if (last_fall_time == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	return fall_and_bounce(rng_taps);
}

/* Moves under friction and, falling (vel_y negative), bounces at its floor. 'rng_taps' the random number generator's
   taps, handed back (the original's D1). */
uint32_t debris_17::fall_and_bounce(uint32_t rng_taps)
{
	cycles(18);
	apply_friction(object);
	cycles((int16_t)object->vel_y >= 0 ? 22 : 20);
	if ((int16_t)object->vel_y >= 0)
	{
		cycles(16);
		return rng_taps;
	}
	cycles(10);
	return bounce(rng_taps);
}

/* At its floor (fall_speed) or below it, stands on it with a random vel_y (debris_17_bounce_data). 'rng_taps' the
   random number generator's taps, handed back (the original's D1). */
uint32_t debris_17::bounce(uint32_t rng_taps)
{
	const uint16_t pos_y = (uint16_t)object->pos_y;
	const uint16_t floor_y = my.fall_speed;

	cycles((floor_y < pos_y) ? 34 : 32);
	if (pos_y <= floor_y)
	{
		bool zero = false;

		cycles(18);
		const uint32_t random = rng(rng_taps, zero);
		object->vel_y = debris_17_bounce_data[(random & 0xEu) / 2u];
		object->pos_y = my.fall_speed;
		cycles(50);
	}
	cycles(16);
	return rng_taps;
}
