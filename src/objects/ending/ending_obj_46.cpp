/**
 *    Name:        objects/ending/ending_obj_46.cpp
 *    Description: the object of type 0x46 (class 0x08): an ending's camera mover, which bounces (variant 0:
 *                 the stage's and the third layer's cameras follow it) or falls to the stage camera's height
 *                 (variant 1: the second layer's camera, shaken), until the scene's cue 2
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x05A8B0: sets up and
   waits, moves, and frees its slot. 'loop_word' the object loop's word (0), unused (the original's D0).
   'dispatch_word' the state table's word in its low word, or the one its handler leaves (the original's D1). */
uint32_t ending_obj_46::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	set_low_word(dispatch_word, ending_obj_46_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_6:
		obj_types_43_46_free();
		return dispatch_word;
	case INIT:
		return init(dispatch_word);
	case MOVE:
		return move(dispatch_word);
	default:
		invalid_jump(ending_obj_46_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* State INIT, by its substate (the table at 0x05A8C4): sets up, then waits out its timer. 'dispatch_word' the
   substate table's word in its low word, handed back (the original's D1). */
uint32_t ending_obj_46::init(uint32_t dispatch_word)
{
	const uint16_t substate = object->substate;

	set_low_word(dispatch_word, ending_obj_46_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		set_up();
		return dispatch_word;
	case WAIT:
		obj_word_1e_step_state(object);
		return dispatch_word;
	default:
		invalid_jump(ending_obj_46_step_state_0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Starts at (0, 0x400) moving right at 0x40, with the vertical speed, its pull and the wait its variant
   gives (0x05A91C, 0x05A920, 0x05A92C), and starts the wait. */
void ending_obj_46::set_up(void)
{
	object->substate += 2u;
	object->step_index = 0u;
	my.toggle = 0u;

	const uint16_t variant_x2 = (uint8_t)(object->variant * 2u);
	object->pos_x = 0;
	object->pos_y = 0x400;
	object->vel_x = 0x40u;
	object->accel_x = 0u;
	object->vel_y = ending_obj_46_step_state_data[variant_x2 / 2u];
	object->accel_y = ending_obj_46_step_state_0_start_accel_y[variant_x2 / 2u];
	object->anim_frames_left = 0x13u;
	object->anim_frame &= 0xFFu;
	const uint32_t wait = ending_obj_46_set_up_data[variant_x2 / 2u];
	object->timer = (uint8_t)(wait >> 8u);
	object->timer_b = (uint8_t)wait;
	cycles(226);
	obj_word_1e_step_state(object);
}

/* State MOVE: moves by its variant (the table at 0x05A93E). 'dispatch_word' the variant table's word in its low
   word, handed back (the original's D1). */
uint32_t ending_obj_46::move(uint32_t dispatch_word)
{
	const uint8_t variant_x2 = (uint8_t)(object->variant * 2u);

	set_low_word(dispatch_word, ending_obj_46_step_state_2_table[variant_x2 / 2u]);
	cycles(44);
	switch (variant_x2)
	{
	case 0:
		bounce();
		return dispatch_word;
	case 2:
		fall();
		return dispatch_word;
	default:
		invalid_jump(ending_obj_46_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Variant 0: moves; back at 0x400 it hops again, every other time straight up (0x05A924, 0x05A928) and
   otherwise with its first speeds, rightwards and leftwards in turn. The stage's and the third layer's
   cameras take its place; at the scene's cue 2 it moves on. */
void ending_obj_46::bounce(void)
{
	cycles(18);
	apply_friction(object);
	cycles(((uint16_t)object->pos_y != 0x400u) ? 26 : 24);
	if ((uint16_t)object->pos_y == 0x400u)
	{
		object->step_index ^= 1u;
		cycles((object->step_index != 0u) ? 30 : 28);
		if (object->step_index != 0u)
		{
			object->vel_y = ending_obj_46_step_state_2_variant_0_data[0];
			object->accel_y = ending_obj_46_slide_accel_y[0];
			object->vel_x = 0u;
			cycles(56);
		}
		else
		{
			object->vel_y = ending_obj_46_step_state_data[0];
			object->accel_y = ending_obj_46_step_state_0_start_accel_y[0];
			object->vel_x = 0x40u;
			my.toggle ^= 1u;
			cycles((my.toggle == 0u) ? 86 : 84);
			if (my.toggle != 0u)
			{
				object->vel_x = 0xFFC0u;
				cycles(26);
			}
		}
	}
	stage_cam_x1 = object->pos_x;
	stage_cam_y1 = object->pos_y;
	layer3_cam_x = object->pos_x;
	layer3_cam_y = object->pos_y;
	cycles((scene_cue != 2u) ? 106 : 104);
	if (scene_cue == 2u)
	{
		object->state += 2u;
		cycles(16);
	}
	cycles(16);
}

/* Variant 1: moves, held at the stage camera's height once below it (its speed then 0x05A91E's); the second
   layer's camera takes the stage camera's x and its height, shaken 0x200 to the right every other 14
   frames; at the scene's cue 2 it moves on. */
void ending_obj_46::fall(void)
{
	cycles(18);
	apply_friction(object);
	layer2_cam_x = stage_cam_x1;

	const uint16_t floor = stage_cam_y1;
	cycles((int16_t)object->pos_y <= (int16_t)floor ? 54 : 52);
	if ((int16_t)floor < (int16_t)object->pos_y)
	{
		object->vel_y = ending_obj_46_step_state_2_variant_2_data[0];
		object->pos_y = floor;
		cycles(32);
	}
	layer2_cam_y = object->pos_y;
	cycles((scene_cue != 2u) ? 46 : 44);
	if (scene_cue == 2u)
	{
		object->state += 2u;
		cycles(16);
	}

	const uint16_t frames_left = object->anim_frames_left;
	object->anim_frames_left = frames_left - 1u;
	cycles((frames_left != 1u) ? 26 : 24);
	if (frames_left == 1u)
	{
		object->anim_frame ^= 0x100u;
		object->anim_frames_left = 0xEu;
		cycles(36);
	}
	cycles(((uint8_t)(object->anim_frame >> 8u) == 0u) ? 22 : 20);
	if ((uint8_t)(object->anim_frame >> 8u) != 0u)
	{
		layer2_cam_x += 0x200u;
		cycles(20);
	}
	screen_x = layer2_cam_x;
	screen_y = layer2_cam_y;
	cycles(56);
}
