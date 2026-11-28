/**
 *    Name:        objects/linked/linked_obj_81.cpp
 *    Description: the linked game's object of type 0x81: a part of a slot (linked_slots_79 spawns it), the
 *                 picture of the character the slot came from; region 0 only
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x063F6E), called by the object loop: outside region 0 it frees itself; in it, its
   init, its drawing (until the scene's cue 3), and its end. 'loop_word' the object loop's zeroed word, unused (the
   original's D0). 'jump_word' the state table's word, then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_81::step(uint32_t loop_word, uint32_t jump_word)
{
	cycles((region != 0u) ? 22 : 24);
	if (region == 0u)
	{
		const uint16_t state = object->state;

		set_low_word(jump_word, linked_obj_81_step_table[state / 2u]);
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
			invalid_jump(linked_obj_81_step_table_ADDRESS + (int16_t)jump_word);
		}
	}
	obj_types_77_86_free();
	return jump_word;
}

/* From the frame after its spawn: 6 left of the slot and 0x36 lower, the animation of the character in its
   slot (slot_source_a, by the board and its variant) from the table of the region (variant 0: 0x063FE0's,
   the others 0x063FF8's), and draws. 'dispatch_word' the state table's word, handed back while waiting, its high
   word kept with the region's offset (the original's D1). */
uint32_t linked_obj_81::init(uint32_t dispatch_word)
{
	if (linked_objects::before_trigger(my.trigger_frame))
		return dispatch_word;
	object->state += 2u;
	object->pos_x -= 6u;
	object->pos_y += 0x36u;

	uint32_t anim_tables = linked_obj_81_init_data_2_ADDRESS;
	cycles((object->variant == 0u) ? 86 : 84);
	if (object->variant != 0u)
	{
		anim_tables = linked_obj_81_init_data_3_ADDRESS;
		cycles(8);
	}
	const uint32_t anim_index = RAM8(slot_source_a_ADDRESS + (uint8_t)(link_board_id * 2u + object->variant));
	uint32_t region_x2 = dispatch_word;
	set_low_word(region_x2, region * 2u);
	cycles(94);
	anim::install(anim_index, rom_pointer(DATA32(anim_tables + (int16_t)region_x2)), object);
	return obj_cull_unless_mode_3(region_x2);
}
