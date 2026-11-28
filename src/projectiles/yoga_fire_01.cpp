/**
 *    Name:        projectiles/yoga_fire_01.cpp
 *    Description: the projectile of type 0x01 (class 0x04): Dhalsim's Yoga Fire, its launch and flight
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06EE22), called by the class-0x04 object loop: launch, fly, a step and its end. 'cleared' the
   zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to
   the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed
   on to the state (saved around a launch's sound request) (the original's D2). 'third' the caller's third word,
   handed on to the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer' the caller's A4,
   handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void yoga_fire_01::step(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | yoga_fire_01_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		dispatch_word = launch(sound_pan, third, kept_pointer);
		return;
	case FLY:
		projectile_fly(5u, dispatch_word, kept_pointer);    /* (its burst: hit effect variant 5) */
		return;
	case CLEAR_OWNER:
		kept_pointer = address_of(obj_state_step_clear_owner(object));
		return;
	case FREE:
		free();
		return;
	default:
		invalid_jump(yoga_fire_01_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places the projectile 0x38 ahead of its owner and 0x28 up, sets its hit box, motion and animation by its
   variant, and requests its sound on its owner's side. 'sound_id' the sound pair requested, handed back cleared by
   the request (the original's D1). 'sound_pan' the caller's pan word, saved around the sound request (the original's
   D2). 'third' the caller's third word, its low word set to 0xC0 for the sound request (the original's D3).
   'kept_pointer' the caller's A4, saved around the sound request (the original's A4). */
uint32_t yoga_fire_01::launch(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	object->state += 2u;
	object->onscreen = 1u;
	object->step_index = object->facing ^ 1u;
	object->life = 0x100u;
	object->hitbox_ptr = 0x6F3B6u;
	object->motion_data = 0x6F408u;

	uint16_t ahead = 0x38u;
	cycles((object->facing != FACING_LEFT) ? 166 : 164);
	if (object->facing == FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x28u;

	const uint32_t variant_x2 = (uint16_t)(object->variant * 2u);
	object->data_ptr = PROGRAM32(yoga_fire_01_launch_data_ADDRESS + variant_x2);
	cycles(126);
	anim::install((uint8_t)variant_x2 >> 2, rom_pointer(yoga_fire_01_launch_anim_table_ADDRESS), object);

	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	sound_id = 0x18A0189u;
	set_low_word(third, 0xC0u);
	cycles(54);
	sound_req_side_of(owner->step_index, (ram_ptr<struct player>)owner, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* Frees the projectile's slot. */
void yoga_fire_01::free(void)
{
	cycles(10);
	obj4_free(object);
}
