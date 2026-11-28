/**
 *    Name:        objects/ending/ending_obj_3d.cpp
 *    Description: the object of type 0x3D (class 0x08): an ending picture that applies its palette by its spawn
 *                 parameter, installs its animation by its variant, is drawn and is freed
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop through its table at 0x04F26C: sets up, is drawn,
   and frees its slot. 'unused' 0 from the object loop, unused (the original's D0). 'palette_number' the jump word,
   then the palette number the init leaves (the original's D1). */
void ending_obj_3d::step(uint32_t unused, uint32_t &palette_number, uint32_t &cleared)
{
	const uint16_t state = object->state;

	palette_number = (palette_number & ~0xFFFFu) | ending_obj_3d_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		init(palette_number, cleared);
		return;
	case DRAW:
		palette_number = draw(palette_number);
		return;
	case FREE:
	case FREE_6:
		obj_free();
		return;
	default:
		invalid_jump(ending_obj_3d_step_table_ADDRESS + (int16_t)palette_number);
	}
}

/* Moves on, list 0; with a spawn parameter, applies the palette pages its table (0x04F2CC) gives for it
   (for parameter 7 merging the palette at 0x04F372 into the palette RAM at 0x900200 first, eight longs
   twice); installs the animation (0x04F2DC) by its variant. */
void ending_obj_3d::init(uint32_t &palette_number, uint32_t &cleared)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;

	uint32_t palette = object->spawn_param;
	cycles((object->spawn_param == 0u) ? 74 : 72);
	if (object->spawn_param != 0u)
	{
		uint32_t ignored = 0;
		cycles((object->spawn_param != 7u) ? 26 : 24);
		if (object->spawn_param == 7u)
		{
			uint32_t to = 0x900200u;
			uint32_t from = ending_obj_3d_init_data_2_ADDRESS;
			cycles(38);
			palette_eight_longs_merge(ignored, to, from);
			cycles(18);
			/* (the merge leaves the last long it wrote where the palette's number was: the table below is
			   read by that, as the original does) */
			palette_eight_longs_merge(palette, to, from);
		}
		const uint32_t pages = ending_obj_3d_init_data_ADDRESS + (int16_t)ending_obj_3d_init_data[(int16_t)(palette * 2u) / 2];
		cycles(50);
		palette_pages_apply_from_table(pages, palette_number, cleared);
	}
	cycles(34);
	anim::install(object->variant, rom_pointer(ending_obj_3d_init_anim_table_ADDRESS), object);
}

/* Is drawn. 'dispatch_word' the word handed to the draw dispatch (the original's D1). */
uint32_t ending_obj_3d::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}
