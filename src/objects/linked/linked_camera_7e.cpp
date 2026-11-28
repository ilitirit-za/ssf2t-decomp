/**
 *    Name:        objects/linked/linked_camera_7e.cpp
 *    Description: the linked game's object of type 0x7E: the camera of the slots' scene, which scrolls to the
 *                 round's place, settles on its target, holds it (the scene's cue 2) and lets go
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x0680EC), called by the object loop: its init, its run, and its end. 'loop_word' the object
   loop's zeroed word, unused (the original's D0). 'jump_word' the state table's word, then what the handler it runs
   leaves (the original's D1). */
uint32_t linked_camera_7e::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	set_low_word(jump_word, linked_camera_7e_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		return jump_word;
	case RUN:
		return run(jump_word);
	case FREE:
	case FREE_6:
		obj_types_7e_7f_87_free();
		return jump_word;
	default:
		invalid_jump(linked_camera_7e_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Starts the camera (and the screen, and layer 2 0xC0 behind) at x 0x100, y 0, moving at 0x600 across. */
void linked_camera_7e::init(void)
{
	object->pos_x = 0x100;
	screen_x = 0x100u;
	layer2_cam_x = 0x40u;
	object->pos_y = 0;
	screen_y = 0u;
	layer2_cam_y = 0u;
	object->vel_x = 0x600u;
	object->vel_y = 0u;
	object->state += 2u;
	cycles(160);
}

/* Its run's substates (0x068142): it scrolls, settles, and holds. 'jump_word' the substate table's word, then what
   the handler it runs leaves (the original's D1). */
uint32_t linked_camera_7e::run(uint32_t jump_word)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_word, linked_camera_7e_step_state_2_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SCROLL:
		return scroll(jump_word);
	case SETTLE:
		settle();
		return jump_word;
	case HOLD:
		hold();
		return jump_word;
	default:
		invalid_jump(linked_camera_7e_step_state_2_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Moves until it passes x 0x268 (0x258 in round 2); there it stops at that x and takes the speed and the
   target of the round and the board (the tables of linked_camera_7e_step_state_2_start), to settle in 0x3C
   frames. Hands back 'jump_word' until it moves on, then four times the board (the original's D1). 'jump_word' the
   substate table's word (the original's D1). */
uint32_t linked_camera_7e::scroll(uint32_t jump_word)
{
	cycles(18);
	move_clamped();

	uint16_t limit = 0x268u;
	cycles((slot_round_8 != 2u) ? 34 : 32);
	if (slot_round_8 == 2u)
	{
		limit = 0x258u;
		cycles(8);
	}
	const uint16_t pos_x = object->pos_x;
	cycles((limit < pos_x) ? 22 : 20);
	if (pos_x <= limit)
	{
		cycles(16);
		return jump_word;
	}

	object->pos_x = limit;
	const uint32_t board_x4 = (uint16_t)(link_board_id * 4u);
	const uint16_t index = (uint16_t)(((uint32_t)slot_round_8 << 4) + board_x4);
	object->vel_x = linked_camera_7e_step_state_2_start_vel_x[index / 2u];
	object->vel_y = linked_camera_7e_step_state_2_start_vel_y[index / 2u];
	my.target_x = linked_camera_7e_scroll_data[index / 2u];
	my.target_y = linked_camera_7e_step_state_2_start_target_y[index / 2u];
	my.hold_timer = 0x3Cu;
	object->substate += 2u;
	cycles(280);
	return board_x4;
}

/* Moves for its count of frames; at its end it sets itself at its target, still, cues the scene (2) and
   holds for 0x3C frames. */
void linked_camera_7e::settle(void)
{
	const uint8_t hold_timer = my.hold_timer;
	my.hold_timer = hold_timer - 1u;
	cycles((hold_timer == 1u) ? 26 : 24);
	if (hold_timer != 1u)
	{
		cycles(10);
		move_clamped();
		return;
	}
	object->pos_x = my.target_x;
	object->pos_y = my.target_y;
	object->vel_x = 0u;
	object->vel_y = 0u;
	cycles(90);
	move_clamped();
	scene_cue = 2u;
	my.hold_timer = 0x3Cu;
	object->substate += 2u;
	cycles(64);
}

/* Holds for its count of frames, then clears the scene's cue (each frame from then on). */
void linked_camera_7e::hold(void)
{
	const uint8_t hold_timer = my.hold_timer;
	cycles((hold_timer == 0u) ? 22 : 20);
	if (hold_timer == 0u)
	{
		scene_cue = 0u;
		cycles(32);
		return;
	}
	my.hold_timer = hold_timer - 1u;
	cycles(32);
}

/* Moves it by its speed (apply_velocity), stopping it at its target (x at least target_x, y at most
   target_y, signed), and puts the screen there (layer 2 0xC0 behind across, the row scroll with it). */
void linked_camera_7e::move_clamped(void)
{
	cycles(18);
	apply_velocity(object);

	const uint16_t target_x = my.target_x;
	const uint16_t pos_x = object->pos_x;
	cycles((int16_t)target_x <= (int16_t)pos_x ? 34 : 32);
	if ((int16_t)pos_x < (int16_t)target_x)
	{
		object->pos_x = target_x;
		object->vel_x = 0u;
		cycles(28);
	}
	const uint16_t target_y = my.target_y;
	const uint16_t pos_y = object->pos_y;
	cycles((int16_t)pos_y <= (int16_t)target_y ? 34 : 32);
	if ((int16_t)target_y < (int16_t)pos_y)
	{
		object->pos_y = target_y;
		object->vel_y = 0u;
		cycles(28);
	}

	const uint16_t screen_pos_x = (uint16_t)object->pos_x;
	screen_x = screen_pos_x;
	layer2_cam_x = screen_pos_x - 0xC0u;
	const uint16_t screen_pos_y = (uint16_t)object->pos_y;
	screen_y = screen_pos_y;
	layer2_cam_y = screen_pos_y;
	rowscroll_cam_y = screen_pos_y;
	cycles(108);
}
