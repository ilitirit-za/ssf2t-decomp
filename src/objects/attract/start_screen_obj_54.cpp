/**
 *    Name:        objects/attract/start_screen_obj_54.cpp
 *    Description: the start screen's object of type 0x54 (class 0x08): a still picture at (0x120, 0xB0) on
 *                 list 6
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06CB42's table), called by the class-0x08 object loop: init, draw (screen_object's:
   the original has its own copy), free. 'unused' unused word (the original's D0). 'jump_offset' step's jump-table
   offset, handed on as the paint count (the original's D1). */
uint32_t start_screen_obj_54::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	jump_offset = (jump_offset & ~0xFFFFu) | start_screen_obj_54_step_table[state / 2u];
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
		invalid_jump(start_screen_obj_54_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT: placed at (0x120, 0xB0) on list 6 with its animation, and drawn. */
uint32_t start_screen_obj_54::init(uint32_t paint_count)
{
	object->state += 2u;
	object->list_index = 6u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0x120;
	object->pos_y = 0xB0;
	cycles(108);
	anim::install_resolved(rom_pointer(start_screen_obj_54_init_anim_record_ADDRESS), object);
	return draw(paint_count);
}

/* State FREE: frees its slot. */
void start_screen_obj_54::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
