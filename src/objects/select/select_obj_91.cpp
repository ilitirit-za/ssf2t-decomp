/**
 *    Name:        objects/select/select_obj_91.cpp
 *    Description: the select screen's object of type 0x91 (class 0x08): the stage's picture (by stage_number),
 *                 which after 0x1E frames slides in from the right, holds 0x3C frames and slides back out
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0317DE's table), called by the class-0x08 object loop: init, run, free (the shared
   obj8_free_tail_b). 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the
   state table's entry, then the word its handler leaves (the original's D1). */
uint32_t select_obj_91::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, select_obj_91_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj8_free_tail_b();
		return dispatch_word;
	case INIT:
		return init(dispatch_word);
	case RUN:
		return run(dispatch_word);
	default:
		invalid_jump(select_obj_91_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* State INIT, by its substate: sets up, then waits. 'dispatch_word' the substate table's entry, then the word its
   handler leaves (the original's D1). */
uint32_t select_obj_91::init(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, select_obj_91_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		set_up();
		return dispatch_word;
	case WAIT:
		wait();
		return dispatch_word;
	default:
		invalid_jump(select_obj_91_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Substate SET_UP: a wait of 0x1E frames. */
void select_obj_91::set_up(void)
{
	object->substate += 2u;
	object->timer = 0u;
	object->timer_b = 0x1Eu;
	cycles(48);
}

/* Substate WAIT: at the wait's end, runs, placed at (0x1D4, 0x28) moving left at 0x1800 and slowing by 0x100,
   with the stage's animation. */
void select_obj_91::wait(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	object->vel_x = 0xE800u;
	object->vel_y = 0u;
	object->accel_x = 0xFF00u;
	object->accel_y = 0u;
	object->pos_x = 0x1D4;
	object->pos_y = 0x28;
	cycles(158);
	anim::install(stage_number, rom_pointer(select_obj_91_init_anim_anim_table_ADDRESS), object);
}

/* State RUN, by its substate: slides in, holds, slides out; is drawn. 'dispatch_word' the substate table's entry,
   then the word its handler leaves (the original's D1). */
uint32_t select_obj_91::run(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, select_obj_91_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case SLIDE_IN:
		slide_in();
		break;
	case HOLD:
		hold();
		break;
	case SLIDE_OUT:
		slide_out();
		break;
	default:
		invalid_jump(select_obj_91_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Substate SLIDE_IN: moves until it stops, then holds for 0x3C frames. */
void select_obj_91::slide_in(void)
{
	cycles(18);
	apply_friction(object);
	cycles((object->vel_x != 0u) ? 22 : 20);
	if (object->vel_x == 0u)
	{
		object->substate += 2u;
		object->timer = 0u;
		object->timer_b = 0x3Cu;
		cycles(32);
	}
	cycles(16);
}

/* Substate HOLD: at the wait's end, speeds off to the left (the slowing turned round: 0x100). */
void select_obj_91::hold(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (ran_out)
	{
		object->substate += 2u;
		object->accel_x = 0x100u;
		cycles(32);
	}
	cycles(16);
}

/* Substate SLIDE_OUT: moves until it is faster than 0x1800 to the left, then is done. */
void select_obj_91::slide_out(void)
{
	cycles(18);
	apply_friction(object);
	cycles((int16_t)object->vel_x >= -0x1800 ? 26 : 24);
	if ((int16_t)object->vel_x < -0x1800)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(16);
}
