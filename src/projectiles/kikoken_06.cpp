/**
 *    Name:        projectiles/kikoken_06.cpp
 *    Description: the projectile of type 0x06 (class 0x04): Chun-Li's Kikoken, which flies its range and fades
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    20-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x07310E), called by the class-0x04 object loop: launch, fly, fade and its end. 'cleared' the
   zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to
   the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed
   on to the state (saved around a launch's sound request) (the original's D2). 'third' the caller's third word,
   handed on to the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer' the caller's A4,
   handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void kikoken_06::step(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | kikoken_06_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		dispatch_word = launch(sound_pan, third, kept_pointer);
		return;
	case FLY:
		fly(dispatch_word, kept_pointer);
		return;
	case FADE:
		dispatch_word = fade(dispatch_word);
		return;
	case FREE:
		free();
		return;
	default:
		invalid_jump(kikoken_06_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places the projectile 0x28 ahead of its owner and 0x38 up, sets its range (0x0731D2) and strength
   (0x0731C6) by its variant, its hit box, motion, palette (player 2's its own) and animation, and requests
   its sound on its owner's side. 'sound_id' the sound pair requested, handed back cleared by the request (the
   original's D1). 'sound_pan' the caller's pan word, saved around the sound request (the original's D2). 'third' the
   caller's third word, its low word set to 0xC0 for the sound request (the original's D3). 'kept_pointer' the
   caller's A4, saved around the sound request (the original's A4). */
uint32_t kikoken_06::launch(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	object->state += 2u;
	object->onscreen = 1u;
	object->step_index = object->facing ^ 1u;
	my.seen = 0u;
	my.distance_travelled = 0u;
	object->life = 0x100u;

	uint16_t ahead = 0x28u;
	cycles((object->facing != FACING_LEFT) ? 150 : 148);
	if (object->facing == FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x38u;
	object->hitbox_ptr = 0x73AC2u;
	object->motion_data = 0x73B44u;

	const uint16_t variant = object->variant;
	my.range = kikoken_06_launch_data[variant / 2u];
	object->data_ptr = TABLE32(kikoken_06_launch_data_2, (uint16_t)(variant * 2u));

	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	object->palette_override = 1u;
	object->palette = 2u;
	cycles((owner->index == PLAYER_1) ? 230 : 228);
	if (owner->index != PLAYER_1)
	{
		object->palette = 0x11u;
		cycles(16);
	}
	cycles(46);
	anim::install(object->variant >> 1, rom_pointer(kikoken_06_anim_table_ADDRESS), object);

	const ram_ptr<struct actor> owner_actor = pointer_to((int16_t)object->owner);
	sound_id = 0x1860185u;
	set_low_word(third, 0xC0u);
	cycles(54);
	sound_req_side_of(owner_actor->step_index, (ram_ptr<struct player>)owner_actor, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* Flies while its life lasts and it is on screen (projectile_in_flight), measuring how far it went; past its range,
   it frees its owner's slot and fades (state FADE, animation 3). Spent (life 0xFFFF), it leaves a hit effect (type
   0x20, variant 4) where it is; out of life or off screen, it ends (end). 'frame_slot' the caller's D1, its low word
   handed back as the animation and cull leave it (the original's D1). 'kept_pointer' the caller's A4, handed back as
   the hit effect's or owner's address, as the original leaves A4 (the original's A4). */
void kikoken_06::fly(uint32_t &frame_slot, uint32_t &kept_pointer)
{
	uint32_t ignored = 0, ignored_2 = 0;

	if (!projectile_in_flight())
	{
		cycles((object->life != 0xFFFFu) ? 26 : 24);
		if (object->life == 0xFFFFu)
		{
			object->state += 2u;
			cycles(34);
			bool none_free = false;
			ignored = obj8_alloc(ignored_2, kept_pointer, none_free);
			cycles(none_free ? 10 : 8);
			if (!none_free)
			{
				const ram_ptr<struct object> burst = pointer_to(kept_pointer);
				burst->active = 1u;
				burst->obj_type = OBJ_HIT_EFFECT_20;
				burst->pos_x = object->pos_x;
				burst->pos_y = object->pos_y;
				burst->facing = object->facing;
				burst->variant = 4u;
				cycles(108);
			}
		}
		kept_pointer = address_of(end());
		return;
	}

	const uint16_t pos_x = (uint16_t)object->pos_x;
	cycles(30);
	object_motion(object, ignored, ignored_2);
	my.distance_travelled += pos_x - object->pos_x;
	uint16_t distance = my.distance_travelled;
	cycles((int16_t)my.distance_travelled >= 0 ? 50 : 48);
	if ((int16_t)my.distance_travelled < 0)
	{
		distance = (uint16_t)-distance;
		cycles(4);
	}
	cycles((my.range < distance) ? 22 : 24);
	if (my.range < distance)
	{
		object->state += 2u;
		my.seen = 1u;
		object->substate = 0u;
		kept_pointer = (int16_t)object->owner;
		PLAYER(kept_pointer)->owned_object_ptr = 0u;
		object->palette_override = 0u;
		cycles(118);
		anim::install(3u, rom_pointer(kikoken_06_anim_table_ADDRESS), object);
		return;
	}
	uint32_t frame_word = frame_slot;
	cycles(18);
	anim::advance(object, frame_word, ignored_2);
	cycles(10);
	set_low_word(frame_slot, obj_cull_service(frame_word));
}

/* Frees its owner's slot and moves on, past the fade, unseen. Hands back the owner. */
ram_ptr<struct player> kikoken_06::end(void)
{
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	owner->owned_object_ptr = 0u;
	object->state += 2u;
	my.seen = 0u;
	cycles(76);
	return owner;
}

/* Fades: animates while it is seen and on screen until its animation ends, then moves on. 'frame_slot' the caller's
   D1, handed back as the animation and cull leave it (the original's D1). */
uint32_t kikoken_06::fade(uint32_t frame_slot)
{
	cycles((my.seen == 0u) ? 22 : 20);
	if (my.seen != 0u)
	{
		cycles((object->onscreen == 0u) ? 22 : 20);
		if (object->onscreen != 0u)
		{
			uint32_t ignored = 0;
			cycles(18);
			anim::advance(object, frame_slot, ignored);
			cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
			if ((int16_t)object->anim_frame >= 0)
			{
				cycles(10);
				return obj_cull_service(frame_slot);
			}
		}
	}
	object->state += 2u;
	cycles(32);
	return frame_slot;
}

/* Frees the projectile's slot. */
void kikoken_06::free(void)
{
	cycles(10);
	obj4_free(object);
}
