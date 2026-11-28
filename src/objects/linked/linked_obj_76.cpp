/**
 *    Name:        objects/linked/linked_obj_76.cpp
 *    Description: the linked game's object of type 0x76: a character of the slots, placed by the round and its
 *                 variant (the slot), facing by the slot's side
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x063B84), called by the object loop: its init and its drawing. 'loop_word' the object loop's
   zeroed word, unused (the original's D0). 'jump_word' the state table's word, then what the handler it runs leaves
   (the original's D1). */
uint32_t linked_obj_76::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_76_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_word);
	case DRAW:
		return draw_culled(jump_word);
	default:
		invalid_jump(linked_obj_76_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Puts it in draw list 4, facing right for an even variant, at its place by the round and the variant (the
   table 0x063BF6), with the animation of the character in its slot (slot_source_a), and draws. 'dispatch_word' the
   state table's word, handed on to the draw dispatch (the original's D1). */
uint32_t linked_obj_76::init(uint32_t dispatch_word)
{
	object->state += 2u;
	object->list_index = 4u;
	object->tile_bank = 0xA000u;
	cycles((object->variant & 1u) != 0u ? 74 : 72);
	if ((object->variant & 1u) == 0u)
	{
		object->facing = FACING_RIGHT;
		cycles(16);
	}

	const uint16_t round_x32 = (uint16_t)((uint32_t)slot_round_8 << 5);
	const uint32_t places = 0x63BF6u + round_x32;
	uint16_t variant_word = round_x32;
	set_low_byte(variant_word, object->variant);
	const uint16_t variant_x4 = (uint16_t)((uint32_t)variant_word << 2);
	object->pos_x = DATA16(places + variant_x4);
	object->pos_y = DATA16(places + 2u + variant_x4);
	object->unk0e = DATA16(places + 2u + variant_x4);
	cycles(208);
	anim::install(RAM8(slot_source_a_ADDRESS + object->variant) & 0xFu, rom_pointer(linked_obj_anim_table_ADDRESS),
		object);
	cycles(10);
	return draw_culled(dispatch_word);
}

/* Draws it, culled. 'dispatch_word' the word handed to the draw dispatch, as it leaves it (the original's D1). */
uint32_t linked_obj_76::draw_culled(uint32_t dispatch_word)
{
	cycles(10);
	return obj_cull_service(dispatch_word);
}
