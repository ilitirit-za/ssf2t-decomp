/**
 *    Name:        objects/attract/start_screen_obj_5f.cpp
 *    Description: the start screen's object of type 0x5F (class 0x08): the background's motion, one of two (by
 *                 chance, or in turn in a linked game; variant 1 the first): the third layer's camera swaying
 *                 through seven places, or the camera still and a palette run through its colours in bursts
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* State FREE: frees its slot. */
void start_screen_obj_5f::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x05D034's table), called by the class-0x08 object loop: init, run, free. 'unused' unused word
   (the original's D0). 'jump_offset' word whose low half takes the step's jump-table offset (the original's D1).
   'loop_count' palette copy counter handed back (the original's D3). */
void start_screen_obj_5f::step(uint32_t unused, uint32_t &jump_offset, uint32_t &loop_count)
{
	const uint16_t state = object->state;
	uint32_t offset = start_screen_obj_5f_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		break;
	case INIT:
		offset = init(loop_count);
		break;
	case RUN:
		run(offset, loop_count);
		break;
	default:
		invalid_jump(start_screen_obj_5f_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* State INIT: picks its motion (its substate): variant 1 the sway; the others one at random, or in a linked
   game the one start_screen_toggle says (and turns it for the next); sets the motion's first step and wait
   (its tables), and runs. 'jump_offset' cleared, then the run's jump-table offset handed back (the original's D1).
   'loop_count' palette copy counter handed back (the original's D3). */
uint32_t start_screen_obj_5f::init(uint32_t &loop_count)
{
	uint32_t jump_offset = 0;
	jump_offset = 0;
	uint32_t motion = 0, ignored = 0;
	bool zero = false;

	object->state += 2u;
	cycles(34);
	motion = rng(ignored, zero);
	motion = motion & 2u;
	cycles((object->variant == 0u) ? 30 : 28);
	if (object->variant == 0u)
	{
		cycles((net_link_active == 0u) ? 22 : 20);
		if (net_link_active != 0u)
		{
			motion = start_screen_toggle;
			start_screen_toggle ^= 2u;
			cycles(32);
		}
	}
	else
	{
		motion = 0u;
		cycles(14);
	}
	object->substate = motion;
	object->anim_frames_left = start_screen_obj_5f_init_data[motion / 2u];
	const uint32_t wait = start_screen_obj_5f_init_timer[motion / 2u];
	object->timer = (uint8_t)(wait >> 8u);
	object->timer_b = (uint8_t)wait;
	cycles(66);
	run(jump_offset, loop_count);
	return jump_offset;
}

/* State RUN, by its substate: the sway or the palette's run. 'jump_offset' word whose low half takes the step's
   jump-table offset (the original's D1). 'loop_count' palette copy counter handed back (the original's D3). */
void start_screen_obj_5f::run(uint32_t &jump_offset, uint32_t &loop_count)
{
	const uint16_t substate = object->substate;
	uint32_t offset = start_screen_obj_5f_step_state_2_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case SWAY:
		sway();
		break;
	case PALETTE_RUN:
		palette_run(offset, loop_count);
		break;
	default:
		invalid_jump(start_screen_obj_5f_step_state_2_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Substate SWAY: every six frames, the next of the seven places (its step in anim_frames_left, 0 to 0xC by
   2), and the third layer's camera there (its tables). */
void start_screen_obj_5f::sway(void)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 28 : 30);
	if (ran_out)
	{
		object->timer = 0u;
		object->timer_b = 6u;
		object->anim_frames_left += 2u;
		cycles((int16_t)object->anim_frames_left <= 0xC ? 58 : 56);
		if ((int16_t)object->anim_frames_left > 0xC)
		{
			object->anim_frames_left = 0u;
			cycles(16);
		}
	}
	const uint16_t place = object->anim_frames_left;
	layer3_cam_x = start_screen_obj_5f_idle_layer3_cam_x[(int16_t)place / 2];
	layer3_cam_y = start_screen_obj_5f_idle_layer3_cam_y[(int16_t)place / 2];
	cycles(72);
}

/* Substate PALETTE_RUN: the third layer's camera at (0x600, 0x400); unless the scene's cue is up, every
   other frame the next of the palette's 0x11 colour sets (its step in anim_frames_left, 0 to 0x20 by 2; past
   the last, a wait at random, its table) copied from 0x2F5400 on (by its table) to the colours at 0x900E60,
   each colour's brightness kept. Hands back the copy's count, spent, in p_count's low word. 'rng_taps' random call's
   taps word handed back (the original's D1). 'loop_count' palette copy counter handed back (the original's D3). */
void start_screen_obj_5f::palette_run(uint32_t &rng_taps, uint32_t &loop_count)
{
	uint32_t taps = rng_taps;
	uint16_t count = (uint16_t)loop_count;

	layer3_cam_x = 0x600u;
	layer3_cam_y = 0x400u;
	cycles((scene_cue != 0u) ? 54 : 52);
	if (scene_cue == 0u)
	{
		const bool ran_out = timer_ran_out();
		cycles(ran_out ? 28 : 30);
		if (ran_out)
		{
			object->timer = 0u;
			object->timer_b = 2u;
			object->anim_frames_left += 2u;
			cycles((int16_t)object->anim_frames_left <= 0x20 ? 58 : 56);
			if ((int16_t)object->anim_frames_left > 0x20)
			{
				object->anim_frames_left = 0u;
				uint32_t random = 0;
				bool zero = false;
				cycles(34);
				random = rng(taps, zero);
				const uint32_t wait = start_screen_obj_5f_step_state_2_sub_2_data[(random & 0xEu) / 2u];
				object->timer = (uint8_t)(wait >> 8u);
				object->timer_b = (uint8_t)wait;
				cycles(30);
			}
			const uint16_t set = object->anim_frames_left;
			uint32_t source = 0x2F5400u + (int16_t)((uint32_t)start_screen_obj_5f_palette_run_data[(int16_t)set / 2] << 5);
			uint32_t colours = 0x900E60u;
			count = 7u;
			cycles(86);
			do
			{
				io_write32(colours, (io_read32(colours) & ~0xFFF0FFFu) | DATA32(source));
				count--;
				source += 4u;
				colours += 4u;
				cycles((count != 0xFFFFu) ? 64 : 68);
			} while (count != 0xFFFFu);
		}
	}
	cycles(16);
	set_low_word(rng_taps, taps);
	set_low_word(loop_count, count);
}
