/**
 *    Name:        objects/linked/linked_obj_84.cpp
 *    Description: the linked game's object of type 0x84: a part of a slot (linked_slots_79 spawns it), a still
 *                 picture by the region
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0640D4), called by the object loop: its init, its drawing (until the scene's cue
   3), and its end. 'loop_word' the object loop's zeroed word, unused (the original's D0). 'jump_word' the state
   table's word, then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_84::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_84_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_word);
	case DRAW:
		return obj_cull_unless_mode_3(jump_word);
	case FREE:
	case FREE_6:
		obj_types_77_86_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_84_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* From the frame after its spawn: 0x58 above the slot (outside region 0, 0x10 right and only 0x38 above),
   palette 0xF for a non-zero variant in region 0, the region's animation (0x064138), and draws. 'dispatch_word' the
   state table's word, handed back while waiting, its high word kept with the region's offset (the original's D1). */
uint32_t linked_obj_84::init(uint32_t dispatch_word)
{
	if (linked_objects::before_trigger(my.trigger_frame))
		return dispatch_word;
	object->state += 2u;
	object->pos_x = object->pos_x;    /* (the original adds a zero offset: it writes pos_x back as it was) */
	object->pos_y -= 0x58u;

	cycles((region == 0u) ? 78 : 76);
	if (region == 0u)
	{
		cycles((object->variant == 0u) ? 22 : 20);
		if (object->variant != 0u)
		{
			object->palette_override = 1u;
			object->palette = 0xFu;
			cycles(32);
		}
	}
	else
	{
		object->pos_x += 0x10u;
		object->pos_y += 0x20u;
		cycles(50);
	}
	uint32_t region_x2 = dispatch_word;
	set_low_word(region_x2, region * 2u);
	cycles(40);
	anim::install_resolved(rom_pointer(PROGRAM32(linked_obj_84_init_anim_record_ADDRESS + (int16_t)region_x2)), object);
	cycles(10);
	return obj_cull_unless_mode_3(region_x2);
}
