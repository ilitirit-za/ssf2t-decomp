/**
 *    Name:        objects/effects/helper_obj_69.cpp
 *    Description: the object of type 0x69: Dee Jay's two overlays (variants 0 and 1, owner his player),
 *                 which follow him and show the animation his frame asks for
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05F810), called by the class-0x08 object loop: start, follow and its end. A4 the
   owner after follow, as the original leaves A4. 'unused' unused word (the original's D0). 'jump_offset' word whose
   low half takes the step's jump-table offset (the original's D1). */
void helper_obj_69::step(uint32_t unused, uint32_t &jump_offset, uint32_t &owner_address)
{
	const uint16_t state = object->state;
	uint32_t offset = helper_obj_69_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		owner_address = init(offset);
		break;
	case FOLLOW:
		owner_address = follow(offset);
		break;
	case FREE:
		obj8_type105_free();
		break;
	default:
		invalid_jump(helper_obj_69_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Sets its palette (1, 0x10 when the owner is player 2: his index, +0x381) and draw list (variant 0:
   8, else 0xA; variant 1: 0xC, else 0xE), keeps the palette, and follows at once. 'dispatch_word' the draw
   dispatch's jump table word in its low word (the original's D1). 'owner_address' its owner, as follow leaves it
   (the original's A4). */
uint32_t helper_obj_69::init(uint32_t &dispatch_word)
{
	uint32_t owner_address = 0;
	object->state += 2u;
	object->palette_override = 1u;
	object->palette = 1u;
	const uint32_t owner = ((uint32_t)object->owner << 16u) | object->owner_low;
	object->list_index = 8u;
	cycles((object->variant != 0u) ? 102 : 100);
	if (object->variant != 0u)
	{
		object->list_index = 0xCu;
		const uint8_t owner_side = mem_read8(owner + 0x381u);    /* (owner->index) */
		cycles((owner_side == 0u) ? 38 : 36);
		if (owner_side != 0u)
		{
			object->list_index = 0xEu;
			object->palette = 0x10u;
			cycles(32);
		}
	}
	else
	{
		const uint8_t owner_side = mem_read8(owner + 0x381u);    /* (owner->index) */
		cycles((owner_side == 0u) ? 22 : 20);
		if (owner_side != 0u)
		{
			object->list_index = 0xAu;
			object->palette = 0x10u;
			cycles(42);
		}
	}
	my.palette_value = object->palette;
	cycles(20);
	owner_address = follow(dispatch_word);
	return owner_address;
}

/* While its owner is active, takes his facing and place and the animation his frame asks for (a number
   from 1; 0 for none): variant 1 the frame's byte 2's bits 4-6 (table 0x05F94C); variant 0 the byte's
   low nibble, from the table at 0x05F940 with the next palette when the frame's byte 0x15 is set, else
   from the table at 0x05F90E and not while the owner is in hit freeze. Hands back the owner in A4. 'dispatch_word'
   the draw dispatch's jump table word in its low word (the original's D1). 'owner_address' its owner (the original's
   A4). */
uint32_t helper_obj_69::follow(uint32_t &dispatch_word)
{
	uint32_t owner_address = 0;
	object->palette = my.palette_value;
	owner_address = ((uint32_t)object->owner << 16u) | object->owner_low;
	const ram_ptr<struct actor> owner = pointer_to(owner_address);
	cycles((owner->active != 0u) ? 58 : 56);
	if (owner->active == 0u)
	{
		cycles(16);
		return owner_address;
	}
	object->facing = owner->facing;
	object->pos_x = owner->pos_x;
	object->pos_y = owner->pos_y;

	uint16_t anim_number = 0;
	uint32_t anim_table = 0;
	cycles((object->variant != 0u) ? 82 : 80);
	if (object->variant != 0u)
	{
		anim_number = (mem_read8(owner->anim_ptr + 2u) >> 4) & 7u;
		cycles((anim_number == 0u) ? 60 : 58);
		if (anim_number == 0u)
		{
			cycles(16);
			return owner_address;
		}
		anim_table = helper_obj_69_obj8_type105_frame_anim_table_3_ADDRESS;
	}
	else
	{
		const uint32_t frame = owner->anim_ptr;
		const uint8_t alternate = mem_read8(frame + 0x15u);
		cycles((alternate != 0u) ? 38 : 36);
		if (alternate != 0u)
		{
			object->palette++;
			anim_number = mem_read8(owner->anim_ptr + 2u) & 0xFu;
			cycles((anim_number == 0u) ? 66 : 64);
			if (anim_number == 0u)
			{
				cycles(16);
				return owner_address;
			}
			anim_table = helper_obj_69_obj8_type105_frame_anim_table_2_ADDRESS;
		}
		else
		{
			cycles((owner->hitfreeze_counter != 0u) ? 22 : 20);
			if (owner->hitfreeze_counter != 0u)
			{
				cycles(16);
				return owner_address;
			}
			anim_number = mem_read8(frame + 2u) & 0xFu;
			cycles((anim_number == 0u) ? 30 : 28);
			if (anim_number == 0u)
			{
				cycles(16);
				return owner_address;
			}
			anim_table = helper_obj_69_obj8_type105_frame_anim_table_ADDRESS;
		}
	}
	cycles(30);
	anim::install((uint16_t)(anim_number - 1u), rom_pointer(anim_table), object);
	cycles(10);
	set_low_word(dispatch_word, obj_cull_service(dispatch_word));
	return owner_address;
}
