/**
 *    Name:        objects/stage/stage_prop_24.cpp
 *    Description: the stage object of type 0x24: the stages' props by variant (variant 0 bobs layer 3's camera,
 *                 2 animates tiles, 4 to 8 animate, 0xA follows the scene's cues, 0xC switches between two
 *                 animations at random times, 0xE and 0x10 are placed and drawn, 0x12 and 0x14 stand still)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The handler (0x046F64), called by the stage objects' loop: each variant runs its own states (the table at
   0x046F72). 'loop_word' the object loop's cleared word, unused (the original's D0). 'kept_word' the loop's word
   scratch: the variant handler's word, handed back (the original's D1). 'tile_columns' the loop's tile columns,
   handed on to the tile animation (the original's D3). 'tile_rows' the loop's tile rows, handed on to the tile
   animation (the original's D4). */
void stage_prop_24::step(uint32_t loop_word, uint32_t &kept_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t variant_x2 = (uint16_t)(object->variant * 2u);
	uint32_t dispatch_word = kept_word;
	set_low_word(dispatch_word, stage_prop_24_step_table[variant_x2 / 2u]);

	cycles(44);
	switch (variant_x2)
	{
	case 0:
		dispatch_word = camera_bob(dispatch_word);
		break;
	case 2:
		tiles(dispatch_word, blit_count, tile_columns, tile_rows);
		break;
	case 4:
	case 6:
	case 8:
		dispatch_word = animated(dispatch_word);
		break;
	case 10:
		dispatch_word = cued(dispatch_word);
		break;
	case 12:
		dispatch_word = switcher(dispatch_word);
		break;
	case 14:
		dispatch_word = drawn(dispatch_word);
		break;
	case 16:
		dispatch_word = placed(dispatch_word);
		break;
	case 18:
		dispatch_word = standing(dispatch_word, 0xF8, 0x40, stage_prop_24_variant_12_step_anim_record_ADDRESS);
		break;
	case 20:
		dispatch_word = standing(dispatch_word, 0xC0, 0xC0, stage_prop_24_variant_14_step_anim_record_ADDRESS);
		break;
	default:
		invalid_jump(stage_prop_24_step_table_ADDRESS + (int16_t)dispatch_word);
	}
	kept_word = dispatch_word;
}

/* Variant 0: bobs layer 3's camera (by its state: start, bob, free). 'dispatch_word' the state table's entry, then
   the word its handler leaves (the original's D1). */
uint32_t stage_prop_24::camera_bob(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_prop_24_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		camera_bob_start();
		return dispatch_word;
	case RUN:
		camera_bob_run();
		return dispatch_word;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(stage_prop_24_step_variant_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Notes layer 3's camera height and sets the camera off upward (speed -0xA000, slowing by 0x1000 a frame). */
void stage_prop_24::camera_bob_start(void)
{
	object->state += 2u;
	object->substate = BOB_MOVE;
	my.layer_y_seen = (uint8_t)(layer3_cam_y >> 8u);
	my.cam_speed = 0xFFFF6000u;
	my.cam_accel = 0x1000u;
	cycles(116);
}

/* Moves the stage camera (and layer 3's with it) by its speed, which its acceleration changes; past the
   height it noted, the camera is put back there and rests 0x1E frames, then sets off again. */
void stage_prop_24::camera_bob_run(void)
{
	cycles((object->substate != BOB_MOVE) ? 22 : 20);
	if (object->substate != BOB_MOVE)
	{
		const uint8_t timer = object->timer;
		object->timer = timer - 1u;
		cycles((timer == 1u) ? 26 : 24);
		if (timer != 1u)
		{
			cycles(16);
			return;
		}
		object->substate = BOB_MOVE;
		my.layer_y_seen = (uint8_t)(layer3_cam_y >> 8u);
		my.cam_speed = 0xFFFF6000u;
		my.cam_accel = 0x1000u;
		cycles(100);
		return;
	}
	const uint32_t cam_y = (((uint32_t)stage_cam_y1 << 16u) | layer_b_y_frac) + my.cam_speed;
	stage_cam_y1 = (uint16_t)(cam_y >> 16u);
	layer_b_y_frac = (uint16_t)cam_y;
	my.cam_speed += my.cam_accel;
	layer3_cam_y = stage_cam_y1;
	const uint32_t rest_y = my.layer_y_word;
	cycles(((uint16_t)layer3_cam_y <= rest_y) ? 138 : 136);
	if (rest_y < (uint16_t)layer3_cam_y)
	{
		layer3_cam_y = rest_y;
		const uint32_t rest_cam_y = (rest_y << 16) | (rest_y >> 16);
		stage_cam_y1 = (uint16_t)(rest_cam_y >> 16u);
		layer_b_y_frac = (uint16_t)rest_cam_y;
		object->substate = BOB_REST;
		object->timer = 0x1Eu;
		cycles(64);
	}
	cycles(16);
}

/* Variant 2: a tile animation (by its state: the shared first frame, tick, free). 'kept_word' the word the tile
   animation leaves, handed back (the original's D1). 'tile_columns' the tile columns the tile animation leaves (the
   original's D3). 'tile_rows' the tile rows the tile animation leaves (the original's D4). */
void stage_prop_24::tiles(uint32_t &kept_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;
	uint32_t dispatch_word = kept_word;
	set_low_word(dispatch_word, stage_prop_24_step_variant_2_table[state / 2u]);

	cycles(40);
	switch (state)
	{
	case START:
		stage_prop_24_obj_tile_anim_first_frame(dispatch_word, blit_count, tile_columns, tile_rows);
		break;
	case RUN:
		stage_prop_24_tile_anim_tick_keep_count(dispatch_word, blit_count, tile_columns, tile_rows);
		break;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(stage_prop_24_step_variant_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	kept_word = dispatch_word;
}

/* Variants 4 to 8: an animation (by its state: start, animate, free). 'dispatch_word' the state table's entry, then
   the word its handler leaves (the original's D1). */
uint32_t stage_prop_24::animated(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_prop_24_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case START:
		return animated_start(dispatch_word);
	case RUN:
		return stage_prop_24_obj_anim_advance_and_cull_service(dispatch_word);
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	default:
		invalid_jump(stage_prop_24_step_variant_4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Starts animation variant - 2 (of the table at stage_prop_24_step_variant_anim_table); variant 8 holds its
   first frame 0x80 frames. The original writes those 0x80 frames up to three times, more with a region and
   with unk0e 6 in the object 0x7D40 below this one: a quirk, kept. Drawn while on screen. 'kept_word' the word
   scratch handed on to the drawing (the original's D1). */
uint32_t stage_prop_24::animated_start(uint32_t kept_word)
{
	object->state += 2u;
	cycles(58);
	anim::install((uint8_t)(object->variant - 2u), rom_pointer(stage_prop_24_step_variant_anim_table_ADDRESS), object);
	cycles((object->variant != 8u) ? 26 : 24);
	if (object->variant == 8u)
	{
		object->anim_frames_left = 0x80u;
		cycles((region == 0u) ? 38 : 36);
		if (region != 0u)
		{
			object->anim_frames_left = 0x80u;
			const uint16_t unk0e = OBJECT(address_of(object) - 0x7D40u)->unk0e;
			cycles((unk0e != 6u) ? 42 : 40);
			if (unk0e == 6u)
			{
				object->anim_frames_left = 0x80u;
				cycles(16);
			}
		}
	}
	cycles(10);
	return obj_cull_service(kept_word);
}

/* Variant 0xA: follows the scene's cues (by its state: start, run, free). 'dispatch_word' the state table's entry,
   then the word its handler leaves (the original's D1). */
uint32_t stage_prop_24::cued(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_prop_24_step_variant_a_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	case START:
		return cued_start(dispatch_word);
	case RUN:
		return cued_run(dispatch_word);
	default:
		invalid_jump(stage_prop_24_step_variant_a_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Goes to (0x4C0, 0x750) with its own palette and animation 3; drawn while on screen. 'kept_word' the word scratch
   handed on to the drawing (the original's D1). */
uint32_t stage_prop_24::cued_start(uint32_t kept_word)
{
	object->state += 2u;
	object->palette_override = 0u;
	object->pos_x = 0x4C0;
	object->pos_y = 0x750;
	cycles(94);
	anim::install(3u, rom_pointer(stage_prop_24_step_variant_anim_table_ADDRESS), object);
	cycles(10);
	return obj_cull_service(kept_word);
}

/* Runs by its substate: waits for cue 1, then for cue 2, then is only drawn. 'dispatch_word' the substate table's
   entry, then the word the drawing leaves (the original's D1). */
uint32_t stage_prop_24::cued_run(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, stage_prop_24_step_variant_a_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case CUE_1:
		return await_cue_1(dispatch_word);
	case CUE_2:
		return await_cue_2(dispatch_word);
	case CUED:
		return draw_culled(dispatch_word);
	default:
		invalid_jump(stage_prop_24_step_variant_a_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* At scene cue 1, moves to (0x4B8, 0x750) and takes its cued animation. Drawn while on screen. 'kept_word' the word
   scratch handed on to the drawing (the original's D1). */
uint32_t stage_prop_24::await_cue_1(uint32_t kept_word)
{
	cycles((scene_cue != 1u) ? 26 : 24);
	if (scene_cue == 1u)
	{
		object->substate += 2u;
		object->pos_x = 0x4B8;
		object->pos_y = 0x750;
		cycles(74);
		anim::install_resolved(rom_pointer(stage_prop_24_step_variant_a_state_2_start_anim_record_ADDRESS), object);
	}
	cycles(10);
	return obj_cull_service(kept_word);
}

/* At scene cue 2, moves on. Drawn while on screen. 'kept_word' the word scratch handed on to the drawing (the
   original's D1). */
uint32_t stage_prop_24::await_cue_2(uint32_t kept_word)
{
	cycles((scene_cue != 2u) ? 26 : 24);
	if (scene_cue != 2u)
		return draw_culled(kept_word);
	object->substate += 2u;
	cycles(16);
	return draw_culled(kept_word);
}

/* Drawn while on screen (obj_cull_service): variants 0xA and 0x10. 'kept_word' the word scratch handed on to the
   drawing (the original's D1). */
uint32_t stage_prop_24::draw_culled(uint32_t kept_word)
{
	cycles(10);
	return obj_cull_service(kept_word);
}

/* Variant 0xC: switches between two animations (by its state: start, run, free). 'dispatch_word' the state table's
   entry, then the word its handler leaves (the original's D1). */
uint32_t stage_prop_24::switcher(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_prop_24_step_variant_c_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	case START:
		return switcher_start(dispatch_word);
	case RUN:
		return switcher_run(dispatch_word);
	default:
		invalid_jump(stage_prop_24_step_variant_c_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Faces by its step_index and starts the animation the top byte of its cam_speed long names (the byte the
   spawner left, the rest cleared), then runs at once. */
uint32_t stage_prop_24::switcher_start(uint32_t rng_taps)
{
	object->state += 2u;
	my.cam_speed &= 0xFFFFFFu;
	object->facing = object->step_index;
	cycles(90);
	anim::install((uint8_t)(my.cam_speed >> 24u), rom_pointer(stage_prop_24_step_variant_c_anim_table_ADDRESS), object);
	cycles(4);
	return switcher_run(rng_taps);
}

/* Runs by its substate (switch, wait); drawn while on screen. 'rng_taps' the substate table's entry and the random
   taps, then the word the drawing leaves (the original's D1). */
uint32_t stage_prop_24::switcher_run(uint32_t rng_taps)
{
	const uint16_t substate = object->substate;

	set_low_word(rng_taps, stage_prop_24_step_variant_c_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case SWITCH:
		rng_taps = switcher_switch(rng_taps);
		break;
	case SWITCH_WAIT:
		switcher_wait();
		break;
	default:
		invalid_jump(stage_prop_24_step_variant_c_state_2_table_ADDRESS + (int16_t)rng_taps);
	}
	cycles(10);
	return obj_cull_service(rng_taps);
}

/* Waits a random time (stage_prop_24_switcher_switch_data) with the animation its cam_speed's top
   byte names, and runs again at once (so it is drawn twice on this frame, as in the original). */
uint32_t stage_prop_24::switcher_switch(uint32_t rng_taps)
{
	object->substate += 2u;
	cycles(34);
	bool zero = false;
	const uint32_t random = rng(rng_taps, zero);
	object->timer = stage_prop_24_switcher_switch_data[random & 7u];
	cycles(40);
	cycles(38);
	anim::install((uint8_t)(my.cam_speed >> 24u), rom_pointer(stage_prop_24_step_variant_c_anim_table_ADDRESS), object);
	cycles(4);
	return switcher_run(rng_taps);
}

/* Counts its timer down; then switches to the other animation (bit 24 of its cam_speed). */
void stage_prop_24::switcher_wait(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->substate = SWITCH;
		my.cam_speed ^= 0x1000000u;
		cycles(36);
	}
	cycles(16);
}

/* Variant 0xE: takes the shared animation (obj_anim_install_state_step), then is drawn (by its state).
   'dispatch_word' the state table's entry, then the word its handler leaves (the original's D1). */
uint32_t stage_prop_24::drawn(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_prop_24_step_variant_e_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	case START:
		obj_anim_install_state_step(object);
		return dispatch_word;
	case RUN:
		return draw(dispatch_word);
	default:
		invalid_jump(stage_prop_24_step_variant_e_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Draws (obj_class_dispatch). 'kept_word' the word scratch handed on to the drawing (the original's D1). */
uint32_t stage_prop_24::draw(uint32_t kept_word)
{
	cycles(10);
	return obj_class_dispatch(kept_word);
}

/* Variant 0x10: placed on the screen, then drawn while on screen (by its state). 'dispatch_word' the state table's
   entry, then the word its handler leaves (the original's D1). */
uint32_t stage_prop_24::placed(uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, stage_prop_24_step_variant_10_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return dispatch_word;
	case START:
		placed_start();
		return dispatch_word;
	case RUN:
		return draw_culled(dispatch_word);
	default:
		invalid_jump(stage_prop_24_step_variant_10_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Its place is on the screen (moved by the screen's position), in list 0; faces by its spawn parameter, which
   also picks its palette (stage_prop_24_placed_start_data) and its animation record (the first for
   0, else the second). */
void stage_prop_24::placed_start(void)
{
	object->state += 2u;
	object->list_index = 0u;
	object->pos_x += screen_x;
	object->pos_y += screen_y;
	object->palette_override = 1u;
	const uint16_t side = object->spawn_param;
	object->facing = (uint8_t)side;
	const uint16_t side_x2 = (uint16_t)(side * 2u);
	object->palette = stage_prop_24_placed_start_data[side_x2 / 2u];
	uint32_t anim_record = stage_prop_24_step_variant_10_init_anim_record;
	cycles((uint8_t)side_x2 == 0u ? 192 : 190);
	if ((uint8_t)side_x2 != 0u)
	{
		anim_record = stage_prop_24_step_variant_10_init_anim_record_2;
		cycles(20);
	}
	cycles(10);
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* Variants 0x12 and 0x14 (the same code at two places, but for the place and the record): first goes to
   (x, y) on no plane in list 2 with its record; drawn. 'kept_word' the word scratch handed on to the drawing (the
   original's D1). */
uint32_t stage_prop_24::standing(uint32_t kept_word, int16_t x, int16_t y, uint32_t anim_record)
{
	cycles((object->state != 0u) ? 22 : 20);
	if (object->state == 0u)
	{
		object->state += 2u;
		object->plane_sel = 0xFFu;
		object->list_index = 2u;
		object->pos_x = x;
		object->pos_y = y;
		cycles(106);
		anim::install_resolved(rom_pointer(anim_record), object);
	}
	cycles(10);
	return obj_class_dispatch(kept_word);
}
