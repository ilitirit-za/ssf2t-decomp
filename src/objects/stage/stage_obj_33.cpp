/**
 *    Name:        objects/stage/stage_obj_33.cpp
 *    Description: the stage object of type 0x33: a piece of scenery that shows its variant's animation, facing
 *                 the way it was spawned (variant 5 moved across by a random step)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x04DBF6), called by the stage objects' loop: start, draw, free. 'loop_word' the object loop's
   cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its handler
   leaves (the original's D1). */
uint32_t stage_obj_33::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | stage_obj_33_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case START:
		return start(dispatch_word);
	case DRAW:
		return draw(dispatch_word);
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(stage_obj_33_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Faces by its step_index, draws in the list its spawn parameter names and starts its
   variant's animation; variant 5 first moves across by a random entry of stage_obj_33_start_data. 'rng_taps' the
   random taps, handed back (the original's D1). */
uint32_t stage_obj_33::start(uint32_t rng_taps)
{
	object->state += 2u;
	object->facing = object->step_index;
	object->list_index = object->spawn_param;
	cycles((object->variant != 5u) ? 82 : 80);
	if (object->variant == 5u)
	{
		uint32_t random = 0;
		bool zero = false;
		cycles(18);
		random = rng(rng_taps, zero);
		object->pos_x += stage_obj_33_start_data[(random & 0x1Eu) / 2u];
		cycles(46);
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(stage_obj_33_init_anim_table_ADDRESS), object);
	return rng_taps;
}

/* Draws while on screen (obj_cull_service). 'kept_word' the word scratch handed on to the drawing (the original's
   D1). */
uint32_t stage_obj_33::draw(uint32_t kept_word)
{
	cycles(10);
	return obj_cull_service(kept_word);
}
