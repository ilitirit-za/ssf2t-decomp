/**
 *    Name:        objects/linked/linked_obj_71.cpp
 *    Description: the linked game's object of type 0x71: a picture by the slots' round, either still (variant 0)
 *                 or placed by the round and the board
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x061486), called by the object loop: its init, its drawing, and its end. 'loop_word' the
   object loop's zeroed word, unused (the original's D0). 'jump_word' the state table's word, then what the handler
   it runs leaves (the original's D1). */
uint32_t linked_obj_71::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_71_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_word);
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_70_71_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_71_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 0: moves on with the round's animation (slot_round_8), undrawn this frame. The others: place it
   by the round and the board (the table 0x0614EE; 0x90 lower with a non-zero step_index), install the
   animation of the round and the board, and draw. (The others never leave this state: the original does
   all this again each frame.) 'dispatch_word' the state table's word, handed on to the draw dispatch (the original's
   D1). */
uint32_t linked_obj_71::init(uint32_t dispatch_word)
{
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant == 0u)
	{
		object->state += 2u;
		cycles(46);
		anim::install(slot_round_8, rom_pointer(linked_obj_71_init_anim_table_ADDRESS), object);
		return dispatch_word;
	}

	const uint16_t round_x16 = (uint16_t)((uint32_t)slot_round_8 << 4);
	const uint32_t places = 0x614EEu + round_x16;
	uint16_t board_word = round_x16;
	set_low_byte(board_word, link_board_id);
	const uint16_t board_x4 = (uint16_t)((uint32_t)board_word << 2);
	object->pos_x = DATA16(places + board_x4);
	object->pos_y = DATA16(places + 2u + board_x4);
	cycles((object->step_index == 0u) ? 126 : 124);
	if (object->step_index != 0u)
	{
		object->pos_y += 0x90u;
		cycles(20);
	}
	cycles(60);
	anim::install((uint8_t)(((uint32_t)slot_round_8 << 2) + link_board_id),
		rom_pointer(linked_obj_71_init_anim_table_2_ADDRESS), object);
	cycles(10);
	return draw(dispatch_word);
}

/* Draws it. 'dispatch_word' the word handed to the draw dispatch, as it leaves it (the original's D1). */
uint32_t linked_obj_71::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}
