/**
 *    Name:        projectiles/sonic_boom_03.cpp
 *    Description: the projectile of type 0x03 (class 0x04): Guile's Sonic Boom, its launch and flight
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x070F20), called by the class-0x04 object loop: launch, fly, a step and its end. 'cleared' the
   zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to
   the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed
   on to the state (saved around a launch's sound request) (the original's D2). 'third' the caller's third word,
   handed on to the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer' the caller's A4,
   handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void sonic_boom_03::step(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | sonic_boom_03_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		dispatch_word = launch(sound_pan, third, kept_pointer);
		return;
	case FLY:
		projectile_fly(4u, dispatch_word, kept_pointer);    /* (its burst: hit effect variant 4) */
		return;
	case CLEAR_OWNER:
		kept_pointer = address_of(obj_state_step_clear_owner(object));
		return;
	case FREE:
		free();
		return;
	default:
		invalid_jump(sonic_boom_03_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places the projectile 0x40 ahead of its owner and 0x32 up, sets its hit box, motion and palette (player 2's
   its own), its strength (0x070FC2) and animation by its variant, and requests its sound on its owner's
   side. 'sound_id' the sound pair requested, handed back cleared by the request (the original's D1). 'sound_pan' the
   caller's pan word, saved around the sound request (the original's D2). 'third' the caller's third word, its low
   word set to 0xC0 for the sound request (the original's D3). 'kept_pointer' the caller's A4, saved around the sound
   request (the original's A4). */
uint32_t sonic_boom_03::launch(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	object->state += 2u;
	object->onscreen = 1u;
	object->life = 0x100u;
	object->step_index = object->facing ^ 1u;

	uint16_t ahead = 0x40u;
	cycles((object->facing != FACING_LEFT) ? 118 : 116);
	if (object->facing == FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x32u;
	object->hitbox_ptr = 0x712E8u;
	object->motion_data = 0x7136Au;

	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	object->palette_override = 1u;
	object->palette = 2u;
	cycles((owner->index == PLAYER_1) ? 150 : 148);
	if (owner->index != PLAYER_1)
	{
		object->palette = 0x11u;
		cycles(16);
	}

	const uint32_t variant_x2 = (uint16_t)(object->variant * 2u);
	object->data_ptr = TABLE32(sonic_boom_03_launch_data, variant_x2);
	cycles(90);
	anim::install(variant_x2 >> 2, rom_pointer(sonic_boom_03_launch_anim_table_ADDRESS), object);

	const ram_ptr<struct actor> owner_actor = pointer_to((int16_t)object->owner);
	sound_id = 0x1880187u;
	set_low_word(third, 0xC0u);
	cycles(54);
	sound_req_side_of(owner_actor->step_index, (ram_ptr<struct player>)owner_actor, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* Frees the projectile's slot. */
void sonic_boom_03::free(void)
{
	cycles(10);
	obj4_free(object);
}
