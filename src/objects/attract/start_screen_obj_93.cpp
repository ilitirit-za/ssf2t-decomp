/**
 *    Name:        objects/attract/start_screen_obj_93.cpp
 *    Description: the start screen's object of type 0x93 (class 0x08): a still picture at (0x10E, 0x62) shown
 *                 outside region 0 only, variant 1 after 0xC8 frames
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06CDF8's table), called by the class-0x08 object loop: init, draw (screen_object's:
   the original has its own copy), free. 'unused' unused word (the original's D0). 'jump_offset' step's jump-table
   offset, handed on as the paint count (the original's D1). */
uint32_t start_screen_obj_93::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, start_screen_obj_93_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_offset);
	case DRAW:
		return draw(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(start_screen_obj_93_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT: in region 0 it frees itself; variant 0 is shown at once, the others, by their substate, after
   a wait. 'jump_offset' step's jump-table offset, handed on as the paint count (the original's D1). */
uint32_t start_screen_obj_93::init(uint32_t jump_offset)
{
	cycles((region == 0u) ? 22 : 24);
	if (region == 0u)
	{
		free();
		return jump_offset;
	}
	cycles((object->variant == 0u) ? 22 : 20);
	if (object->variant == 0u)
		return show(jump_offset);

	const uint16_t substate = object->substate;
	set_low_word(jump_offset, start_screen_obj_93_init_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		set_up();
		return jump_offset;
	case WAIT:
		return wait(jump_offset);
	default:
		invalid_jump(start_screen_obj_93_init_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Substate SET_UP: a wait of 0xC8 frames. */
void start_screen_obj_93::set_up(void)
{
	object->substate += 2u;
	object->timer = 0xC8u;
	cycles(48);
}

/* Substate WAIT: at the wait's end, it is shown. 'paint_count' word handed to the show as the paint count (the
   original's D1). */
uint32_t start_screen_obj_93::wait(uint32_t paint_count)
{
	const bool ran_out = timer_byte_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return paint_count;
	}
	return show(paint_count);
}

/* Placed at (0x10E, 0x62) with its animation, to be drawn from now on, and drawn. (The original has it
   twice: in init and in its wait.) */
uint32_t start_screen_obj_93::show(uint32_t paint_count)
{
	object->state += 2u;
	object->pos_x = 0x10E;
	object->pos_y = 0x62;
	object->substate = 0u;
	cycles(90);
	anim::install_resolved(rom_pointer(start_screen_obj_93_init_anim_record_ADDRESS), object);
	return draw(paint_count);
}

/* State FREE: frees its slot. */
void start_screen_obj_93::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
