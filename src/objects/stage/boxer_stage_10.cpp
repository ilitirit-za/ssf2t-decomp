/**
 *    Name:        objects/stage/boxer_stage_10.cpp
 *    Description: the object of type 0x10 (class 0x08): one of the pieces boxer_stage_06 throws out, which
 *                 waits a random time, then slides off with a random motion, animated, for a random time
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02D5B0), called by the class-0x08 object loop: the start, the slide, and free. 'loop_word'
   the object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word
   its handler leaves (the original's D1). */
uint32_t boxer_stage_10::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, boxer_stage_10_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(dispatch_word);
	case RUN:
		return run(dispatch_word);
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(boxer_stage_10_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* INIT by its substate: sets up, then starts. 'dispatch_word' the substate table's entry, then the word its handler
   leaves (the original's D1). */
uint32_t boxer_stage_10::init(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, boxer_stage_10_init_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		return set_up(dispatch_word);
	case START:
		return start(dispatch_word);
	default:
		invalid_jump(boxer_stage_10_init_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to START with a random time to run (timer, from boxer_stage_10_set_up_data). 'rng_taps' the
   random number generator's taps, handed back (the original's D1). */
uint32_t boxer_stage_10::set_up(uint32_t rng_taps)
{
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(rng_taps, zero);
	object->timer = boxer_stage_10_set_up_data[random & 0xFu];
	cycles(46);
	return rng_taps;
}

/* Moves on to RUN (LAUNCH) on list 4 with one of its two animations at random (the bit of 'rng_taps' the random
   number picks, its low word 0x5555), and a random time on list 4 (timer_b, from
   boxer_stage_10_step_state_0_sub_2_data). 'rng_taps' the random number generator's taps, handed back (the original's
   D1). */
uint32_t boxer_stage_10::start(uint32_t rng_taps)
{
	uint32_t random = 0;
	bool zero = false;

	object->state += 2u;
	object->substate = LAUNCH;
	object->list_index = 4u;
	cycles(66);
	random = rng(rng_taps, zero);
	set_low_word(rng_taps, 0x5555u);
	uint32_t anim_record = boxer_stage_10_step_anim_install_anim_record_ADDRESS;
	/* (the bit tested may be one of rng_taps' high word, which rng leaves as it was) */
	const uint32_t bit = shl32(1u, (int)(random & 0x1Fu));
	cycles((rng_taps & bit) == 0u ? 40 : 38);
	if ((rng_taps & bit) != 0u)
	{
		anim_record = boxer_stage_10_step_anim_install_anim_record_2_ADDRESS;
		cycles(8);
	}
	cycles(18);
	anim::install_resolved(rom_pointer(anim_record), object);
	cycles(18);
	random = rng(rng_taps, zero);
	object->timer_b = boxer_stage_10_step_state_0_sub_2_data[random & 7u];
	cycles(46);
	return rng_taps;
}

/* RUN by its substate (the launch, then the slide, under friction); leaves list 4 when timer_b runs out and
   moves on to FREE when timer does; then animates it and hands it to the cull service. 'dispatch_word' the substate
   table's entry, then the word its handler leaves (the original's D1). */
uint32_t boxer_stage_10::run(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, boxer_stage_10_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case LAUNCH:
		dispatch_word = launch(dispatch_word);
		break;
	case SLIDE:
		cycles(10);
		apply_friction(object);
		break;
	default:
		invalid_jump(boxer_stage_10_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles((object->timer_b == 0u) ? 22 : 20);
	if (object->timer_b != 0u)
	{
		const uint8_t timer_b = object->timer_b;
		object->timer_b = timer_b - 1u;
		cycles((timer_b != 1u) ? 26 : 24);
		if (timer_b == 1u)
		{
			object->list_index = 0u;
			cycles(16);
		}
	}
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	return obj_anim_advance_and_cull_service(dispatch_word, object);
}

/* Moves on to SLIDE with a random time to run (timer, from boxer_stage_10_launch_data) and a
   random vel_x, vel_y, accel_x and accel_y (from their tables). 'rng_taps' the random number generator's taps,
   handed back (the original's D1). */
uint32_t boxer_stage_10::launch(uint32_t rng_taps)
{
	uint32_t random = 0;
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	random = rng(rng_taps, zero);
	object->timer = boxer_stage_10_launch_data[random & 7u];
	cycles(48);
	random = rng(rng_taps, zero);
	object->vel_x = boxer_stage_10_step_state_2_start_vel_x[(random & 0xEu) / 2u];
	cycles(48);
	random = rng(rng_taps, zero);
	object->vel_y = boxer_stage_10_step_state_2_start_vel_y[(random & 0xEu) / 2u];
	cycles(48);
	random = rng(rng_taps, zero);
	object->accel_x = boxer_stage_10_step_state_2_start_accel_x[(random & 0xEu) / 2u];
	cycles(48);
	random = rng(rng_taps, zero);
	object->accel_y = boxer_stage_10_step_state_2_start_accel_y[(random & 0xEu) / 2u];
	cycles(46);
	return rng_taps;
}
