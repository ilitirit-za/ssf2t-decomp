/**
 *    Name:        objects/stage/scenery_shared.cpp
 *    Description: what several of the stages' animated scenery objects share: the start of a tile animation by
 *                 variant, the sound some request at the win pose, and the word timer (timer, timer_b)
 *    Version:     0.1.0
 *    Created:     18-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Moves the state on and picks the object's tile animation by its variant from anim_table: the start of
   guile_stage_00, claw_stage_0c, blanka_stage_08, boxer_stage_06, deejay_stage_27 (variants 0 and 1) and
   hawk_stage_5a, which the original has at an address of each's. */
void scenery_shared::start_tile_anim(uint32_t anim_table, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->state += 2u;
	cycles(46);
	tile_anim_pick(object->variant, anim_table, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Requests the sound sound_id (pan 0x71020, D3 0x50) with the registers saved around it, as claw_stage_0c,
   dictator_stage_0d and hawk_stage_5a do at the win pose; claw_stage_0c's copy reaches the restore by a jump
   (restore_by_jump), the others' by a call. 'tile_offset' the tile animation's offset, kept across the sound request
   (the original's D1). 'third' the sound request's third word, kept across it (the original's D3). 'kept_pointer'
   the pointer kept across the sound request (the original's A4). */
void scenery_shared::win_pose_sound(uint16_t sound_id, bool restore_by_jump, uint32_t &tile_offset, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	sound_req_save(tile_offset, sound_pan, third, 0u, kept_pointer);
	set_low_word(third, 0x50u);
	cycles(46);
	sound_req_post(sound_id, 0x71020u, third, kept_pointer);
	cycles(restore_by_jump ? 10 : 18);
	sound_request_restore(tile_offset, sound_pan, third, ignored, kept_pointer);
}

/* Counts the word timer (timer the high byte, timer_b the low) down by one. Hands back its value before. */
uint16_t scenery_shared::timer_word_count_down(void)
{
	const uint16_t timer_word = ((uint32_t)object->timer << 8u) | object->timer_b;

	timer_word_set(timer_word - 1u);
	return timer_word;
}

/* Sets the word timer: timer the high byte, timer_b the low. */
void scenery_shared::timer_word_set(uint16_t timer_word)
{
	object->timer = (uint8_t)(timer_word >> 8u);
	object->timer_b = (uint8_t)timer_word;
}
