/**
 *    Name:        objects/attract/start_screen_obj_53.cpp
 *    Description: the start screen's object of type 0x53 (class 0x08), at (0x120, 0x60) in region 0, elsewhere
 *                 at (0x10D, 0x61) with an animation of its own, or not at all; variant 1 waits a frame unseen
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06C450's table), called by the class-0x08 object loop: init, animate (the shared
   obj_anim_advance_and_cull's code at its own place, which takes two cycles less), free. 'unused' unused word (the
   original's D0). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t start_screen_obj_53::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, start_screen_obj_53_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_offset);
	case ANIMATE:
		return start_screen_obj_53_obj_anim_advance_and_cull(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(start_screen_obj_53_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* State INIT, by its substate: sets up, then (variant 1) waits. 'jump_offset' step's jump-table offset handed on and
   back (the original's D1). */
uint32_t start_screen_obj_53::init(uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, start_screen_obj_53_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		return set_up(jump_offset);
	case WAIT:
		wait();
		return jump_offset;
	default:
		invalid_jump(start_screen_obj_53_step_state_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Substate SET_UP: placed at (0x120, 0x60) on list 4; outside region 0, at (0x10D, 0x61) on list 2 with its
   third animation if the object record 0x7D40 bytes before its own has its word unk0e set, otherwise freed
   at once. Variant 1 waits a frame with its first animation; the others animate with the second at once.
   'jump_offset' jump offset word handed to the advance and cull (the original's D1). */
uint32_t start_screen_obj_53::set_up(uint32_t jump_offset)
{
	/* Places it by the region; false when it is freed. */
	const auto place_by_region = [&](uint32_t &anim_record) {
		cycles((region == 0u) ? 126 : 124);
		if (region == 0u)
			return true;
		const ram_ptr<struct object> other = pointer_to(address_of(object) - 0x7D40u);
		cycles((other->unk0e != 0u) ? 22 : 20);
		if (other->unk0e == 0u)
		{
			object->state = FREE;
			object->substate = 0u;
			cycles(48);
			return false;
		}
		object->pos_x = 0x10D;
		object->pos_y = 0x61;
		anim_record = start_screen_obj_53_step_state_0_start_anim_record_3_ADDRESS;
		object->list_index = 2u;
		cycles(56);
		return true;
	};

	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		object->substate += 2u;
		object->list_index = 4u;
		object->plane_sel = 0xFFu;
		object->timer = 0u;
		object->timer_b = 1u;
		object->pos_x = 0x120;
		object->pos_y = 0x60;
		uint32_t anim_record = start_screen_obj_53_step_state_0_start_anim_record_ADDRESS;
		if (!place_by_region(anim_record))
			return jump_offset;
		cycles(10);
		anim::install_resolved(rom_pointer(anim_record), object);
		return jump_offset;
	}
	object->state += 2u;
	object->substate = 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 4u;
	object->pos_x = 0x120;
	object->pos_y = 0x60;
	uint32_t anim_record = start_screen_obj_53_step_state_0_start_anim_record_2_ADDRESS;
	if (!place_by_region(anim_record))
		return jump_offset;
	cycles(20);
	anim::install_resolved(rom_pointer(anim_record), object);
	cycles(10);
	return start_screen_obj_53_obj_anim_advance_and_cull(jump_offset);
}

/* Substate WAIT: at the wait's end, animates. (Its test's cycles are the other way round from the others'
   count downs: the original's branch is the other way.) */
void start_screen_obj_53::wait(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 26 : 24);
	if (ran_out)
	{
		object->state += 2u;
		cycles(32);
		return;
	}
	cycles(16);
}

/* State FREE: frees its slot. */
void start_screen_obj_53::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
