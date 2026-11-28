/**
 *    Name:        objects/effects/player_trail_50.cpp
 *    Description: the object of type 0x50: the trail a player's move leaves every fourth frame
 *                 (spawn_player_trail_50; variant 0 Ken's, 1 the others'), placed by the player's animation
 *                 frame and animated once
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x060E98), called by the object loop: start, animate and its end. 'unused' unused word (the
   original's D0). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t player_trail_50::step(uint32_t unused, uint32_t jump_offset, uint8_t count)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, player_trail_50_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		return start(jump_offset);
	case ANIMATE:
		return animate(jump_offset, count);
	case FREE:
		free();
		return jump_offset;
	default:
		invalid_jump(player_trail_50_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Starts at its owner's position; if the owner's animation frame has no trail point (its high byte clear),
   it moves straight on to FREE. Otherwise it moves by the frame's point (its x the other way facing right;
   Ken's points or the others') and a random x step, and installs a random one of four animations (rising
   ones while the owner rises). Hands back the word the random step was made in. 'rng_taps' offset word, then
   the random call's taps (the original's D1). */
uint32_t player_trail_50::start(uint32_t rng_taps)
{
	object->state += 2u;
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	object->pos_x = owner->pos_x;
	object->pos_y = owner->pos_y;
	const uint8_t point = (uint8_t)(owner->anim_frame >> 8u);
	cycles((point == 0u) ? 90 : 88);
	if (point == 0u)
	{
		object->state += 2u;
		cycles(32);
		return rng_taps;
	}
	const uint16_t point_x2 = (uint16_t)((point & 0xFu) * 2u);

	uint32_t offsets_x = player_trail_50_start_data_2_ADDRESS;
	cycles((object->variant == 0u) ? 42 : 40);
	if (object->variant != 0u)
	{
		offsets_x = player_trail_50_start_data_4_ADDRESS;
		cycles(8);
	}
	set_low_word(rng_taps, DATA16(offsets_x + point_x2));
	cycles((owner->facing == FACING_LEFT) ? 36 : 38);
	if (owner->facing != FACING_LEFT)
	{
		set_low_word(rng_taps, 0u - rng_taps);
		cycles(4);
	}
	object->pos_x += rng_taps;

	uint32_t offsets_y = player_trail_50_start_data_3_ADDRESS;
	cycles((object->variant == 0u) ? 46 : 44);
	if (object->variant != 0u)
	{
		offsets_y = player_trail_50_start_data_5_ADDRESS;
		cycles(8);
	}
	set_low_word(rng_taps, DATA16(offsets_y + point_x2));
	object->pos_y += rng_taps;

	bool ignored_zero = false;
	cycles(48);
	const uint32_t random = rng(rng_taps, ignored_zero);
	uint32_t step_x = rng_taps;
	set_low_byte(step_x, random);
	step_x &= ~0xFFE1u;
	set_low_word(step_x, step_x + player_trail_50_start_data[(uint16_t)step_x / 2u]);
	object->pos_x = (uint16_t)object->pos_x + step_x;

	uint32_t anim_table = player_trail_50_init_anim_table_ADDRESS;
	cycles((int16_t)owner->vel_y >= 0 ? 72 : 70);
	if ((int16_t)owner->vel_y < 0)
	{
		anim_table = player_trail_50_init_anim_table_2_ADDRESS;
		cycles(8);
	}
	cycles(26);
	/* the original's ROR.W #1 of the random number, of which it keeps two bits */
	anim::install((random >> 1) & 3u, rom_pointer(anim_table), object);
	return step_x;
}

/* Animates until its animation ends (then it moves on to FREE), and hands itself to the cull service on
   every other frame only (by the frame number and its slot). 'frame_slot' frame slot word handed to the advance and
   cull (the original's D1). */
uint32_t player_trail_50::animate(uint32_t frame_slot, uint8_t count)
{
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles((int8_t)(uint8_t)(object->anim_frame >> 8u) < 0 ? 22 : 20);
	if ((int8_t)(uint8_t)(object->anim_frame >> 8u) < 0)
	{
		object->state += 2u;
		cycles(16);
		cycles(16);
		return frame_slot;
	}
	const uint8_t odd_frame = (frame_number + count) & 1u;
	cycles((odd_frame != 0u) ? 34 : 32);
	if (odd_frame != 0u)
	{
		cycles(16);
		return frame_slot;
	}
	cycles(10);
	return obj_cull_service(frame_slot);
}

/* Frees the object's slot. */
void player_trail_50::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
