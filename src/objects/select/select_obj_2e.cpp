/**
 *    Name:        objects/select/select_obj_2e.cpp
 *    Description: the select screen's object of type 0x2E (class 0x08): a marker that flies from its start (by
 *                 variant) to its choice's place, calling a sound on the side it heads for; there it marks the
 *                 choice taken and, after 0x32 frames, calls the choice's sound
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x030A32's table), called by the class-0x08 object loop: init, fly, free (the shared
   player_pick_by_side_free). 'loop_word' the object loop's cleared word, unused (the original's D0). 'dispatch_word'
   the state table's entry, then the word its handler leaves (the original's D1). 'third' the sound request's third
   word, the angle helper's scratch on the way (the original's D3). 'kept_pointer' the pointer kept across the sound
   request (the original's A4). */
void select_obj_2e::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &count, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, select_obj_2e_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		player_pick_by_side_free();
		return;
	case INIT:
		init(dispatch_word, sound_pan, third, count, kept_pointer);
		return;
	case FLY:
		fly(dispatch_word, sound_pan, third, count, kept_pointer);
		return;
	default:
		invalid_jump(select_obj_2e_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* State INIT, by its substate: aims, then waits and calls its sound. 'dispatch_word' the substate table's entry,
   then the word its handler leaves (the original's D1). 'sound_pan' the sound request's pan, the angle helper's
   scratch on the way (the original's D2). 'third' the sound request's third word, the angle helper's scratch on the
   way (the original's D3). 'kept_pointer' the pointer kept across the sound request (the original's A4). */
void select_obj_2e::init(uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &count, uint32_t &kept_pointer)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, select_obj_2e_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case AIM:
		aim(dispatch_word, sound_pan, third, count);
		return;
	case WAIT:
		wait_then_sound(dispatch_word, sound_pan, third, count, kept_pointer);
		return;
	default:
		invalid_jump(select_obj_2e_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Substate AIM: a wait of 0x32 frames on list 2. If its choice is the one shown already, marks it taken, cues the
   scene and is freed (FREE_2); otherwise placed at its start and given its target (its tables, by its variant),
   turned towards it with the animation of that direction. Hands back the target's y and what the angle helper leaves.
   'target_word' the word whose low half gets the target's y (the original's D1). 'sound_pan' the angle helper's
   scratch, the sound pan on the way (the original's D2). 'third' the angle helper's scratch, the sound request's
   third word on the way (the original's D3). */
void select_obj_2e::aim(uint32_t &target_word, uint32_t &sound_pan, uint32_t &third, uint32_t &count)
{
	object->substate += 2u;
	object->timer = 0x32u;
	object->list_index = 2u;
	object->data_ptr = 0x2F9674u;
	cycles((my.shown_choice == my.choice) ? 106 : 104);
	if (my.shown_choice == my.choice)
	{
		select_choices_taken((uint32_t)(int16_t)(int8_t)my.choice) = 1u;
		object->state = FREE_2;
		object->substate = 0u;
		scene_cue = 0xFFu;
		cycles(106);
		return;
	}
	const uint16_t variant_x8 = (uint16_t)((uint32_t)object->variant << 3);
	object->pos_x = select_obj_2e_aim_data[variant_x8 / 2u];
	object->pos_y = select_obj_2e_step_state_0_start_pos_y[variant_x8 / 2u];
	my.target_x = select_obj_2e_step_state_0_start_target_x[variant_x8 / 2u];
	my.target_y = select_obj_2e_step_state_0_start_target_y[variant_x8 / 2u];
	uint32_t target_y = my.target_y;
	uint32_t angle = 0;
	cycles(158);
	direction_to_angle(my.target_x, object, target_y, sound_pan, third, count, angle);
	object->step_index = (uint8_t)(angle + 2u) >> 2;
	cycles(72);
	const uint32_t direction = (uint8_t)(angle + 0x10u) >> 5;
	anim::install(direction, rom_pointer(select_obj_2e_step_state_0_start_anim_table_ADDRESS), object);
	set_low_word(target_word, target_y);
}

/* Substate WAIT: at the wait's end, flies, and calls its sound (0x5E, with the pan 0x30020, or 0x42020 when
   its target is at an angle from 0x80), with the registers kept around it. 'sound_id' the sound request's first word
   (the target's y), kept across it (the original's D1). 'pan_word' the sound request's pan, kept across it (the
   original's D2). 'third' the sound request's third word, kept across it (the original's D3). 'kept_pointer' the
   pointer kept across the sound request (the original's A4). */
void select_obj_2e::wait_then_sound(uint32_t &sound_id, uint32_t &pan_word, uint32_t &third, uint32_t &count, uint32_t &kept_pointer)
{
	const bool ran_out = timer_byte_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	set_low_word(sound_id, my.target_y);
	pan_word = 0; third = 0; uint32_t angle = 0;
	cycles(74);
	direction_to_angle(my.target_x, object, sound_id, pan_word, third, count, angle);
	cycles(18);
	sound_req_save(sound_id, pan_word, third, 0u, kept_pointer);
	uint32_t sound_pan = 0x30020u;
	cycles((angle < 0x80u) ? 42 : 40);
	if (angle >= 0x80u)
	{
		sound_pan = 0x42020u;
		cycles(12);
	}
	third = 0x80u;
	cycles(30);
	sound_req_post(0x5Eu, sound_pan, third, kept_pointer);
	uint32_t ignored = 0;
	cycles(10);
	sound_request_restore(sound_id, pan_word, third, ignored, kept_pointer);
}

/* State FLY: substate 0 flies towards its target, turned to it; within 3 of it on both axes, marks its choice
   taken, cues the scene and takes the choice's sound (target_wait_data, kept in its word wait) for 0x32
   frames on. Then, at that wait's end, calls the sound (with the registers kept around it). Is drawn. 'target_word'
   the target's y in its low word, then the word the drawing leaves (the original's D1). 'third' the sound request's
   third word, kept across it (the original's D3). 'kept_pointer' the pointer kept across the sound request (the
   original's A4). */
void select_obj_2e::fly(uint32_t &target_word, uint32_t &sound_pan, uint32_t &third, uint32_t &count, uint32_t &kept_pointer)
{
	cycles((object->substate != 0u) ? 22 : 24);
	if (object->substate != 0u)
	{
		const bool ran_out = timer_byte_ran_out();
		cycles(ran_out ? 24 : 26);
		if (ran_out)
		{
			cycles(18);
			sound_req_save(target_word, sound_pan, third, 0u, kept_pointer);
			third = 0xC10u;
			cycles(54);
			sound_req_post(my.wait, 0x71020u, third, kept_pointer);
			uint32_t ignored = 0;
			cycles(18);
			sound_request_restore(target_word, sound_pan, third, ignored, kept_pointer);
		}
		cycles(10);
		target_word = obj_class_dispatch(target_word);
		return;
	}

	set_low_word(target_word, my.target_y);
	uint32_t angle = 0;
	cycles(42);
	direction_to_angle(my.target_x, object, target_word, sound_pan, third, count, angle);
	object->step_index = (uint8_t)(angle + 2u) >> 2;
	uint16_t off_by = (uint16_t)(object->pos_x - my.target_x + 3u);
	cycles((off_by > 6u) ? 76 : 74);
	if (off_by <= 6u)
	{
		off_by = (uint16_t)(object->pos_y - my.target_y + 3u);
		cycles((off_by > 6u) ? 50 : 48);
		if (off_by <= 6u)
		{
			object->substate += 2u;
			scene_cue = 0xFFu;
			const uint16_t choice = (uint16_t)(int8_t)my.choice;
			select_choices_taken((uint32_t)(int16_t)choice) = 1u;
			my.wait = TABLE16(target_wait_data, (uint32_t)(int16_t)(choice * 2u));
			object->timer = 0x32u;
			cycles(138);
			target_word = obj_class_dispatch(target_word);
			return;
		}
	}
	uint32_t ignored = 0, ignored_2 = 0;
	cycles(18);
	object_motion(object, ignored, ignored_2);
	cycles(10);
	target_word = obj_class_dispatch(target_word);
}
