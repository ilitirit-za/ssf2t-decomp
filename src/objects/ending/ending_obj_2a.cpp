/**
 *    Name:        objects/ending/ending_obj_2a.cpp
 *    Description: the object of type 0x2A (class 0x08): an ending's pair of pictures that slide in, one from
 *                 above and one from below; when both are in place, the scene's cue 1
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x04AE74: sets up, slides,
   is drawn, and frees its slot. 'unused' 0 from the object loop, unused (the original's D0). 'kept_word' low word:
   the jump word, or the variant word the state leaves (the original's D1). 'new_partner' the partner object made
   (the original's A4). */
void ending_obj_2a::step(uint32_t unused, uint32_t &kept_word, uint32_t &new_partner)
{
	const uint16_t state = object->state;
	uint32_t jump_word = ending_obj_2a_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		init(jump_word, new_partner);
		break;
	case SLIDE:
		jump_word = slide(new_partner);
		break;
	case DRAW:
		jump_word = draw(jump_word);
		break;
	case FREE:
		obj_free();
		break;
	default:
		invalid_jump(ending_obj_2a_step_table_ADDRESS + (int16_t)jump_word);
	}
	set_low_word(kept_word, jump_word);
}

/* The first of the pair (step index 0) goes 0x30 below the screen, doubles its variant and makes its
   partner: an object of its type with the next variant, 0xF0 up, step index 0xFF, whose owner it is
   (spawn parameter 0; with no free slot 0xFF, as if the partner were in place). Then each (step index not
   0) moves on: list 2, x 0xC0, with the speed and the time its variant gives (0x04AEFC, 0x04AF08) and its
   animation (0x04AF58). 'variant_word' the doubled variant in its low word, the first time (the original's D1).
   'new_partner' the partner made (the original's A4). */
void ending_obj_2a::init(uint32_t &variant_word, uint32_t &new_partner)
{
	cycles((object->step_index != 0u) ? 22 : 20);
	if (object->step_index != 0u)
	{
		object->state += 2u;
		object->list_index = 2u;
		object->pos_x = 0xC0;
		object->plane_sel = 0xFFu;
		const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);
		object->vel_y = ending_obj_2a_init_data[variant_x2 / 2u];
		const uint32_t time = ending_obj_2a_init_timer[variant_x2 / 2u];
		object->timer = (uint8_t)(time >> 8u);
		object->timer_b = (uint8_t)time;
		cycles(146);
		anim::install_resolved(rom_pointer(ending_obj_2a_init_anim_record_ADDRESS), object);
		return;
	}

	object->pos_y = -0x30;
	object->step_index = 1u;
	uint16_t variant = (uint16_t)variant_word;
	set_low_byte(variant, object->variant);
	variant = (uint16_t)(variant * 2u);
	object->variant = (uint8_t)variant;

	uint32_t partner_address = new_partner;
	uint32_t ignored = 0;
	bool none_free = false;
	cycles(78);
	obj8_alloc(ignored, partner_address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		object->spawn_param = 0xFFu;
		cycles(32);
	}
	else
	{
		const ram_ptr<struct object> partner = pointer_to(partner_address);
		partner->active = 1u;
		partner->obj_type = OBJ_ENDING_OBJ_2A;
		partner->step_index = 0xFFu;
		set_low_byte(variant, variant + 1u);
		partner->variant = (uint8_t)variant;
		const uint32_t owner = address_of(object);
		partner->owner = (uint16_t)(owner >> 16u);
		partner->owner_low = (uint16_t)owner;
		partner->pos_y = 0xF0;
		object->spawn_param = 0u;
		cycles(128);
	}
	set_low_word(variant_word, variant);
	new_partner = partner_address;
}

/* Slides by its speed while its time lasts and is drawn. Then the partner tells its owner it is in place
   (the owner's spawn parameter 0xFF) and moves on; the first moves on, giving the scene its cue 1, once
   its partner is in place, and is drawn. Hands back the word the draw dispatch leaves (the original's D1).
   'owner_address' the owner, where the partner sets it (the original's A4). */
uint32_t ending_obj_2a::slide(uint32_t &owner_address)
{
	uint32_t dispatch_word = 0;

	cycles(((((uint32_t)object->timer << 8u) | object->timer_b) == 0u) ? 22 : 20);
	if ((((uint32_t)object->timer << 8u) | object->timer_b) != 0u)
	{
		const uint32_t time_left = (((uint32_t)object->timer << 8u) | object->timer_b) - 1u;
		object->timer = (uint8_t)(time_left >> 8u);
		object->timer_b = (uint8_t)time_left;
		object->pos_y += object->vel_y;
		cycles(54);
		dispatch_word = obj_class_dispatch(dispatch_word);
	}
	else
	{
		cycles((int8_t)object->step_index >= 0 ? 22 : 20);
		if ((int8_t)object->step_index < 0)
		{
			owner_address = ((uint32_t)object->owner << 16u) | object->owner_low;
			const ram_ptr<struct object> owner = pointer_to(owner_address);
			owner->spawn_param = 0xFFu;
			object->state += 2u;
			cycles(58);
			dispatch_word = obj_class_dispatch(dispatch_word);
		}
		else
		{
			cycles((object->spawn_param == 0u) ? 22 : 20);
			if (object->spawn_param != 0u)
			{
				scene_cue = 1u;
				object->state += 2u;
				cycles(32);
			}
			dispatch_word = draw(dispatch_word);
		}
	}
	return dispatch_word;
}

/* Is drawn. */
uint32_t ending_obj_2a::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}
