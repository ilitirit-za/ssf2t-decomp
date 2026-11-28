/**
 *    Name:        objects/linked/linked_obj_7a.cpp
 *    Description: the linked game's object of type 0x7A: seven pictures by its variant (each with its own state
 *                 table: an init, the drawing and the end), still ones, the players' slots, one by the region
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The variant handler (0x065FD6), called by the object loop: each variant's state handler. 'loop_word' the object
   loop's zeroed word, unused (the original's D0). 'jump_word' the variant table's word, then what the handler it
   runs leaves (the original's D1). */
uint32_t linked_obj_7a::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint32_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(jump_word, linked_obj_7a_step_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
		return variant_0_step(jump_word);
	case 2:
		return variant_2_step(jump_word);
	case 4:
		return variant_4_step(jump_word);
	case 6:
		return variant_6_step(jump_word);
	case 8:
		return variant_8_step(jump_word);
	case 10:
		return variant_a_step(jump_word);
	case 12:
		return variant_c_step(jump_word);
	default:
		invalid_jump(linked_obj_7a_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 0's states (0x065FF2): a still picture (obj_state_step_anim_install_a's, 0x0667EA). 'jump_word' the state
   table's word, then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_7a::variant_0_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7a_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		obj_state_step_anim_install_a(object);
		return jump_word;
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_75_7a_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7a_step_variant_0_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 2's states (0x066022): a still picture (0x066850). 'jump_word' the state table's word, then what the
   handler it runs leaves (the original's D1). */
uint32_t linked_obj_7a::variant_2_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7a_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		linked_obj_7a_obj_state_step_anim_install_a();
		return jump_word;
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_75_7a_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7a_step_variant_2_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 4's states (0x066052): a still picture (0x0667C2). 'jump_word' the state table's word, then what the
   handler it runs leaves (the original's D1). */
uint32_t linked_obj_7a::variant_4_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7a_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		install_still(linked_obj_7a_obj_state_step_anim_install_a_b_anim_record_ADDRESS);
		return jump_word;
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_75_7a_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7a_step_variant_4_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves on and puts it in draw list 0 with the animation `anim_record`. The original has this as copies of
   obj_state_step_anim_install_a, the same but for the animation: variant 4's (0x0667C2) and variant 0xC's
   (0x066274). */
void linked_obj_7a::install_still(uint32_t anim_record)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	cycles(66);
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* Variant 6's states (0x066082): the slot of player 1 (spawn_param 0) or player 2. 'jump_word' the state table's
   word, then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_7a::variant_6_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7a_step_variant_6_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_6_init(jump_word);
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_75_7a_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7a_step_variant_6_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Installs the animation of its player's linked slot (player 1's for spawn_param 0, else player 2's), from
   the second table outside region 0, and draws. 'dispatch_word' the state table's word, handed on to the draw
   dispatch (the original's D1). */
uint32_t linked_obj_7a::variant_6_init(uint32_t dispatch_word)
{
	object->state += 2u;
	uint32_t anim_index = players[PLAYER_1]->linked_slot;
	cycles((object->spawn_param == 0u) ? 50 : 48);
	if (object->spawn_param != 0u)
	{
		anim_index = players[PLAYER_2]->linked_slot;
		cycles(12);
	}

	uint32_t anim_table = linked_obj_7a_step_variant_6_init_anim_table_ADDRESS;
	cycles((region == 0u) ? 30 : 28);
	if (region != 0u)
	{
		anim_table = linked_obj_7a_step_variant_6_init_anim_table_2_ADDRESS;
		cycles(8);
	}
	cycles(18);
	anim::install(anim_index, rom_pointer(anim_table), object);
	return draw(dispatch_word);
}

/* Variant 8's states (0x0660BE): a picture that greys a colour of the palette. 'jump_word' the state table's word,
   then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_7a::variant_8_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7a_step_variant_8_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_8_init(jump_word);
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_75_7a_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7a_step_variant_8_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Puts it in draw list 4 with tile bank 0x8000, makes the colour at 0x900020 grey (0x333, keeping its
   brightness), installs its animation, and draws. 'dispatch_word' the state table's word, handed on to the draw
   dispatch (the original's D1). */
uint32_t linked_obj_7a::variant_8_init(uint32_t dispatch_word)
{
	object->state += 2u;
	object->list_index = 4u;
	object->plane_sel = 0xFFu;
	object->tile_bank = 0x8000u;
	io_write16(GFX_RAM_900020, (io_read16(GFX_RAM_900020) & ~0xFFFu) | 0x333u);
	cycles(134);
	anim::install_resolved(rom_pointer(linked_obj_7a_step_variant_8_init_anim_record_ADDRESS), object);
	return draw(dispatch_word);
}

/* Variant 0xA's states (0x066106): a still picture by the region. 'jump_word' the state table's word, then what the
   handler it runs leaves (the original's D1). */
uint32_t linked_obj_7a::variant_a_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7a_step_variant_a_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_a_init(jump_word);
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_75_7a_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7a_step_variant_a_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves on and puts it in draw list 0 with the region's animation, undrawn this frame. Hands back 'dispatch_word' with
   twice the region in its low word, as the original leaves it. 'dispatch_word' the word whose high word the region's
   offset keeps, handed back (the original's D1). */
uint32_t linked_obj_7a::variant_a_init(uint32_t dispatch_word)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	uint32_t region_x2 = dispatch_word;
	set_low_word(region_x2, region * 2u);
	cycles(92);
	anim::install_resolved(rom_pointer(PROGRAM32(linked_obj_7a_step_variant_a_init_anim_record_ADDRESS + (int16_t)region_x2)),
		object);
	return region_x2;
}

/* Variant 0xC's states (0x066240): a still picture (0x066274). 'jump_word' the state table's word, then what the
   handler it runs leaves (the original's D1). */
uint32_t linked_obj_7a::variant_c_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7a_step_variant_c_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		install_still(linked_obj_7a_obj_state_step_anim_install_a_c_anim_record_ADDRESS);
		return jump_word;
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_75_7a_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7a_step_variant_c_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Draws it: every variant's drawing (the original has it once for each). 'dispatch_word' the word handed to the draw
   dispatch, as it leaves it (the original's D1). */
uint32_t linked_obj_7a::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}
