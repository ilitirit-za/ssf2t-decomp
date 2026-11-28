/**
 *    Name:        projectiles/shinku_hadouken_08.cpp
 *    Description: the projectile of type 0x08 (class 0x04): Ryu's Shinku Hadouken, which a hit holds and
 *                 scripts
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0741F8), called by the class-0x04 object loop: launch, fly, and its end (twice in the
   table). 'cleared' the zero the object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1,
   its low word set to the state's jump offset and handed on to the state (the original's D1). 'sound_pan' the
   caller's pan word, handed on to the state (saved around a launch's sound request) (the original's D2). 'third' the
   caller's third word, handed on to the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer'
   the caller's A4, handed back as the state leaves it (the effect's or owner's address) (the original's A4). */
void shinku_hadouken_08::dispatch(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | shinku_hadouken_08_dispatch_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case LAUNCH:
		dispatch_word = launch(sound_pan, third, kept_pointer);
		return;
	case FLY:
		fly(dispatch_word, kept_pointer);
		return;
	case FREE:
	case FREE_2:
		free();
		return;
	default:
		invalid_jump(shinku_hadouken_08_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Places the projectile 0x5D ahead of its owner and 0x36 up, sets its strength, hit freeze, hit box, motion
   and animation, and requests its sound on its owner's side. 'sound_id' the sound pair requested, handed back
   cleared by the request (the original's D1). 'sound_pan' the caller's pan word, saved around the sound request (the
   original's D2). 'third' the caller's third word, its low word set to 0xC0 for the sound request (the original's
   D3). 'kept_pointer' the caller's A4, saved around the sound request (the original's A4). */
uint32_t shinku_hadouken_08::launch(uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t sound_id = 0;
	object->state += 2u;
	object->onscreen = 1u;
	object->unk24 = 5u;
	object->script_bank = (object->script_bank & 0xFF00u) | 0x4u;
	object->hitfreeze_self = 0xAu;
	object->hit_influence_b_given = 1u;
	object->life = 0x100u;
	object->step_index = object->facing ^ 1u;

	uint16_t ahead = 0x5Du;
	cycles((object->facing != FACING_LEFT) ? 182 : 180);
	if (object->facing == FACING_LEFT)
	{
		ahead = (uint16_t)-ahead;
		cycles(4);
	}
	object->pos_x += ahead;
	object->pos_y += 0x36u;
	object->hitbox_ptr = 0x744BAu;
	object->motion_data = 0x747B0u;
	object->data_ptr = 0x2F885Cu;
	cycles(138);
	anim::install(0u, rom_pointer(shinku_hadouken_08_launch_anim_table_ADDRESS), object);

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

	const ram_ptr<struct actor> owner_actor = pointer_to((int16_t)object->owner);
	sound_id = 0x1820181u;
	set_low_word(third, 0xC0u);
	cycles(54);
	sound_req_side_of(owner_actor->step_index, (ram_ptr<struct player>)owner_actor, sound_id, sound_pan, third, kept_pointer);
	return sound_id;
}

/* Flies while its life lasts and it is on screen; a hit holds it (hitfreeze_counter), and the hold's last
   frame runs its script (script_bank_step) before it moves again. Out of life or off screen: spent (life
   0xFFFF), it leaves a hit effect (type 0x20, variant 4) where it is; either way it frees its owner's slot and
   its own. A4 the owner or the effect, as the original leaves A4. 'frame_slot' the caller's D1, its low word handed
   back as the animation and cull leave it (the original's D1). 'kept_pointer' the caller's A4, handed back as the
   hit effect's or owner's address where it bursts (the original's A4). */
void shinku_hadouken_08::fly(uint32_t &frame_slot, uint32_t &kept_pointer)
{
	uint32_t frame_word = frame_slot;
	uint32_t effect_or_owner = kept_pointer;
	uint32_t ignored = 0, ignored_2 = 0;

	const auto end = [&] {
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
				burst->variant = 4u;
				cycles(108);
			}
		}
		effect_or_owner = (int16_t)object->owner;
		PLAYER(effect_or_owner)->owned_object_ptr = 0u;
		cycles(28);
		free();
	};

	cycles((int16_t)object->life < 0 ? 22 : 24);
	if ((int16_t)object->life < 0)
		end();
	else
	{
		cycles((object->onscreen == 0u) ? 22 : 24);
		if (object->onscreen == 0u)
			end();
		else
		{
			cycles((object->hitfreeze_counter == 0u) ? 22 : 20);
			if (object->hitfreeze_counter == 0u)
			{
				cycles(18);
				object_motion(object, ignored, ignored_2);
				cycles(18);
				anim::advance(object, frame_word, ignored_2);
			}
			else
			{
				const uint8_t hold_left = object->hitfreeze_counter;
				object->hitfreeze_counter = hold_left - 1u;
				cycles((hold_left != 1u) ? 26 : 24);
				if (hold_left == 1u)
				{
					cycles(18);
					frame_word = script_bank_step(frame_word);
					cycles(18);
					object_motion(object, ignored, ignored_2);
					cycles(18);
					anim::advance(object, frame_word, ignored_2);
				}
			}
			cycles(10);
			frame_word = obj_cull_service(frame_word);
		}
	}
	set_low_word(frame_slot, frame_word);
	kept_pointer = effect_or_owner;
}

/* Frees the projectile's slot. */
void shinku_hadouken_08::free(void)
{
	cycles(10);
	obj4_free(object);
}

/* Runs its script's entry (script_bank's low byte, while not negative: the table 0x07431E): entry 0 sets the
   script on (0x3C), entry 1 sets it on (0x14) with the second hit influence; the others do nothing. 'frame_word' the
   caller's D1, handed back with its low word the script entry's jump offset (the original's D1). */
uint32_t shinku_hadouken_08::script_bank_step(uint32_t frame_word)
{
	const uint8_t entry = (uint8_t)object->script_bank;
	cycles((int8_t)entry < 0 ? 26 : 24);
	if ((int8_t)entry >= 0)
	{
		frame_word = (frame_word & ~0xFFFFu) | shinku_hadouken_08_unk4c_steps_table[entry & 0x7FFFu];
		cycles(32);
		switch (entry)
		{
		case 0:
			script_bank_set_3c();
			return frame_word;
		case 1:
			script_bank_set_14();
			return frame_word;
		case 2:
		case 3:
		case 4:
			break;
		default:
			invalid_jump(shinku_hadouken_08_unk4c_steps_table_ADDRESS + (int16_t)frame_word);
		}
	}
	script_bank_nop();
	return frame_word;
}

/* Script entry 0: sets the script on, 0x3C (script_index's low byte 1). */
void shinku_hadouken_08::script_bank_set_3c(void)
{
	object->script_index = (object->script_index & 0xFF00u) | 0x1u;
	object->script_bank = (object->script_bank & 0xFFu) | 0x3C00u;
	cycles(32);
	script_bank_nop();
}

/* The script's empty entry. */
void shinku_hadouken_08::script_bank_nop(void)
{
	cycles(16);
}

/* Script entry 1: sets the script on, 0x14 (script_index's low byte 1), and the second hit influence 2. */
void shinku_hadouken_08::script_bank_set_14(void)
{
	object->script_index = (object->script_index & 0xFF00u) | 0x1u;
	object->script_bank = (object->script_bank & 0xFFu) | 0x1400u;
	object->hit_influence_b_given = 2u;
	cycles(64);
}
