/**
 *    Name:        objects/select/select_obj_1e.cpp
 *    Description: the select screen's object of type 0x1E (class 0x08): a character's animation, set up by its
 *                 variant (the players' choices, its own, or a fixed one), then drawn
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x031272's table), called by the class-0x08 object loop: init, draw (screen_object's:
   the original has its own copy), free (the shared obj8_free_tail_b). 'loop_word' the object loop's cleared word,
   unused (the original's D0). 'result_word' the word whose low half its state leaves (the original's D1).
   'kept_pointer' the pointer the character animations leave (the original's A4). */
void select_obj_1e::step(uint32_t loop_word, uint32_t &result_word, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;
	uint32_t dispatch_word = select_obj_1e_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj8_free_tail_b();
		break;
	case INIT:
		init(dispatch_word, kept_pointer);
		break;
	case DRAW:
		dispatch_word = draw(dispatch_word);
		break;
	default:
		invalid_jump(select_obj_1e_step_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(result_word, dispatch_word);
}

/* State INIT, by its variant (0x031286's table): player 1's or player 2's character's animation (two ways
   each), its own (by its spawn parameter, two copies with their own tables), or a fixed one (two copies).
   'result_word' the word whose low half the animation leaves (the original's D1). 'kept_pointer' the pointer the
   character animations leave (the original's A4). */
void select_obj_1e::init(uint32_t &result_word, uint32_t &kept_pointer)
{
	const uint16_t variant = object->variant;
	uint32_t dispatch_word = select_obj_1e_step_state_0_table[variant / 2u];

	cycles(40);
	switch (variant)
	{
	case PLAYER_1_A:
		char_anim_p1_a(dispatch_word, kept_pointer);
		break;
	case PLAYER_1_B:
		char_anim_p1_b(dispatch_word, kept_pointer);
		break;
	case PLAYER_2_A:
		char_anim_p2_a(dispatch_word, kept_pointer);
		break;
	case PLAYER_2_B:
		char_anim_p2_b(dispatch_word, kept_pointer);
		break;
	case OWN:
		dispatch_word = char_anim_own(dispatch_word, object);
		break;
	case OWN_B:
		dispatch_word = select_obj_1e_char_anim_own(dispatch_word);
		break;
	case FIXED:
		dispatch_word = obj_anim_install_and_cull(dispatch_word, object);
		break;
	case FIXED_B:
		dispatch_word = select_obj_1e_obj_anim_install_and_cull(dispatch_word);
		break;
	default:
		invalid_jump(select_obj_1e_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(result_word, dispatch_word);
}
