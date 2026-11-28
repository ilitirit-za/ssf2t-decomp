/**
 *    Name:        objects/hud/round_announce_48.cpp
 *    Description: the object of type 0x48: a round announcement at the screen's centre, blinking, with its two
 *                 calls
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x053820): init and run. 'loop_word' the object loop's D0, unused (the original's D0).
   'call_id' the call's sound id as the request leaves it (the original's D1). 'sound_pan' the call's sound pan (the
   original's D2). 'third' the call's third word (low word 0xA0) (the original's D3). 'kept_pointer' what the sound
   request hands back in A4 (the original's A4). */
void round_announce_48::step(uint32_t loop_word, uint32_t &call_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;
	const uint16_t offset = round_announce_48_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		init(call_id, sound_pan, third, kept_pointer);
		return;
	case RUN:
		run(call_id, sound_pan, third, kept_pointer);
		return;
	default:
		invalid_jump(round_announce_48_step_table_ADDRESS + (int16_t)offset);
	}
}

/* Moves on to RUN, runs its first call step, and installs its variant's animation (from the region's
   table) at (0xC0, 0xA0) in palette 0xE, its blink's timer 4. 'call_id' the call's sound id as the request leaves it
   (the original's D1). 'sound_pan' the call's sound pan (the original's D2). 'third' the call's third word (low word
   0xA0) (the original's D3). 'kept_pointer' what the sound request hands back in A4 (the original's A4). */
void round_announce_48::init(uint32_t &call_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	my.announce_step = 0u;
	my.cleared = 0u;
	cycles(50);
	sub_step(call_id, sound_pan, third, kept_pointer);
	object->timer = 4u;
	object->list_index = 0u;
	object->plane_sel = 0xFFu;
	object->pos_x = 0xC0;
	object->pos_y = 0xA0;
	uint32_t anim_table = round_announce_48_init_anim_table_ADDRESS;
	const uint16_t region_now = region;
	cycles((region_now == 0u) ? 110 : 108);
	if (region_now != 0u)
	{
		anim_table = round_announce_48_init_anim_table_2_ADDRESS;
		cycles(8);
	}
	const uint32_t anim_index = object->variant;
	object->palette_override = 0u;
	object->palette = 0xEu;
	cycles(54);
	anim::install(anim_index, rom_pointer(anim_table), object);
}

/* Runs its call step and blinks (its palette override toggled, shown 4 frames, hidden 1); draws, or once
   the objects are frozen frees itself. 'call_id' the call's sound id as the request leaves it (the original's D1).
   'sound_pan' the call's sound pan (the original's D2). 'third' the call's third word (low word 0xA0) (the
   original's D3). 'kept_pointer' what the sound request hands back in A4 (the original's A4). */
void round_announce_48::run(uint32_t &call_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(18);
	sub_step(call_id, sound_pan, third, kept_pointer);
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->timer = 4u;
		object->palette_override ^= 1u;
		const uint8_t hidden = object->palette_override;
		object->timer -= hidden;
		object->timer -= hidden;
		object->timer -= hidden;
		cycles(96);
	}
	const uint8_t frozen = objects_frozen;
	cycles((frozen == 0u) ? 22 : 20);
	if (frozen == 0u)
	{
		cycles(10);
		call_id = obj_class_dispatch(call_id);
		return;
	}
	cycles(10);
	obj8_free(address_of(object));
}

/* Its call step (its announce_step, through the table at 0x0538BA): the first call, the wait and the
   second call, then nothing. 'call_id' the call's sound id as the request leaves it (the original's D1). 'sound_pan'
   the call's sound pan (the original's D2). 'third' the call's third word (low word 0xA0) (the original's D3).
   'kept_pointer' what the sound request hands back in A4 (the original's A4). */
void round_announce_48::sub_step(uint32_t &call_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t step = my.announce_step;
	const uint16_t offset = round_announce_48_sub_step_table[step / 2u];

	cycles(40);
	switch (step)
	{
	case CALL:
		call(call_id, sound_pan, third, kept_pointer);
		return;
	case WAIT:
		wait(call_id, sound_pan, third, kept_pointer);
		return;
	case DONE:
		nop();
		return;
	default:
		invalid_jump(round_announce_48_sub_step_table_ADDRESS + (int16_t)offset);
	}
}

/* Requests the call 'sound_id' (pan 0x71010, D3's low word 0xA0); A4 what the request hands back, D1
   the call. The original has this three times (once in call, twice in wait). 'call_id' the call's sound id as the
   request leaves it (the original's D1). 'sound_pan' the call's sound pan (the original's D2). 'third' the call's
   third word (low word 0xA0) (the original's D3). 'kept_pointer' what the sound request hands back in A4 (the
   original's A4). */
void round_announce_48::call_post(uint32_t sound_id, uint32_t &call_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	sound_pan = 0x71010u;
	set_low_word(third, 0xA0u);
	cycles(30);
	kept_pointer = sound_req_post(sound_id, sound_pan, third, kept_pointer);
	call_id = sound_id;
}

/* Moves on to WAIT and makes its first call: by its variant from the region's tables, its wait too; with
   the variant's bit 0x10, call 0xAE and a wait of 0x18 frames. 'call_id' the call's sound id as the request leaves
   it (the original's D1). 'sound_pan' the call's sound pan (the original's D2). 'third' the call's third word (low
   word 0xA0) (the original's D3). 'kept_pointer' what the sound request hands back in A4 (the original's A4). */
void round_announce_48::call(uint32_t &call_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;

	my.announce_step += 2u;
	uint32_t variant = object->variant;
	cycles((variant & 0x10u) == 0u ? 52 : 50);
	if ((variant & 0x10u) == 0u)
	{
		uint32_t waits = round_announce_48_call_data_3_ADDRESS;
		uint32_t calls = round_announce_48_call_data_2_ADDRESS;
		const uint16_t region_now = region;
		cycles((region_now == 0u) ? 38 : 36);
		if (region_now != 0u)
		{
			waits = round_announce_48_call_data_5_ADDRESS;
			calls = round_announce_48_call_data_4_ADDRESS;
			cycles(16);
		}
		my.frame_timer = DATA8(waits + variant);
		variant = (uint16_t)(variant * 2u);
		sound_id = DATA16(calls + variant);
		cycles(40);
	}
	else
	{
		my.frame_timer = 0x18u;
		sound_id = 0xAEu;
		cycles(34);
	}
	call_post(sound_id, call_id, sound_pan, third, kept_pointer);
}

/* Counts its wait down; at its end moves on to DONE and makes its second call: 0x1E4 (0xAF with the
   variant's bit 0x10); for variant 0x11, 0xB0 (with bit 0x10, as it has), else 0x1E5 centred. 'call_id' the call's
   sound id as the request leaves it (the original's D1). 'sound_pan' the call's sound pan (the original's D2).
   'third' the call's third word (low word 0xA0) (the original's D3). 'kept_pointer' what the sound request hands
   back in A4 (the original's A4). */
void round_announce_48::wait(uint32_t &call_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	my.frame_timer--;
	cycles((my.frame_timer != 0u) ? 38 : 36);
	if (my.frame_timer != 0u)
	{
		nop();
		return;
	}
	my.announce_step += 2u;
	cycles((object->variant != 0x11u) ? 42 : 40);
	if (object->variant != 0x11u)
	{
		set_low_word(call_id, 0xAFu);
		cycles((object->variant & 0x10u) != 0u ? 38 : 36);
		if ((object->variant & 0x10u) == 0u)
		{
			set_low_word(call_id, 0x1E4u);
			cycles(8);
		}
		call_post(call_id, call_id, sound_pan, third, kept_pointer);
		return;
	}
	set_low_word(call_id, 0xB0u);
	cycles((object->variant & 0x10u) != 0u ? 38 : 36);
	if ((object->variant & 0x10u) != 0u)
	{
		call_post(call_id, call_id, sound_pan, third, kept_pointer);
		return;
	}
	set_low_word(call_id, 0x1E5u);
	cycles(18);
	sound_req_centred_1000(call_id, sound_pan, third, kept_pointer);
}

/* Does nothing. */
void round_announce_48::nop(void)
{
	cycles(16);
}
