/**
 *    Name:        objects/ending/ending_obj_95.cpp
 *    Description: the object of type 0x95 (class 0x08): an ending picture that rises from below the screen,
 *                 slowing to a stop, waits, and changes its animation with a sound
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x06D260: sets up, shows
   itself, and frees its slot. 'loop_word' the object loop's word (0), unused (the original's D0). 'anim_group' the
   state table's word, then the animation group or frame word its handler leaves (the original's D1). */
void ending_obj_95::step(uint32_t loop_word, uint32_t &anim_group, uint32_t &anim_facing, uint32_t &third, uint32_t &anim_loader)
{
	const uint16_t state = object->state;

	set_low_word(anim_group, ending_obj_95_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(anim_group, anim_facing, anim_loader);
		return;
	case SHOW:
		show(anim_group, anim_facing, third, anim_loader);
		return;
	case FREE:
	case FREE_6:
		obj_free();
		return;
	default:
		invalid_jump(ending_obj_95_step_table_ADDRESS + (int16_t)anim_group);
	}
}

/* Moves on: list 4, palette 0xA, at (0xC0, -0x100) rising at 0x40000 (a speed in its 32-bit y, kept in
   data_ptr), with animation 2; is drawn. 'anim_group' the animation's group, then the dispatch word (the original's
   D1). 'anim_facing' the facing byte the animation's prologue leaves (the original's D2). 'anim_loader' the
   animation loader table's address (the original's A4). */
void ending_obj_95::init(uint32_t &anim_group, uint32_t &anim_facing, uint32_t &anim_loader)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 4u;
	object->palette_override = 1u;
	object->palette = 0xAu;
	object->pos_x = 0xC0;
	object->pos_y = -0x100;
	object->data_ptr = 0x40000u;

	anim_group = 0u;
	cycles(174);
	set_animation_a(2u, 0x10u, address_of(object), anim_group, anim_facing, anim_loader);
	cycles(10);
	anim_group = obj_class_dispatch(anim_group);
}

/* State SHOW, by its substate (the table at 0x06D2B6): rises, waits, then animates. 'frame_word' takes the frame
   word its substate's handler leaves (the original's D1). 'loader_facing' the facing the animation's prologue
   leaves, then the sound pan (the original's D2). 'anim_loader' the animation loader table's address (the original's
   A4). */
void ending_obj_95::show(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	uint32_t dispatch_word = frame_word;

	set_low_word(dispatch_word, ending_obj_95_step_state_2_table[object->substate / 2u]);
	cycles(40);
	switch (object->substate)
	{
	case RISE:
		dispatch_word = rise(dispatch_word);
		break;
	case WAIT:
		wait_then_sound(dispatch_word, loader_facing, third, anim_loader);
		break;
	case ANIMATE:
		dispatch_word = ending_obj_95_obj_anim_advance_and_cull(dispatch_word);
		break;
	default:
		invalid_jump(ending_obj_95_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	frame_word = dispatch_word;
}

/* Rises by its speed, which slows by 0x780 a frame; when it would go below zero, stops and waits 0x40
   frames (substate WAIT). Animates and is drawn. */
uint32_t ending_obj_95::rise(uint32_t frame_slot)
{
	const uint32_t speed = object->data_ptr - 0x780u;
	object->data_ptr = speed;
	cycles((int32_t)speed < 0 ? 42 : 40);
	if ((int32_t)speed >= 0)
	{
		AT32(object->pos_y, -2) += object->data_ptr;
		cycles(58);
	}
	else
	{
		object->substate += 2u;
		object->data_ptr = 0u;
		object->timer = 0u;
		object->timer_b = 0x40u;
		cycles(74);
	}
	uint32_t ignored = 0;
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}

/* Animates while its wait lasts; at its end moves on (substate ANIMATE) with animation 0x52, is drawn,
   and requests sound 0x9B panned by its x. 'frame_word' the frame word the advance leaves; at the wait's end the
   animation group, then the sound id (the original's D1). 'loader_facing' the facing the animation's prologue
   leaves, then the sound pan (the original's D2). 'anim_loader' the animation loader table's address, kept across
   the sound request (the original's A4). */
void ending_obj_95::wait_then_sound(uint32_t &frame_word, uint32_t &loader_facing, uint32_t &third, uint32_t &anim_loader)
{
	const uint16_t wait = ((uint32_t)object->timer << 8u) | object->timer_b;
	const uint32_t wait_left = wait - 1u;
	object->timer = (uint8_t)(wait_left >> 8u);
	object->timer_b = (uint8_t)wait_left;
	cycles((wait != 1u) ? 30 : 28);
	if (wait != 1u)
	{
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(object, frame_word, ignored);
		cycles(10);
		frame_word = obj_class_dispatch(frame_word);
		return;
	}

	object->substate += 2u;
	frame_word = 0x52u;
	anim_loader = 0;
	cycles(70);
	set_animation_a(0u, 0x10u, address_of(object), frame_word, loader_facing, anim_loader);
	cycles(18);
	frame_word = obj_class_dispatch(frame_word);
	cycles(18);
	sound_req_save(frame_word, loader_facing, third, 0u, anim_loader);
	cycles(30);
	const uint32_t pan = sound_pan_from_x(address_of(object));
	cycles(18);
	sound_req_post(0x9Bu, pan, third, anim_loader);
	uint32_t ignored = 0;
	cycles(10);
	sound_request_restore(frame_word, loader_facing, third, ignored, anim_loader);
}
