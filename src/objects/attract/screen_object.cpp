/**
 *    Name:        objects/attract/screen_object.cpp
 *    Description: what the attract mode's, the start screen's and the select screen's objects share: their
 *                 timers' count down, the random cry of the attract intro's birds and the start screen's two
 *                 captions (types 0x26 and 0x3E: one code at two places)
 *    Version:     0.1.0
 *    Created:     19-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Counts its timer word (timer and timer_b) down; true when it runs out (it was 1). The original has it
   written out in each of its callers. */
bool screen_object::timer_ran_out(void)
{
	const uint16_t timer = ((uint32_t)object->timer << 8u) | object->timer_b;
	const uint32_t counted = timer - 1u;
	object->timer = (uint8_t)(counted >> 8u);
	object->timer_b = (uint8_t)counted;
	return timer == 1u;
}

/* Counts its timer byte down; true when it runs out (it was 1). The original has it written out in each
   of its callers. */
bool screen_object::timer_byte_ran_out(void)
{
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	return timer == 1u;
}

/* One time in (chance_mask + 1), by the random number: a cry (sound 0xC3, 0xC4 on odd frames), with the
   registers kept around it; true when it cried. (attract_intro_5e's and attract_intro_6c's: the same code
   at two places, with chances of 1 in 16 and 1 in 32.) 'rng_taps' random call's taps word, kept around the cry (the
   original's D1). 'kept_word' word the sound request keeps (the original's D2). 'third' sound request's third word,
   kept around the cry (the original's D3). 'kept_pointer' pointer word the sound request keeps (the original's A4). */
bool screen_object::random_cry(uint16_t chance_mask, uint32_t &rng_taps, uint32_t &kept_word, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t random = 0;
	bool zero = false;

	cycles(18);
	random = rng(rng_taps, zero);
	const bool cries = (random & chance_mask) == 0u;
	cycles(cries ? 16 : 18);
	if (!cries)
		return false;

	cycles(18);
	sound_req_save(rng_taps, kept_word, third, 0u, kept_pointer);
	uint16_t sound_id = 0xC3u;
	uint32_t sound_pan = 0x30010u;
	set_low_word(third, 0xA0u);
	cycles((frame_number & 1u) == 0u ? 54 : 52);
	if ((frame_number & 1u) != 0u)
	{
		sound_id = 0xC4u;
		sound_pan = 0x42010u;
		cycles(20);
	}
	cycles(18);
	sound_req_post(sound_id, sound_pan, third, kept_pointer);
	cycles(10);
	uint32_t ignored = 0;
	sound_request_restore(rng_taps, kept_word, third, ignored, kept_pointer);
	return true;
}

/* A start screen caption's state handler (start_screen_obj_26's at 0x0501D8 and start_screen_obj_3e's at
   0x05050A: the same code, each with its table and place): place it (caption_init), draw it, or free it.
   'jump_offset' word whose low half takes the step's jump-table offset (the original's D1). */
void screen_object::caption_step(const caption_kind &kind, uint32_t &jump_offset, uint32_t &paint_count_2, uint32_t &paint_attribute)
{
	const uint16_t state = object->state;
	uint32_t offset = kind.step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case caption_kind::INIT:
		offset = caption_init(kind, paint_count_2, paint_attribute);
		break;
	case caption_kind::DRAW:
		offset = draw(offset);
		break;
	case caption_kind::FREE:
	case caption_kind::FREE_2:
		obj_types_26_29_3e_65_free();
		break;
	default:
		invalid_jump(kind.step_table_address + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Places a caption at x 0xC0 on the first list: variant 0 at its upper y, the others at its lower y with the
   region's legal text painted; installs its animation by its variant and draws it. 'paint_count' the legal text's
   count left, then draw's word (the original's D1). 'paint_count_2' the legal text's second count left (the
   original's D2). 'paint_attribute' the legal text's attribute word (the original's D3). */
uint32_t screen_object::caption_init(const caption_kind &kind, uint32_t &paint_count_2, uint32_t &paint_attribute)
{
	uint32_t paint_count = 0;
	paint_count = 0;

	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 0u;
	object->pos_x = 0xC0;
	object->pos_y = kind.pos_y;
	uint32_t anim_index = object->variant;
	cycles((object->variant == 0u) ? 102 : 100);
	if (object->variant != 0u)
	{
		object->pos_y = kind.pos_y_lower;
		cycles(34);
		region_legal_text_paint(paint_count, paint_count_2, paint_attribute);
		anim_index = object->variant;
		cycles(12);
	}
	cycles(26);
	anim::install(anim_index, rom_pointer(kind.anim_table), object);
	paint_count = draw(paint_count);
	return paint_count;
}

/* Queues it for drawing by its class. */
uint32_t screen_object::draw(uint32_t paint_count)
{
	cycles(10);
	return obj_class_dispatch(paint_count);
}
