/**
 *    Name:        objects/effects/player_effect_3a.cpp
 *    Description: the object of type 0x3A: a piece a player throws off, in its owner's palette, which flies
 *                 off to one side with a sound, falls to the ground and animates there
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x04E764), called by the object loop: start, run and its end. 'unused' unused word (the
   original's D0). 'jump_offset' step's jump-table offset, kept around the sound request (the original's D1).
   'sound_pan' sound pan word the sound request keeps (the original's D2). 'third' sound request's third word (the
   original's D3). 'kept_pointer' pointer word the sound request keeps (the original's A4). */
void player_effect_3a::step(uint32_t unused, uint32_t &jump_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, player_effect_3a_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		start(jump_offset, sound_pan, third, kept_pointer);
		return;
	case RUN:
		jump_offset = run(jump_offset);
		return;
	case FREE:
	case FREE_2:
		free();
		return;
	default:
		invalid_jump(player_effect_3a_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Takes its owner's palette (1, player 2's 0x10), moves 0x28 back (variant 0, flying left) or 0x1B on
   (flying right) from where it was placed, 0x10 more on if its owner faces right, starts at height 0x75
   rising and slowing, plays sound 0x47 panned by its x, and installs its variant's animation. Hands back
   'sound_pan' and 'third' as the sound request restored them. 'sound_pan' sound pan word, kept around the sound request (the
   original's D2). 'third' sound request's third word, kept around the request (the original's D3). 'kept_pointer'
   pointer word the sound request keeps (the original's A4). */
void player_effect_3a::start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->list_index = 0u;
	const uint32_t owner_address = (int16_t)object->owner;
	const ram_ptr<struct player> owner = pointer_to(owner_address);
	const ram_ptr<struct actor> owner_actor = pointer_to(owner_address);
	object->palette_override = 1u;
	object->palette = 1u;
	cycles((owner->index == PLAYER_1) ? 98 : 96);
	if (owner->index != PLAYER_1)
	{
		object->palette = 0x10u;
		cycles(16);
	}

	cycles((object->variant == 0u) ? 22 : 20);
	if (object->variant == 0u)
	{
		object->pos_x -= 0x28u;
		cycles((owner_actor->facing == FACING_LEFT) ? 42 : 40);
		if (owner_actor->facing != FACING_LEFT)
		{
			object->pos_x += 0x10u;
			cycles(20);
		}
		object->vel_x = 0xFF00u;
		cycles(16);
	}
	else
	{
		object->pos_x += 0x1Bu;
		cycles((owner_actor->facing == FACING_LEFT) ? 42 : 40);
		if (owner_actor->facing != FACING_LEFT)
		{
			object->pos_x += 0x10u;
			cycles(20);
		}
		object->vel_x = 0x100u;
		cycles(26);
	}
	object->pos_y = 0x75;
	object->vel_y = 0x100u;
	object->accel_x = 0u;
	object->accel_y = 0x18u;

	cycles(82);
	sound_req_save(sound_id, sound_pan, third, 0u, kept_pointer);
	cycles(42);
	sound_pan = sound_pan_from_x(address_of(object));
	third = 0u;
	cycles(38);
	sound_req_post(0x47u, sound_pan, third, kept_pointer);
	uint32_t ignored = 0;
	cycles(18);
	sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
	cycles(34);
	anim::install(object->variant, rom_pointer(player_effect_3a_init_anim_table_ADDRESS), object);
}

/* Falls (FALL) until it lands, then only animates (LANDED); either way hands itself to the cull service.
   'jump_offset' step's jump-table offset, then the cull's word handed back (the original's D1). */
uint32_t player_effect_3a::run(uint32_t jump_offset)
{
	const uint8_t substate = object->substate;

	set_low_word(jump_offset, player_effect_3a_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case FALL:
		jump_offset = fall(jump_offset);
		break;
	case LANDED:
		jump_offset = player_effect_3a_anim_advance_ret(jump_offset, object);
		break;
	default:
		invalid_jump(player_effect_3a_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(10);
	return obj_cull_service(jump_offset);
}

/* Moves by its speeds, slowing; at height 0x28 or below it lands there (LANDED). Animates unless its
   animation's frame byte is clear. 'frame_slot' frame slot word handed to the advance (the original's D1). */
uint32_t player_effect_3a::fall(uint32_t frame_slot)
{
	cycles(18);
	apply_friction(object);
	cycles((object->pos_y > 0x28u) ? 26 : 24);
	if (object->pos_y <= 0x28u)
	{
		object->substate += 2u;
		object->pos_y = 0x28;
		cycles(32);
	}
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame == 0u)
	{
		cycles(16);
		return frame_slot;
	}
	uint32_t ignored = 0;
	cycles(10);
	anim::advance(object, frame_slot, ignored);
	return frame_slot;
}

/* Frees the object's slot. */
void player_effect_3a::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
