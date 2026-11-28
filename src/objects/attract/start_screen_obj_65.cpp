/**
 *    Name:        objects/attract/start_screen_obj_65.cpp
 *    Description: the start screen's object of type 0x65 (class 0x08): one of the legal text's two marks, placed
 *                 by start_screen_obj_12, which plays its animation once on list 4
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0504B8's table), called by the class-0x08 object loop: init, run, free (the shared
   obj_types_26_29_3e_65_free). 'unused' unused word (the original's D0). 'jump_offset' step's jump-table offset
   handed on and back (the original's D1). */
uint32_t start_screen_obj_65::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, start_screen_obj_65_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj_types_26_29_3e_65_free();
		return jump_offset;
	case INIT:
		return init(jump_offset);
	case RUN:
		return run(jump_offset);
	default:
		invalid_jump(start_screen_obj_65_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT: on list 4 with its animation, and runs. 'jump_offset' jump offset word handed to the run (the
   original's D1). */
uint32_t start_screen_obj_65::init(uint32_t jump_offset)
{
	object->state += 2u;
	object->list_index = 4u;
	object->plane_sel = 0xFFu;
	cycles(74);
	anim::install_resolved(rom_pointer(start_screen_obj_65_init_anim_record_ADDRESS), object);
	return run(jump_offset);
}

/* State RUN, by its substate (a table of one entry): plays its animation to its end, then is done
   (obj_anim_advance_state_on_sign); is drawn. 'jump_offset' step's jump-table offset handed to the class dispatch
   (the original's D1). */
uint32_t start_screen_obj_65::run(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, start_screen_obj_65_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case PLAY:
		obj_anim_advance_state_on_sign(object);
		break;
	default:
		invalid_jump(start_screen_obj_65_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(10);
	return obj_class_dispatch(jump_offset);
}
