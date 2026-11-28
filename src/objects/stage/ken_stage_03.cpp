/**
 *    Name:        objects/stage/ken_stage_03.cpp
 *    Description: the stage object of type 0x03: Ken's stage's sway, an animation whose frame shakes layer B
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x029DB2), called by the stage objects' loop: start, sway, free. 'loop_word' the object loop's
   cleared word, unused (the original's D0). 'dispatch_word' the state table's entry, then the word its handler
   leaves (the original's D1). */
void ken_stage_03::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | ken_stage_03_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case START:
		start(dispatch_word, sound_pan, third, kept_pointer);
		return;
	case SWAY:
		sway(dispatch_word, sound_pan, third, kept_pointer);
		return;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(ken_stage_03_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Draws in list 6 with layer B still, starts its animation and requests sound 0x1A7 centred. 'sound_id' the sound
   request's id (the original's D1). */
void ken_stage_03::start(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	object->state += 2u;
	object->list_index = 6u;
	layer_b_shake = 0u;
	cycles(74);
	anim::install_resolved(rom_pointer(ken_stage_03_init_anim_record_ADDRESS), object);
	set_low_word(sound_id, 0x1A7u);
	cycles(18);
	sound_req_centred(sound_id, sound_pan, third, kept_pointer);
}

/* Once the win pose has begun, requests sound 0x1A2 centred, once. Advances its animation on 9 draws of 16
   (the bits of 0x74F6) and shakes layer B by its frame's low four bits. 'work' the sound id, the random mask, then
   the word the drawing leaves (the original's D1). */
void ken_stage_03::sway(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{

	cycles((win_pose_begun == 0u) ? 22 : 20);
	if (win_pose_begun != 0u)
	{
		cycles((object->substate != 0u) ? 22 : 20);
		if (object->substate == 0u)
		{
			object->substate += 2u;
			set_low_word(work, 0x1A2u);
			cycles(42);
			sound_req_centred(work, sound_pan, third, kept_pointer);
		}
	}

	uint32_t random = 0;
	bool zero = false;
	cycles(18);
	random = rng(work, zero);
	set_low_word(work, 0x74F6u);
	const uint32_t draw = shl32(1u, (int)(random & 0xFu));
	cycles((work & draw) == 0u ? 32 : 30);
	if ((work & draw) != 0u)
	{
		uint32_t ignored = 0;
		cycles(18);
		anim::advance(object, work, ignored);
	}
	layer_b_shake = object->anim_frame & 0xFu;
	cycles(42);
	work = obj_class_dispatch(work);
}
