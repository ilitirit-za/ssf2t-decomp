/**
 *    Name:        objects/attract/legal_text_29.cpp
 *    Description: the start screen's object of type 0x29 (class 0x08): the region's legal text, painted on the
 *                 tile layer, with a sprite of its own drawn in region 0 only
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x050228's table), called by the class-0x08 object loop: init, run, free (the shared
   obj_types_26_29_3e_65_free). 'unused' unused word (the original's D0). 'jump_offset' word whose low half takes the
   step's jump-table offset (the original's D1). */
void legal_text_29::step(uint32_t unused, uint32_t &jump_offset, uint32_t &paint_count_2, uint32_t &paint_attribute)
{
	const uint16_t state = object->state;
	uint32_t offset = legal_text_29_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case FREE:
	case FREE_2:
		obj_types_26_29_3e_65_free();
		break;
	case INIT:
		init(offset, paint_count_2, paint_attribute);
		break;
	case RUN:
		offset = run(offset);
		break;
	default:
		invalid_jump(legal_text_29_step_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* State INIT: paints the region's legal text, places itself at (0xC0, 0x40) on list 6 with region 0's
   animation or the others', and runs. 'paint_count' the legal text's count left, then run's word (the original's
   D1). 'paint_count_2' the legal text's second count left (the original's D2). 'paint_attribute' the legal text's
   attribute word (the original's D3). */
void legal_text_29::init(uint32_t &paint_count, uint32_t &paint_count_2, uint32_t &paint_attribute)
{
	paint_count = 0;
	paint_attribute = 0;

	object->state += 2u;
	cycles(34);
	region_legal_text_paint(paint_count, paint_count_2, paint_attribute);
	object->plane_sel = 0xFFu;
	object->list_index = 6u;
	object->pos_x = 0xC0;
	object->pos_y = 0x40;
	uint32_t anim_record = legal_text_29_init_anim_record_ADDRESS;
	cycles((region == 0u) ? 94 : 92);
	if (region != 0u)
	{
		anim_record = legal_text_29_init_anim_record_2_ADDRESS;
		cycles(8);
	}
	cycles(18);
	anim::install_resolved(rom_pointer(anim_record), object);
	paint_count = run(paint_count);
}

/* State RUN: is drawn in region 0 only. */
uint32_t legal_text_29::run(uint32_t paint_count)
{
	cycles((region != 0u) ? 22 : 20);
	if (region != 0u)
	{
		cycles(16);
		return paint_count;
	}
	cycles(10);
	return obj_class_dispatch(paint_count);
}
