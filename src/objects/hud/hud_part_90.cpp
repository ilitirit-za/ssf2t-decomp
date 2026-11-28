/**
 *    Name:        objects/hud/hud_part_90.cpp
 *    Description: the object of type 0x90: a HUD part, an animation by its variant in its spawner's palette
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x053088): init, draw and its end (the code types 0x51 and 0x90 share). 'loop_word' the object
   loop's D0, unused (the original's D0). 'dispatch_word' D1 with the state's jump table word, then the class
   dispatch's (the original's D1). */
uint32_t hud_part_90::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;

	dispatch_word = (dispatch_word & ~0xFFFFu) | hud_part_90_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj_types_51_90_free();
		return dispatch_word;
	case INIT:
		init();
		return dispatch_word;
	case DRAW:
		return draw(dispatch_word);
	default:
		invalid_jump(hud_part_90_step_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Moves on to DRAW, faces the way its step index says, takes its palette by its spawn parameter and
   installs its animation by its variant. */
void hud_part_90::init(void)
{
	object->state += 2u;
	object->list_index = 4u;
	object->palette_override = 1u;
	object->facing = object->step_index;
	object->palette = hud_part_90_init_data[(uint8_t)(object->spawn_param * 2u) / 2u];
	cycles(136);
	anim::install(object->variant, rom_pointer(hud_part_90_init_anim_table_ADDRESS), object);
}

/* Draws it: its class's dispatch. 'dispatch_word' D1 handed to the class dispatch (the original's D1). */
uint32_t hud_part_90::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}
