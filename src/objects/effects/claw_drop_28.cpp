/**
 *    Name:        objects/effects/claw_drop_28.cpp
 *    Description: the object of type 0x28: the Claw's claw, knocked off him (variant 0, owner the Claw): it
 *                 flies, bounces and lies on the floor with its two other parts (variants 1 and 2) until
 *                 he walks over it and takes it back
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x04A9D6), called by the class-0x08 object loop (count its loop's count): start,
   run and its end. 'unused' unused word (the original's D0). 'jump_offset' step's jump-table offset handed on (the
   original's D1). 'kept_pointer' pointer word the sound request keeps (the original's A4). */
void claw_drop_28::step(uint32_t unused, uint8_t count, uint32_t &jump_offset, uint32_t &kept, uint32_t &sound_third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, claw_drop_28_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(jump_offset, kept, sound_third, kept_pointer);
		return;
	case RUN:
		run(count, jump_offset, kept, sound_third, kept_pointer);
		return;
	case FREE:
	case FREE_TOO:
		free();
		return;
	default:
		invalid_jump(claw_drop_28_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The parts take their animation: variant 1 animation 2, variant 2 animation 3 (4 when spawn_param is
   set). The claw flies (x 0x380 its way, y 0x400 slowing by 0x40) in draw list 2 for 0x100 frames once
   landed, with palette 1 (0x10 for player 2's), requests its sound (0x1A8/0x1A9, 0x90) and takes
   animation 0. p_owner the owner after the claw's start. 'sound_pair' the sound pair requested, 0 after (the
   original's D1). 'kept' saved and restored around the sound request (the original's D2). 'sound_third' the
   request's third longword (0x90) (the original's D3). */
void claw_drop_28::init(uint32_t &sound_pair, uint32_t &kept, uint32_t &sound_third, ram_ref<struct player> p_owner)
{
	object->state += 2u;
	cycles((object->variant != 0u) ? 38 : 36);
	if (object->variant != 0u)
	{
		cycles((object->variant == 2u) ? 26 : 24);
		if (object->variant != 2u)
		{
			cycles(22);
			anim::install(2u, rom_pointer(claw_drop_28_anim_table_ADDRESS), object);
			return;
		}
		uint32_t anim_index = 3u;
		cycles((object->spawn_param == 0u) ? 26 : 24);
		if (object->spawn_param != 0u)
		{
			anim_index = 4u;
			cycles(4);
		}
		cycles(18);
		anim::install(anim_index, rom_pointer(claw_drop_28_anim_table_ADDRESS), object);
		return;
	}
	object->list_index = 2u;
	object->vel_x = 0x380u;
	object->vel_y = 0x400u;
	object->accel_x = 0u;
	object->accel_y = 0x40u;
	cycles((object->facing == FACING_LEFT) ? 102 : 100);
	if (object->facing != FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		cycles(16);
	}
	p_owner = pointer_to((int16_t)object->owner);
	object->timer = 1u;
	object->timer_b = 0u;
	object->palette_override = 1u;
	object->palette = 1u;
	cycles((p_owner->index == PLAYER_1) ? 82 : 80);
	if (p_owner->index != PLAYER_1)
	{
		object->palette = 0x10u;
		cycles(16);
	}
	uint32_t sounds = 0x1A901A8u;
	set_low_word(sound_third, 0x90u);
	cycles(38);
	sound_req_object_facing(object, sounds, kept, sound_third, p_owner.address);
	cycles(22);
	anim::install(0u, rom_pointer(claw_drop_28_anim_table_ADDRESS), object);
	sound_pair = sounds;
}

/* Landed (my.landed), it counts its frames (timer, timer_b as one word) down and frees its slot at their
   end, slowing and bouncing off the floor (y 0x28) at half speed meanwhile, animated. Otherwise the claw
   runs its substate (fly, bounce, wait to be taken back), variant 2 animates and variant 1 stays as it
   is. 'jump_offset' jump offset and frame slot word, then the cull's word handed back (the original's D1).
   'sound_third' sound request's third word (the original's D3). 'kept_pointer' pointer word the sound request keeps
   (the original's A4). */
void claw_drop_28::run(uint8_t count, uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &sound_third, uint32_t &kept_pointer)
{
	uint32_t work = jump_offset;
	uint32_t ignored = 0;

	cycles((my.landed != 0u) ? 22 : 20);
	if (my.landed != 0u)
	{
		const uint16_t timer = ((uint32_t)object->timer << 8u) | object->timer_b;
		const uint32_t timer_left = timer - 1u;
		object->timer = (uint8_t)(timer_left >> 8u);
		object->timer_b = (uint8_t)timer_left;
		cycles((timer != 1u) ? 26 : 24);
		if (timer == 1u)
		{
			cycles(10);
			obj8_free(address_of(object));
			jump_offset = work;
			return;
		}
		cycles(18);
		apply_friction(object);
		cycles(((uint16_t)object->pos_y >= 0x28u) ? 26 : 24);
		if ((uint16_t)object->pos_y < 0x28u)
		{
			object->vel_y = (int16_t)(0u - object->vel_y) >> 1;
			object->pos_y = 0x29;
			cycles(52);
		}
		cycles(18);
		anim::advance(object, work, ignored);
		cycles(10);
		jump_offset = obj_cull_service(work);
		return;
	}
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant == 0u)
	{
		const uint8_t substate = object->substate;
		set_low_word(work, claw_drop_28_step_state_2_table[substate / 2u]);
		cycles(48);
		switch (substate)
		{
		case FLY:
			work = fly(work);
			break;
		case BOUNCE:
			work = bounce(kept_pointer);
			break;
		case WAIT_PICKUP:
			wait_pickup(count, work, kept_pan, sound_third, kept_pointer);
			break;
		default:
			invalid_jump(claw_drop_28_step_state_2_table_ADDRESS + (int16_t)work);
		}
		cycles(10);
		jump_offset = obj_cull_service(work);
		return;
	}
	cycles((object->variant != 2u) ? 26 : 24);
	if (object->variant == 2u)
	{
		cycles(18);
		anim::advance(object, work, ignored);
	}
	cycles(10);
	jump_offset = obj_cull_service(work);
}

/* Flies, slowing, held inside the screen; below the floor (y 0x28) it goes back up to it and bounces
   (y 0x1C0). 'frame_slot' frame slot word handed to the edge stop and advance (the original's D1). */
uint32_t claw_drop_28::fly(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(object);
	cycles(18);
	frame_slot = screen_edge_stop(frame_slot);
	cycles(((uint16_t)object->pos_y >= 0x28u) ? 26 : 24);
	if ((uint16_t)object->pos_y < 0x28u)
	{
		object->substate += 2u;
		object->pos_y = 0x28;
		object->vel_y = 0x1C0u;
		cycles(48);
	}
	cycles(10);
	anim::advance(object, frame_slot, ignored);
	return frame_slot;
}

/* Bounces, slowing, held inside the screen; below the floor it lies there (animation 1) and spawns its
   parts at its place: variant 1 (facing its way, its address in the claw's owner_low) and variant 2
   (spawn_param the owner's index, +0x381, its address in my.offset_x). p_part the last part, as the
   original leaves it (the original's A4). 'frame_word' the screen edge stop's word, then the frame word (the original's D1). */
uint32_t claw_drop_28::bounce(ram_ref<struct object> p_part)
{
	ram_ptr<struct object> part = p_part;
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(object);
	cycles(18);
	uint32_t frame_word = screen_edge_stop(0u);
	cycles(((uint16_t)object->pos_y >= 0x28u) ? 26 : 24);
	if ((uint16_t)object->pos_y >= 0x28u)
	{
		cycles(10);
		anim::advance(object, frame_word, ignored);
		p_part = part;
		return frame_word;
	}
	object->substate += 2u;
	cycles(34);
	bool none_free = false;
	obj8_alloc(ignored, part.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		part->active = 1u;
		part->obj_type = OBJ_CLAW_DROP_28;
		part->variant = 1u;
		part->pos_x = object->pos_x;
		part->pos_y = object->pos_y;
		part->facing = object->facing;
		object->owner_low = address_of(part);
		cycles(138);
		obj8_alloc(ignored, part.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			part->active = 1u;
			part->obj_type = OBJ_CLAW_DROP_28;
			part->variant = 2u;
			part->pos_x = object->pos_x;
			part->pos_y = object->pos_y;
			part->spawn_param = mem_read8((int16_t)object->owner + 0x381u);
			my.offset_x = address_of(part);
			cycles(132);
		}
	}
	cycles(22);
	anim::install(1u, rom_pointer(claw_drop_28_anim_table_ADDRESS), object);
	p_part = part;
	return frame_word;
}

/* Every fourth frame (by the frame number and the object loop's count), when its owner stands (state
   phase 2, state 0) within 0x18 of it in x and 0x10 in y, he takes it back: it and its two parts move
   on (the parts' states, the bytes at +2 of the addresses it kept), his claw hits clear and his claw
   flag set, his hit boxes the claw's again (the table at 0x10026C: entry 0x2C, 0x70 for the old Claw
   played by a human), and the sound (0x1A8/0x1A9, 0x90) by its facing. 'sound_id' sound word handed to the sound
   request (the original's D1). 'third' sound request's third word (the original's D3). */
void claw_drop_28::wait_pickup(uint8_t count, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t phase = (frame_number + count) & 3u;
	cycles((phase != 0u) ? 34 : 36);
	if (phase == 0u)
	{
		const ram_ptr<struct actor> owner_actor = pointer_to((int16_t)object->owner);
		const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
		cycles((owner_actor->state_phase != 2u) ? 38 : 36);
		if (owner_actor->state_phase == 2u)
		{
			cycles((owner_actor->state != 0u) ? 22 : 20);
			if (owner_actor->state == 0u)
			{
				const uint16_t near_x = (uint16_t)(object->pos_x - owner_actor->pos_x + 0x18u);
				cycles((near_x > 0x30u) ? 50 : 48);
				if (near_x <= 0x30u)
				{
					const uint16_t near_y = (uint16_t)(object->pos_y - owner_actor->pos_y + 0x10u);
					cycles((near_y > 0x20u) ? 50 : 48);
					if (near_y <= 0x20u)
					{
						object->state += 2u;
						const uint32_t part_1 = (int16_t)object->owner_low;
						mem_write8(part_1 + 2u, mem_read8(part_1 + 2u) + 2u);
						const uint32_t part_2 = (int16_t)my.offset_x;
						mem_write8(part_2 + 2u, mem_read8(part_2 + 2u) + 2u);
						owner->claw_hits = 0u;
						owner->claw_flag = 1u;
						uint16_t hitbox_entry = 0x2Cu;
						cycles((owner->human_controlled == 0u) ? 134 : 132);
						if (owner->human_controlled != 0u)
						{
							cycles((owner->char_old == 0u) ? 22 : 20);
							if (owner->char_old != 0u)
							{
								hitbox_entry = 0x70u;
								cycles(8);
							}
						}
						owner_actor->hitbox_ptr = TABLE32(claw_weapon_roll_data, hitbox_entry);
						sound_id = 0x1A901A8u;
						set_low_word(third, 0x90u);
						cycles(72);
						sound_req_object_facing(object, sound_id, kept_pan, third, kept_pointer);
						return;
					}
				}
			}
		}
	}
	cycles(16);
}

/* Frees its slot. */
void claw_drop_28::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* Stops it (vel_x 0) at the screen's edges: its x less 0x18 left of screen_x, or its x plus 0x18 at
   screen_x plus 0x180 or right of it. Hands back 'edge_x' with the edge it last tested in its low word. 'edge_x' word
   whose low half takes the screen edge x, handed back (the original's D1). */
uint32_t claw_drop_28::screen_edge_stop(uint32_t edge_x)
{
	const uint16_t left = (uint16_t)(object->pos_x - 0x18u);

	set_low_word(edge_x, screen_x);
	const uint16_t past_left = left - edge_x;
	cycles((int16_t)past_left >= 0 ? 46 : 44);
	if ((int16_t)past_left < 0)
	{
		object->vel_x = 0u;
		cycles(32);
		return edge_x;
	}
	set_low_word(edge_x, edge_x + 0x180u);
	const uint16_t past_right = left + 0x30u - edge_x;
	cycles((int16_t)past_right < 0 ? 42 : 40);
	if ((int16_t)past_right >= 0)
	{
		object->vel_x = 0u;
		cycles(16);
	}
	cycles(16);
	return edge_x;
}
