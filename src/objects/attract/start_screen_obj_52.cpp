/**
 *    Name:        objects/attract/start_screen_obj_52.cpp
 *    Description: the start screen's object of type 0x52 (class 0x08), at (0x120, 0xB0): variant 1 waits 0xB8
 *                 frames and fades in, the others are shown at once with an animation of their own
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06C2A2's table), called by the class-0x08 object loop: init, run, free. 'unused' unused word
   (the original's D0). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t start_screen_obj_52::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, start_screen_obj_52_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_offset);
	case RUN:
		return run(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(start_screen_obj_52_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT, by its substate: sets up, then (variant 1) waits. 'jump_offset' step's jump-table offset handed on and
   back (the original's D1). */
uint32_t start_screen_obj_52::init(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, start_screen_obj_52_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		return set_up(jump_offset);
	case WAIT:
		wait();
		return jump_offset;
	default:
		invalid_jump(start_screen_obj_52_step_state_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Substate SET_UP: placed at (0x120, 0xB0) on list 0. Variant 1 waits 0xB8 frames with its first animation
   and its palette overridden (0xC0, from which it fades in); the others are shown at once (RUN's ANIMATE)
   with the second animation, and run. 'jump_offset' jump offset word handed to the run (the original's D1). */
uint32_t start_screen_obj_52::set_up(uint32_t jump_offset)
{
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		object->substate += 2u;
		object->list_index = 0u;
		object->plane_sel = 0xFFu;
		object->palette_override = 0xFFu;
		object->palette = 0xC0u;
		object->pos_x = 0x120;
		object->pos_y = 0xB0;
		object->timer = 0u;
		object->timer_b = 0xB8u;
		cycles(146);
		anim::install_resolved(rom_pointer(start_screen_obj_52_step_state_0_start_anim_record_ADDRESS), object);
		return jump_offset;
	}
	object->state += 2u;
	object->substate = 2u;
	object->list_index = 0u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0x120;
	object->pos_y = 0xB0;
	cycles(124);
	anim::install_resolved(rom_pointer(start_screen_obj_52_step_state_0_start_anim_record_2_ADDRESS), object);
	cycles(10);
	return run(jump_offset);
}

/* Substate WAIT: at the wait's end, runs. (Its test's cycles are the other way round from the others'
   count downs: the original's branch is the other way.) */
void start_screen_obj_52::wait(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 26 : 24);
	if (ran_out)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(48);
		return;
	}
	cycles(16);
}

/* State RUN, by its substate: fades in, then animates; is drawn (obj_anim_advance_and_cull). 'jump_offset' step's
   jump-table offset handed on as the frame slot (the original's D1). */
uint32_t start_screen_obj_52::run(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, start_screen_obj_52_step_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case FADE_IN:
		return fade_in(jump_offset);
	case ANIMATE:
		return obj_anim_advance_and_cull(jump_offset, object);
	default:
		invalid_jump(start_screen_obj_52_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Substate FADE_IN: its palette down by 0x18 a frame; at 0, it animates with its own colours. Animates and
   is drawn. */
uint32_t start_screen_obj_52::fade_in(uint32_t frame_slot)
{
	const uint16_t palette = object->palette;
	object->palette = palette - 0x18u;
	cycles((palette != 0x18u) ? 30 : 28);
	if (palette != 0x18u)
		return obj_anim_advance_and_cull(frame_slot, object);
	object->palette_override = 0u;
	object->substate += 2u;
	cycles(32);
	return obj_anim_advance_and_cull(frame_slot, object);
}

/* State FREE: frees its slot. */
void start_screen_obj_52::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
