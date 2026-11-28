/**
 *    Name:        projectiles/dhalsim_projectile_09.cpp
 *    Description: the projectile of type 0x09 (class 0x04): a flame at Dhalsim's hand that a hit can fan
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0747DC), called by the class-0x04 object loop: launch, follow, a step and its end. 'cleared'
   the zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set
   to the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word,
   handed on to the state (saved around a launch's sound request) (the original's D2). 'kept_pointer' the caller's
   A4, handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void dhalsim_projectile_09::dispatch(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | dhalsim_projectile_09_dispatch_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		launch(dispatch_word, sound_pan, third, kept_pointer);
		return;
	case FOLLOW:
		follow(dispatch_word, kept_pointer);
		return;
	case CLEAR_OWNER:
		kept_pointer = address_of(obj_state_step_clear_owner(object));
		return;
	case FREE:
		free();
		return;
	default:
		invalid_jump(dhalsim_projectile_09_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places the flame 0x48 from its owner (the other way from the other projectiles) and 0x1E up, sets its
   strength, hit freeze, hit box, motion, palette 0xF and first animation, and requests its sound panned by
   where it is. 'sound_id' the sound pair requested, handed back cleared by the request (the original's D1).
   'sound_pan' the caller's pan word, saved around the sound request (the original's D2). */
void dhalsim_projectile_09::launch(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->onscreen = 1u;
	object->step_index = object->facing ^ 1u;
	object->unk24 = 5u;
	object->script_bank = (object->script_bank & 0xFF00u) | 0x4u;
	object->hitfreeze_self = 0xAu;
	object->life = 0x100u;
	object->hitbox_ptr = 0x74E7Eu;
	object->motion_data = 0x74ED4u;
	object->palette_override = 1u;
	object->palette = 0xFu;

	uint16_t ahead = 0x48u;
	cycles((object->facing == FACING_LEFT) ? 246 : 244);
	if (object->facing != FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x1Eu;
	cycles(66);
	anim::install(0u, rom_pointer(dhalsim_projectile_09_anim_table_ADDRESS), object);

	const uint32_t owner = (int16_t)object->owner;
	sound_id = 0x12B005Bu;
	cycles(34);
	sound_req_pan_x(pointer_to(owner), object, sound_id, sound_pan, third, kept_pointer);
}

/* Burns at its owner's hand (projectile_at_hand) until the owner stops making it (projectile_owner_stopped)
   or its animation ends, then detaches. Its life run out (negative), its second animation plays. While a
   hit freezes it, it animates only every other pair of frames; the freeze's last frame starts its script
   (0x3A00, entry 1) unless one runs. A4 the owner, as the original leaves A4. 'frame_slot' the caller's D1, its low
   word handed back as the animation and cull leave it (the original's D1). 'owner_address' handed back as the
   owner's address (the original's A4). */
void dhalsim_projectile_09::follow(uint32_t &frame_slot, uint32_t &owner_address)
{
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	owner_address = (int16_t)object->owner;
	uint32_t frame_word = projectile_at_hand(dhalsim_projectile_09_follow_data, dhalsim_projectile_09_follow_data_2, owner);

	const auto advance = [&] {
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(object, frame_word, ignored);
	};
	const auto cull = [&] {
		cycles(10);
		set_low_word(frame_slot, obj_cull_service(frame_word));
	};

	if (!projectile_owner_stopped(owner))
	{
		cycles((int16_t)object->life >= 0 ? 22 : 20);
		if ((int16_t)object->life < 0)
		{
			cycles(30);
			anim::install(1u, rom_pointer(dhalsim_projectile_09_anim_table_ADDRESS), object);
			object->life = 0u;
			cycles(16);
		}
		cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
		if ((int16_t)object->anim_frame >= 0)
		{
			cycles((object->hitfreeze_counter == 0u) ? 22 : 20);
			if (object->hitfreeze_counter == 0u)
			{
				advance();
				cull();
				return;
			}
			const uint8_t freeze_left = object->hitfreeze_counter;
			object->hitfreeze_counter = freeze_left - 1u;
			cycles((freeze_left == 1u) ? 26 : 24);
			if (freeze_left == 1u)
			{
				cycles(((uint8_t)object->script_bank != 0u) ? 22 : 20);
				if ((uint8_t)object->script_bank == 0u)
				{
					object->script_index = (object->script_index & 0xFF00u) | 0x1u;
					object->script_bank = (object->script_bank & 0xFFu) | 0x3A00u;
					cycles(32);
				}
				advance();
				cull();
				return;
			}
			cycles((object->hitfreeze_counter & 2u) != 0u ? 26 : 24);
			if ((object->hitfreeze_counter & 2u) != 0u)
				advance();
			else
				cycles(10);
			cull();
			return;
		}
	}
	projectile_detach((ram_ptr<struct player>)owner);
	set_low_word(frame_slot, frame_word);
}

/* Frees the projectile's slot. */
void dhalsim_projectile_09::free(void)
{
	cycles(10);
	obj4_free(object);
}
