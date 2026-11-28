/**
 *    Name:        objects/attract/attract_intro_66.cpp
 *    Description: the attract intro's object of type 0x66 (class 0x08): waits 0x2B frames at (0x60, 0x70),
 *                 starts the scene's objects of types 0x1A and 0x1B, then plays its animation once
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05C08E's table), called by the class-0x08 object loop: init, animate, free. count the
   loop's count, whose parity with the frame's says on which frames it animates. 'unused' unused word (the original's
   D0). 'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). 'new_object' last
   slot the spawn was given, handed back (the original's A4). */
void attract_intro_66::step(uint32_t unused, uint8_t count, uint32_t &jump_offset, uint32_t &new_object)
{
	const uint16_t state = object->state;
	uint32_t offset = attract_intro_66_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		init(offset, new_object);
		break;
	case ANIMATE:
		offset = animate(offset, count);
		break;
	case FREE:
	case FREE_2:
		free();
		break;
	default:
		invalid_jump(attract_intro_66_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* State INIT, by its substate: sets up, then waits and starts the scene's two objects. 'jump_offset' word whose low
   half takes the step's jump-table offset (the original's D1). 'new_object' last slot the spawn was given, handed
   back (the original's A4). */
void attract_intro_66::init(uint32_t &jump_offset, uint32_t &new_object)
{
	const uint16_t substate = object->substate;
	const uint16_t offset = attract_intro_66_step_state_0_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case SET_UP:
		set_up();
		break;
	case WAIT:
		new_object = wait_then_spawn(new_object);
		break;
	default:
		invalid_jump(attract_intro_66_step_state_0_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Substate SET_UP: placed at (0x60, 0x70) on list 6 with its animation, a wait of 0x2B frames. */
void attract_intro_66::set_up(void)
{
	object->substate += 2u;
	object->list_index = 6u;
	object->pos_x = 0x60;
	object->pos_y = 0x70;
	object->plane_sel = 0xFFu;
	object->timer = 0u;
	object->timer_b = 0x2Bu;
	cycles(114);
	anim::install_resolved(rom_pointer(attract_intro_66_step_state_0_start_anim_record_ADDRESS), object);
}

/* Substate WAIT: at the wait's end, animates, and starts two of the scene's objects (class 0x0A) of the types
   0x1A and 0x1B (the second only if the first had a slot). Hands back A4: the last slot objA_alloc gave. */
uint32_t attract_intro_66::wait_then_spawn(uint32_t kept_pointer)
{
	uint32_t new_object = 0;
	new_object = kept_pointer;
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (ran_out)
	{
		object->state += 2u;
		object->substate = 0u;
		uint32_t ignored = 0;
		bool none_free = false;
		cycles(50);
		ignored = objA_alloc(new_object, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			/* (active, and the word at 0x20, its type, 0x001A) */
			mem_write8(new_object, 1u);
			mem_write8(new_object + 0x20u, 0u);
			mem_write8(new_object + 0x21u, 0x1Au);
			cycles(66);
			ignored = objA_alloc(new_object, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				mem_write8(new_object, 1u);
				mem_write8(new_object + 0x20u, 0u);
				mem_write8(new_object + 0x21u, 0x1Bu);
				cycles(48);
			}
		}
	}
	cycles(16);
	return new_object;
}

/* State ANIMATE: on every other frame, animates (at its animation's end it is done) and is drawn. 'frame_slot' frame
   slot word handed to the advance and class dispatch (the original's D1). */
uint32_t attract_intro_66::animate(uint32_t frame_slot, uint8_t count)
{
	const bool this_frame = ((frame_number ^ count) & 1u) != 0u;
	cycles(this_frame ? 32 : 34);
	if (!this_frame)
	{
		cycles(16);
		return frame_slot;
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles((int8_t)(object->anim_frame >> 8u) >= 0 ? 22 : 20);
	if ((int8_t)(object->anim_frame >> 8u) < 0)
	{
		object->state += 2u;
		cycles(16);
	}
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* State FREE: frees its slot. */
void attract_intro_66::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
