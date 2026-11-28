/**
 *    Name:        objects/ending/ending_cammy_3f.cpp
 *    Description: the object of type 0x3F (class 0x08): Cammy's ending piece, a picture that installs its palette and
 *                 animation, animates and is freed
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x056C64: installs its
   palette (variant 0's), list index and animation by its variant (its own copy of obj_palette_and_anim_install_a), animates and draws, and frees
   its slot. 'unused' 0 from the object loop, unused (the original's D0). 'spent_palette' the jump word, then the
   palette the install leaves or the animation's frame slot (the original's D1). */
void ending_cammy_3f::step(uint32_t unused, uint32_t &spent_palette, uint32_t &spent_page)
{
	const uint16_t state = object->state;

	spent_palette = (spent_palette & ~0xFFFFu) | ending_cammy_3f_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		ending_cammy_3f_obj_palette_and_anim_install_a(spent_palette, spent_page);
		return;
	case ANIMATE:
		spent_palette = ending_cammy_3f_obj_anim_advance_and_cull(spent_palette);
		return;
	case FREE:
	case FREE_6:
		obj_free();
		return;
	default:
		invalid_jump(ending_cammy_3f_step_table_ADDRESS + (int16_t)spent_palette);
	}
}
