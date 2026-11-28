/**
 *    Name:        projectiles/ryu_hadouken_05.cpp
 *    Description: the projectile of type 0x05 (class 0x04): Ryu and Ken's fireball, which shrinks as it flies
 *                 and, past its range, lingers
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x071FA4), called by the class-0x04 object loop: launch, fly, linger and free. 'cleared' the
   zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to
   the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed
   on to the state (saved around a launch's sound request) (the original's D2). 'third' the caller's third word,
   handed on to the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer' the caller's A4,
   handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void ryu_hadouken_05::dispatch(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | ryu_hadouken_05_dispatch_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		dispatch_word = launch(sound_pan, third, kept_pointer);
		return;
	case FLY:
		fly(dispatch_word, kept_pointer);
		return;
	case LINGER:
		linger(dispatch_word, kept_pointer);
		return;
	case FREE:
		free();
		return;
	default:
		invalid_jump(ryu_hadouken_05_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places the fireball 0x5D ahead of its owner and 0x36 up, sets its hit box, motion, strength and animation
   by its variant (the strong one's, spawn_param negative, four on, palette 0xF), and requests its sound on its
   owner's side. 'sound_id' the sound pair requested, handed back cleared by the request (the original's D1).
   'sound_pan' the caller's pan word, saved around the sound request (the original's D2). 'third' the caller's third
   word, its low word set to 0xC0 for the sound request (the original's D3). 'kept_pointer' the caller's A4, saved
   around the sound request (the original's A4). */
uint32_t ryu_hadouken_05::launch(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	object->state += 2u;
	my.seen = 0u;
	my.distance_travelled = 0u;
	object->onscreen = 1u;
	object->life = 0x100u;
	object->step_index = object->facing ^ 1u;

	uint16_t ahead = 0x5Du;
	cycles((object->facing != FACING_LEFT) ? 150 : 148);
	if (object->facing == FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x36u;
	my.distance_travelled = 0u;
	object->hitbox_ptr = 0x72CFAu;
	object->motion_data = 0x730EEu;

	const uint32_t variant_x2 = (uint16_t)(object->variant * 2u);
	object->data_ptr = TABLE32(ryu_hadouken_05_launch_data_2, variant_x2);
	uint32_t anim_index = variant_x2 >> 2;
	cycles((int8_t)object->spawn_param >= 0 ? 194 : 192);
	if ((int8_t)object->spawn_param < 0)
	{
		anim_index = (uint8_t)(anim_index + 4u);
		cycles(4);
	}
	cycles(18);
	anim::install(anim_index, rom_pointer(ryu_hadouken_05_anim_table_ADDRESS), object);

	/* (palette 0xE for either player: the original writes it again for player 1) */
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	object->palette_override = 1u;
	object->palette = 0xEu;
	cycles((owner->index != PLAYER_1) ? 66 : 64);
	if (owner->index == PLAYER_1)
	{
		object->palette = 0xEu;
		cycles(16);
	}
	cycles((int8_t)object->spawn_param >= 0 ? 22 : 20);
	if ((int8_t)object->spawn_param < 0)
	{
		object->palette = 0xFu;
		cycles(16);
	}
	object->launch_param = ryu_hadouken_05_launch_data[object->variant >> 1];

	const ram_ptr<struct actor> owner_actor = pointer_to((int16_t)object->owner);
	sound_id = 0x1820181u;
	set_low_word(third, 0xC0u);
	cycles(100);
	sound_req_side_of(owner_actor->step_index, (ram_ptr<struct player>)owner_actor, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* Flies while its life lasts and it is on screen, measuring how far it went: by its variant it shrinks (2
   once, 4 twice: fly_shrink_once, fly_shrink_twice) and, past its range, lingers (range_check). Spent (life
   0xFFFF), it leaves a hit effect (type 0x20, variant 4, the strong one's 7) where it is and frees its owner's
   slot; either way its state moves on. A4 the effect or the owner, as the original leaves A4. 'frame_slot' the
   caller's D1, its low word handed back as the animation and cull leave it (the original's D1). 'kept_pointer' the
   caller's A4, handed back as the hit effect's or owner's address where it bursts (the original's A4). */
void ryu_hadouken_05::fly(uint32_t &frame_slot, uint32_t &kept_pointer)
{
	uint32_t effect_or_owner = kept_pointer;
	uint32_t fly_index = 0, ignored = 0, ignored_2 = 0;

	cycles((int16_t)object->life < 0 ? 22 : 24);
	if ((int16_t)object->life >= 0)
	{
		cycles((object->onscreen == 0u) ? 22 : 24);
		if (object->onscreen != 0u)
		{
			const uint16_t pos_x = (uint16_t)object->pos_x;
			cycles(30);
			object_motion(object, fly_index, ignored);
			my.distance_travelled += pos_x - object->pos_x;
			fly_index |= object->variant;    /* (the variant into what object_motion leaves in D0's low byte) */
			uint32_t frame_word = ryu_hadouken_05_fly_table[(int16_t)fly_index / 2];
			cycles(76);
			switch ((uint32_t)(int16_t)fly_index)
			{
			case 0:
				effect_or_owner = range_check(effect_or_owner);
				break;
			case 2:
				fly_shrink_once(frame_word, effect_or_owner);
				break;
			case 4:
				fly_shrink_twice(frame_word, effect_or_owner);
				break;
			default:
				invalid_jump(ryu_hadouken_05_fly_table_ADDRESS + (int16_t)frame_word);
			}
			cycles(18);
			anim::advance(object, frame_word, ignored);
			cycles(10);
			set_low_word(frame_slot, obj_cull_service(frame_word));
			kept_pointer = effect_or_owner;
			return;
		}
	}
	cycles((object->life != 0xFFFFu) ? 26 : 24);
	if (object->life == 0xFFFFu)
	{
		object->state += 2u;
		cycles(34);
		bool none_free = false;
		ignored_2 = obj8_alloc(ignored, effect_or_owner, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			const ram_ptr<struct object> burst = pointer_to(effect_or_owner);
			burst->active = 1u;
			burst->obj_type = OBJ_HIT_EFFECT_20;
			burst->pos_x = object->pos_x;
			burst->pos_y = object->pos_y;
			burst->facing = object->facing;
			burst->variant = 4u;
			burst->spawn_param = object->spawn_param;
			cycles((int8_t)object->spawn_param >= 0 ? 138 : 136);
			if ((int8_t)object->spawn_param < 0)
			{
				burst->variant = 7u;
				cycles(16);
			}
			effect_or_owner = (int16_t)object->owner;
			PLAYER(effect_or_owner)->owned_object_ptr = 0u;
			cycles(28);
		}
	}
	object->state += 2u;
	cycles(32);
	kept_pointer = effect_or_owner;
}

/* Lingers while it is seen and on screen, animating until its animation ends, then moves on; unseen, it frees
   its owner's slot and moves on. p_player the owner where it freed it, as the original leaves A4. 'frame_slot' the
   caller's D1, its low word handed back as the animation and cull leave it (the original's D1). 'kept_pointer' the
   caller's A4 (also given as p_player), untouched here (the original's A4). */
void ryu_hadouken_05::linger(uint32_t &frame_slot, ram_ref<struct player> p_player)
{
	uint32_t frame_word = frame_slot;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles((my.seen == 0u) ? 22 : 20);
	if (my.seen == 0u)
	{
		p_player = pointer_to((int16_t)object->owner);
		p_player->owned_object_ptr = 0u;
		object->state += 2u;
		cycles(60);
		set_low_word(frame_slot, frame_word);
		return;
	}
	cycles((object->onscreen == 0u) ? 22 : 20);
	if (object->onscreen != 0u)
	{
		cycles(18);
		object_motion(object, ignored, ignored_2);
		cycles(18);
		anim::advance(object, frame_word, ignored_2);
		cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
		if ((int16_t)object->anim_frame >= 0)
		{
			cycles(10);
			set_low_word(frame_slot, obj_cull_service(frame_word));
			return;
		}
	}
	object->state += 2u;
	cycles(32);
	set_low_word(frame_slot, frame_word);
}

/* Frees the projectile's slot. */
void ryu_hadouken_05::free(void)
{
	cycles(10);
	obj4_free(object);
}

/* Its range: past 0x180 (travelled either way) it frees its owner's slot and lingers, seen (state LINGER,
   animation 3). Hands back the owner then, else 'kept_pointer' as it was (A4). */
uint32_t ryu_hadouken_05::range_check(uint32_t kept_pointer)
{
	uint16_t travelled = my.distance_travelled;
	cycles((int16_t)my.distance_travelled >= 0 ? 22 : 20);
	if ((int16_t)my.distance_travelled < 0)
	{
		travelled = (uint16_t)-travelled;
		cycles(4);
	}
	cycles((travelled > 0x180u) ? 18 : 20);
	if (travelled <= 0x180u)
	{
		cycles(16);
		return kept_pointer;
	}
	object->state += 2u;
	my.seen = 1u;
	object->substate = 0u;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	owner->owned_object_ptr = 0u;
	cycles(102);
	anim::install(3u, rom_pointer(ryu_hadouken_05_anim_table_ADDRESS), object);
	return address_of(owner);
}

/* Variant 2's size by its substate (its table): shrinks once past 0xC0 (animation 0), then keeps to its
   range. 'frame_slot' the caller's D1, its low word handed back as the shrink leaves it (the original's D1).
   'kept_pointer' the caller's A4, handed back as the owner's address once past its range (the original's A4). */
void ryu_hadouken_05::fly_shrink_once(uint32_t &frame_slot, uint32_t &kept_pointer)
{
	uint32_t frame_word = ryu_hadouken_05_fly_shrink_once_table[object->substate / 2u];
	cycles(40);
	switch (object->substate)
	{
	case 0:
		frame_word = fireball_shrink(0xC0u, 0u, ryu_hadouken_05_anim_table_ADDRESS, frame_word);
		break;
	case 2:
		kept_pointer = range_check(kept_pointer);
		break;
	default:
		invalid_jump(ryu_hadouken_05_fly_shrink_once_table_ADDRESS + (int16_t)frame_word);
	}
	set_low_word(frame_slot, frame_word);
}

/* Variant 4's size by its substate (its table): shrinks past 0x80 (animation 2), again past 0x100 (animation
   0), then keeps to its range. 'frame_slot' the caller's D1, its low word handed back as the shrink leaves it (the
   original's D1). 'kept_pointer' the caller's A4, handed back as the owner's address once past its range (the
   original's A4). */
void ryu_hadouken_05::fly_shrink_twice(uint32_t &frame_slot, uint32_t &kept_pointer)
{
	uint32_t frame_word = ryu_hadouken_05_fly_shrink_twice_table[object->substate / 2u];
	cycles(40);
	switch (object->substate)
	{
	case 0:
		frame_word = fireball_shrink(0x80u, 2u, ryu_hadouken_05_anim_table_ADDRESS, frame_word);
		break;
	case 2:
		frame_word = fireball_shrink(0x100u, 0u, ryu_hadouken_05_anim_table_ADDRESS, frame_word);
		break;
	case 4:
		kept_pointer = range_check(kept_pointer);
		break;
	default:
		invalid_jump(ryu_hadouken_05_fly_shrink_twice_table_ADDRESS + (int16_t)frame_word);
	}
	set_low_word(frame_slot, frame_word);
}
