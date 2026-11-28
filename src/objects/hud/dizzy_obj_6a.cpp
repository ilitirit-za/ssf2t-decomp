/**
 *    Name:        objects/hud/dizzy_obj_6a.cpp
 *    Description: the object of type 0x6A: the dizzy effect that circles a stunned player's head, and its sounds
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06C772): init, run and its end. 'loop_word' the object loop's word (0), unused (the
   original's D0). 'sound_id' the state table's word, then the sound id or the x offset its handler leaves (the
   original's D1). 'kept_pointer' the pointer kept across the sound request; the owner once freed (the original's
   A4). */
void dizzy_obj_6a::step(uint32_t loop_word, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &sound_third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(sound_id, dizzy_obj_6a_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free(sound_id, sound_pan, sound_third, kept_pointer);
		return;
	case INIT:
		init(sound_id, sound_pan, sound_third, kept_pointer);
		return;
	case RUN:
		sound_id = run(state, sound_pan);
		return;
	default:
		invalid_jump(dizzy_obj_6a_step_table_ADDRESS + (int16_t)sound_id);
	}
}

/* Requests the sound that ends the dizziness (0x1B0, 0x1B1 for player 2) and frees the object. p_player
   what the sound request hands back. 'sound_word' the sound id in its low word (the original's D1). 'sound_pan' the
   request's pan (0) (the original's D2). 'sound_third' the request's third longword (0) (the original's D3). */
void dizzy_obj_6a::free(uint32_t &sound_word, uint32_t &sound_pan, uint32_t &sound_third, ram_ref<struct player> p_player)
{
	ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	uint16_t sound_id = 0x1B0u;

	cycles((owner->index == PLAYER_1) ? 42 : 40);
	if (owner->index != PLAYER_1)
	{
		sound_id = 0x1B1u;
		cycles(8);
	}
	sound_pan = 0u;
	sound_third = 0u;
	cycles(26);
	owner = pointer_to(sound_req_post(sound_id, sound_pan, sound_third, address_of(owner)));
	cycles(10);
	obj8_free(address_of(object));
	set_low_word(sound_word, sound_id);
	p_player = owner;
}

/* Moves on to RUN in its palette (0xB for variant 1, else 0xE), requests its sound (by its variant, from
   its table's half for the owner's side) panned by where the owner is on screen, and runs. 'kept_pan' the sound pan
   saved and restored around the request, then the y offset run leaves (the original's D2). 'third' the request's
   third longword, saved and restored around it (the original's D3). */
void dizzy_obj_6a::init(uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->palette = 0xBu;
	cycles((object->variant == 1u) ? 58 : 56);
	if (object->variant != 1u)
	{
		object->palette = 0xEu;
		cycles(16);
	}
	cycles(18);
	sound_req_save(sound_id, kept_pan, third, 0u, kept_pointer);

	const uint32_t owner = (int16_t)object->owner;
	uint32_t sound_ids = dizzy_obj_6a_init_data[object->variant];
	cycles((PLAYER(owner)->index == PLAYER_1) ? 74 : 72);
	if (PLAYER(owner)->index != PLAYER_1)
	{
		sound_ids = (sound_ids << 16) | (sound_ids >> 16);
		cycles(4);
	}
	uint32_t sound_pan = 0x20010u;
	const uint16_t on_screen_x = (uint16_t)(ACTOR(owner)->pos_x - screen_x);
	cycles((on_screen_x < 0xC0u) ? 54 : 52);
	if (on_screen_x >= 0xC0u)
	{
		sound_pan = 0x22010u;
		cycles(12);
	}
	set_low_word(third, 0x60u);
	cycles(26);
	sound_req_post(sound_ids, sound_pan, third, owner);
	cycles(18);
	uint32_t ignored = 0;
	sound_request_restore(sound_id, kept_pan, third, ignored, kept_pointer);
	/* (run reads the original's D0 left here: the owner's place on screen, whose high byte indexes its tables) */
	sound_id = run(on_screen_x, kept_pan);
}

/* Parks on its owner's head and circles it (its step through 0x40 positions, in front of the owner the
   half of the time), blinking every two frames; its animation by its variant and step. Moves on (to its
   end) once the owner is no longer dizzy: neither suppress flag pending, or the owner neither hit nor
   thrown. 'index_word' the word whose high byte indexes the circling tables with the step (the original's D0).
   'offset_x' the x offset, then the word the cull leaves (the original's D1). 'pan_word' the sound pan, its low word
   replaced by the y offset (the original's D2). */
uint32_t dizzy_obj_6a::run(uint32_t index_word, uint32_t &pan_word)
{
	cycles(18);
	const ram_ptr<struct player> owner = pointer_to(park_on_owner(index_word));
	const uint8_t dizzy = owner->dizzy_suppress_b_pending | owner->dizzy_suppress_pending;
	cycles((dizzy == 0u) ? 34 : 32);
	if (dizzy == 0u)
	{
		object->state += 2u;
		cycles(16);
	}
	else
	{
		cycles((owner->state == PLAYER_HIT) ? 26 : 24);
		if (owner->state != PLAYER_HIT)
		{
			cycles((owner->state == PLAYER_THROWN) ? 26 : 24);
			if (owner->state != PLAYER_THROWN)
			{
				object->state += 2u;
				cycles(16);
			}
		}
	}

	object->step_index++;
	object->step_index &= 0x3Fu;
	uint32_t index_step = index_word;
	set_low_byte(index_step, object->step_index);
	const uint16_t step_x4 = (uint16_t)(index_step << 2);
	uint32_t offset_x = (uint16_t)((int16_t)TABLE16(dizzy_obj_6a_step_state_2_data, (uint32_t)(int16_t)step_x4) >> 6);
	const uint16_t offset_y = (uint16_t)((int16_t)TABLE16(dizzy_obj_6a_run_data, (uint32_t)(int16_t)step_x4) >> 8);
	object->pos_x += offset_x;
	object->pos_y += offset_y;

	object->palette_override = 0u;
	const uint8_t blink = frame_counter & 2u;
	cycles((blink == 0u) ? 216 : 214);
	if (blink != 0u)
	{
		object->palette_override = 1u;
		cycles(16);
	}
	object->list_index = 0u;
	const uint8_t quarter_ahead = (object->step_index + 0x10u) & 0x3Fu;
	cycles((int8_t)quarter_ahead >= 0x20 ? 62 : 60);
	if ((int8_t)quarter_ahead < 0x20)
	{
		object->list_index = 4u;
		cycles(16);
	}

	/* (offset_x keeps the x offset's high byte under the variant's animations) */
	set_low_byte(offset_x, object->variant);
	set_low_byte(offset_x, offset_x << 3);
	cycles(78);
	anim::install((uint8_t)((object->step_index >> 3) + offset_x), rom_pointer(dizzy_obj_6a_run_anim_table_ADDRESS), object);
	cycles(10);
	offset_x = obj_cull_service(offset_x);
	set_low_word(pan_word, offset_y);
	return offset_x;
}
