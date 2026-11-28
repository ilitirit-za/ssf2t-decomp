/**
 *    Name:        objects/linked/linked_obj_83.cpp
 *    Description: the linked game's object of type 0x83: a part of a slot (linked_slots_79 spawns it), a
 *                 picture by where the slot goes (slot_permutation)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06407E), called by the object loop: its init, its drawing (until the scene's cue
   3), and its end. 'loop_word' the object loop's zeroed word, unused (the original's D0). 'jump_word' the state
   table's word, then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_83::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_83_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case DRAW:
		return obj_cull_unless_mode_3(jump_word);
	case INIT:
		return init(jump_word);
	case FREE:
	case FREE_6:
		obj_types_77_86_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_83_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* From the frame after its spawn: 4 right of the slot, the animation of where its slot goes (by the board
   and its variant) from the table of its variant (0: 0x064C78, the others 0x064C88), and draws. 'dispatch_word' the
   state table's word, handed back while waiting, its high bytes kept with the variant (the original's D1). */
uint32_t linked_obj_83::init(uint32_t dispatch_word)
{
	if (linked_objects::before_trigger(my.trigger_frame))
		return dispatch_word;
	object->state += 2u;
	object->pos_x += 4u;
	object->pos_y = object->pos_y;    /* (the original adds a zero offset: it writes pos_y back as it was) */

	uint32_t anim_table = linked_obj_83_init_anim_table_ADDRESS;
	uint32_t variant_word = dispatch_word;
	set_low_byte(variant_word, object->variant);
	cycles((object->variant == 0u) ? 86 : 84);
	if (object->variant != 0u)
	{
		anim_table = linked_obj_83_init_anim_table_2_ADDRESS;
		cycles(8);
	}
	const uint32_t anim_index = slot_permutation((uint8_t)(link_board_id * 2u + object->variant));
	cycles(60);
	anim::install(anim_index, rom_pointer(anim_table), object);
	cycles(10);
	return obj_cull_unless_mode_3(variant_word);
}
