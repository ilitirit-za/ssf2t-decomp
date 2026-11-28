/**
 *    Name:        projectiles/gou_hadouken_0a.cpp
 *    Description: the projectile of type 0x0A (class 0x04): Akuma's Gou Hadouken, on the ground or from the
 *                 air (its variants from 6), which bursts where it meets the ground
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x07510A), called by the class-0x04 object loop: launch, fly, end and free. 'cleared' the zero
   the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to the
   state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed on
   to the state (saved around a launch's sound request) (the original's D2). 'third' the caller's third word, handed
   on to the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer' the caller's A4, handed
   back as the state leaves it (the effect's or owner's address) (the original's A4). */
void gou_hadouken_0a::step(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | gou_hadouken_0a_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		dispatch_word = launch(sound_pan, third, kept_pointer);
		return;
	case FLY:
		fly(dispatch_word, kept_pointer);
		return;
	case END:
		kept_pointer = end();
		return;
	case FREE:
		free();
		return;
	default:
		invalid_jump(gou_hadouken_0a_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Launches it: the variants from 6 are the air one's (launched, the variant 6 less), placed 0x24 ahead and
   0x34 up, the ground one 0x2A ahead and 0x3C up; sets its hit box, motion, strength (by variant), animation
   (the CPU's three on), palette 0xE, and requests its sound on its owner's side. 'sound_id' the sound pair
   requested, handed back cleared by the request (the original's D1). 'up_word' the caller's D2, handed back with its
   low word the launch's offset up (saved around the sound request) (the original's D2). 'third' the caller's third
   word, its low word set to 0xC0 for the sound request (the original's D3). 'kept_pointer' the caller's A4, saved
   around the sound request (the original's A4). */
uint32_t gou_hadouken_0a::launch(uint32_t &up_word, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	uint32_t up = up_word;

	object->state += 2u;
	my.launched = 0u;
	cycles((object->variant < 6u) ? 58 : 56);
	if (object->variant >= 6u)
	{
		object->variant -= 6u;
		my.launched = 1u;
		cycles(32);
	}
	object->onscreen = 1u;
	object->life = 0x100u;

	uint16_t ahead = 0x2Au;
	set_low_word(up, 0x3Cu);
	cycles((my.launched == 0u) ? 70 : 68);
	if (my.launched != 0u)
	{
		ahead = 0x24u;
		set_low_word(up, 0x34u);
		cycles(16);
	}
	object->step_index = 0xAu;
	cycles((object->facing != FACING_LEFT) ? 38 : 36);
	if (object->facing == FACING_LEFT)
	{
		object->step_index = 0x16u;
		ahead = (uint16_t)-ahead;
		cycles(20);
	}
	object->pos_x += ahead;
	object->pos_y += up;
	object->hitbox_ptr = 0x75564u;
	object->motion_data = 0x7566Eu;

	const uint32_t variant_x2 = (uint16_t)(object->variant * 2u);
	object->data_ptr = TABLE32(gou_hadouken_0a_launch_data, variant_x2);
	uint32_t anim_index = variant_x2 >> 2;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	cycles((owner->human_controlled != 0u) ? 178 : 176);
	if (owner->human_controlled == 0u)
	{
		anim_index = (uint8_t)(anim_index + 3u);
		cycles(4);
	}
	cycles(26);
	anim::install(anim_index, rom_pointer(gou_hadouken_0a_launch_anim_table_ADDRESS), object);

	/* (palette 0xE for either player: the original writes it again for player 1) */
	object->palette_override = 1u;
	object->palette = 0xEu;
	cycles((owner->index != PLAYER_1) ? 66 : 64);
	if (owner->index == PLAYER_1)
	{
		object->palette = 0xEu;
		cycles(16);
	}

	const ram_ptr<struct actor> owner_actor = pointer_to((int16_t)object->owner);
	sound_id = 0x1840183u;
	set_low_word(third, 0xC0u);
	cycles(54);
	up_word = up;
	sound_req_side_of(owner_actor->step_index, (ram_ptr<struct player>)owner_actor, sound_id, up_word, third, kept_pointer);
	return sound_id;
}

/* Flies while its life lasts and it is on screen; reaching the ground (stage_ground_y), or spent (life 0xFFFF),
   it leaves a hit effect (type 0x20, variant 8) where it is and frees its owner's slot; out of life or off
   screen it moves on. A4 the effect or the owner, as the original leaves A4. 'frame_slot' the caller's D1, its low
   word handed back as the animation and cull leave it (the original's D1). 'kept_pointer' the caller's A4, handed
   back as the hit effect's or owner's address where it bursts (the original's A4). */
void gou_hadouken_0a::fly(uint32_t &frame_slot, uint32_t &kept_pointer)
{
	uint32_t frame_word = frame_slot;
	uint32_t effect_or_owner = kept_pointer;
	uint32_t ignored = 0, ignored_2 = 0;

	const auto burst = [&] {
		object->state += 2u;
		cycles(34);
		bool none_free = false;
		ignored = obj8_alloc(ignored_2, effect_or_owner, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			const ram_ptr<struct object> effect = pointer_to(effect_or_owner);
			effect->active = 1u;
			effect->obj_type = OBJ_HIT_EFFECT_20;
			effect->pos_x = object->pos_x;
			effect->pos_y = object->pos_y;
			effect->facing = object->facing;
			effect->variant = 8u;
			cycles(126);
			effect_or_owner = owner_slot_clear();
		}
		next_state();
	};
	const auto burst_if_spent = [&] {
		cycles((object->life != 0xFFFFu) ? 26 : 24);
		if (object->life != 0xFFFFu)
			next_state();
		else
			burst();
	};

	cycles((int16_t)object->life < 0 ? 22 : 20);
	if ((int16_t)object->life < 0)
		burst_if_spent();
	else
	{
		cycles((object->onscreen == 0u) ? 22 : 20);
		if (object->onscreen == 0u)
			burst_if_spent();
		else
		{
			cycles(18);
			object_motion(object, ignored, ignored_2);
			const uint16_t ground_y = stage_ground_y;
			const uint16_t pos_y = object->pos_y;
			frame_word = (uint16_t)(pos_y - ground_y);
			cycles((int16_t)pos_y < (int16_t)ground_y ? 34 : 32);
			if ((int16_t)pos_y < (int16_t)ground_y)
				burst();
			else
			{
				cycles(18);
				anim::advance(object, frame_word, ignored_2);
				cycles(10);
				frame_word = obj_cull_service(frame_word);
			}
		}
	}
	set_low_word(frame_slot, frame_word);
	kept_pointer = effect_or_owner;
}

/* Moves its state on. */
void gou_hadouken_0a::next_state(void)
{
	object->state += 2u;
	cycles(32);
}

/* Clears its owner's slot for it: the air one's (owned_object2_ptr) or the ground one's (owned_object_ptr).
   Hands back the owner's address. */
uint32_t gou_hadouken_0a::owner_slot_clear(void)
{
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	cycles((my.launched != 0u) ? 42 : 40);
	if (my.launched != 0u)
		owner->owned_object2_ptr = 0u;
	else
	{
		owner->owned_object_ptr = 0u;
		cycles(8);
	}
	cycles(28);
	return (int16_t)object->owner;
}

/* Moves its state on and clears its owner's slot for it. Hands back the owner's address. */
uint32_t gou_hadouken_0a::end(void)
{
	object->state += 2u;
	cycles(26);
	return owner_slot_clear();
}

/* Frees the projectile's slot. */
void gou_hadouken_0a::free(void)
{
	cycles(10);
	obj4_free(object);
}
