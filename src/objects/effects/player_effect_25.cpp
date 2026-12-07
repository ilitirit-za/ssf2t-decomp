/**
 *    Name:        objects/effects/player_effect_25.cpp
 *    Description: the object of type 0x25: the props of the players' win poses and endings, one by variant
 *                 (a palette shift, still and animated pictures, Ken's, Blanka's and Guile's props that come
 *                 in from a side of the screen)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    29-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    Every variant's handler runs by the object's state: INIT, RUN, then FREE (FREE_2 the same).
 */
#include "game.h"

/* The handler (0x047982), called by the object loop: its variant's. 'unused' unused word (the original's D0).
   'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). 'turned' whether the
   owner faces the other way, handed back (the original's D3). */
void player_effect_25::step(uint32_t unused, uint32_t &jump_offset, uint32_t &camera_x_word, uint32_t &turned)
{
	const uint8_t variant = object->variant;
	uint32_t offset = player_effect_25_step_table[variant];

	cycles(44);
	switch (variant)
	{
	case PALETTE_SHIFT:
		offset = palette_shift(offset);
		break;
	case STILL_A:
		offset = still_a(offset);
		break;
	case ANIMATED_A:
		offset = animated_a(offset);
		break;
	case STILL_B:
		offset = still_b(offset);
		break;
	case STILL_C:
		offset = still_c(offset);
		break;
	case LAYER3_CAMERA:
		layer3_camera(offset, camera_x_word);
		break;
	case ANIMATED_B:
		offset = animated_b(offset);
		break;
	case TURNING_A:
		offset = turning_a(offset);
		break;
	case TURNING_B:
		offset = turning_b(offset);
		break;
	case KEN_FINAL_WIN:
		offset = ken_final_win(offset);
		break;
	case BLANKA_KNOCKDOWN:
		offset = blanka_knockdown(offset);
		break;
	case GUILE_POSE_B:
		guile_pose_b(offset, camera_x_word, turned);
		break;
	case GUILE_POSE_C:
		guile_pose_c(offset, camera_x_word, turned);
		break;
	case GUILE_FINAL_WIN:
		offset = guile_final_win(offset);
		break;
	case FLIPPING:
		offset = flipping(offset);
		break;
	case ZANGIEF_FINAL_WIN:
		offset = zangief_final_win(offset);
		break;
	case REGION_ANIMATED:
		offset = region_animated(offset);
		break;
	case FEI_FINAL_WIN:
		offset = fei_final_win(offset);
		break;
	case HAWK_FINAL_WIN:
		offset = hawk_final_win(offset);
		break;
	case CAMMY_FINAL_WIN:
		offset = cammy_final_win(offset);
		break;
	default:
		invalid_jump(player_effect_25_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Frees the object's slot (every variant's FREE). */
void player_effect_25::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* Hands the object to the object class's draw (obj_class_dispatch). The original has this three times
   (STILL_A's, STILL_B's and STILL_C's RUN). 'dispatch_word' word handed to the class dispatch (the original's D1). */
uint32_t player_effect_25::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Hands the object to the cull service. The original has this twice (GUILE_POSE_B's and GUILE_POSE_C's
   STOPPED). 'cull_word' word handed to the cull service (the original's D1). */
uint32_t player_effect_25::cull(uint32_t cull_word)
{
	cycles(10);
	return obj_cull_service(cull_word);
}

/* Does nothing (BLANKA_KNOCKDOWN's STOPPED). */
void player_effect_25::idle(void)
{
	cycles(16);
}

/* PALETTE_SHIFT: waits for scene_cue 2, then shifts three palette rows (each row's next 0x20 bytes over
   it) once, and ends. 'jump_offset' step's jump-table offset handed back (the original's D1). */
uint32_t player_effect_25::palette_shift(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_0_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		cycles((scene_cue != 2u) ? 26 : 24);
		if (scene_cue == 2u)
		{
			object->state += 2u;
			cycles(16);
		}
		cycles(16);
		return jump_offset;
	case RUN:
		palette_shift_copy();
		return jump_offset;
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Copies 0x900220, 0x900840 and 0x900C40 (8 long words each) 0x20 down, and moves on (FREE). */
void player_effect_25::palette_shift_copy(void)
{
	object->state += 2u;
	uint32_t from = 0x900220u, to = 0x900200u;
	cycles(58);
	copy_8_lwords(from, to);
	to = 0x900820u;
	from = 0x900840u;
	cycles(42);
	copy_8_lwords(from, to);
	to = 0x900C20u;
	from = 0x900C40u;
	cycles(34);
	copy_8_lwords(from, to);
}

/* STILL_A: installs its picture (player_effect_25_obj6_type_0_init) and is drawn. 'jump_offset' step's jump-table
   offset handed on and back (the original's D1). */
uint32_t player_effect_25::still_a(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_2_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		player_effect_25_obj6_type_0_init();
		return jump_offset;
	case RUN:
		return draw(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_2_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* ANIMATED_A: installs its animation (0x047AE6, as player_effect_25_obj6_type_0_init does its own),
   animates and is drawn. 'jump_offset' step's jump-table offset, handed on as the frame slot (the original's D1). */
uint32_t player_effect_25::animated_a(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_4_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		object->state += 2u;
		cycles(34);
		anim::install_resolved(rom_pointer(player_effect_25_obj6_type_0_init_b_anim_record_ADDRESS), object);
		return jump_offset;
	case RUN:
		return player_effect_25_obj_anim_advance_and_cull(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_4_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* STILL_B: installs its picture in list 0 (player_effect_25_obj_anim_install_state_step) and is drawn. 'jump_offset'
   step's jump-table offset handed on and back (the original's D1). */
uint32_t player_effect_25::still_b(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_6_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		player_effect_25_obj_anim_install_state_step();
		return jump_offset;
	case RUN:
		return draw(jump_offset);
	default:
		invalid_jump(player_effect_25_step_variant_6_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Moves on (RUN) with the animation at anim_record installed, drawn in list 6. The original has this
   twice (STILL_C's and LAYER3_CAMERA's INIT). */
void player_effect_25::start_in_list_6(uint32_t anim_record)
{
	object->state += 2u;
	object->list_index = 6u;
	cycles(50);
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* STILL_C: installs its picture in list 6 and is drawn. 'jump_offset' step's jump-table offset handed on and back
   (the original's D1). */
uint32_t player_effect_25::still_c(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_8_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		start_in_list_6(player_effect_25_step_variant_8_init_anim_record_ADDRESS);
		return jump_offset;
	case RUN:
		return draw(jump_offset);
	default:
		invalid_jump(player_effect_25_step_variant_8_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* LAYER3_CAMERA: installs its animation in list 6, then animates and moves the third layer's camera by
   its frame. 'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). */
void player_effect_25::layer3_camera(uint32_t &jump_offset, uint32_t &camera_x_word)
{
	const uint8_t state = object->state;
	uint32_t offset = player_effect_25_step_variant_a_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		break;
	case INIT:
		start_in_list_6(player_effect_25_step_variant_a_init_anim_record_ADDRESS);
		break;
	case RUN:
		offset = layer3_camera_run(camera_x_word);
		break;
	default:
		invalid_jump(player_effect_25_step_variant_a_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Animates, sets the third layer's camera by the animation's frame byte (0: 0x400, 0x500; 2: 0x600,
   0x700; others: 0x400, 0x700), and is drawn. Hands back the camera's x in 'camera_x_word' and the class
   dispatch's result. 'camera_x_word' the camera's x in its low word (the original's D2). */
uint32_t player_effect_25::layer3_camera_run(uint32_t &camera_x_word)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	anim::advance(object, ignored, ignored_2);
	uint16_t camera_x = 0x400u;
	uint32_t camera_y = 0x500u;    /* the camera's y, then the dispatch word (the original's D1) */
	cycles(((uint8_t)object->anim_frame == 0u) ? 38 : 36);
	if ((uint8_t)object->anim_frame != 0u)
	{
		camera_x = 0x400u;
		camera_y = 0x700u;
		cycles(((uint8_t)object->anim_frame != 2u) ? 42 : 40);
		if ((uint8_t)object->anim_frame == 2u)
		{
			camera_x = 0x600u;
			camera_y = 0x700u;
			cycles(16);
		}
	}
	layer3_cam_x = camera_x;
	layer3_cam_y = camera_y;
	cycles(34);
	camera_y = obj_class_dispatch(camera_y);
	set_low_word(camera_x_word, camera_x);
	return camera_y;
}

/* ANIMATED_B: installs its animation in list 6, facing as its step_index says, animates and is drawn. 'jump_offset'
   step's jump-table offset, handed on as the frame slot (the original's D1). */
uint32_t player_effect_25::animated_b(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_c_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		object->state += 2u;
		object->list_index = 6u;
		object->facing = object->step_index;
		cycles(70);
		anim::install_resolved(rom_pointer(player_effect_25_step_variant_c_init_anim_record_ADDRESS), object);
		return jump_offset;
	case RUN:
		/* (the original's own copy of this, at 0x048104) */
		return player_effect_25_obj_anim_advance_and_cull(jump_offset);
	default:
		invalid_jump(player_effect_25_step_variant_c_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* TURNING_A: installs its animation in list 6, then animates, turns round every 0x40 frames and is
   drawn. 'jump_offset' step's jump-table offset, handed on as the frame slot (the original's D1). */
uint32_t player_effect_25::turning_a(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_e_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		object->state += 2u;
		object->list_index = 6u;
		object->timer = 0x40u;
		cycles(66);
		anim::install_resolved(rom_pointer(player_effect_25_step_variant_e_init_anim_record_ADDRESS), object);
		return jump_offset;
	case RUN:
		return turning_a_run(jump_offset);
	default:
		invalid_jump(player_effect_25_step_variant_e_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Animates; every 0x40 frames turns round; is drawn. */
uint32_t player_effect_25::turning_a_run(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	anim::advance(object, frame_slot, ignored);
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->timer = 0x40u;
		object->facing ^= 1u;
		cycles(36);
	}
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* TURNING_B: installs its animation in list 4 facing left, then turns round every 0x40 frames, animates
   and is drawn. 'jump_offset' step's jump-table offset, handed on as the frame slot (the original's D1). */
uint32_t player_effect_25::turning_b(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_10_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		object->state += 2u;
		object->list_index = 4u;
		object->facing = FACING_LEFT;
		object->timer = 0x40u;
		cycles(82);
		anim::install_resolved(rom_pointer(player_effect_25_step_variant_10_init_anim_record_ADDRESS), object);
		return jump_offset;
	case RUN:
		return turning_b_run(jump_offset);
	default:
		invalid_jump(player_effect_25_step_variant_10_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Every 0x40 frames turns round; animates; is drawn. */
uint32_t player_effect_25::turning_b_run(uint32_t frame_slot)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		object->facing ^= 1u;
		object->timer = 0x40u;
		cycles(36);
	}
	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* Comes in from the screen's left edge (0x20 off it, facing right, at speed vel_x slowing by accel_x) or,
   when the player at target is within near_x of the screen's left, from its right edge (0x1A0 on, facing
   left); at height pos_y, rising at 0x80 slowing by 0xC, with the animation at anim_record. cycles_far the
   cycles since the last when it comes from the left. Hands back 'start_x' with its x. The original has this four
   times (KEN_FINAL_WIN's, BLANKA_KNOCKDOWN's, GUILE_POSE_B's and GUILE_POSE_C's entrances). 'start_x' word whose low
   half takes the start x, handed back (the original's D1). */
uint32_t player_effect_25::enter_from_side(uint32_t start_x, uint16_t vel_x, uint16_t accel_x, uint32_t target,
	uint16_t near_x, int cycles_far, uint16_t pos_y, uint32_t anim_record)
{
	set_low_word(start_x, screen_x);
	set_low_word(start_x, start_x - 0x20u);
	object->pos_x = start_x;
	object->vel_x = vel_x;
	object->accel_x = accel_x;
	object->facing = FACING_RIGHT;
	const uint16_t target_on_screen = (uint16_t)(mem_read16(target + 6u) - screen_x);
	cycles((target_on_screen > near_x) ? cycles_far : cycles_far - 2);
	if (target_on_screen <= near_x)
	{
		set_low_word(start_x, start_x + 0x1C0u);
		object->pos_x = start_x;
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		object->facing = FACING_LEFT;
		cycles(68);
	}
	object->pos_y = pos_y;
	object->vel_y = 0x80u;
	object->accel_y = 0xCu;
	cycles(66);
	anim::install_resolved(rom_pointer(anim_record), object);
	return start_x;
}

/* KEN_FINAL_WIN: comes in (its colours at 0x9003C0 first) at height 0x40, away from the ending's player,
   then runs (obj_substate_cull_a). 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t player_effect_25::ken_final_win(uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_12_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		object->state += 2u;
		cycles(54);
		copy_record_merge_bright(player_effect_25_enter_from_side_data_2_ADDRESS, 0x9003C0u);
		return enter_from_side(jump_offset, 0x300u, 0x25u, (int16_t)ending_player, 0xC0u, 134, 0x40u,
			player_effect_25_ken_final_win_init_anim_record_ADDRESS);
	case RUN:
		return obj_substate_cull_a(state, jump_offset, object);
	default:
		invalid_jump(player_effect_25_step_variant_12_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* BLANKA_KNOCKDOWN: comes in (its colours at 0x9003C0 first) at height 0x30, away from the ending's
   player, then flies until it reaches him (MOVING, then STOPPED), culled. 'jump_offset' step's jump-table offset
   handed on and back (the original's D1). */
uint32_t player_effect_25::blanka_knockdown(uint32_t jump_offset)
{
	const uint16_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_14_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	case INIT:
		object->state += 2u;
		cycles(54);
		copy_record_merge_bright(player_effect_25_blanka_knockdown_init_data_2_ADDRESS, 0x9003C0u);
		return enter_from_side(jump_offset, 0x300u, 0x25u, (int16_t)ending_player, 0xC0u, 134, 0x30u,
			player_effect_25_blanka_knockdown_init_anim_record_ADDRESS);
	case RUN:
		return blanka_knockdown_run(jump_offset);
	default:
		invalid_jump(player_effect_25_step_variant_14_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Flies (MOVING) or stays (STOPPED), and is culled. 'jump_offset' step's jump-table offset handed on and back (the
   original's D1). */
uint32_t player_effect_25::blanka_knockdown_run(uint32_t jump_offset)
{
	const uint8_t substate = object->substate;

	set_low_word(jump_offset, player_effect_25_step_variant_14_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case MOVING:
		jump_offset = blanka_knockdown_move(jump_offset);
		break;
	case STOPPED:
		idle();
		break;
	default:
		invalid_jump(player_effect_25_step_variant_14_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(10);
	return obj_cull_service(jump_offset);
}

/* Within 0x40 of the ending's player, stops at height 0x30 (STOPPED). Otherwise moves by its speeds,
   bouncing: back at height 0x30 or below, it sets off again (0x300 its way slowing by 0x25, 0x80 up slowing
   by 0xC). Hands back 'distance' with its distance from the player. 'distance' word whose low half takes the distance to the
   ending player, handed back (the original's D1). */
uint32_t player_effect_25::blanka_knockdown_move(uint32_t distance)
{
	set_low_word(distance, mem_read16((int16_t)ending_player + 6u));
	set_low_word(distance, distance - object->pos_x);
	set_low_word(distance, distance + 0x40u);
	cycles((uint16_t)distance <= 0x80u ? 62 : 60);
	if ((uint16_t)distance <= 0x80u)
	{
		object->substate += 2u;
		object->pos_y = 0x30;
		cycles(32);
		idle();
		return distance;
	}
	cycles((object->pos_y > 0x30u) ? 26 : 24);
	if (object->pos_y > 0x30u)
	{
		cycles(10);
		apply_friction(object);
		return distance;
	}
	object->vel_x = 0x300u;
	object->accel_x = 0x25u;
	cycles((object->facing != FACING_LEFT) ? 54 : 52);
	if (object->facing == FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(32);
	}
	object->vel_y = 0x80u;
	object->accel_y = 0xCu;
	cycles(32);
	cycles(10);
	apply_friction(object);
	return distance;
}

/* GUILE_POSE_B: waits (its colours at 0x9003C0 first; 0x21C frames, 0x708 outside region 0), comes in,
   then flies until it reaches its owner. 'jump_offset' word whose low half takes the step's jump-table offset (the
   original's D1). 'facing_scratch' facing word the approach leaves, handed back (the original's D2). 'turned'
   whether the owner faces the other way, handed back (the original's D3). */
void player_effect_25::guile_pose_b(uint32_t &jump_offset, uint32_t &facing_scratch, uint32_t &turned)
{
	const uint16_t state = object->state;
	uint32_t offset = player_effect_25_step_variant_16_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		break;
	case INIT:
		offset = guile_pose_b_init(offset);
		break;
	case RUN:
		guile_pose_b_run(offset, facing_scratch, turned);
		break;
	default:
		invalid_jump(player_effect_25_step_variant_16_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Sets up (SET_UP), then waits (WAITING) and comes in. 'jump_offset' step's jump-table offset handed on and back
   (the original's D1). */
uint32_t player_effect_25::guile_pose_b_init(uint32_t jump_offset)
{
	const uint8_t substate = object->substate;

	set_low_word(jump_offset, player_effect_25_step_variant_16_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		guile_pose_b_set_up();
		return jump_offset;
	case WAITING:
		return guile_pose_b_enter(jump_offset);
	default:
		invalid_jump(player_effect_25_step_variant_16_state_0_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Copies its colours to 0x9003C0 and sets its wait (0x21C frames, 0x708 outside region 0) in its two
   timer bytes; moves on (WAITING). */
void player_effect_25::guile_pose_b_set_up(void)
{
	object->substate += 2u;
	cycles(54);
	copy_record_merge_bright(player_effect_25_guile_pose_b_set_up_data_2_ADDRESS, 0x9003C0u);
	object->timer = 2u;
	object->timer_b = 0x1Cu;
	cycles((region == 0u) ? 38 : 36);
	if (region != 0u)
	{
		object->timer = 7u;
		object->timer_b = 8u;
		cycles(16);
	}
	cycles(16);
}

/* Counts its wait down; at its end moves on (RUN), arms player_effect_25_armed (GUILE_POSE_C waits for
   it), and comes in at height 0x38, away from its owner. 'start_x' word handed to the side entry, back with the
   start x (the original's D1). */
uint32_t player_effect_25::guile_pose_b_enter(uint32_t start_x)
{
	const uint16_t timer = (((uint32_t)object->timer << 8u) | object->timer_b);
	const uint32_t timer_left = timer - 1u;
	object->timer = (uint8_t)(timer_left >> 8u);
	object->timer_b = (uint8_t)timer_left;
	cycles((timer == 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return start_x;
	}
	object->state += 2u;
	object->substate = 0u;
	player_effect_25_armed = 1u;
	return enter_from_side(start_x, 0x2C0u, 0x20u, (int16_t)object->owner, 0x90u, 182, 0x38u,
		player_effect_25_guile_pose_b_init_anim_anim_record_ADDRESS);
}

/* Flies (MOVING) until it reaches its owner, then stays (STOPPED). 'jump_offset' word whose low half takes the
   step's jump-table offset (the original's D1). 'facing_scratch' facing word the approach leaves, handed back (the
   original's D2). 'turned' whether the owner faces the other way, handed back (the original's D3). */
void player_effect_25::guile_pose_b_run(uint32_t &jump_offset, uint32_t &facing_scratch, uint32_t &turned)
{
	const uint8_t substate = object->substate;
	uint32_t offset = player_effect_25_step_variant_16_state_2_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case MOVING:
		guile_pose_b_move(offset, facing_scratch, turned);
		break;
	case STOPPED:
		offset = cull(offset);
		break;
	default:
		invalid_jump(player_effect_25_step_variant_16_state_2_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Flies towards its owner until within 0x78 of him (facing the other way) or 0x30 (facing his way). 'cull_word' word
   whose low half takes the approach's cull word (the original's D1). 'facing_scratch' facing word whose low half the
   approach leaves (the original's D2). 'turned' word whose low byte says the owner faces the other way (the
   original's D3). */
void player_effect_25::guile_pose_b_move(uint32_t &cull_word, uint32_t &facing_scratch, uint32_t &turned)
{
	uint16_t facing = (uint16_t)facing_scratch;
	uint8_t is_turned = 0;

	const uint32_t culled = approach(0x2C0u, 0x78u, 0x30u, facing, is_turned);
	set_low_word(cull_word, culled);
	set_low_word(facing_scratch, facing);
	set_low_byte(turned, is_turned);
}

/* Stops at height 0x38 (STOPPED) once within reach of its owner (reach_turned when he faces another way
   than it does, reach_same when the same), else flies on (launch at vel_x, slowing by 0x20); culled.
   'facing_scratch''s low byte hands back its facing (0x20 as a whole when it flies on), 'turned_out' whether the
   two facings differ.
   The original has this twice (GUILE_POSE_B's and GUILE_POSE_C's), with its own reaches and speed. 'facing_scratch'
   the object's facing in its low byte, then the launch's 0x20 (the original's D2). 'turned_out' nonzero when the
   owner faces the other way (the original's D3). */
uint32_t player_effect_25::approach(uint16_t vel_x, uint16_t reach_turned, uint16_t reach_same, uint16_t &facing_scratch,
	uint8_t &turned_out)
{
	const ram_ptr<struct actor> owner = pointer_to((int16_t)object->owner);
	uint32_t gap = (uint16_t)(object->pos_x - owner->pos_x);
	set_low_byte(facing_scratch, object->facing);
	const uint8_t turned = owner->facing ^ facing_scratch;
	turned_out = turned;
	cycles((turned != 0u) ? 74 : 72);
	const uint16_t reach = (turned != 0u) ? reach_turned : reach_same;
	gap = (uint16_t)(gap + reach);
	cycles((gap <= 2u * reach) ? 26 : 24);
	if (gap <= 2u * reach)
	{
		object->substate += 2u;
		object->pos_y = 0x38;
		cycles(32);
		return cull(gap);
	}
	if (turned == 0u)
		cycles(10);
	gap = vel_x;
	facing_scratch = 0x20u;
	cycles(34);
	launch((uint16_t)gap, facing_scratch);
	cycles(10);
	return obj_cull_service(gap);
}

/* At height 0x38 or below, sets off again (vel_x its way slowing by accel_x, 0x80 up slowing by 0xC);
   moves by its speeds. */
void player_effect_25::launch(uint16_t vel_x, uint16_t accel_x)
{
	cycles((object->pos_y > 0x38u) ? 26 : 24);
	if (object->pos_y > 0x38u)
	{
		cycles(10);
		apply_friction(object);
		return;
	}
	object->vel_x = vel_x;
	object->accel_x = accel_x;
	cycles((object->facing != FACING_LEFT) ? 46 : 44);
	if (object->facing == FACING_LEFT)
	{
		object->vel_x = 0u - object->vel_x;
		object->accel_x = 0u - object->accel_x;
		cycles(32);
	}
	object->vel_y = 0x80u;
	object->accel_y = 0xCu;
	cycles(32);
	cycles(10);
	apply_friction(object);
}

/* GUILE_POSE_C: comes in (its colours at 0x9003A0 first) at height 0x38, away from its owner, then, once
   GUILE_POSE_B has come in and 0x3C frames on, flies until it reaches its owner. 'jump_offset' word whose low half
   takes the step's jump-table offset (the original's D1). 'facing_scratch' facing word the approach leaves, handed
   back (the original's D2). 'turned' whether the owner faces the other way, handed back (the original's D3). */
void player_effect_25::guile_pose_c(uint32_t &jump_offset, uint32_t &facing_scratch, uint32_t &turned)
{
	const uint16_t state = object->state;
	uint32_t offset = player_effect_25_step_variant_18_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		free();
		break;
	case INIT:
		object->state += 2u;
		cycles(54);
		copy_record_merge_bright(player_effect_25_guile_pose_c_init_data_2_ADDRESS, 0x9003A0u);
		object->timer = 0x3Cu;
		offset = enter_from_side(offset, 0x290u, 0x20u, (int16_t)object->owner, 0x90u, 150, 0x38u,
			player_effect_25_guile_pose_c_init_anim_record_ADDRESS);
		break;
	case RUN:
		guile_pose_c_run(offset, facing_scratch, turned);
		break;
	default:
		invalid_jump(player_effect_25_step_variant_18_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Flies (MOVING) until it reaches its owner, then stays (STOPPED). 'jump_offset' word whose low half takes the
   step's jump-table offset (the original's D1). 'facing_scratch' facing word the approach leaves, handed back (the
   original's D2). 'turned' whether the owner faces the other way, handed back (the original's D3). */
void player_effect_25::guile_pose_c_run(uint32_t &jump_offset, uint32_t &facing_scratch, uint32_t &turned)
{
	const uint8_t substate = object->substate;
	uint32_t offset = player_effect_25_step_variant_18_state_2_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case MOVING:
		guile_pose_c_move(offset, facing_scratch, turned);
		break;
	case STOPPED:
		offset = cull(offset);
		break;
	default:
		invalid_jump(player_effect_25_step_variant_18_state_2_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Once player_effect_25_armed is set (GUILE_POSE_B has come in), counts its timer down, then flies towards
   its owner until within 0xA0 of him (facing the other way) or 0x58 (facing his way). 'cull_word' cull word the
   approach hands back (the original's D1). 'facing_scratch' facing word whose low half the approach leaves (the
   original's D2). 'turned' word whose low byte says the owner faces the other way (the original's D3). */
void player_effect_25::guile_pose_c_move(uint32_t &cull_word, uint32_t &facing_scratch, uint32_t &turned)
{
	uint16_t facing = (uint16_t)facing_scratch;
	uint8_t is_turned = (uint8_t)turned;

	cycles((player_effect_25_armed == 0u) ? 22 : 20);
	if (player_effect_25_armed == 0u)
		cycles(16);
	else
	{
		cycles((object->timer == 0u) ? 22 : 20);
		if (object->timer == 0u)
			cull_word = approach(0x290u, 0xA0u, 0x58u, facing, is_turned);
		else
		{
			object->timer--;
			cycles(16);
			cycles(16);
		}
	}
	set_low_word(facing_scratch, facing);
	set_low_byte(turned, is_turned);
}

/* GUILE_FINAL_WIN (0x048AB8): the prop of Guile's final win, at his beaten opponent (guile::win_pose_walk): set up
   once (guile_final_win_init), then culled every frame, its first frame included. 'jump_offset' step's jump-table
   offset handed on and back (the original's D1). */
uint32_t player_effect_25::guile_final_win(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_1a_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		guile_final_win_init();
		return cull(jump_offset);
	case RUN:
		return cull(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_1a_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* GUILE_FINAL_WIN's set-up: with spawn parameter 0, 0x3D behind its place (0x3D ahead facing the other way) and
   0x16 lower, with its animation; else 0xC higher, turned round, with the other animation. Its owner is hidden
   (onscreen 0) and it takes palette 0x1A over its own, or 0x1B when the byte at +0x3BD is set and the one at +0x3B1
   clear. Those two, and the word at +0x39E the original also loads into A2 and never uses, are a player's
   char_akuma, colour and opponent: the original reads them at those offsets from this object itself, past its
   0xC0 bytes, and so does this. */
void player_effect_25::guile_final_win_init(void)
{
	uint32_t anim_record = player_effect_25_guile_final_win_anim_record_ADDRESS;

	object->state += 2u;
	cycles((object->spawn_param != 0u) ? 38 : 36);
	if (object->spawn_param == 0u)
	{
		object->pos_x -= 0x3Du;
		cycles((object->facing == 0u) ? 42 : 40);
		if (object->facing != 0u)
		{
			object->pos_x += 0x7Au;
			cycles(20);
		}
		object->pos_y += 0x16u;
		cycles(38);
	}
	else
	{
		object->pos_y -= 0xCu;
		object->facing ^= 1u;
		anim_record = player_effect_25_guile_final_win_turned_anim_record_ADDRESS;
		cycles(48);
	}
	ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
	owner->onscreen = 0u;
	object->palette_override = 1u;
	object->palette = 0x1Au;
	const uint8_t akuma = mem_read8(address_of(object) + 0x3BDu);
	cycles((akuma == 0u) ? 94 : 92);
	if (akuma != 0u)
	{
		const uint8_t colour = mem_read8(address_of(object) + 0x3B1u);
		cycles((colour != 0u) ? 22 : 20);
		if (colour == 0u)
		{
			object->palette = 0x1Bu;
			cycles(16);
		}
	}
	cycles(18);
	anim::install_resolved(rom_pointer(anim_record), object);
}

/* FLIPPING (0x048BFC): in list 0 with its animation, animated and drawn, turned round every 0x40 frames. 'jump_offset'
   step's jump-table offset handed on and back, the frame slot of the animation's advance (the original's D1). */
uint32_t player_effect_25::flipping(uint32_t jump_offset)
{
	const uint8_t state = object->state;
	uint32_t ignored = 0;

	set_low_word(jump_offset, player_effect_25_step_variant_1c_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		object->state += 2u;
		object->list_index = 0u;
		object->timer = 0x40u;
		cycles(66);
		anim::install_resolved(rom_pointer(player_effect_25_flipping_anim_record_ADDRESS), object);
		return jump_offset;
	case RUN:
		cycles(18);
		anim::advance(object, jump_offset, ignored);
		object->timer--;
		cycles((object->timer != 0u) ? 26 : 24);
		if (object->timer == 0u)
		{
			object->timer = 0x40u;
			object->facing ^= 1u;
			cycles(36);
		}
		return draw(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_1c_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* ZANGIEF_FINAL_WIN (0x048D78): the prop of Zangief's final win: set up with a companion object
   (zangief_final_win_init), then it rises and bobs (zangief_final_win_run). 'jump_offset' step's jump-table offset
   handed on and back (the original's D1). */
uint32_t player_effect_25::zangief_final_win(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_1e_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		zangief_final_win_init();
		return jump_offset;
	case RUN:
		return zangief_final_win_run(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_1e_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* ZANGIEF_FINAL_WIN's set-up: in list 6; while an object is free, a companion of type 0x2D (OBJ_TYPE_2D, its
   obj_work_80 clear) 0x10 below it facing its way, which becomes its owner; then its colours at 0x9003A0 and its
   animation. */
void player_effect_25::zangief_final_win_init(void)
{
	ram_ptr<struct object> companion = object;
	uint32_t ignored = 0;
	bool none_free = false;

	object->state += 2u;
	object->list_index = 6u;
	cycles(50);
	obj8_alloc(ignored, companion.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		companion->active = 1u;
		companion->obj_type = OBJ_TYPE_2D;
		companion->obj_work_80 = 0u;
		object->owner = address_of(companion);
		companion->pos_x = object->pos_x;
		companion->pos_y = object->pos_y;
		companion->pos_y += 0x10u;
		companion->facing = object->facing;
		cycles(140);
	}
	cycles(38);
	copy_record_merge_bright(player_effect_25_zangief_final_win_data_ADDRESS, 0x9003A0u);
	cycles(18);
	anim::install_resolved(rom_pointer(player_effect_25_zangief_final_win_anim_record_ADDRESS), object);
}

/* ZANGIEF_FINAL_WIN's run: by its substate (the table at 0x048E0E, called), rises or bobs, then the wider cull
   (obj_cull_service_wide). 'jump_offset' step's jump-table offset, then the substate's, handed on and back (the
   original's D1). */
uint32_t player_effect_25::zangief_final_win_run(uint32_t jump_offset)
{
	const uint8_t substate = object->substate;

	set_low_word(jump_offset, player_effect_25_step_variant_1e_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case RISING:
		zangief_final_win_rise();
		break;
	case BOBBING:
		zangief_final_win_bob();
		break;
	default:
		invalid_jump(player_effect_25_step_variant_1e_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(10);
	return obj_cull_service_wide(jump_offset);
}

/* RISING: up 2 a frame with its owner (the companion) until at height 0x70 or less; then BOBBING, its timer 0xA and
   its obj_work_80 6. */
void player_effect_25::zangief_final_win_rise(void)
{
	cycles(((uint16_t)object->pos_y <= 0x70u) ? 26 : 24);
	if ((uint16_t)object->pos_y > 0x70u)
	{
		object->pos_y -= 2u;
		ram_ptr<struct object> owner = pointer_to((int16_t)object->owner);
		owner->pos_y -= 2u;
		cycles(60);
		return;
	}
	object->substate += 2u;
	object->timer = 0xAu;
	object->obj_work_80 = 6u;
	cycles(64);
}

/* BOBBING: every 0xA frames 2 up or down (bit 1 of its height flipped), and while its owner's obj_work_80 is clear
   the owner is put 0x10 below it; its own obj_work_80 counts those down, and at 0 sets the owner's. */
void player_effect_25::zangief_final_win_bob(void)
{
	object->timer--;
	cycles((object->timer != 0u) ? 26 : 24);
	if (object->timer != 0u)
	{
		cycles(16);
		return;
	}
	object->timer = 0xAu;
	object->pos_y ^= 2u;
	ram_ptr<struct object> owner = pointer_to((int16_t)object->owner);
	const uint8_t held = owner->obj_work_80;
	cycles((held != 0u) ? 70 : 68);
	if (held != 0u)
	{
		cycles(16);
		return;
	}
	owner->pos_y = object->pos_y;
	owner->pos_y += 0x10u;
	object->obj_work_80--;
	cycles((object->obj_work_80 != 0u) ? 66 : 64);
	if (object->obj_work_80 == 0u)
	{
		owner->obj_work_80 = 1u;
		cycles(16);
	}
	cycles(16);
}

/* REGION_ANIMATED (0x04906E): a picture by the board's region (region): its place from the table at 0x049082 and
   its animation from the table at 0x049108, numbered by the frame timer (region_animated_frame); drawn, and
   animated once scene_cue is set, numbered again by the timer every frame before. 'jump_offset' step's jump-table
   offset handed on and back, the frame slot of the animation's advance (the original's D1). */
uint32_t player_effect_25::region_animated(uint32_t jump_offset)
{
	const uint8_t state = object->state;
	uint32_t ignored = 0;

	set_low_word(jump_offset, player_effect_25_step_variant_20_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
	{
		object->state += 2u;
		object->list_index = 0u;
		const uint16_t place = (uint16_t)(region + region);
		object->pos_x = player_effect_25_region_animated_place_table[(int16_t)place / 2];
		object->pos_y = player_effect_25_region_animated_place_table[(int16_t)place / 2 + 1];
		object->plane_sel = 0xFFu;
		cycles(176);
		anim::install(region_animated_frame(), rom_pointer(player_effect_25_region_animated_anim_table_ADDRESS), object);
		return jump_offset;
	}
	case RUN:
	{
		const uint8_t cue = scene_cue;
		cycles((cue == 0u) ? 22 : 20);
		if (cue != 0u)
		{
			cycles(18);
			anim::advance(object, jump_offset, ignored);
			cycles(10);
			return draw(jump_offset);
		}
		cycles(76);
		anim::install(region_animated_frame(), rom_pointer(player_effect_25_region_animated_anim_table_ADDRESS), object);
		return draw(jump_offset);
	}
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_20_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* REGION_ANIMATED's animation number: half the frame timer (game_timer_d) and the region's first number (the table at
   0x0490D4, by the region's word offset). */
uint16_t player_effect_25::region_animated_frame(void)
{
	return (uint16_t)((game_timer_d >> 1) + player_effect_25_region_animated_first_table[(int16_t)region / 2]);
}

/* FEI_FINAL_WIN (0x04A51C): the prop of Fei Long's final win: comes in from a side (fei_final_win_init), then flies
   towards its owner and lands (fei_final_win_run). 'jump_offset' step's jump-table offset handed on and back (the
   original's D1). */
uint32_t player_effect_25::fei_final_win(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_22_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		fei_final_win_init();
		return jump_offset;
	case RUN:
		return fei_final_win_run(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_22_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* FEI_FINAL_WIN's set-up: plane 0, 0x20 left of the screen at height 0x30, moving right at 0x100 (vertically 0x80,
   accelerating 0x10), or from 0x1A0 right of the screen moving left when facing 0; its colours at 0x9003A0 and its
   animation. */
void player_effect_25::fei_final_win_init(void)
{
	object->state += 2u;
	object->plane_sel = 0u;
	object->unk0e = 0u;
	object->pos_x = screen_x;
	object->pos_x -= 0x20u;
	object->pos_y = 0x30u;
	object->vel_x = 0x100u;
	object->accel_x = 0u;
	object->vel_y = 0x80u;
	object->accel_y = 0x10u;
	cycles((object->facing != 0u) ? 190 : 188);
	if (object->facing == 0u)
	{
		object->pos_x += 0x1C0u;
		object->vel_x = 0u - object->vel_x;
		cycles(36);
	}
	cycles(38);
	copy_record_merge_bright(player_effect_25_fei_final_win_data_ADDRESS, 0x9003A0u);
	cycles(18);
	anim::install_resolved(rom_pointer(player_effect_25_fei_final_win_anim_record_ADDRESS), object);
}

/* FEI_FINAL_WIN's run: by its substate (the table at 0x04A5BE, called), flies, closes in or has landed, then is
   culled. 'jump_offset' step's jump-table offset, then the substate's, handed on and back (the original's D1). */
uint32_t player_effect_25::fei_final_win_run(uint32_t jump_offset)
{
	const uint8_t substate = object->substate;

	set_low_word(jump_offset, player_effect_25_step_variant_22_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case FLYING:
		jump_offset = fei_final_win_fly(jump_offset);
		break;
	case CLOSING:
		jump_offset = fei_final_win_wait(jump_offset);
		break;
	case LANDED:
		cycles(16);
		break;
	default:
		invalid_jump(player_effect_25_step_variant_22_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	return cull(jump_offset);
}

/* FLYING: moves (apply_friction), its vertical motion started again (0x80, 0x10) each time it is back at height
   0x30. With spawn parameter set it has landed (LANDED, the landing's animation); else it animates, CLOSING once
   within 0x30 of its owner. The original reads the owner as a long (movea.l): the owner word as its high half and
   the word after it (+0x28) as its low, so it is that 24-bit address's word +6 it measures from, and so does this.
   'frame_slot' the frame slot of the animation's advance, handed back (the original's D1). */
uint32_t player_effect_25::fei_final_win_fly(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles(18);
	apply_friction(object);
	cycles((object->pos_y != 0x30u) ? 26 : 24);
	if (object->pos_y == 0x30u)
	{
		object->vel_y = 0x80u;
		object->accel_y = 0x10u;
		cycles(32);
	}
	cycles((object->spawn_param == 0u) ? 22 : 20);
	if (object->spawn_param != 0u)
	{
		object->substate = LANDED;
		cycles(34);
		anim::install_resolved(rom_pointer(player_effect_25_fei_final_win_landed_anim_record_ADDRESS), object);
		return frame_slot;
	}
	const uint32_t owner = ((uint32_t)object->owner << 16 | mem_read16(address_of(object) + 0x28u)) & 0xFFFFFFu;
	const uint16_t off = (uint16_t)(object->pos_x - mem_read16((owner + 6u) & 0xFFFFFFu) + 0x30u);
	cycles((off > 0x60u) ? 66 : 64);
	if (off <= 0x60u)
	{
		object->substate += 2u;
		cycles(16);
	}
	cycles(10);
	anim::advance(object, frame_slot, ignored);
	return frame_slot;
}

/* CLOSING: animates until spawn parameter is set, then has landed (LANDED, the landing's animation). 'frame_slot' the
   frame slot of the animation's advance, handed back (the original's D1). */
uint32_t player_effect_25::fei_final_win_wait(uint32_t frame_slot)
{
	uint32_t ignored = 0;

	cycles((object->spawn_param == 0u) ? 22 : 20);
	if (object->spawn_param != 0u)
	{
		object->substate += 2u;
		cycles(34);
		anim::install_resolved(rom_pointer(player_effect_25_fei_final_win_landed_anim_record_ADDRESS), object);
		return frame_slot;
	}
	cycles(10);
	anim::advance(object, frame_slot, ignored);
	return frame_slot;
}

/* HAWK_FINAL_WIN (0x04A702): the prop of T. Hawk's final win: set up once (plane 0, list 6, turned round, its colours
   at 0x9003A0 and its animation, its owner hidden, final_win_palette), then culled every frame, its first frame
   included. 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t player_effect_25::hawk_final_win(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_24_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
	{
		object->state += 2u;
		object->plane_sel = 0u;
		object->unk0e = 0u;
		object->list_index = 6u;
		object->facing ^= 1u;
		cycles(122);
		copy_record_merge_bright(player_effect_25_hawk_final_win_data_ADDRESS, 0x9003A0u);
		cycles(26);
		anim::install_resolved(rom_pointer(player_effect_25_hawk_final_win_anim_record_ADDRESS), object);
		ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
		owner->onscreen = 0u;
		cycles(28);
		final_win_palette(address_of(owner));
		return cull(jump_offset);
	}
	case RUN:
		return cull(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_24_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* CAMMY_FINAL_WIN (0x04A814): the prop of Cammy's final win: set up once (plane 0, list 6, turned round, its owner
   hidden, its animation or with spawn parameter set the other, final_win_palette), then culled every frame, its
   first frame included. 'jump_offset' step's jump-table offset handed on and back (the original's D1). */
uint32_t player_effect_25::cammy_final_win(uint32_t jump_offset)
{
	const uint8_t state = object->state;

	set_low_word(jump_offset, player_effect_25_step_variant_26_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
	{
		uint32_t anim_record = player_effect_25_cammy_final_win_anim_record_ADDRESS;
		object->state += 2u;
		object->plane_sel = 0u;
		object->unk0e = 0u;
		object->list_index = 6u;
		object->facing ^= 1u;
		ram_ptr<struct player> owner = pointer_to((int16_t)object->owner);
		owner->onscreen = 0u;
		cycles((object->spawn_param == 0u) ? 142 : 140);
		if (object->spawn_param != 0u)
		{
			anim_record = player_effect_25_cammy_final_win_b_anim_record_ADDRESS;
			cycles(8);
		}
		cycles(18);
		anim::install_resolved(rom_pointer(anim_record), object);
		final_win_palette(address_of(owner));
		return cull(jump_offset);
	}
	case RUN:
		return cull(jump_offset);
	case FREE:
	case FREE_2:
		free();
		return jump_offset;
	default:
		invalid_jump(player_effect_25_step_variant_26_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Palette 0x1A over the prop's own (palette_override). The original then tests the owner's index (+0x381) and
   sets 0x1A again when it is set: the same palette either way. The original has this twice (HAWK_FINAL_WIN's
   and CAMMY_FINAL_WIN's INIT). 'owner_address' the owner, a player. */
void player_effect_25::final_win_palette(uint32_t owner_address)
{
	object->palette_override = 1u;
	object->palette = 0x1Au;
	const uint8_t index = mem_read8(owner_address + 0x381u);
	cycles((index == 0u) ? 54 : 52);
	if (index != 0u)
	{
		object->palette = 0x1Au;
		cycles(16);
	}
}
