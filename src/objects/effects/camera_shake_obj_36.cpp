/**
 *    Name:        objects/effects/camera_shake_obj_36.cpp
 *    Description: the object of type 0x36: the camera shake, which jolts the screen 3 lines down every other
 *                 frame, by the stage's layers, for its count of eight-frame rounds
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x04E184), called by the class-0x08 object loop: start, shake and its end. 'unused' unused word
   (the original's D0). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t camera_shake_obj_36::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, camera_shake_obj_36_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		return jump_offset;
	case SHAKE:
		return shake(jump_offset);
	case FREE:
		free();
		return jump_offset;
	default:
		invalid_jump(camera_shake_obj_36_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Keeps the cameras' places as they are now (where each jolt returns to). */
void camera_shake_obj_36::save_cameras(void)
{
	my.saved_cam_y0 = stage_cam_y0;
	my.saved_screen_y = screen_y;
	my.saved_cam_y1 = stage_cam_y1;
}

/* Puts the cameras back where they were kept, unshaken. */
void camera_shake_obj_36::restore_cameras(void)
{
	camera_shake_y = 0u;
	stage_cam_y0 = my.saved_cam_y0;
	screen_y = my.saved_screen_y;
	stage_cam_y1 = my.saved_cam_y1;
	cycles(92);
}

/* Starts the first eight-frame round and keeps the cameras' places. */
void camera_shake_obj_36::init(void)
{
	object->state += 2u;
	object->timer_b = 7u;
	save_cameras();
	cycles(108);
}

/* Counts the round's frames down (object->timer the rounds left; after the last, the cameras go back and
   it ends). On odd frames it keeps the cameras' places and jolts them 3 down by the stage's handler (the
   table at 0x04E216, by the stage number); on even frames it puts them back. 'jump_offset' stage handler's
   jump-table offset handed back (the original's D1). */
uint32_t camera_shake_obj_36::shake(uint32_t jump_offset)
{
	/* the table's offsets of the stage handlers: Ryu's stage LAYER_B_PLANE; Blanka's, Boxer's, T. Hawk's
	   (and the table's entries 0x11 and 0x12) LAYER_B; Zangief's and Cammy's LAYER_A; the rest of its
	   first 20 entries BOTH */
	constexpr uint16_t LAYER_A = 0x2Eu, LAYER_B = 0x38u, BOTH = 0x42u, LAYER_B_PLANE = 0x50u;
	constexpr uint16_t jolt = 3u;

	const uint8_t round_frames = object->timer_b - 1u;
	object->timer_b = round_frames;
	cycles((int8_t)round_frames >= 0 ? 26 : 24);
	if ((int8_t)round_frames < 0)
	{
		const uint8_t rounds = object->timer;
		object->timer = rounds - 1u;
		cycles((rounds == 1u) ? 26 : 24);
		if (rounds == 1u)
		{
			object->state += 2u;
			cycles(16);
			restore_cameras();
			return jump_offset;
		}
		object->timer_b = 7u;
		cycles(16);
	}
	cycles((object->timer_b & 1u) == 0u ? 26 : 24);
	if ((object->timer_b & 1u) == 0u)
	{
		restore_cameras();
		return jump_offset;
	}
	camera_shake_y = jolt;
	save_cameras();
	cycles(90);
	const uint16_t stage_x2 = (uint16_t)(stage_pack_row(stage_number) * 2u);
	const uint16_t handler = camera_shake_obj_36_shake_table[(int16_t)stage_x2 / 2];
	set_low_word(jump_offset, handler);
	cycles(44);
	switch (handler)
	{
	case LAYER_A:
		camera_shake_layer_a(jolt);
		return jump_offset;
	case LAYER_B:
		camera_shake_layer_b(jolt);
		return jump_offset;
	case BOTH:
		camera_shake_both(jolt);
		return jump_offset;
	case LAYER_B_PLANE:
		shake_layer_b_plane(jolt);
		return jump_offset;
	default:
		invalid_jump(camera_shake_obj_36_shake_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Ryu's stage's shake: as camera_shake_layer_b, and in the ending (ending_state set) the front layer's camera
   goes back to 0x100 in place of where it was kept. */
void camera_shake_obj_36::shake_layer_b_plane(uint16_t amount)
{
	cycles(((uint8_t)ending_state == 0u) ? 22 : 20);
	if ((uint8_t)ending_state != 0u)
	{
		my.saved_cam_y0 = 0x100u;
		cycles(16);
	}
	screen_y += amount;
	stage_cam_y1 += amount;
	cycles(48);
}

/* Lets another shake start, and frees the object's slot. */
void camera_shake_obj_36::free(void)
{
	camera_shake_spawned = 0u;
	cycles(26);
	obj8_free(address_of(object));
}
