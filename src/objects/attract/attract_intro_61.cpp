/**
 *    Name:        objects/attract/attract_intro_61.cpp
 *    Description: the attract intro's object of type 0x61 (class 0x08): waits 0x14 frames unseen, plays its
 *                 first animation for 0x32 frames, then its second once
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* State FREE: frees its slot. */
void attract_intro_61::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x05D7B2's table), called by the class-0x08 object loop: init, run, free. 'unused' unused word
   (the original's D0). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t attract_intro_61::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, attract_intro_61_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		return init(jump_offset);
	case RUN:
		return run(jump_offset);
	default:
		invalid_jump(attract_intro_61_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT, by its substate: sets up, then waits. 'jump_offset' step's jump-table offset handed back (the
   original's D1). */
uint32_t attract_intro_61::init(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, attract_intro_61_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		set_up();
		return jump_offset;
	case WAIT:
		wait();
		return jump_offset;
	default:
		invalid_jump(attract_intro_61_step_state_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Substate SET_UP: a wait of 0x14 frames, with its first animation. */
void attract_intro_61::set_up(void)
{
	object->substate += 2u;
	object->timer = 0u;
	object->timer_b = 0x14u;
	object->plane_sel = 0xFFu;
	cycles(70);
	anim::install(0u, rom_pointer(attract_intro_61_step_state_anim_table_ADDRESS), object);
}

/* Substate WAIT: at the wait's end, runs for 0x32 frames. */
void attract_intro_61::wait(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (ran_out)
	{
		object->timer = 0u;
		object->timer_b = 0x32u;
		object->state += 2u;
		object->substate = 0u;
		cycles(48);
	}
	cycles(16);
}

/* State RUN, by its substate: animates for its time, then plays its second animation to its end (the shared
   obj_anim_advance_state_on_sign: the original has its own copy at 0x05D828); is drawn. 'jump_offset' step's
   jump-table offset handed to the class dispatch (the original's D1). */
uint32_t attract_intro_61::run(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, attract_intro_61_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case ANIMATE:
		animate();
		break;
	case PLAY_OUT:
		obj_anim_advance_state_on_sign(object);
		break;
	default:
		invalid_jump(attract_intro_61_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(10);
	return obj_class_dispatch(jump_offset);
}

/* Substate ANIMATE: animates until its time runs out, then installs its second animation. */
void attract_intro_61::animate(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		uint32_t ignored = 0, ignored_2 = 0;
		cycles(10);
		anim::advance(object, ignored, ignored_2);
		return;
	}
	object->substate += 2u;
	cycles(38);
	anim::install(1u, rom_pointer(attract_intro_61_step_state_anim_table_ADDRESS), object);
}
