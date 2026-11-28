/**
 *    Name:        objects/effects/cpu_entrance_6d.cpp
 *    Description: the object of type 0x6D, spawned by a CPU character's state at his place
 *                 (akuma_cpu_entrance_effect; he starts it through his cpu_state.entrance_object): it
 *                 waits, then plays its three animations in turn, 0x10 frames each, the last for good
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06B3D0), called by the class-0x08 object loop: start, run and its end. A4 the
   owner's opponent after init, as the original leaves A4. 'unused' unused word (the original's D0). 'jump_offset'
   word whose low half takes the step's jump-table offset (the original's D1). */
void cpu_entrance_6d::step(uint32_t unused, uint32_t &jump_offset, uint32_t &opponent_address)
{
	const uint16_t state = object->state;
	uint32_t offset = cpu_entrance_6d_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		opponent_address = init(offset);
		break;
	case RUN_TOO:
	case RUN:
		offset = run(offset);
		break;
	case FREE:
	case FREE_TOO:
		free();
		break;
	default:
		invalid_jump(cpu_entrance_6d_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Goes straight to RUN, in plane 0 and draw list 6, not started, with palette 0x1A (0x1B when the owner's
   opponent is the Dictator and his byte at +0x3B1 clear), its x 0x10 more facing left, 0x10 less
   otherwise. Variant 0 waits for its start with animation 0; the others go to x 0x280 and
   play their last animation (3) at once. 'dispatch_word' the draw dispatch's jump table word in its low word (the
   original's D1). 'opponent_address' the owner's opponent (the original's A4). */
uint32_t cpu_entrance_6d::init(uint32_t &dispatch_word)
{
	uint32_t opponent_address = 0;
	object->state = RUN;
	object->plane_sel = 0u;
	my.started = 0u;
	object->palette_override = 1u;
	object->list_index = 6u;
	object->palette = 0x1Au;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	opponent_address = (int16_t)owner->opponent;
	const uint8_t opponent_character = mem_read8(opponent_address + 0x391u);    /* (opponent->character) */
	cycles((opponent_character != CHAR_DICTATOR) ? 146 : 144);
	if (opponent_character == CHAR_DICTATOR)
	{
		const uint8_t opponent_flag = mem_read8(opponent_address + 0x3B1u);
		cycles((opponent_flag != 0u) ? 26 : 24);
		if (opponent_flag == 0u)
		{
			object->palette = 0x1Bu;
			cycles(16);
		}
	}
	uint16_t ahead = 0x10u;
	cycles((object->facing == FACING_LEFT) ? 30 : 28);
	if (object->facing != FACING_LEFT)
	{
		ahead = (uint16_t)(0u - ahead);
		cycles(4);
	}
	object->pos_x += ahead;
	uint32_t anim_index = 0u;
	cycles((object->variant != 0u) ? 38 : 36);
	if (object->variant != 0u)
	{
		object->substate = LAST;
		object->pos_x = 0x280;
		anim_index = 3u;
		cycles(62);
	}
	else
		cycles(30);
	anim::install(anim_index, rom_pointer(cpu_entrance_6d_anim_table_ADDRESS), object);
	cycles(10);
	set_low_word(dispatch_word, obj_cull_service(dispatch_word));
	return opponent_address;
}

/* The run's handler, by the substate: the wait for its start, then its animations. 'jump_offset' step's jump-table
   offset, handed on as the frame slot (the original's D1). */
uint32_t cpu_entrance_6d::run(uint32_t jump_offset)
{
	const uint8_t substate = object->substate;

	jump_offset = (jump_offset & ~0xFFFFu) | cpu_entrance_6d_step_state_2_table[substate / 2u];
	cycles(40);
	switch (substate)
	{
	case WAIT:
		return wait(jump_offset);
	case FIRST:
		return animate_then(2u, jump_offset);
	case SECOND:
		return animate_then(3u, jump_offset);
	case LAST:
		return cpu_entrance_6d_obj_anim_advance_and_cull_service(jump_offset);
	default:
		invalid_jump(cpu_entrance_6d_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Moves on to the next substate with animation anim_index, for 0x10 frames. */
uint32_t cpu_entrance_6d::next_animation(uint32_t anim_index, uint32_t frame_slot)
{
	object->substate += 2u;
	object->timer = 0x10u;
	cycles(62);
	anim::install(anim_index, rom_pointer(cpu_entrance_6d_anim_table_ADDRESS), object);
	cycles(10);
	return obj_cull_service(frame_slot);
}

/* Animates until its owner starts it (my.started), then takes animation 1. */
uint32_t cpu_entrance_6d::wait(uint32_t frame_slot)
{
	cycles((my.started == 0u) ? 22 : 20);
	if (my.started == 0u)
		return cpu_entrance_6d_obj_anim_advance_and_cull_service(frame_slot);
	return next_animation(1u, frame_slot);
}

/* Animates for its 0x10 frames, then takes animation next_anim (0x06B4A0 with 2, 0x06B4C6 with 3: the
   same code). */
uint32_t cpu_entrance_6d::animate_then(uint32_t next_anim, uint32_t frame_slot)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
		return cpu_entrance_6d_obj_anim_advance_and_cull_service(frame_slot);
	return next_animation(next_anim, frame_slot);
}

/* Frees its slot. */
void cpu_entrance_6d::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
