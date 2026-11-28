/**
 *    Name:        objects/linked/linked_obj_78.cpp
 *    Description: the linked game's object of type 0x78: a still picture by its variant and the region
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x063CAA), called by the object loop: its init, its drawing, and its end. 'loop_word' the
   object loop's zeroed word, unused (the original's D0). 'jump_word' the state table's word, then what the handler
   it runs leaves (the original's D1). */
uint32_t linked_obj_78::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	jump_word = (jump_word & ~0xFFFFu) | linked_obj_78_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_word);
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_77_86_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_78_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Puts it in draw list 0 with the animation of its variant (from the second table outside region 0), and
   draws. 'dispatch_word' the state table's word, handed on to the draw dispatch (the original's D1). */
uint32_t linked_obj_78::init(uint32_t dispatch_word)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;

	uint32_t anim_table = linked_obj_78_init_anim_table_ADDRESS;
	cycles((region == 0u) ? 90 : 88);
	if (region != 0u)
	{
		anim_table = linked_obj_78_init_anim_table_2_ADDRESS;
		cycles(8);
	}
	cycles(18);
	anim::install(object->variant, rom_pointer(anim_table), object);
	return draw(dispatch_word);
}

/* Draws it. 'dispatch_word' the word handed to the draw dispatch, as it leaves it (the original's D1). */
uint32_t linked_obj_78::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}
