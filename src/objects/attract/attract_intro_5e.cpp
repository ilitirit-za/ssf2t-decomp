/**
 *    Name:        objects/attract/attract_intro_5e.cpp
 *    Description: the attract intro's object of type 0x5E (class 0x08): an animated creature that cries at
 *                 random (one frame in sixteen) for 0x80 frames
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05C862's table), called by the class-0x08 object loop: init, run, free. 'count' the loop's
   count, whose parity with the frame's says on which frames it animates. 'unused' unused word (the original's D0).
   'jump_offset' step's jump-table offset handed on (the original's D1). 'kept_word' word the random cry keeps (the
   original's D2). 'third' sound request's third word, kept around the cry (the original's D3). 'kept_pointer' pointer
   word the random cry keeps (the original's A4). */
void attract_intro_5e::step(uint32_t unused, uint8_t count, uint32_t &jump_offset, uint32_t &kept_word, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, attract_intro_5e_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj_types_5e_6c_free();
		return;
	case INIT:
		init();
		return;
	case RUN:
		run(count, jump_offset, kept_word, third, kept_pointer);
		return;
	default:
		invalid_jump(attract_intro_5e_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT: faces by its spawn parameter, lasts 0x80 frames, with its animation by its variant. */
void attract_intro_5e::init(void)
{
	object->state += 2u;
	object->facing = object->spawn_param;
	object->timer = 0u;
	object->timer_b = 0x80u;
	object->plane_sel = 0xFFu;
	cycles(98);
	anim::install(object->variant, rom_pointer(attract_intro_5e_init_anim_table_ADDRESS), object);
}

/* State RUN, by its substate (a table of one entry, which leads to the code right after it): cry_or_animate.
   'jump_offset' step's jump-table offset handed on (the original's D1). 'kept_word' word the random cry keeps (the
   original's D2). 'third' sound request's third word, kept around the cry (the original's D3). 'kept_pointer'
   pointer word the random cry keeps (the original's A4). */
void attract_intro_5e::run(uint8_t count, uint32_t &jump_offset, uint32_t &kept_word, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t substate = object->substate;
	set_low_word(jump_offset, attract_intro_5e_step_state_2_table[substate / 2u]);

	cycles(40);
	switch (substate)
	{
	case CRY_OR_ANIMATE:
		break;
	default:
		invalid_jump(attract_intro_5e_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cry_or_animate(count, jump_offset, kept_word, third, kept_pointer);
}

/* Substate CRY_OR_ANIMATE: cries at random (one frame in sixteen); otherwise counts its time down (at its end
   it is done) and animates and is drawn on every other frame. 'frame_slot' random taps, then the frame slot and
   class dispatch word (the original's D1). 'kept_word' word the random cry keeps (the original's D2). 'third' sound
   request's third word, kept around the cry (the original's D3). 'kept_pointer' pointer word the random cry keeps
   (the original's A4). */
void attract_intro_5e::cry_or_animate(uint8_t count, uint32_t &frame_slot, uint32_t &kept_word, uint32_t &third, uint32_t &kept_pointer)
{
	if (random_cry(0xFu, frame_slot, kept_word, third, kept_pointer))
		return;

	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (ran_out)
	{
		object->state += 2u;
		cycles(16);
	}
	const bool this_frame = ((frame_number ^ count) & 1u) != 0u;
	cycles(this_frame ? 32 : 34);
	if (this_frame)
	{
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(object, frame_slot, ignored);
		cycles(10);
		frame_slot = obj_class_dispatch(frame_slot);
		return;
	}
	cycles(16);
}
