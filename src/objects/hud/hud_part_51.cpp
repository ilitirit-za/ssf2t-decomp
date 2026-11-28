/**
 *    Name:        objects/hud/hud_part_51.cpp
 *    Description: the object of type 0x51: a HUD part that waits its variant's delay, then plays its animation
 *                 with a sound at its end
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x053016): init, run and its end (the code types 0x51 and 0x90 share). 'loop_word' the object
   loop's D0, unused (the original's D0). 'dispatch_word' the state's jump table word, then the run's frame and
   dispatch word (the original's D1). 'kept_pointer' pointer kept around the sound request (the original's A4). */
void hud_part_51::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | hud_part_51_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		init();
		return;
	case RUN:
		run(dispatch_word, sound_pan, third, kept_pointer);
		return;
	case FREE:
	case FREE_2:
		obj_types_51_90_free();
		return;
	default:
		invalid_jump(hud_part_51_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to RUN, takes its variant's delay (a word in its timer and timer_b) and installs its variant's
   animation. */
void hud_part_51::init(void)
{
	object->state += 2u;
	const uint32_t delay = hud_part_51_init_data[object->variant];
	object->timer = (uint8_t)(delay >> 8u);
	object->timer_b = (uint8_t)delay;
	cycles(84);
	anim::install(object->variant, rom_pointer(hud_part_51_init_anim_table_ADDRESS), object);
}

/* Counts its delay down; then animates and draws, requesting sound 0xCC (the registers kept around it) each
   time its animation ends. 'frame_word' animation frame word, then the class dispatch's word (the original's D1).
   'kept_pointer' pointer kept around the sound request (the original's A4). */
void hud_part_51::run(uint32_t &frame_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t delay = (uint16_t)(((uint32_t)object->timer << 8u) | object->timer_b);
	cycles((int16_t)delay > 0 ? 22 : 20);
	if ((int16_t)delay <= 0)
	{
		uint32_t ignored = 0;

		cycles(18);
		anim::advance(object, frame_word, ignored);
		cycles((int8_t)(uint8_t)object->anim_frame >= 0 ? 22 : 20);
		if ((int8_t)(uint8_t)object->anim_frame < 0)
		{
			cycles(18);
			sound_req_save(frame_word, sound_pan, third, 0u, kept_pointer);
			cycles(54);
			sound_req_post(0xCCu, 0x71020u, 0x100u, kept_pointer);
			cycles(18);
			sound_request_restore(frame_word, sound_pan, third, ignored, kept_pointer);
		}
		cycles(10);
		frame_word = obj_class_dispatch(frame_word);
		return;
	}
	const uint32_t delay_left = (((uint32_t)object->timer << 8u) | object->timer_b) - 1u;
	object->timer = (uint8_t)(delay_left >> 8u);
	object->timer_b = (uint8_t)delay_left;
	cycles(32);
}
