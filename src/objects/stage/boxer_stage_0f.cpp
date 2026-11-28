/**
 *    Name:        objects/stage/boxer_stage_0f.cpp
 *    Description: the object of type 0x0F (class 0x08): a piece of the Boxer's stage, which waits a random
 *                 time, then flies off in one of its directions, animated, until it is culled
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02D488), called by the class-0x08 object loop: the wait, the flight, and free. 'count' the
   object loop's count, which staggers the cull. 'loop_word' the object loop's cleared word, unused (the original's
   D0). 'dispatch_word' the state table's entry, then the word its handler leaves (the original's D1). */
uint32_t boxer_stage_0f::step(uint32_t loop_word, uint32_t dispatch_word, uint8_t count)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, boxer_stage_0f_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(dispatch_word);
	case RUN:
		return run(dispatch_word, count);
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(boxer_stage_0f_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* INIT by its substate: sets up, then waits. 'dispatch_word' the substate table's entry, then the word its handler
   leaves (the original's D1). */
uint32_t boxer_stage_0f::init(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, boxer_stage_0f_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		return set_up(dispatch_word);
	case WAIT:
		wait();
		return dispatch_word;
	default:
		invalid_jump(boxer_stage_0f_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to WAIT on list 4, with a random direction (step_index, from boxer_stage_0f_set_up_data)
   and wait (timer, from boxer_stage_0f_step_state_0_start_timer). 'rng_taps' the random number generator's taps,
   handed back (the original's D1). */
uint32_t boxer_stage_0f::set_up(uint32_t rng_taps)
{
	uint32_t random = 0;
	bool zero = false;

	object->substate += 2u;
	object->list_index = 4u;
	cycles(50);
	random = rng(rng_taps, zero);
	object->step_index = boxer_stage_0f_set_up_data[random & 0xFu];
	cycles(48);
	random = rng(rng_taps, zero);
	object->timer = boxer_stage_0f_step_state_0_start_timer[random & 0xFu];
	cycles(46);
	return rng_taps;
}

/* Counts its wait down; at its end, moves on to RUN (LAUNCH) with its animation
   (boxer_stage_0f_init_anim_anim_table). */
void boxer_stage_0f::wait(void)
{
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = LAUNCH;
	cycles(50);
	anim::interpreter(rom_pointer(boxer_stage_0f_init_anim_anim_table_ADDRESS), object);
}

/* RUN by its substate (the launch, then the flight); every eighth frame (staggered by count) culls it off
   screen; then animates it and hands it to the cull service. 'dispatch_word' the substate table's entry, then the
   word its handler leaves (the original's D1). */
uint32_t boxer_stage_0f::run(uint32_t dispatch_word, uint8_t count)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, boxer_stage_0f_run_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case LAUNCH:
		dispatch_word = launch(dispatch_word);
		break;
	case FLY:
		fly();
		break;
	default:
		invalid_jump(boxer_stage_0f_run_table_ADDRESS + (int16_t)dispatch_word);
	}
	const uint8_t frame = (frame_number + count) & 7u;
	cycles((frame != 0u) ? 34 : 32);
	if (frame == 0u)
	{
		cycles(18);
		cull_offscreen(object);
	}
	return obj_anim_advance_and_cull_service(dispatch_word, object);
}

/* Moves on to FLY with a random vel_y (boxer_stage_0f_launch_data) and its direction's vel_x and
   accel_x. 'rng_taps' the random number generator's taps, handed back (the original's D1). */
uint32_t boxer_stage_0f::launch(uint32_t rng_taps)
{
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(rng_taps, zero);
	object->vel_y = boxer_stage_0f_launch_data[(random & 0xEu) / 2u];
	const uint16_t direction_x2 = (uint16_t)(object->step_index * 2u);
	object->vel_x = boxer_stage_0f_step_state_2_start_vel_x[direction_x2 / 2u];
	object->accel_x = boxer_stage_0f_step_state_2_start_accel_x[direction_x2 / 2u];
	cycles(106);
	return rng_taps;
}

/* Flies: vel_y grows by 6 (and, the original's, jumps to 0x400 once it is 0x300 or more, compared unsigned),
   vel_x falls by accel_x; each moves its position (16.16). */
void boxer_stage_0f::fly(void)
{
	uint16_t vel_y = (uint16_t)(object->vel_y + 6u);

	cycles((vel_y < 0x300u) ? 38 : 36);
	if (vel_y >= 0x300u)
	{
		vel_y = 0x400u;
		cycles(8);
	}
	object->vel_y = vel_y;
	AT32(object->pos_y, -2) += (uint32_t)(int16_t)vel_y << 8;
	const uint16_t vel_x = (uint16_t)(object->vel_x - object->accel_x);
	object->vel_x = vel_x;
	AT32(object->pos_x, -2) += (uint32_t)(int16_t)vel_x << 8;
	cycles(168);
}
