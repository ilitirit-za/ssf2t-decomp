/**
 *    Name:        objects/effects/hit_effect_20.cpp
 *    Description: the object of type 0x20: the hit effect (a hit's flash, a spent projectile's burst), its
 *                 palette by its variant and owner, a random jog of its place, and its animation once through
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Frees the effect's slot. */
void hit_effect_20::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* The state handler (0x04C8BE), called by the class-0x08 object loop: start, animate and its end. 'unused' unused
   word (the original's D0). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t hit_effect_20::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, hit_effect_20_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_offset);
	case ANIMATE:
		return animate(jump_offset);
	case FREE:
		free();
		return jump_offset;
	default:
		invalid_jump(hit_effect_20_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Variants 0 to 2 take palette 0xB, 0xE when spawn_param is clear and the owner is player 2 (his index,
   +0x381); the effect moves by one of four random (x, y) offsets (0x04C940), a negative spawn_param gives
   it palette 0xF, and its animation is its variant's (0x04C982). (The owner is read only with
   spawn_param clear.) 'rng_taps' random call's taps word, then the jitter handed back (the original's D1). */
uint32_t hit_effect_20::init(uint32_t rng_taps)
{
	object->state += 2u;
	object->palette_override = 0u;
	cycles((object->variant >= 3u) ? 62 : 60);
	if (object->variant < 3u)
	{
		object->palette_override = 1u;
		object->palette = 0xBu;
		cycles((object->spawn_param != 0u) ? 54 : 52);
		if (object->spawn_param == 0u)
		{
			const uint8_t owner_side = mem_read8((int16_t)object->owner + 0x381u);    /* (owner->index) */
			cycles((owner_side == 0u) ? 34 : 32);
			if (owner_side != 0u)
			{
				object->palette = 0xEu;
				cycles(16);
			}
		}
	}
	cycles(18);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	const uint32_t offset_x2 = random & 0xCu;
	set_low_word(rng_taps, hit_effect_20_init_data[offset_x2 / 2u]);
	object->pos_x += rng_taps;
	set_low_word(rng_taps, hit_effect_20_init_data_2[offset_x2 / 2u]);
	object->pos_y += rng_taps;
	cycles((int8_t)object->spawn_param >= 0 ? 98 : 96);
	if ((int8_t)object->spawn_param < 0)
	{
		object->palette_override = 1u;
		object->palette = 0xFu;
		cycles(32);
	}
	cycles(30);
	anim::install(object->variant, rom_pointer(hit_effect_20_init_anim_table_ADDRESS), object);
	return rng_taps;
}

/* Animates until the animation ends (then moves on to FREE). Variants 0 to 2 take the frame's low byte
   as their palette override; the tile bank is 0xE000 while takeover_effects_hold is set, else 0. 'frame_slot' frame
   slot word handed to the advance and cull (the original's D1). */
uint32_t hit_effect_20::animate(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles((int16_t)object->anim_frame < 0 ? 22 : 20);
	if ((int16_t)object->anim_frame < 0)
	{
		object->state += 2u;
		cycles(32);
		return frame_slot;
	}
	cycles((object->variant >= 3u) ? 26 : 24);
	if (object->variant < 3u)
	{
		object->palette_override = (uint8_t)object->anim_frame;
		cycles(20);
	}
	object->tile_bank = 0u;
	cycles((takeover_effects_hold == 0u) ? 38 : 36);
	if (takeover_effects_hold != 0u)
	{
		object->tile_bank = 0xE000u;
		cycles(16);
	}
	cycles(10);
	return obj_cull_service(frame_slot);
}
