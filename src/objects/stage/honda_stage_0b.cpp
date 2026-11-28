/**
 *    Name:        objects/stage/honda_stage_0b.cpp
 *    Description: the object of type 0x0B (class 0x08): a piece of E. Honda's stage, which animates up to a
 *                 rest, rests a random time, animates again and drops by its step_index to its floor, again
 *                 and again
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x02C336), called by the class-0x08 object loop: the start, run, and free. 'loop_word' the
   object loop's cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its
   handler leaves (the original's D1). */
uint32_t honda_stage_0b::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, honda_stage_0b_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(dispatch_word);
	case RUN:
		return run(dispatch_word);
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(honda_stage_0b_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN, its floor step_index below where it is (floor_y, also handed back in the low word of 'floor_y',
   the original's D1) and its place kept (saved_y); on list 0, or 6 when the floor is at the stage's ground or above
   it. */
uint32_t honda_stage_0b::init(uint32_t floor_y)
{
	object->state += 2u;
	set_low_word(floor_y, (uint16_t)object->pos_y);
	set_low_word(floor_y, floor_y - object->step_index);
	my.floor_y = floor_y;
	object->list_index = 0u;
	const uint16_t ground_y = stage_ground_y;
	cycles((uint16_t)floor_y < ground_y ? 94 : 92);
	if (ground_y <= (uint16_t)floor_y)
	{
		object->list_index = 6u;
		cycles(16);
	}
	my.saved_y = object->pos_y;
	cycles(36);
	return floor_y;
}

/* RUN by its substate, then the cull service. 'dispatch_word' the substate table's entry, then the word its handler
   leaves (the original's D1). */
uint32_t honda_stage_0b::run(uint32_t dispatch_word)
{
	const uint8_t substate = object->substate;

	set_low_word(dispatch_word, honda_stage_0b_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case START:
		start();
		break;
	case ANIMATE_TO_REST:
		dispatch_word = animate_to_rest(dispatch_word);
		break;
	case REST:
		rest();
		break;
	case ANIMATE_TO_DROP:
		dispatch_word = animate_to_drop(dispatch_word);
		break;
	case DROP:
		drop();
		break;
	case LAND:
		dispatch_word = land(dispatch_word);
		break;
	default:
		invalid_jump(honda_stage_0b_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	cycles(10);
	return obj_cull_service(dispatch_word);
}

/* Moves on to ANIMATE_TO_REST back at its place (saved_y, unk0e with it) with its animation by variant
   (honda_stage_0b_step_state_2_start_anim_table). */
void honda_stage_0b::start(void)
{
	object->substate += 2u;
	object->pos_y = my.saved_y;
	object->unk0e = object->pos_y;
	cycles(86);
	anim::install(object->variant, rom_pointer(honda_stage_0b_step_state_2_start_anim_table_ADDRESS), object);
}

/* Animates until the frame's mark is 1; then moves on to REST for a random time
   (honda_stage_0b_step_state_2_sub_2_data). 'frame_word' the frame word the animation advance leaves (the original's
   D1). */
uint32_t honda_stage_0b::animate_to_rest(uint32_t frame_word)
{
	cycles(((uint8_t)object->anim_frame != 1u) ? 26 : 24);
	if ((uint8_t)object->anim_frame != 1u)
	{
		uint32_t ignored = 0;

		cycles(10);
		anim::advance(object, frame_word, ignored);
		return frame_word;
	}
	bool zero = false;

	object->substate += 2u;
	cycles(34);
	const uint32_t random = rng(frame_word, zero);
	object->timer = honda_stage_0b_step_state_2_sub_2_data[random & 7u];
	cycles(46);
	return frame_word;
}

/* Counts its rest down; at its end, moves on to ANIMATE_TO_DROP, vel_y 0. */
void honda_stage_0b::rest(void)
{
	const uint8_t timer = object->timer;

	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate += 2u;
		object->vel_y = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Animates until the frame's mark is 2; then moves on to DROP. 'frame_word' the frame word the animation advance
   leaves (the original's D1). */
uint32_t honda_stage_0b::animate_to_drop(uint32_t frame_word)
{
	cycles(((uint8_t)object->anim_frame != 2u) ? 26 : 24);
	if ((uint8_t)object->anim_frame != 2u)
	{
		uint32_t ignored = 0;

		cycles(10);
		anim::advance(object, frame_word, ignored);
		return frame_word;
	}
	object->substate += 2u;
	cycles(32);
	return frame_word;
}

/* Drops (vel_y falling by 0x18 a frame, to -0x400 at most); at its floor (floor_y) or below it, moves on to
   LAND with its landing animation by variant (honda_stage_0b_step_anim_install_anim_table). */
void honda_stage_0b::drop(void)
{
	uint16_t vel_y = (uint16_t)(object->vel_y - 0x18u);

	cycles((int16_t)vel_y > -0x400 ? 38 : 36);
	if ((int16_t)vel_y <= -0x400)
	{
		vel_y = 0xFC00u;
		cycles(8);
	}
	object->vel_y = vel_y;
	AT32(object->pos_y, -2) += (uint32_t)(int16_t)vel_y << 8;
	const uint16_t pos_y = (uint16_t)object->pos_y;
	const uint16_t floor_y = my.floor_y;
	cycles((floor_y < pos_y) ? 98 : 96);
	if (floor_y < pos_y)
	{
		cycles(16);
		return;
	}
	object->substate += 2u;
	cycles(46);
	anim::install(object->variant, rom_pointer(honda_stage_0b_step_anim_install_anim_table_ADDRESS), object);
}

/* Animates; once the frame has a mark, back to START. 'frame_word' the frame word the animation advance leaves (the
   original's D1). */
uint32_t honda_stage_0b::land(uint32_t frame_word)
{
	uint32_t ignored = 0;

	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		object->substate = START;
		cycles(16);
	}
	cycles(10);
	anim::advance(object, frame_word, ignored);
	return frame_word;
}
