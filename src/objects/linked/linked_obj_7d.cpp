/**
 *    Name:        objects/linked/linked_obj_7d.cpp
 *    Description: the linked game's object of type 0x7D: four pictures by its variant (each with its own state
 *                 table), the first of which cycles its palette
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The variant handler (0x067064), called by the object loop: each variant's state handler. 'loop_word' the object
   loop's zeroed word, unused (the original's D0). 'jump_word' the variant table's word, then what the handler it
   runs leaves (the original's D1). */
void linked_obj_7d::step(uint32_t loop_word, uint32_t &jump_word, uint32_t &copy_count)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(jump_word, linked_obj_7d_step_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
		variant_0_step(jump_word, copy_count);
		return;
	case 2:
		jump_word = variant_2_step(jump_word);
		return;
	case 4:
		jump_word = variant_4_step(jump_word);
		return;
	case 6:
		jump_word = variant_6_step(jump_word);
		return;
	default:
		invalid_jump(linked_obj_7d_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 0's states (0x06707A): a picture whose palette cycles. 'jump_word' the state table's word, then what the
   handler leaves (the original's D1). 'copy_count' the colour copy's count (0xFFFF) in its low word (the original's
   D2). */
void linked_obj_7d::variant_0_step(uint32_t &jump_word, uint32_t &copy_count)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7d_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_0_init();
		return;
	case RUN:
		jump_word = variant_0_run(copy_count);
		return;
	case FREE:
	case FREE_6:
		free();
		return;
	default:
		invalid_jump(linked_obj_7d_step_variant_0_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves on with its palette's step 0 (palette 0x11 for a non-zero spawn_param), puts it in draw list 4
   with its animation, undrawn this frame. */
void linked_obj_7d::variant_0_init(void)
{
	object->state += 2u;
	object->timer = 0u;
	cycles((object->spawn_param == 0u) ? 54 : 52);
	if (object->spawn_param != 0u)
	{
		object->palette_override = 1u;
		object->palette = 0x11u;
		cycles(32);
	}
	object->list_index = 4u;
	object->plane_sel = 0xFFu;
	cycles(50);
	anim::install_resolved(rom_pointer(linked_obj_7d_step_variant_0_init_anim_record_ADDRESS), object);
}

/* Steps its palette (by its spawn_param: linked_objects::palette_cycle), and draws. Hands back the word the draw
   dispatch leaves (the original's D1). 'copy_count' the colour copy's count (0xFFFF) in its low word (the original's D2). */
uint32_t linked_obj_7d::variant_0_run(uint32_t &copy_count)
{
	uint32_t dispatch_word = 0;
	cycles(18);
	const uint16_t count = palette_cycle(object->spawn_param, dispatch_word);
	cycles(16);
	cycles(10);
	dispatch_word = obj_class_dispatch(dispatch_word);
	set_low_word(copy_count, count);
	return dispatch_word;
}

/* Variant 2's states (0x067122): a still picture (obj_anim_install_clear_index's). 'jump_word' the state table's
   word, then what the handler it runs leaves (the original's D1). */
uint32_t linked_obj_7d::variant_2_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7d_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		obj_anim_install_clear_index(object);
		return jump_word;
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7d_step_variant_2_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 4's states (0x067152): a still picture. 'jump_word' the state table's word, then what the handler it runs
   leaves (the original's D1). */
uint32_t linked_obj_7d::variant_4_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7d_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		linked_obj_7d_obj_anim_install_clear_index();
		return jump_word;
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7d_step_variant_4_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Variant 6's states (0x067182): a still picture. 'jump_word' the state table's word, then what the handler it runs
   leaves (the original's D1). */
uint32_t linked_obj_7d::variant_6_step(uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_obj_7d_step_variant_6_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_6_init();
		return jump_word;
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7d_step_variant_6_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves on and puts it in draw list 0 with its animation, undrawn this frame. A copy of
   obj_anim_install_clear_index (the same C, at its own addresses, with its own animation). */
void linked_obj_7d::variant_6_init(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->plane_sel = 0xFFu;
	cycles(66);
	anim::install_resolved(rom_pointer(linked_obj_7d_obj_anim_install_clear_index_b_anim_record_ADDRESS), object);
}

/* Draws it: variants 2, 4 and 6's drawing (the original has it once for each). 'dispatch_word' the word handed to
   the draw dispatch, as it leaves it (the original's D1). */
uint32_t linked_obj_7d::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Frees it: every variant's end (0x0671B2). */
void linked_obj_7d::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
