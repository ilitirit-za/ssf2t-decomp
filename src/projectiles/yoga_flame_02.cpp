/**
 *    Name:        projectiles/yoga_flame_02.cpp
 *    Description: the projectile of type 0x02 (class 0x04): Dhalsim's Yoga Flame, its launch and its burning at his hand
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06F4F0), called by the class-0x04 object loop: launch, fly, a step and its end. 'cleared' the
   zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to
   the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed
   on to the state (saved around a launch's sound request) (the original's D2). 'kept_pointer' the caller's A4,
   handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void yoga_flame_02::step(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | yoga_flame_02_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		launch(dispatch_word, sound_pan, third, kept_pointer);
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
		invalid_jump(yoga_flame_02_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places Dhalsim's flame 0x48 ahead of him (the other way from the others) and 0x1E up, sets its hit box,
   motion and animation by its variant, and requests its sound panned by where it is. 'sound_id' the sound pair
   requested, handed back cleared by the request (the original's D1). 'sound_pan' the caller's pan word, saved around
   the sound request (the original's D2). */
void yoga_flame_02::launch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->onscreen = 1u;
	object->step_index = object->facing ^ 1u;
	object->life = 0x100u;
	object->hitbox_ptr = 0x70B2Cu;
	object->motion_data = 0x70C42u;

	uint16_t ahead = 0x48u;
	cycles((object->facing == FACING_LEFT) ? 166 : 164);
	if (object->facing != FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x1Eu;
	cycles(82);
	anim::install(object->variant >> 1, rom_pointer(yoga_flame_02_anim_table_ADDRESS), object);

	const uint32_t owner = (int16_t)object->owner;
	sound_id = 0x12B005Bu;
	cycles(34);
	sound_req_pan_x(pointer_to(owner), object, sound_id, sound_pan, third, kept_pointer);
}

/* Burns at Dhalsim's hand (projectile_at_hand) until he stops making it (projectile_owner_stopped) or its own
   animation ends: then it detaches. Its life run out (negative), its last animation (6, or 7 for the variants
   from 6) plays first. p_actor the owner, as the original leaves A6. 'frame_slot' the caller's D1, its low word
   handed back as the animation and cull leave it (the original's D1). 'kept_pointer' the caller's A4 (also given as
   p_actor), untouched here (the original's A4). */
void yoga_flame_02::fly(uint32_t &frame_slot, ram_ref<struct actor> p_actor)
{
	ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	uint32_t frame_word = projectile_at_hand(yoga_flame_02_fly_data, yoga_flame_02_fly_data_2, owner);

	if (projectile_owner_stopped(owner))
	{
		object->life = 0xFFFEu;
		cycles(16);
		owner = projectile_detach((ram_ptr<struct player>)owner);
	}
	else
	{
		cycles((int16_t)object->life >= 0 ? 22 : 20);
		if ((int16_t)object->life < 0)
		{
			uint32_t anim_index = 6u;
			cycles((object->variant < 6u) ? 30 : 28);
			if (object->variant >= 6u)
			{
				anim_index = 7u;
				cycles(4);
			}
			cycles(26);
			anim::install(anim_index, rom_pointer(yoga_flame_02_anim_table_ADDRESS), object);
			object->life = 0u;
			cycles(16);
		}
		cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
		if ((int16_t)object->anim_frame < 0)
			owner = projectile_detach((ram_ptr<struct player>)owner);
		else
		{
			uint32_t ignored = 0;
			cycles(18);
			anim::advance(object, frame_word, ignored);
			cycles(10);
			frame_word = obj_cull_service(frame_word);
		}
	}
	set_low_word(frame_slot, frame_word);
	p_actor = owner;
}

/* Frees the projectile's slot. */
void yoga_flame_02::free(void)
{
	cycles(10);
	obj4_free(object);
}
