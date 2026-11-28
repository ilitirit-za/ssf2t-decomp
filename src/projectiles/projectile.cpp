/**
 *    Name:        projectiles/projectile.cpp
 *    Description: what the projectiles (class 0x04) share: their flight and burst
 *    Version:     0.1.0
 *    Created:     19-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Whether the projectile is still flying: its life lasts and it is on screen. */
bool object_methods::projectile_in_flight(void)
{
	cycles((int16_t)object->life < 0 ? 22 : 20);
	if ((int16_t)object->life < 0)
		return false;
	cycles((object->onscreen == 0u) ? 22 : 20);
	return object->onscreen != 0u;
}

/* The end of a projectile's flight: spent (life 0xFFFF), it leaves a hit effect (type 0x20) of
   'burst_variant' where it is and frees its owner's slot; either way its state moves on (twice when spent).
   A4 the effect's object, else the owner, as the original leaves A4. 'kept_pointer' the caller's A4, handed back as
   the hit effect's or owner's address where it bursts (the original's A4). */
void object_methods::projectile_spend(uint8_t burst_variant, uint32_t &kept_pointer)
{
	uint32_t effect_or_owner = kept_pointer;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles((object->life != 0xFFFFu) ? 26 : 24);
	if (object->life == 0xFFFFu)
	{
		object->state += 2u;
		cycles(34);
		bool none_free = false;
		ignored = obj8_alloc(ignored_2, effect_or_owner, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			const ram_ptr<struct object> burst = pointer_to(effect_or_owner);
			burst->active = 1u;
			burst->obj_type = OBJ_HIT_EFFECT_20;
			burst->pos_x = object->pos_x;
			burst->pos_y = object->pos_y;
			burst->facing = object->facing;
			burst->variant = burst_variant;
			effect_or_owner = (int16_t)object->owner;
			PLAYER(effect_or_owner)->owned_object_ptr = 0u;
			cycles(136);
		}
	}
	object->state += 2u;
	cycles(32);
	kept_pointer = effect_or_owner;
}

/* Flies while its life lasts and it is on screen: moves, animates and is culled; then spends itself
   (projectile_spend). The original has this code four times, one for each projectile that uses it
   (hadouken_00 0x06EB5C, yoga_fire_01 0x06EEB4, sonic_boom_03 0x070FCE, air_slasher_07 0x073C18), each with
   its burst. 'frame_slot' the caller's D1, its low word handed back as the animation and cull leave it (the
   original's D1). 'kept_pointer' the caller's A4, handed back as the hit effect's or owner's address where it bursts
   (the original's A4). */
void object_methods::projectile_fly(uint8_t burst_variant, uint32_t &frame_slot, uint32_t &kept_pointer)
{
	if (!projectile_in_flight())
	{
		projectile_spend(burst_variant, kept_pointer);
		return;
	}
	uint32_t frame_word = frame_slot;
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	object_motion(object, ignored, ignored_2);
	cycles(18);
	anim::advance(object, frame_word, ignored_2);
	cycles(10);
	set_low_word(frame_slot, obj_cull_service(frame_word));
}

/* Puts the projectile at its owner's hand: where the owner's animation frame says (by frame, the offset
   ahead, the other way from the owner's own facing, and the offset up). Hands back the offset up, which the
   original leaves in D1. Dhalsim's flames (yoga_flame_02 0x06F57E, dhalsim_projectile_09 0x07486C). */
uint32_t object_methods::projectile_at_hand(const uint16_t *ahead_by_frame, const uint16_t *up_by_frame,
                                            ram_ptr<struct actor> owner)
{
	const uint16_t frame_x4 = (uint16_t)((uint32_t)(int8_t)(uint8_t)owner->anim_frame << 2);
	uint16_t ahead = ahead_by_frame[(int16_t)frame_x4 / 2];
	object->pos_x = owner->pos_x;
	cycles((object->facing == FACING_LEFT) ? 94 : 92);
	if (object->facing != FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	const uint32_t up = up_by_frame[(int16_t)frame_x4 / 2];
	object->pos_y = owner->pos_y;
	object->pos_y += up;
	return up;
}

/* Whether the owner of a projectile at its hand has stopped making it: knocked out (life negative), between
   its move's phases (phase 4), hit, or thrown. */
bool object_methods::projectile_owner_stopped(ram_ptr<struct actor> owner)
{
	cycles((int16_t)owner->life < 0 ? 88 : 86);
	if ((int16_t)owner->life < 0)
		return true;
	cycles((owner->state_phase == 4u) ? 26 : 24);
	if (owner->state_phase == 4u)
		return true;
	cycles((owner->state == PLAYER_HIT) ? 26 : 24);
	if (owner->state == PLAYER_HIT)
		return true;
	cycles((owner->throw_flag != 0u) ? 22 : 20);
	return owner->throw_flag != 0u;
}

/* Moves a projectile at its owner's hand on from its flight; spent (life 0xFFFF), on again, freeing its
   owner's slot. Hands back the owner where it freed it, else 'player' as it was. */
ram_ptr<struct player> object_methods::projectile_detach(ram_ptr<struct player> player)
{
	object->state += 2u;
	cycles((object->life != 0xFFFFu) ? 42 : 40);
	if (object->life == 0xFFFFu)
	{
		object->state += 2u;
		player = pointer_to((int16_t)object->owner);
		player->owned_object_ptr = 0u;
		cycles(44);
	}
	cycles(16);
	return player;
}

/* A big fireball's shrinking as it flies: past 'distance' (travelled either way), its next substate, and the
   animation 'entry' of 'anim_table' (entry + 8, the other colour's, for spawn_param negative) from the frame
   it is at. Hands back D1 as the original leaves it. The original has this nine times: ryu_hadouken_05,
   gou_hadouken_0b and akuma_projectile_0c, three sizes each (0x072180, 0x0721C0, 0x0721EE ...). 'frame_word' the
   caller's D1, handed back as it is or with the new animation's frame offset (the original's D1). */
uint32_t object_methods::fireball_shrink(uint16_t distance, uint16_t entry, uint32_t anim_table, uint32_t frame_word)
{
	uint16_t travelled = object->fireball.distance_travelled;
	cycles((int16_t)object->fireball.distance_travelled >= 0 ? 22 : 20);
	if ((int16_t)object->fireball.distance_travelled < 0)
	{
		travelled = (uint16_t)-travelled;
		cycles(4);
	}
	cycles((travelled < distance) ? 18 : 16);
	if (travelled < distance)
	{
		cycles(16);
		return frame_word;
	}
	object->substate += 2u;
	cycles((int8_t)object->spawn_param >= 0 ? 50 : 48);
	if ((int8_t)object->spawn_param < 0)
	{
		entry += 8u;
		cycles(4);
	}
	const uint32_t animation = anim_table + (int16_t)DATA16(anim_table + entry);
	cycles(36);
	return obj_anim_ptr_from_frame(frame_word, animation, object);
}

/* The state handler of Akuma's big fireballs (gou_hadouken_0b 0x07569A, akuma_projectile_0c 0x0767F8: the same
   code at two places, with their own tables, hit boxes and motions in 'kind'): launch, fly, a step and its
   end. 'dispatch_word' the caller's D1, its low word set to the state's jump offset and handed on to the state (the
   original's D1). 'sound_pan' the caller's pan word, handed on to the state (saved around a launch's sound request)
   (the original's D2). 'third' the caller's third word, handed on to the state (its low word 0xC0 after a launch)
   (the original's D3). 'kept_pointer' the caller's A4, handed back as the state leaves it (the effect's or owner's
   address) (the original's A4). */
void big_fireball::dispatch(const big_fireball_kind &kind, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | kind.dispatch_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		launch(kind, dispatch_word, sound_pan, third, kept_pointer);
		return;
	case FLY:
		fly(kind, dispatch_word, kept_pointer);
		return;
	case CLEAR_OWNER:
		kept_pointer = address_of(obj_state_step_clear_owner(object));
		return;
	case FREE:
		cycles(10);
		obj4_free(object);
		return;
	default:
		invalid_jump(kind.dispatch_table_address + (int16_t)dispatch_word);
	}
}

/* Places the fireball 0x5D ahead of its owner and 0x36 up, sets its hit box, motion, strength and animation
   by its variant; the strong one (spawn_param negative: its animations four on, palette 0xF) also holds its
   target (hit freeze) and, past variant 0, scripts its hits. Requests its sound on its owner's side. 'sound_id' the
   sound pair requested, handed back cleared by the request (the original's D1). 'sound_pan' the caller's pan word,
   saved around the sound request (the original's D2). 'third' the caller's third word, its low word set to 0xC0 for
   the sound request (the original's D3). 'kept_pointer' the caller's A4, saved around the sound request (the
   original's A4). */
void big_fireball::launch(const big_fireball_kind &kind, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->fireball.distance_travelled = 0u;
	object->onscreen = 1u;
	object->life = 0x100u;
	object->step_index = object->facing ^ 1u;

	uint16_t ahead = 0x5Du;
	cycles((object->facing != FACING_LEFT) ? 134 : 132);
	if (object->facing == FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x36u;
	object->fireball.distance_travelled = 0u;
	object->hitbox_ptr = kind.hitbox;
	object->motion_data = kind.motion;

	const uint32_t variant_x2 = (uint16_t)(object->variant * 2u);
	object->data_ptr = DATA32(kind.launch_data_2_address + variant_x2);
	uint32_t anim_index = variant_x2 >> 2;
	cycles((int8_t)object->spawn_param >= 0 ? 194 : 192);
	if ((int8_t)object->spawn_param < 0)
	{
		anim_index = (uint8_t)(anim_index + 4u);
		const uint8_t variant = object->variant;
		cycles((variant == 0u) ? 26 : 24);
		if (variant != 0u)
		{
			object->unk24 = 3u;
			object->script_bank = (object->script_bank & 0xFF00u) | (variant >> 1 & 0xFFu);
			cycles(36);
		}
		object->hitfreeze_self = 0xAu;
		object->hit_influence_b_given = 1u;
		cycles(32);
	}
	cycles(18);
	anim::install(anim_index, rom_pointer(kind.anim_table), object);
	object->palette_override = 1u;
	object->palette = 0xEu;
	cycles((int8_t)object->spawn_param >= 0 ? 54 : 52);
	if ((int8_t)object->spawn_param < 0)
	{
		object->palette = 0xFu;
		cycles(16);
	}
	object->launch_param = kind.launch_data[object->variant >> 1];

	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	sound_id = 0x1820181u;
	set_low_word(third, 0xC0u);
	cycles(100);
	sound_req_side_of(owner->step_index, (ram_ptr<struct player>)owner, sound_id, sound_pan, third, kept_pointer);
}

/* Flies while its life lasts and it is on screen, measuring how far it went and shrinking by its variant (2
   once, 4 twice: fly_shrink_once, fly_shrink_twice); a hit holds it (hitfreeze_counter), and the hold's last
   frame runs its script (obj_script_bank_step) before it moves again. Spent (life 0xFFFF), it leaves a hit
   effect (type 0x20, variant 4, the strong one's 7) where it is and frees its owner's slot; either way its state
   moves on. A4 the effect or the owner, as the original leaves A4. 'frame_slot' the caller's D1, its low word handed
   back as the animation and cull leave it (the original's D1). 'kept_pointer' the caller's A4, handed back as the
   hit effect's or owner's address where it bursts (the original's A4). */
void big_fireball::fly(const big_fireball_kind &kind, uint32_t &frame_slot, uint32_t &kept_pointer)
{
	uint32_t frame_word = frame_slot;
	uint32_t effect_or_owner = kept_pointer;
	uint32_t fly_index = 0, ignored = 0, ignored_2 = 0;

	const auto move = [&] {
		const uint16_t pos_x = (uint16_t)object->pos_x;
		cycles(30);
		object_motion(object, fly_index, ignored);
		object->fireball.distance_travelled += pos_x - object->pos_x;
		fly_index |= object->variant;    /* (the variant into what object_motion leaves in D0's low byte) */
		frame_word = kind.fly_table[(int16_t)fly_index / 2];
		cycles(76);
		switch ((uint32_t)(int16_t)fly_index)
		{
		case 0:
			cycles(16);
			break;
		case 2:
			frame_word = fly_shrink_once(kind, frame_word);
			break;
		case 4:
			frame_word = fly_shrink_twice(kind, frame_word);
			break;
		default:
			invalid_jump(kind.fly_table_address + (int16_t)frame_word);
		}
		cycles(18);
		anim::advance(object, frame_word, ignored);
	};

	cycles((int16_t)object->life < 0 ? 22 : 24);
	if ((int16_t)object->life >= 0)
	{
		cycles((object->onscreen == 0u) ? 22 : 24);
		if (object->onscreen != 0u)
		{
			cycles((object->hitfreeze_counter == 0u) ? 22 : 20);
			if (object->hitfreeze_counter == 0u)
				move();
			else
			{
				const uint8_t hold_left = object->hitfreeze_counter;
				object->hitfreeze_counter = hold_left - 1u;
				cycles((hold_left != 1u) ? 26 : 24);
				if (hold_left == 1u)
				{
					cycles(18);
					obj_script_bank_step();
					move();
				}
			}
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

/* Variant 2's size by its substate (its table): shrinks once past 0xC0 (animation 0), then stays. 'frame_word' the
   caller's D1, its low word the jump offset, handed back as the shrink leaves it (the original's D1). */
uint32_t big_fireball::fly_shrink_once(const big_fireball_kind &kind, uint32_t frame_word)
{
	frame_word = (frame_word & ~0xFFFFu) | kind.shrink_once_table[object->substate / 2u];
	cycles(40);
	switch (object->substate)
	{
	case 0:
		return fireball_shrink(0xC0u, 0u, kind.anim_table, frame_word);
	case 2:
		cycles(16);
		return frame_word;
	default:
		invalid_jump(kind.shrink_once_table_address + (int16_t)frame_word);
	}
}

/* Variant 4's size by its substate (its table): shrinks past 0x80 (animation 2), again past 0x100 (animation 0),
   then stays. 'frame_word' the caller's D1, its low word the jump offset, handed back as the shrink leaves it (the
   original's D1). */
uint32_t big_fireball::fly_shrink_twice(const big_fireball_kind &kind, uint32_t frame_word)
{
	frame_word = (frame_word & ~0xFFFFu) | kind.shrink_twice_table[object->substate / 2u];
	cycles(40);
	switch (object->substate)
	{
	case 0:
		return fireball_shrink(0x80u, 2u, kind.anim_table, frame_word);
	case 2:
		return fireball_shrink(0x100u, 0u, kind.anim_table, frame_word);
	case 4:
		cycles(16);
		return frame_word;
	default:
		invalid_jump(kind.shrink_twice_table_address + (int16_t)frame_word);
	}
}
