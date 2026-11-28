/**
 *    Name:        objects/select/select_obj_4e.cpp
 *    Description: the select screen's object of type 0x4E (class 0x08): a character's face frame, whose states
 *                 are the shared face_bring_up and face_frame
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x031142's table), called by the class-0x08 object loop: bring up, frame, free (the
   shared obj8_free_tail_b). 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word'
   the state table's entry, then the word its handler leaves (the original's D1). */
uint32_t select_obj_4e::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | select_obj_4e_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj8_free_tail_b();
		return dispatch_word;
	case BRING_UP:
		return face_bring_up(dispatch_word);
	case FRAME:
		return face_frame(dispatch_word);
	default:
		invalid_jump(select_obj_4e_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}
