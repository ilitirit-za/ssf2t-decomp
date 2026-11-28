/**
 *    Name:        objects/attract/attract_intro_6c.cpp
 *    Description: the attract intro's object of type 0x6C (class 0x08): an animated creature that waits (by its
 *                 spawn parameter), then plays its animation once, crying at random (one frame in 32)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05CCDA's table), called by the class-0x08 object loop: init, run, free. count the
   loop's count, whose parity with the frame's says on which frames it is drawn. 'unused' unused word (the original's
   D0). 'jump_offset' step's jump-table offset handed on (the original's D1). 'kept_word' word the random cry keeps
   (the original's D2). 'third' sound request's third word, kept around the cry (the original's D3). 'kept_pointer'
   pointer word the random cry keeps (the original's A4). */
void attract_intro_6c::step(uint32_t unused, uint8_t count, uint32_t &jump_offset, uint32_t &kept_word, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, attract_intro_6c_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj_types_5e_6c_free();
		return;
	case INIT:
		jump_offset = init(jump_offset);
		return;
	case RUN:
		run(count, jump_offset, kept_word, third, kept_pointer);
		return;
	default:
		invalid_jump(attract_intro_6c_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT: waits by its spawn parameter (attract_intro_6c_init_data), faces by its step index, or the other way at
   random, with its animation by its variant. 'rng_taps' the random call's taps word, handed back as the draw leaves
   it (the original's D1). */
uint32_t attract_intro_6c::init(uint32_t rng_taps)
{
	object->state += 2u;
	const uint32_t wait = attract_intro_6c_init_data[(uint8_t)(object->spawn_param * 2u) / 2u];
	object->timer = (uint8_t)(wait >> 8u);
	object->timer_b = (uint8_t)wait;
	object->plane_sel = 0xFFu;
	object->facing = object->step_index;
	bool zero = false;
	cycles(108);
	const uint32_t random = rng(rng_taps, zero);
	object->facing |= random & 1u;
	cycles(54);
	anim::install(object->variant, rom_pointer(attract_intro_6c_init_anim_table_ADDRESS), object);
	return rng_taps;
}

/* State RUN, by its substate: waits (obj_word_1e_substate_step), then cries or animates. 'jump_offset' step's
   jump-table offset handed on (the original's D1). 'kept_word' word the random cry keeps (the original's D2).
   'third' sound request's third word, kept around the cry (the original's D3). 'kept_pointer' pointer word the
   random cry keeps (the original's A4). */
void attract_intro_6c::run(uint8_t count, uint32_t &jump_offset, uint32_t &kept_word, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, attract_intro_6c_step_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case WAIT:
		obj_word_1e_substate_step(object);
		return;
	case CRY_OR_ANIMATE:
		cry_or_animate(count, jump_offset, kept_word, third, kept_pointer);
		return;
	default:
		invalid_jump(attract_intro_6c_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Substate CRY_OR_ANIMATE: cries at random (one frame in 32); otherwise animates (at its animation's end it
   is done) and is drawn on every other frame. 'frame_slot' random taps, then the frame slot and class dispatch word
   (the original's D1). 'kept_word' word the random cry keeps (the original's D2). 'third' sound request's third
   word, kept around the cry (the original's D3). 'kept_pointer' pointer word the random cry keeps (the original's
   A4). */
void attract_intro_6c::cry_or_animate(uint8_t count, uint32_t &frame_slot, uint32_t &kept_word, uint32_t &third, uint32_t &kept_pointer)
{
	if (random_cry(0x1Fu, frame_slot, kept_word, third, kept_pointer))
		return;

	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles((int8_t)(object->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(object->anim_frame >> 8u) < 0)
	{
		object->state += 2u;
		cycles(16);
	}
	const bool this_frame = ((frame_number ^ count) & 1u) != 0u;
	cycles(this_frame ? 32 : 34);
	if (this_frame)
	{
		cycles(10);
		frame_slot = obj_class_dispatch(frame_slot);
		return;
	}
	cycles(16);
}
