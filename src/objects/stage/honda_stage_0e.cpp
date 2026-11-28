/**
 *    Name:        objects/stage/honda_stage_0e.cpp
 *    Description: the object of type 0x0E (class 0x08): one of the drops honda_stage_09 spawns, which appears,
 *                 waits a moment, falls to a random floor and lands, animated, before it is freed
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02D09A), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). */
uint32_t honda_stage_0e::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, honda_stage_0e_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		return dispatch_word;
	case RUN:
		return run(dispatch_word);
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(honda_stage_0e_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN on list 6 with its animation (honda_stage_0e_init_anim_record). */
void honda_stage_0e::init(void)
{
	object->state += 2u;
	object->list_index = 6u;
	cycles(50);
	anim::install_resolved(rom_pointer(honda_stage_0e_init_anim_record_ADDRESS), object);
}

/* RUN by its substate, then the cull service. 'dispatch_word' the substate table's entry, then the word its handler
   leaves (the original's D1). */
uint32_t honda_stage_0e::run(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, honda_stage_0e_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case APPEAR:
		dispatch_word = appear(dispatch_word);
		break;
	case WAIT:
		dispatch_word = wait(dispatch_word);
		break;
	case FALL:
		dispatch_word = fall(dispatch_word);
		break;
	case LAND:
		dispatch_word = land(dispatch_word);
		break;
	default:
		invalid_jump(honda_stage_0e_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Animates; once the frame has a mark, moves on to WAIT, vel_y -0x80, for a random 1 to 8 frames. 'frame_word' the
   frame word the animation advance leaves, the random draw's on the way (the original's D1). */
uint32_t honda_stage_0e::appear(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_word, ignored);
	cycles((object->anim_frame == 0u) ? 22 : 20);
	if (object->anim_frame != 0u)
	{
		bool zero = false;

		object->substate += 2u;
		object->vel_y = 0xFF80u;
		cycles(50);
		const uint32_t random = rng(frame_word, zero);
		object->timer = (random & 7u) + 1u;
		cycles(24);
	}
	cycles(16);
	return frame_word;
}

/* Counts its wait down; at its end, moves on to FALL with a random floor (base_y: 0x3F less 0 to 3, also handed back
   in the low word of 'base_y', the original's D1). */
uint32_t honda_stage_0e::wait(uint32_t base_y)
{
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		bool zero = false;

		object->substate += 2u;
		cycles(34);
		const uint32_t random = rng(base_y, zero);
		set_low_word(base_y, 0x3Fu);
		set_low_word(base_y, base_y - (random & 3u));
		my.base_y = base_y;
		cycles(32);
	}
	cycles(16);
	return base_y;
}

/* Falls (vel_y falling by 0x20 a frame); at its floor (base_y) or below it, stands on it and moves on to LAND for 0xF
   frames with its landing animation (honda_stage_0e_show_anim_record). 'floor_word' low word: the floor it falls to,
   handed back (the original's D1). */
uint32_t honda_stage_0e::fall(uint32_t floor_word)
{
	const uint16_t vel_y = (uint16_t)(object->vel_y - 0x20u);

	object->vel_y = vel_y;
	AT32(object->pos_y, -2) += (uint32_t)(int16_t)vel_y << 8;
	set_low_word(floor_word, my.base_y);
	const uint16_t pos_y = object->pos_y;
	cycles((uint16_t)floor_word < pos_y ? 118 : 116);
	if ((uint16_t)floor_word < pos_y)
	{
		cycles(16);
		return floor_word;
	}
	object->substate += 2u;
	object->timer = 0xFu;
	object->pos_y = floor_word;
	cycles(62);
	anim::install_resolved(rom_pointer(honda_stage_0e_show_anim_record_ADDRESS), object);
	return floor_word;
}

/* Animates; when its time runs out, moves on to FREE. 'frame_word' the frame word the animation advance leaves (the
   original's D1). */
uint32_t honda_stage_0e::land(uint32_t frame_word)
{
	uint32_t ignored = 0;
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	cycles(10);
	anim::advance(object, frame_word, ignored);
	return frame_word;
}
