/**
 *    Name:        objects/ending/ending_sagat_6e.cpp
 *    Description: the object of type 0x6E (class 0x08): Sagat's ending piece, a picture that installs its palette and
 *                 animation, animates and is freed
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x06BAA6: installs its
   palette (variant 0's), list index and animation by its variant (its own copy of obj_palette_and_anim_install_a), animates and draws, and frees
   its slot. 'loop_word' the object loop's word (0), unused (the original's D0). 'frame_word' the state table's word,
   then the frame word its handler leaves (the original's D1). */
void ending_sagat_6e::step(uint32_t loop_word, uint32_t &frame_word, uint32_t &spent_page)
{
	const uint16_t state = object->state;

	frame_word = (frame_word & ~0xFFFFu) | ending_sagat_6e_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		ending_sagat_6e_obj_palette_and_anim_install_a(frame_word, spent_page);
		return;
	case ANIMATE:
		frame_word = ending_sagat_6e_obj_anim_advance_and_cull(frame_word);
		return;
	case FREE:
	case FREE_6:
		obj_free();
		return;
	default:
		invalid_jump(ending_sagat_6e_step_table_ADDRESS + (int16_t)frame_word);
	}
}
