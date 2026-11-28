/**
 *    Name:        objects/ending/ending_obj_43.cpp
 *    Description: the object of type 0x43 (class 0x08): an ending's pieces by variant, which the scene's cues
 *                 move on: one that bounces (variant 0) carrying a second it makes (variant 4), one shaken with
 *                 the screen (variant 1), and two held at a height by the stage camera's (variants 2 and 3)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x05AA16: sets up and
   waits, moves by its variant, and frees its slot. D1's low word: the word of its state's table, as the
   original leaves D1. 'loop_word' the object loop's word (0), unused (the original's D0). 'dispatch_word' takes the
   low word the state's handler leaves (the original's D1). 'kept_pointer' the pointer kept, or the piece set_up
   makes, handed back (the original's A4). */
void ending_obj_43::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &kept_pointer, ram_ref<struct object> p_object)
{
	const ram_ptr<struct object> object = p_object;
	const uint16_t state = object->state;
	const uint16_t jump_word = ending_obj_43_step_table[state / 2u];
	uint32_t left_word = 0;

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_6:
		object_methods(object).obj_types_43_46_free();
		set_low_word(dispatch_word, jump_word);
		return;
	case INIT:
		ending_obj_43(object).init(left_word, kept_pointer);
		set_low_word(dispatch_word, left_word);
		return;
	case MOVE:
		ending_obj_43(object).move(left_word, kept_pointer);
		set_low_word(dispatch_word, left_word);
		return;
	default:
		invalid_jump(ending_obj_43_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* State INIT, by its substate (the table at 0x05AA2A): sets up, then waits out its timer. A4 as set_up
   leaves it. 'dispatch_word' takes the substate table's word in its low word (the original's D1). 'piece' the
   pointer kept, or the piece set_up makes (the original's A4). */
void ending_obj_43::init(uint32_t &dispatch_word, uint32_t &piece)
{
	const uint16_t substate = object->substate;
	const uint16_t jump_word = ending_obj_43_step_state_0_table[substate / 2u];

	cycles(40);
	switch (substate)
	{
	case SET_UP:
		piece = set_up(piece);
		break;
	case WAIT:
		obj_word_1e_step_state(object);    /* (the original's copy of it, at its own addresses) */
		break;
	default:
		invalid_jump(ending_obj_43_step_state_0_table_ADDRESS + (int16_t)jump_word);
	}
	set_low_word(dispatch_word, jump_word);
}

/* Takes its height, its vertical speed, its pull and its wait by its variant (0x05AABC, 0x05AAC4, 0x05AACC,
   0x05AAB4), standing still across. Variant 0 makes the piece it carries: an object of its type, variant 4,
   already moving (state MOVE), with the animation at 0x05ACA4, tile bank 0xA000 and its plane; it is its
   owner. Installs its animation (0x05AC1C) by its variant and starts the wait. Hands back A4: the piece made,
   or 'piece' as it was. 'piece' the pointer kept, replaced by the piece made (the original's A4). */
uint32_t ending_obj_43::set_up(uint32_t piece)
{
	object->substate += 2u;
	object->step_index = 0u;

	const uint16_t variant_x2 = (uint8_t)(object->variant * 2u);
	object->pos_y = ending_obj_43_step_state_data[variant_x2 / 2u];
	object->vel_x = 0u;
	object->accel_x = 0u;
	object->vel_y = ending_obj_43_step_state_0_start_vel_y[variant_x2 / 2u];
	object->accel_y = ending_obj_43_step_state_0_start_accel_y[variant_x2 / 2u];
	const uint32_t wait = ending_obj_43_set_up_data[variant_x2 / 2u];
	object->timer = (uint8_t)(wait >> 8u);
	object->timer_b = (uint8_t)wait;
	cycles((object->variant != 0u) ? 190 : 188);
	if (object->variant == 0u)
	{
		uint32_t ignored = 0, ignored_2 = 0;
		bool none_free = false;
		cycles(18);
		ignored = obj8_alloc(ignored_2, piece, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			const ram_ptr<struct object> carried = pointer_to(piece);
			carried->active = 1u;
			carried->obj_type = OBJ_ENDING_OBJ_43;
			carried->variant = 4u;
			carried->state = MOVE;
			object->owner = address_of(carried);
			carried->anim_ptr = ending_obj_43_step_state_0_start_anim_ptr_ADDRESS;
			carried->tile_bank = 0xA000u;
			carried->plane_sel = object->plane_sel;
			cycles(136);
		}
	}
	cycles(38);
	anim::install(object->variant, rom_pointer(ending_obj_43_step_state_0_start_anim_table_ADDRESS), object);
	obj_word_1e_step_state(object);    /* (the original's copy of it, at its own addresses) */
	return piece;
}

/* State MOVE: moves by its variant (the table at 0x05AAF2). 'dispatch_word' takes the low word the variant's handler
   leaves (the original's D1). */
void ending_obj_43::move(uint32_t &dispatch_word, uint32_t &piece)
{
	const uint16_t variant_x2 = (uint8_t)(object->variant * 2u);
	uint32_t frame_word = ending_obj_43_step_state_2_table[variant_x2 / 2u];

	cycles(44);
	switch (variant_x2)
	{
	case 0:
		bounce(frame_word, piece);
		break;
	case 8:
		frame_word = draw(frame_word);
		break;
	case 2:
		frame_word = shake(frame_word);
		break;
	case 4:
		frame_word = appear(frame_word);
		break;
	case 6:
		frame_word = stay(frame_word);
		break;
	default:
		invalid_jump(ending_obj_43_step_state_2_table_ADDRESS + (int16_t)frame_word);
	}
	set_low_word(dispatch_word, frame_word);
}

/* Variant 0: moves; back at its height it hops again, every other time with the second speed and pull
   (0x05AAD4, 0x05AADC) and otherwise its first. The piece it carries (its owner) takes its place; at the
   scene's cue 2 it moves on and frees the piece. Animates and is drawn. A4 the piece. 'dispatch_word' the draw
   dispatch's jump table word in its low word (the original's D1). 'piece' the piece it carries (the original's A4). */
void ending_obj_43::bounce(uint32_t &dispatch_word, uint32_t &piece)
{
	cycles(18);
	apply_friction(object);

	const uint16_t variant_x2 = (uint8_t)(object->variant * 2u);
	const uint16_t rest_y = ending_obj_43_step_state_data[variant_x2 / 2u];
	cycles((rest_y != (uint16_t)object->pos_y) ? 56 : 54);
	if (rest_y == (uint16_t)object->pos_y)
	{
		object->step_index ^= 1u;
		cycles((object->step_index != 0u) ? 30 : 28);
		if (object->step_index != 0u)
		{
			object->vel_y = ending_obj_43_step_state_2_variant_0_data[variant_x2 / 2u];
			object->accel_y = ending_obj_43_slide_out_accel_y[variant_x2 / 2u];
			cycles(44);
		}
		else
		{
			object->vel_y = ending_obj_43_step_state_0_start_vel_y[variant_x2 / 2u];
			object->accel_y = ending_obj_43_step_state_0_start_accel_y[variant_x2 / 2u];
			cycles(54);
		}
	}

	const ram_ptr<struct actor> carried = pointer_to((int16_t)object->owner);
	cycles((scene_cue != 2u) ? 26 : 24);
	if (scene_cue != 2u)
	{
		carried->pos_x = object->pos_x;
		carried->pos_y = object->pos_y;
		cycles(52);
	}
	else
	{
		object->state += 2u;
		cycles(52);
		obj8_free(address_of(carried));
		cycles(16);
	}

	dispatch_word = 0; uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, dispatch_word, ignored);
	dispatch_word = draw(dispatch_word);
	piece = address_of(carried);
}

/* Variant 4 (the carried piece): is drawn. */
uint32_t ending_obj_43::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Variant 1: shaken as the screen is (its x's bit 0x200 the screen's); at the scene's cue 2 it moves on.
   Animates and is drawn. */
uint32_t ending_obj_43::shake(uint32_t frame_slot)
{
	const uint16_t shaken = screen_x & 0x200u;
	object->pos_x &= ~0x200u;
	object->pos_x |= shaken;
	cycles((scene_cue != 2u) ? 82 : 80);
	if (scene_cue == 2u)
	{
		object->state += 2u;
		cycles(16);
	}

	uint32_t ignored = 0;
	cycles(18);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* Variant 2, by its substate (the table at 0x05AB98): waits for the scene's cue 1, then stays. 'frame_slot' the
   substate table's word, then the frame word its handler leaves (the original's D1). */
uint32_t ending_obj_43::appear(uint32_t frame_slot)
{
	frame_slot = (frame_slot & ~0xFFFFu) | obj_substate_dispatch_arm_32_table[object->substate / 2u];
	cycles(40);
	switch (object->substate)
	{
	case WAIT_FOR_CUE:
		return wait_for_cue(frame_slot);
	case SHOWN:
		return shown(frame_slot);
	default:
		invalid_jump(obj_substate_dispatch_arm_32_table_ADDRESS + (int16_t)frame_slot);
	}
}

/* Its height by the stage camera's: a quarter of the camera's above 0x400, plus 0x05AAC0's. */
void ending_obj_43::height_by_camera(void)
{
	object->pos_y = ((int16_t)(stage_cam_y1 - 0x400u) >> 2) + ending_obj_43_data[0];
}

/* At the scene's cue 1, installs its animation (0x05B89E) and moves on (substate SHOWN). Its height by the
   stage camera's; animates and is drawn. */
uint32_t ending_obj_43::wait_for_cue(uint32_t frame_slot)
{
	cycles((scene_cue != 1u) ? 26 : 24);
	if (scene_cue == 1u)
	{
		object->substate += 2u;
		cycles(42);
		anim::install_resolved(rom_pointer(ending_obj_43_substate_start_anim_record_ADDRESS), object);
	}
	height_by_camera();

	uint32_t ignored = 0;
	cycles(72);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* At the scene's cue 2, moves on. Its height by the stage camera's; is drawn. 'frame_slot' the frame word handed to
   the draw dispatch (the original's D1). */
uint32_t ending_obj_43::shown(uint32_t frame_slot)
{
	cycles((scene_cue != 2u) ? 26 : 24);
	if (scene_cue == 2u)
	{
		object->state += 2u;
		object->substate = 0u;
		cycles(32);
	}
	height_by_camera();
	cycles(64);
	return obj_class_dispatch(frame_slot);
}

/* Variant 3: hidden at the scene's cue 5; at its cue 4 it moves on. Its height by the stage camera's; is
   drawn. 'frame_slot' the frame word handed to the draw dispatch, or handed back (the original's D1). */
uint32_t ending_obj_43::stay(uint32_t frame_slot)
{
	cycles((scene_cue == 5u) ? 26 : 24);
	if (scene_cue == 5u)
	{
		cycles(16);
		return frame_slot;
	}
	cycles((scene_cue != 4u) ? 26 : 24);
	if (scene_cue == 4u)
	{
		object->state += 2u;
		cycles(16);
	}
	height_by_camera();
	cycles(64);
	return obj_class_dispatch(frame_slot);
}
