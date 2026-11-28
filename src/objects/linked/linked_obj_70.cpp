/**
 *    Name:        objects/linked/linked_obj_70.cpp
 *    Description: the linked game's object of type 0x70: a picture by the board (and its variant), animated
 *                 while the scene's cue is 2
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x061438), called by the object loop: its init, its run, and its end. 'loop_word' the object
   loop's zeroed word, unused (the original's D0). 'frame_slot' the state table's word, then the frame slot the
   handler leaves (the original's D1). */
uint32_t linked_obj_70::step(uint32_t loop_word, uint32_t frame_slot)
{
	const uint16_t state = object->state;

	frame_slot = (frame_slot & ~0xFFFFu) | linked_obj_70_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(frame_slot);
	case RUN:
		return run(frame_slot);
	case FREE:
	case FREE_6:
		obj_types_70_71_free();
		return frame_slot;
	default:
		invalid_jump(linked_obj_70_step_table_ADDRESS + (int16_t)frame_slot);
	}
}

/* Puts it in draw list 6, its animation the board's (twice the board, one more for a non-zero variant), and
   runs. */
uint32_t linked_obj_70::init(uint32_t frame_slot)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 6u;
	object->palette_override = 0u;

	uint32_t anim_index = (uint8_t)(link_board_id * 2u);
	cycles((object->variant == 0u) ? 102 : 100);
	if (object->variant != 0u)
	{
		anim_index = (uint8_t)(anim_index + 1u);
		cycles(4);
	}
	cycles(26);
	anim::install(anim_index, rom_pointer(linked_obj_70_init_anim_table_ADDRESS), object);
	return run(frame_slot);
}

/* Animates while the scene's cue is 2, and draws. */
uint32_t linked_obj_70::run(uint32_t frame_slot)
{
	cycles((scene_cue != 2u) ? 26 : 24);
	if (scene_cue == 2u)
	{
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(object, frame_slot, ignored);
	}
	cycles(10);
	return obj_class_dispatch(frame_slot);
}
