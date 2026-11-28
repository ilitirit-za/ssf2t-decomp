/**
 *    Name:        objects/linked/linked_obj_8b.cpp
 *    Description: the linked game's object of type 0x8B: three pictures of the linked matches by its variant
 *                 (each with its own state table): the match's number, a word over the round's winner, and a
 *                 still one
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The variant handler (0x06A5D6), called by the object loop: each variant's state handler. 'loop_word' the object
   loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). */
uint32_t linked_obj_8b::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);

	set_low_word(dispatch_word, linked_obj_8b_step_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
		return variant_0_step(dispatch_word);
	case 2:
		return variant_2_step(dispatch_word);
	case 4:
		return variant_4_step(dispatch_word);
	default:
		invalid_jump(linked_obj_8b_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 0's states (0x06A5EA): the match's number. 'dispatch_word' variant 0's state table entry, then the word
   its handler leaves (the original's D1). */
uint32_t linked_obj_8b::variant_0_step(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, linked_obj_8b_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return variant_0_init(dispatch_word);
	case DRAW:
		return draw(dispatch_word);
	case FREE:
	case FREE_6:
		free();
		return dispatch_word;
	default:
		invalid_jump(linked_obj_8b_step_variant_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* At x 0xC0, y 0xB4: with a positive match limit and at least two matches played, the animation of the
   match count less 2 (from the second table in region 6), and draws; otherwise it frees itself. 'kept_word' the word
   scratch handed on to the drawing (the original's D1). */
uint32_t linked_obj_8b::variant_0_init(uint32_t kept_word)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0xC0;
	object->pos_y = 0xB4;

	const uint8_t limit = linked_match_limit;
	cycles((int8_t)limit < 0 ? 86 : 88);
	if ((int8_t)limit < 0)
	{
		free();
		return kept_word;
	}
	cycles((limit == 0u) ? 10 : 12);
	if (limit == 0u)
	{
		free();
		return kept_word;
	}
	const uint8_t match = linked_match_count - 2u;
	cycles((int8_t)match < 0 ? 26 : 28);
	if ((int8_t)match < 0)
	{
		free();
		return kept_word;
	}

	uint32_t anim_table = linked_obj_8b_step_variant_0_init_anim_table_ADDRESS;
	cycles((region != 6u) ? 34 : 32);
	if (region == 6u)
	{
		anim_table = linked_obj_8b_step_variant_0_init_anim_table_2_ADDRESS;
		cycles(8);
	}
	cycles(18);
	anim::install(match, rom_pointer(anim_table), object);
	return draw(kept_word);
}

/* Variant 2's states (0x06A642): a word over the round's winner. 'dispatch_word' variant 2's state table entry, then
   the word its handler leaves (the original's D1). */
uint32_t linked_obj_8b::variant_2_step(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, linked_obj_8b_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_2_init();
		return dispatch_word;
	case ANIMATE:
		return linked_obj_8b_obj_anim_advance_and_cull(dispatch_word);
	case FREE:
	case FREE_6:
		free();
		return dispatch_word;
	default:
		invalid_jump(linked_obj_8b_step_variant_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Over the round's winner (x 0x38, y 0x18; player 2's at x 0x148 when round_winner is 2), on board 0 and a
   human winner only, and with a match limit: its animation (from the second record in region 6), undrawn
   this frame; but not when the limit is positive, this is the last match (count limit - 1) and round_winner
   is 1. Otherwise it frees itself. */
void linked_obj_8b::variant_2_init(void)
{
	const auto install = [&] {
		uint32_t anim_record = linked_obj_8b_step_variant_2_init_anim_record_ADDRESS;
		cycles((region != 6u) ? 34 : 32);
		if (region == 6u)
		{
			anim_record = linked_obj_8b_step_variant_2_init_anim_record_2_ADDRESS;
			cycles(8);
		}
		cycles(10);
		anim::install_resolved(rom_pointer(anim_record), object);
	};

	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0x38;
	object->pos_y = 0x18;
	ram_ptr<struct player> winner = players[PLAYER_1];
	cycles((round_winner != 2u) ? 98 : 96);
	if (round_winner == 2u)
	{
		object->pos_x = 0x148;
		winner = players[PLAYER_2];
		cycles(24);
	}
	cycles((winner->human_controlled == 0u) ? 22 : 20);
	if (winner->human_controlled == 0u)
	{
		free();
		return;
	}
	cycles((link_board_id != 0u) ? 22 : 20);
	if (link_board_id != 0u)
	{
		free();
		return;
	}

	const uint8_t limit = linked_match_limit;
	cycles((limit == 0u) ? 22 : 24);
	if (limit == 0u)
	{
		free();
		return;
	}
	cycles((int8_t)limit < 0 ? 10 : 8);
	if ((int8_t)limit < 0)
	{
		install();
		return;
	}
	cycles(((uint8_t)(limit - 1u) != linked_match_count) ? 26 : 24);
	if ((uint8_t)(limit - 1u) != linked_match_count)
	{
		install();
		return;
	}
	cycles((round_winner == 1u) ? 26 : 28);
	if (round_winner == 1u)
	{
		free();
		return;
	}
	install();
}

/* Variant 4's states (0x06A6C6): a still picture. 'dispatch_word' variant 4's state table entry, then the word its
   handler leaves (the original's D1). */
uint32_t linked_obj_8b::variant_4_step(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, linked_obj_8b_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		variant_4_init();
		return dispatch_word;
	case DRAW:
		return draw(dispatch_word);
	case FREE:
	case FREE_6:
		free();
		return dispatch_word;
	default:
		invalid_jump(linked_obj_8b_step_variant_4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on and puts it in draw list 0 at x 0xC0, y 0x10 with its animation, undrawn this frame. */
void linked_obj_8b::variant_4_init(void)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	object->pos_x = 0xC0;
	object->pos_y = 0x10;
	cycles(98);
	anim::install_resolved(rom_pointer(linked_obj_8b_step_variant_4_init_anim_record_ADDRESS), object);
}

/* Draws it: variants 0 and 4's drawing (the original has it once for each). 'kept_word' the word scratch handed on
   to the drawing (the original's D1). */
uint32_t linked_obj_8b::draw(uint32_t kept_word)
{
	cycles(10);
	return obj_class_dispatch(kept_word);
}

/* Frees it: every variant's end (0x06A702). */
void linked_obj_8b::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
