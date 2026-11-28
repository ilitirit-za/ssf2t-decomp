/**
 *    Name:        objects/attract/attract_intro_13.cpp
 *    Description: the attract intro's object of type 0x13 (class 0x08): after a wait it glides in from the
 *                 left, slowing down, holds, then speeds off to the right
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Does nothing: an empty entry the scene's loops call. */
void attract_intro_13::step(void)
{
	cycles(16);
}

/* State INIT (the first entry of attract_intro_13_scene_step's table, 0x04B962): waits 0x50 frames, then
   moves on, placed at x -0x50, y 0x10 on list 0 with the speed 0x700 and the slowing 0x14 and its animation
   by its variant. */
void attract_intro_13::scene_init(void)
{
	cycles((object->substate != 0u) ? 22 : 20);
	if (object->substate == 0u)
	{
		object->substate += 2u;
		object->timer = 0x50u;
		cycles(32);
		cycles(16);
		return;
	}

	const bool ran_out = timer_byte_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return;
	}
	object->state += 2u;
	object->substate = 0u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	object->pos_x = -0x50;
	object->pos_y = 0x10;
	object->vel_x = 0x700u;
	object->vel_y = 0u;
	object->accel_x = 0x14u;
	object->accel_y = 0u;
	cycles(190);
	anim::install(object->variant, rom_pointer(attract_intro_13_scene_init_anim_table_ADDRESS), object);
}

/* State RUN: slows down to the speed 0x100, holds it for 0x40 frames, then speeds off to the right until it
   is past x 0x280 (by its substate); moves, animates and is drawn. 'jump_offset' step's jump-table offset, handed to
   the advance and class dispatch (the original's D1). */
uint32_t attract_intro_13::run(uint32_t state, uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	jump_offset = (jump_offset & ~0xFFFFu) | attract_intro_13_scene_step_state_2_table[substate / 2u];
	cycles(48);
	switch (substate)
	{
	case SLOW_DOWN:
		obj_cull_slow_start_100();
		break;
	case HOLD:
		obj_cull_wait_ffec();
		break;
	case LEAVE:
		obj_cull_exit_right_280();
		break;
	default:
		invalid_jump(attract_intro_13_scene_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(18);
	apply_friction(object);
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, jump_offset, ignored);
	cycles(10);
	return obj_class_dispatch(jump_offset);
}

/* State FREE: frees its slot. */
void attract_intro_13::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
