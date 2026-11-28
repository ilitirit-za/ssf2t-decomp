/**
 *    Name:        objects/select/character_portrait_2c.cpp
 *    Description: the select screen's object of type 0x2C (class 0x08): a character's portrait (its variant the
 *                 character), in palette 0x18
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0306CA's table), called by the class-0x08 object loop: init, run, free (the shared
   player_pick_by_side_free). 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word'
   the state table's entry, then the word its handler leaves (the original's D1). */
uint32_t character_portrait_2c::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | character_portrait_2c_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		player_pick_by_side_free();
		return dispatch_word;
	case INIT:
		return init(dispatch_word);
	case RUN:
		return run(dispatch_word);
	default:
		invalid_jump(character_portrait_2c_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* State INIT: its character's animation (by its variant), palette 0x18, and runs. 'kept_word' the word scratch
   handed on to the drawing (the original's D1). */
uint32_t character_portrait_2c::init(uint32_t kept_word)
{
	object->state += 2u;
	cycles(54);
	anim::install(object->variant, rom_pointer(character_portrait_2c_init_anim_table_ADDRESS), object);
	object->palette = 0x18u;
	cycles(16);
	return run(kept_word);
}

/* State RUN: in its own palette, and drawn. (For a human player's character the original clears the palette
   override again: 0 either way.) 'kept_word' the word scratch handed on to the drawing (the original's D1). */
uint32_t character_portrait_2c::run(uint32_t kept_word)
{
	object->palette_override = 0u;
	cycles((players[0]->human_controlled == 0u) ? 76 : 74);
	if (players[0]->human_controlled != 0u)
	{
		cycles((players[0]->character != object->variant) ? 34 : 32);
		if (players[0]->character == object->variant)
		{
			object->palette_override = 0u;
			cycles(16);
		}
	}
	cycles((players[1]->human_controlled == 0u) ? 22 : 20);
	if (players[1]->human_controlled != 0u)
	{
		cycles((players[1]->character != object->variant) ? 34 : 32);
		if (players[1]->character == object->variant)
		{
			object->palette_override = 0u;
			cycles(16);
		}
	}
	cycles(10);
	return obj_class_dispatch(kept_word);
}
