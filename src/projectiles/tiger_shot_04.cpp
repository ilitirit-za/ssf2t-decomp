/**
 *    Name:        projectiles/tiger_shot_04.cpp
 *    Description: the projectile of type 0x04 (class 0x04): Sagat's Tiger Shot, high and low, its launch and flight
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x07138A), called by the class-0x04 object loop: launch, fly, a step and its end. 'cleared' the
   zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to
   the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed
   on to the state (saved around a launch's sound request) (the original's D2). 'third' the caller's third word,
   handed on to the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer' the caller's A4,
   handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void tiger_shot_04::step(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | tiger_shot_04_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		dispatch_word = launch(sound_pan, third, kept_pointer);
		return;
	case FLY:
		fly(dispatch_word, kept_pointer);
		return;
	case CLEAR_OWNER:
		kept_pointer = address_of(obj_state_step_clear_owner(object));
		return;
	case FREE:
		free();
		return;
	default:
		invalid_jump(tiger_shot_04_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places the projectile 0x68 ahead of its owner and 0x4E up (0x26 for the low one, spawn_param), sets its hit
   box, motion, strength (0x071440), palette (player 2's its own) and animation by its variant (the low one's
   three on), and requests its sound on its owner's side. 'sound_id' the sound pair requested, handed back cleared by
   the request (the original's D1). 'sound_pan' the caller's pan word, saved around the sound request (the original's
   D2). 'third' the caller's third word, its low word set to 0xC0 for the sound request (the original's D3).
   'kept_pointer' the caller's A4, saved around the sound request (the original's A4). */
uint32_t tiger_shot_04::launch(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	object->state += 2u;
	object->onscreen = 1u;
	object->life = 0x100u;
	object->step_index = object->facing ^ 1u;

	uint16_t ahead = 0x68u;
	cycles((object->facing != FACING_LEFT) ? 118 : 116);
	if (object->facing == FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x4Eu;
	cycles((object->spawn_param == 0u) ? 58 : 56);
	if (object->spawn_param != 0u)
	{
		object->pos_y -= 0x28u;
		cycles(20);
	}
	object->hitbox_ptr = 0x71E96u;
	object->motion_data = 0x71F78u;

	const uint32_t variant_x2 = (uint16_t)(object->variant * 2u);
	object->data_ptr = TABLE32(tiger_shot_04_launch_data, variant_x2);
	uint32_t anim_index = (uint8_t)variant_x2 >> 2;
	cycles((object->spawn_param == 0u) ? 134 : 132);
	if (object->spawn_param != 0u)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	palette_by_owner();
	cycles(26);
	anim::install(anim_index, rom_pointer(tiger_shot_04_launch_anim_table_ADDRESS), object);

	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	sound_id = 0x18C018Bu;
	set_low_word(third, 0xC0u);
	cycles(54);
	sound_req_side_of(owner->step_index, (ram_ptr<struct player>)owner, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* Its palette by its owner: 2, player 2's 0x11. */
void tiger_shot_04::palette_by_owner(void)
{
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	object->palette_override = 1u;
	object->palette = 2u;
	cycles((owner->index == PLAYER_1) ? 66 : 64);
	if (owner->index != PLAYER_1)
	{
		object->palette = 0x11u;
		cycles(16);
	}
}

/* Flies as the others do (projectile_fly), its palette set again by its owner every frame, 0xE on a frame of
   its animation past the first; spent, it bursts (hit effect variant 5). 'frame_slot' the caller's D1, its low word
   handed back as the animation and cull leave it (the original's D1). 'kept_pointer' the caller's A4, handed back as
   the hit effect's or owner's address where it bursts (the original's A4). */
void tiger_shot_04::fly(uint32_t &frame_slot, uint32_t &kept_pointer)
{
	if (!projectile_in_flight())
	{
		projectile_spend(5u, kept_pointer);
		return;
	}
	uint32_t frame_word = frame_slot;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	object_motion(object, ignored, ignored_2);
	cycles(18);
	anim::advance(object, frame_word, ignored_2);
	palette_by_owner();
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		object->palette = 0xEu;
		cycles(16);
	}
	cycles(10);
	set_low_word(frame_slot, obj_cull_service(frame_word));
}

/* Frees the projectile's slot. */
void tiger_shot_04::free(void)
{
	cycles(10);
	obj4_free(object);
}
