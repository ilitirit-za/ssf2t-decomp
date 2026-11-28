/**
 *    Name:        objects/hud/credit_display_72.cpp
 *    Description: the object of type 0x72: a credit display, an animation drawn by its class's loop
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0623E4): init, draw and its end (the code types 0x72 and 0x74 share). 'loop_word' the object
   loop's word (0), unused (the original's D0). 'frame_word' the state table's word, then the frame word its handler
   leaves (the original's D1). */
uint32_t credit_display_72::step(uint32_t loop_word, uint32_t frame_word)
{
	const uint16_t state = object->state;

	frame_word = (frame_word & ~0xFFFFu) | credit_display_72_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(frame_word);
	case DRAW:
		return draw(frame_word);
	case FREE:
		obj_types_72_74_free();
		return frame_word;
	default:
		invalid_jump(credit_display_72_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves on to DRAW, sets its plane and list, installs its animation and draws. 'frame_word' the frame word handed to
   the draw dispatch (the original's D1). */
uint32_t credit_display_72::init(uint32_t frame_word)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 6u;
	cycles(74);
	anim::install_resolved(rom_pointer(credit_display_72_init_anim_record_ADDRESS), object);
	return draw(frame_word);
}

/* Draws it: its class's dispatch. 'frame_word' the frame word handed to the draw dispatch (the original's D1). */
uint32_t credit_display_72::draw(uint32_t frame_word)
{
	cycles(10);
	return obj_class_dispatch(frame_word);
}
