/**
 *    Name:        objects/linked/linked_obj_85.cpp
 *    Description: the linked game's object of type 0x85: a part of a slot (linked_slots_79 spawns it), a
 *                 picture by the board and its variant; region 0 only
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x064150), called by the object loop: outside region 0 it frees itself; in it, its
   init, its drawing (until the scene's cue 3), and its end. 'loop_word' the object loop's zeroed word, unused (the
   original's D0). 'jump_word' the state table's word, then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_85::step(uint32_t loop_word, uint32_t jump_word)
{
	cycles((region != 0u) ? 22 : 24);
	if (region == 0u)
	{
		const uint16_t state = object->state;

		jump_word = (jump_word & ~0xFFFFu) | linked_obj_85_step_table[state / 2u];
		cycles(40);
		switch (state)
		{
		case INIT:
			return init(jump_word);
		case DRAW:
			return obj_cull_unless_mode_3(jump_word);
		case FREE:
		case FREE_6:
			break;
		default:
			invalid_jump(linked_obj_85_step_table_ADDRESS + (int16_t)jump_word);
		}
	}
	obj_types_77_86_free();
	return jump_word;
}

/* From the frame after its spawn: 0x10 right of the slot and 0x38 above, the animation of the board and
   its variant, and draws. 'dispatch_word' the state table's word, handed back while waiting, else handed to the draw
   (the original's D1). */
uint32_t linked_obj_85::init(uint32_t dispatch_word)
{
	if (linked_objects::before_trigger(my.trigger_frame))
		return dispatch_word;
	object->state += 2u;
	object->pos_x += 0x10u;
	object->pos_y -= 0x38u;
	cycles(110);
	anim::install((uint8_t)(link_board_id * 2u + object->variant), rom_pointer(linked_obj_85_init_anim_table_ADDRESS),
		object);
	cycles(10);
	return obj_cull_unless_mode_3(dispatch_word);
}
