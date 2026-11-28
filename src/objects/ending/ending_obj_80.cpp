/**
 *    Name:        objects/ending/ending_obj_80.cpp
 *    Description: the object of type 0x80 (class 0x08): an ending picture by the region that blinks, until the
 *                 scene's cue 3 frees it
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x066CAC: sets up and
   blinks; at the scene's cue 3, or in its last state, frees its slot. 'loop_word' the object loop's word (0), unused
   (the original's D0). 'frame_word' the state table's word, then the frame word its handler leaves (the original's
   D1). */
uint32_t ending_obj_80::step(uint32_t loop_word, uint32_t frame_word)
{
	cycles((scene_cue == 3u) ? 26 : 28);
	if (scene_cue != 3u)
	{
		const uint16_t state = object->state;

		set_low_word(frame_word, ending_obj_80_step_table[state / 2u]);
		cycles(40);
		switch (state)
		{
		case INIT:
			return init(frame_word);
		case BLINK:
			return blink(frame_word);
		case FREE:
		case FREE_6:
			break;
		default:
			invalid_jump(ending_obj_80_step_table_ADDRESS + (int16_t)frame_word);
		}
	}
	obj_types_7c_80_free();
	return frame_word;
}

/* Moves on, installs the animation the region picks (its records at 0x066CCA) and is drawn. 'frame_word' the word
   whose high word the region index keeps (the original's D1). */
uint32_t ending_obj_80::init(uint32_t frame_word)
{
	object->state += 2u;
	uint32_t by_region = frame_word;
	set_low_word(by_region, region);
	set_low_word(by_region, by_region * 2u);
	const uint32_t anim_record = PROGRAM32(ending_obj_80_init_anim_record_ADDRESS + (int16_t)by_region);
	cycles(68);
	anim::install_resolved(rom_pointer(anim_record), object);
	cycles(10);
	return obj_class_dispatch(by_region);
}

/* Blinks: drawn eight frames, hidden the next eight. 'frame_word' the frame word handed to the draw dispatch, or
   handed back (the original's D1). */
uint32_t ending_obj_80::blink(uint32_t frame_word)
{
	object->substate++;
	cycles((object->substate & 8u) != 0u ? 42 : 44);
	if ((object->substate & 8u) != 0u)
	{
		cycles(16);
		return frame_word;
	}
	cycles(10);
	return obj_class_dispatch(frame_word);
}
