/**
 *    Name:        objects/effects/projectile_obj_4d.cpp
 *    Description: the object of type 0x4D: what Balrog's dashes and E. Honda's follower
 *                 leave at a player's feet (player_follower_4f::spawn_object_4d), thrown off and animated
 *                 until its animation ends
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x054CDC), called by the object loop: start, move and its end. 'unused' unused word (the
   original's D0). 'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). */
void projectile_obj_4d::step(uint32_t unused, uint8_t count, uint32_t &jump_offset, uint32_t &y_offset)
{
	const uint16_t state = object->state;
	uint32_t offset = projectile_obj_4d_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case START:
		start(offset, y_offset);
		break;
	case MOVE:
		offset = move(offset, count);
		break;
	case FREE:
	case FREE_2:
		free();
		break;
	default:
		invalid_jump(projectile_obj_4d_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Moves the object by its variant's offset (0x054D58's entries: x, the other way facing right, and y), sets
   its speeds (the x speed reversed unless its direction byte is negative), and installs its variant's
   animation (animation 2 on Honda's stage). Hands back the offsets in D1 and D2. 'x_offset' the x offset in its low
   word (the original's D1). 'y_offset' the y offset in its low word (the original's D2). */
void projectile_obj_4d::start(uint32_t &x_offset, uint32_t &y_offset)
{
	object->state += 2u;
	object->list_index = 0u;
	object->plane_sel = 0u;
	object->accel_x = 0u;
	object->accel_y = 0u;

	const uint32_t entry = projectile_obj_4d_start_data_ADDRESS
		+ (int16_t)TABLE16(projectile_obj_4d_start_data, object->variant);
	uint16_t offset_x = DATA16(entry);
	const uint16_t offset_y = DATA16(entry + 2u);
	cycles((object->facing == FACING_LEFT) ? 172 : 170);
	if (object->facing != FACING_LEFT)
	{
		offset_x = (uint16_t)-offset_x;
		cycles(4);
	}
	object->pos_x += offset_x;
	object->pos_y += offset_y;
	object->vel_x = DATA16(entry + 4u);
	object->vel_y = DATA16(entry + 6u);
	cycles((int8_t)my.direction < 0 ? 94 : 92);
	if ((int8_t)my.direction >= 0)
	{
		object->vel_x = 0u - object->vel_x;
		cycles(16);
	}

	uint32_t anim_index = DATA16(entry + 8u);
	cycles((stage_number != STAGE_HONDA) ? 38 : 36);
	if (stage_number == STAGE_HONDA)
	{
		anim_index = 2u;
		cycles(4);
	}
	cycles(18);
	anim::install(anim_index, rom_pointer(projectile_obj_4d_init_anim_table_ADDRESS), object);
	set_low_word(x_offset, offset_x);
	y_offset = (y_offset & 0xFFFF0000u) | offset_y;
}

/* Until its animation's frame byte is set (then it moves on to FREE): moves by its speeds, animates, and
   hands itself to the cull service, on every other frame only (by the frame number and its slot). 'frame_slot' frame
   slot word handed to the advance and cull (the original's D1). */
uint32_t projectile_obj_4d::move(uint32_t frame_slot, uint8_t count)
{
	cycles(((uint8_t)object->anim_frame == 0u) ? 22 : 20);
	if ((uint8_t)object->anim_frame != 0u)
	{
		object->state += 2u;
		cycles(32);
		return frame_slot;
	}
	uint32_t ignored = 0;
	cycles(18);
	apply_velocity(object);
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	/* A quirk of the original: it reads the stage number's high byte (start compares the whole word), so
	   the test for stage 1 here is as good as never true and the culling always goes by the frame. */
	const uint8_t stage_high = (uint8_t)(stage_number >> 8u);
	cycles((stage_high == 1u) ? 26 : 28);
	if (stage_high != 1u)
	{
		const uint8_t odd_frame = (frame_number + count) & 1u;
		cycles((odd_frame == 0u) ? 34 : 32);
		if (odd_frame != 0u)
		{
			cycles(16);
			return frame_slot;
		}
	}
	cycles(10);
	return obj_cull_service(frame_slot);
}

/* Frees the object's slot. */
void projectile_obj_4d::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
