/**
 *    Name:        objects/effects/cpu_entrance_3c.cpp
 *    Description: the object of type 0x3C, spawned by a CPU character's state 8 left of him and 0x60 up
 *                 (dictator_cpu_entrance_effect): it flies off, slowing, flickers out, then sets its
 *                 palette and lets the players move again
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Lets the players move again and frees the object's slot. */
void cpu_entrance_3c::free(void)
{
	players_frozen = 0u;
	cycles(26);
	obj8_free(address_of(object));
}

/* The variant's handler (0x04F11A), called by the class-0x08 object loop: variant 0's states, the only
   variant its table has. 'unused' unused word (the original's D0). 'jump_offset' step's jump-table offset handed on
   (the original's D1). 'third' sound request's third word (the original's D3). */
void cpu_entrance_3c::step(uint32_t unused, uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint8_t variant = object->variant;

	set_low_word(jump_offset, cpu_entrance_3c_step_table[(uint16_t)(variant * 2u) / 2u]);
	cycles(44);
	switch (variant)
	{
	case 0u:
		break;
	default:
		invalid_jump(cpu_entrance_3c_step_table_ADDRESS + (int16_t)jump_offset);
	}
	variant_0_step(jump_offset, kept_pan, third, kept_pointer);
}

/* Variant 0's state handler: start, fly, its palette and its end. 'jump_offset' step's jump-table offset handed on
   (the original's D1). 'third' sound request's third word (the original's D3). */
void cpu_entrance_3c::variant_0_step(uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, cpu_entrance_3c_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
		free();
		return;
	case INIT:
		jump_offset = init(kept_pan, third, kept_pointer);
		return;
	case FLY:
		jump_offset = fly(jump_offset);
		return;
	case SET_PALETTE:
		set_palette();
		return;
	default:
		invalid_jump(cpu_entrance_3c_step_variant_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Sets its draw list 6, plane 0, 0x3E frames to fly (the first 0xC shown every frame), its palette by its
   owner's side (player 1 2, player 2 0x11), its speed and slowing (x 0x200 by 2, y 0x100 by 0xC; x the
   other way when not facing left), and starts its animation and sound. 'sound_id' sound word handed back from the
   start sound (the original's D1). 'third' sound request's third word (the original's D3). */
uint32_t cpu_entrance_3c::init(uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->list_index = 6u;
	object->plane_sel = 0u;
	object->timer = 0x3Eu;
	object->timer_b = 0xCu;
	const ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	object->palette_override = 1u;
	object->palette = 2u;
	cycles((owner->index == PLAYER_1) ? 146 : 144);
	if (owner->index != PLAYER_1)
	{
		object->palette = 0x11u;
		cycles(16);
	}
	object->vel_x = 0x200u;
	object->vel_y = 0x100u;
	object->accel_x = 2u;
	object->accel_y = 0xCu;
	cycles((object->facing == FACING_LEFT) ? 86 : 84);
	if (object->facing != FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(32);
	}
	return start_sound(kept_pan, third, kept_pointer);
}

/* Installs its animation (0x04F20A) and requests its sound (0x193/0x194, 0x90) by its facing. 'sound_id' sound word
   handed to the sound request (the original's D1). 'third' sound request's third word (the original's D3). */
uint32_t cpu_entrance_3c::start_sound(uint32_t &kept_pan, uint32_t &third, uint32_t &kept_pointer)
{
	cycles(26);
	anim::install_resolved(rom_pointer(cpu_entrance_3c_start_sound_anim_record_ADDRESS), object);
	uint32_t sound_id = 0x1940193u;
	set_low_word(third, 0x90u);
	cycles(30);
	sound_req_object_facing(object, sound_id, kept_pan, third, kept_pointer);
	return sound_id;
}

/* Moves, slowing (apply_friction), for its frames, then moves on (state SET_PALETTE). Shown every frame
   for its first ones (timer_b), on odd frames after (substate set). 'jump_offset' jump offset word handed to the
   cull service (the original's D1). */
uint32_t cpu_entrance_3c::fly(uint32_t jump_offset)
{
	const auto show_on_odd_frames = [&]() -> uint32_t {
		cycles((frame_number & 1u) == 0u ? 32 : 30);
		if ((frame_number & 1u) == 0u)
		{
			cycles(16);
			return jump_offset;
		}
		cycles(10);
		return obj_cull_service(jump_offset);
	};

	cycles(18);
	apply_friction(object);
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(48);
		return jump_offset;
	}
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate != 0u)
		return show_on_odd_frames();
	const uint8_t shown_frames = object->timer_b;
	object->timer_b = shown_frames - 1u;
	cycles((shown_frames != 1u) ? 26 : 24);
	if (shown_frames != 1u)
	{
		cycles(10);
		return obj_cull_service(jump_offset);
	}
	object->substate += 2u;
	cycles(16);
	return show_on_odd_frames();
}

/* Copies its 16 colours (0x0468B6) into palette 2 (0x900040), or palette 0x11 (0x900220) when the owner's
   index (+0x381) is player 2's, and moves on (state FREE). */
void cpu_entrance_3c::set_palette(void)
{
	object->state += 2u;
	uint32_t palette = 0x900040u;
	const uint8_t owner_side = mem_read8((int16_t)object->owner + 0x381u);    /* (owner->index) */
	cycles((owner_side == 0u) ? 62 : 60);
	if (owner_side != 0u)
	{
		palette = 0x900220u;
		cycles(12);
	}
	uint32_t colours = cpu_entrance_3c_set_palette_data_2_ADDRESS;
	cycles(22);
	copy_8_lwords(colours, palette);
}
