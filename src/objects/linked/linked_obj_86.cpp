/**
 *    Name:        objects/linked/linked_obj_86.cpp
 *    Description: the linked game's object of type 0x86: a part of a slot (linked_slots_79 spawns it), the
 *                 picture of the character the slot goes to
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06419E), called by the object loop: its init, its drawing (until the scene's cue
   3), and its end. 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word' the state
   table's entry, then the word its handler leaves (the original's D1). */
uint32_t linked_obj_86::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, linked_obj_86_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case DRAW:
		return obj_cull_unless_mode_3(dispatch_word);
	case INIT:
		return init(dispatch_word);
	case FREE:
	case FREE_6:
		obj_types_77_86_free();
		return dispatch_word;
	default:
		invalid_jump(linked_obj_86_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* From the frame after its spawn: 0x48 above the slot (outside region 0, 0x10 right too, and in region 6
   0x10 higher still), the animation of the character its slot goes to (slot_dest_a, by the board and its
   variant) from the region's table (0x064206), and draws. 'kept_word' the word whose high half is kept, the region
   index in its low word on the way out (the original's D1). */
uint32_t linked_obj_86::init(uint32_t kept_word)
{
	if (linked_objects::before_trigger(my.trigger_frame))
		return kept_word;
	object->state += 2u;
	object->pos_x = object->pos_x;    /* (the original adds a zero offset: it writes pos_x back as it was) */
	object->pos_y -= 0x48u;

	const uint32_t anim_index = RAM8(slot_dest_a_ADDRESS + (uint8_t)(link_board_id * 2u + object->variant));
	cycles((region == 0u) ? 128 : 126);
	if (region != 0u)
	{
		object->pos_x += 0x10u;
		cycles((region != 6u) ? 38 : 36);
		if (region == 6u)
		{
			object->pos_y -= 0x10u;
			cycles(20);
		}
	}
	uint32_t region_x2 = kept_word;
	set_low_word(region_x2, region * 2u);
	cycles(40);
	anim::install(anim_index, rom_pointer(PROGRAM32(linked_obj_86_init_anim_table_ADDRESS + (int16_t)region_x2)),
		object);
	cycles(10);
	return obj_cull_unless_mode_3(region_x2);
}
