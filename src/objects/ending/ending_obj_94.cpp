/**
 *    Name:        objects/ending/ending_obj_94.cpp
 *    Description: the object of type 0x94 (class 0x08): an ending picture that rises from below the screen,
 *                 slowing to a stop, and animates
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x06CE9C: sets up, shows
   itself, and frees its slot. 'loop_word' the object loop's word (0), unused (the original's D0). 'frame_word' the
   state table's word, then the frame word its handler leaves (the original's D1). */
uint32_t ending_obj_94::step(uint32_t loop_word, uint32_t frame_word)
{
	const uint16_t state = object->state;

	set_low_word(frame_word, ending_obj_94_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		return frame_word;
	case SHOW:
		return show(frame_word);
	case FREE:
	case FREE_6:
		obj_free();
		return frame_word;
	default:
		invalid_jump(ending_obj_94_step_table_ADDRESS + (int16_t)frame_word);
	}
}

/* Moves on: list 6, palette 9, at (0xC0, -0x100) rising at 0x40000 (a speed in its 32-bit y, kept in
   data_ptr), with its animation (0x06CF28). */
void ending_obj_94::init(void)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 6u;
	object->palette_override = 1u;
	object->palette = 9u;
	object->pos_x = 0xC0;
	object->pos_y = -0x100;
	object->data_ptr = 0x40000u;
	cycles(158);
	anim::install(0u, rom_pointer(ending_obj_94_init_anim_table_ADDRESS), object);
}

/* State SHOW, by its substate (the table at 0x06CEEA): rises, then animates. 'frame_slot' the substate table's word,
   then the frame word its handler leaves (the original's D1). */
uint32_t ending_obj_94::show(uint32_t frame_slot)
{
	set_low_word(frame_slot, ending_obj_94_step_state_2_table[object->substate / 2u]);
	cycles(40);
	switch (object->substate)
	{
	case RISE:
		return rise(frame_slot);
	case ANIMATE:
		return ending_obj_94_obj_anim_advance_and_cull(frame_slot);
	default:
		invalid_jump(ending_obj_94_step_state_2_table_ADDRESS + (int16_t)frame_slot);
	}
}

/* Rises by its speed, which slows by 0x800 a frame; when it would go below zero, stops (substate
   ANIMATE). Animates and is drawn. */
uint32_t ending_obj_94::rise(uint32_t frame_slot)
{
	const uint32_t speed = object->data_ptr - 0x800u;
	object->data_ptr = speed;
	cycles((int32_t)speed < 0 ? 42 : 40);
	if ((int32_t)speed >= 0)
		AT32(object->pos_y, -2) += object->data_ptr;
	else
	{
		object->substate += 2u;
		object->data_ptr = 0u;
	}
	uint32_t ignored = 0;
	cycles(58);
	anim::advance(object, frame_slot, ignored);
	cycles(10);
	return obj_class_dispatch(frame_slot);
}
