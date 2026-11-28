/**
 *    Name:        objects/attract/region0_screen_98.cpp
 *    Description: the object of type 0x98 (class 0x08) of region 0's screen: after 0x3C frames, it slides in (by
 *                 variant: 0 from below, the others from above) for 0x20 frames, holds until the round intro's
 *                 phase 6 and slides back out, keeping the round intro's phases (5 and 7) in step
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* State FREE: frees its slot. */
void region0_screen_98::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x06D7F8's table), called by the class-0x08 object loop: init, run, free. 'unused' unused word
   (the original's D0). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t region0_screen_98::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, region0_screen_98_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		init();
		return jump_offset;
	case RUN:
		return run(jump_offset);
	default:
		invalid_jump(region0_screen_98_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT: waits 0x3C frames, then is placed at x 0xC0 on list 2, variant 0 below the screen (y 0xF0)
   rising at 0x200, the others above it (y -0x30) falling at 0x200, with its animation, to slide for 0x20
   frames. */
void region0_screen_98::init(void)
{
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		object->substate += 2u;
		object->timer = 0x3Cu;
		cycles(32);
		cycles(16);
		return;
	}
	const bool ran_out = timer_byte_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	object->list_index = 2u;
	object->plane_sel = 0xFFu;
	object->timer = 0x20u;
	object->pos_x = 0xC0;
	object->pos_y = 0xF0;
	object->vel_x = 0u;
	object->accel_x = 0u;
	object->accel_y = 0u;
	object->vel_y = 0xFE00u;
	cycles((object->variant == 0u) ? 198 : 196);
	if (object->variant != 0u)
	{
		object->pos_y = -0x30;
		object->vel_y = 0x200u;
		cycles(32);
	}
	cycles(18);
	anim::install_resolved(rom_pointer(region0_screen_98_init_anim_record_ADDRESS), object);
}

/* State RUN, by its substate: slides in, holds, slides out; is drawn. 'jump_offset' step's jump-table offset handed
   to the class dispatch (the original's D1). */
uint32_t region0_screen_98::run(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, region0_screen_98_step_state_2_table[substate / 2u]);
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
		invalid_jump(region0_screen_98_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(10);
	return obj_class_dispatch(jump_offset);
}

/* Substate SLIDE_IN: moves until its time runs out, then holds, with 0x20 frames for the slide out; the one from
   above (variant other than 0) moves the round intro on to its phase 5. (It turns its x speed round, which is
   0.) */
void region0_screen_98::slide_in(void)
{
	cycles(18);
	apply_friction(object);
	const bool ran_out = timer_byte_ran_out();
	cycles(ran_out ? 24 : 26);
	if (ran_out)
	{
		object->substate += 2u;
		object->timer = 0x20u;
		object->vel_x = 0u - object->vel_x;
		cycles((object->variant == 0u) ? 70 : 68);
		if (object->variant != 0u)
		{
			round_intro_phase = 5u;
			cycles(16);
		}
	}
	cycles(16);
}

/* Substate HOLD: waits for the round intro's phase 6, then slides out the way it came. */
void region0_screen_98::hold(void)
{
	cycles((round_intro_phase != 6u) ? 26 : 24);
	if (round_intro_phase != 6u)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	object->vel_y = 0u - object->vel_y;
	cycles(48);
}

/* Substate SLIDE_OUT: moves until its time runs out, then is done; the one from below (variant 0) moves the round
   intro on to its phase 7. */
void region0_screen_98::slide_out(void)
{
	cycles(18);
	apply_friction(object);
	const bool ran_out = timer_byte_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	cycles((object->variant != 0u) ? 54 : 52);
	if (object->variant == 0u)
	{
		round_intro_phase = 7u;
		cycles(16);
	}
	cycles(16);
}
