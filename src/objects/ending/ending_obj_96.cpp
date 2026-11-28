/**
 *    Name:        objects/ending/ending_obj_96.cpp
 *    Description: the object of type 0x96 (class 0x08): one of the ending's pictures, drawn in the main tile
 *                 layer by its variant, which brightens its palette page, waits, makes the next picture
 *                 (variant 0xB the last) and darkens and clears itself
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Fills a block of 8 rows of 7 tiles at 'tiles' (rows 0x40 bytes apart) with the blank tile 0x2000. 'tiles' the
   block's first tile, stepped on
   a row (0x40 bytes) at a time (the original's A0). 'tiles_spent' the row's tile count spent (0xFFFF) (the
   original's D2). 'rows_spent' the row count spent (0xFFFF) (the original's D3). 'row_width' the tiles a row less
   one (6) (the original's D4). */
void ending_obj_96::panel_clear(uint32_t tiles, uint32_t &tiles_spent, uint32_t &rows_spent, uint32_t &row_width)
{
	uint16_t rows_left = 7u;
	const uint16_t tiles_per_row = 6u;
	uint16_t tiles_left = 0;

	cycles(16);
	do
	{
		uint32_t tile = tiles;
		tiles_left = tiles_per_row;
		cycles(8);
		do
		{
			io_write16(tile, 0x2000u);
			tile += 2u;
			io_write16(tile, 0u);
			tile += 2u;
			tiles_left--;
			cycles((tiles_left != 0xFFFFu) ? 46 : 50);
		} while (tiles_left != 0xFFFFu);
		rows_left--;
		tiles += 0x40u;
		cycles((rows_left != 0xFFFFu) ? 18 : 22);
	} while (rows_left != 0xFFFFu);
	cycles(20);
	set_low_word(tiles_spent, tiles_left);
	set_low_word(rows_spent, rows_left);
	set_low_word(row_width, tiles_per_row);
}

/* The state handler, called by the class-0x08 object loop through its table at 0x06D678: sets up, shows
   itself, darkens, and clears itself and frees its slot. 'loop_word' the object loop's word (0), unused (the
   original's D0). 'result_word' takes the low word the state's handler leaves (the original's D1). */
void ending_obj_96::step(uint32_t loop_word, uint32_t &result_word, uint32_t &tiles_spent, uint32_t &rows_spent, uint32_t &row_width, uint32_t &next_picture)
{
	const uint16_t state = object->state;
	uint32_t dispatch_word = result_word;

	set_low_word(dispatch_word, ending_obj_96_step_table[state / 2u]);
	cycles(40);
	switch (state)
	{
	case INIT:
		init(dispatch_word, tiles_spent, rows_spent, row_width, next_picture);
		break;
	case SHOW:
		show(dispatch_word, next_picture);
		break;
	case DARKEN:
		dispatch_word = darken(dispatch_word);
		break;
	case CLEAR:
		clear_and_free(tiles_spent, rows_spent, row_width);
		break;
	default:
		invalid_jump(ending_obj_96_step_table_ADDRESS + (int16_t)dispatch_word);
	}
	result_word = dispatch_word;
}

/* Moves on, the second layer's camera at 0. A negative variant only waits 0xF0 frames (substate WAIT).
   Otherwise slices the main tile layer where its variant says (0x06D6EC, 0x06D704), draws its tiles there
   with the palette page its step index picks (0x900800 for 1, 0x900A00 for 0) and its tiles' bank by the
   ladder's entry for its variant, and puts its spawn parameter in saved_stage_index_p2. 'bank' the palette bank
   handed to the tile blit (0) (the original's D1). 'side' the variant's index, then the step index handed to the
   tile blit as its side (the original's D2). 'character' the ladder's character for its variant, handed to the tile
   blit (the original's D3). 'row_width' what the tile blit leaves (the original's D4). 'ladder_ptr' set to the
   ladder copy's address (the original's A4). */
void ending_obj_96::init(uint32_t &bank, uint32_t &side, uint32_t &character, uint32_t &row_width, uint32_t &ladder_ptr)
{
	object->state += 2u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;

	set_low_byte(side, object->variant);
	cycles((int8_t)object->variant >= 0 ? 70 : 68);
	if ((int8_t)object->variant < 0)
	{
		object->timer = 0u;
		object->timer_b = 0xF0u;
		object->substate = WAIT;
		cycles(48);
		return;
	}

	side = (uint16_t)(side * 2u);
	const uint16_t column = ending_obj_96_init_data[(int16_t)side / 2];
	uint32_t row = ending_obj_96_init_data_2[(int16_t)side / 2];
	uint32_t ignored = 0;
	cycles(50);
	const uint32_t tiles = tile_slice_main(column, row, ignored);
	object->motion_data = tiles;

	uint32_t palette = 0x900800u;
	side = object->step_index;
	cycles((object->step_index != 0u) ? 54 : 52);
	if (object->step_index == 0u)
	{
		palette = 0x900A00u;
		cycles(12);
	}
	object->owner = (uint16_t)(palette >> 16u);
	object->owner_low = (uint16_t)palette;

	bank = 0u;
	const uint32_t variant_x2 = (uint16_t)(object->variant * 2u);
	ladder_ptr = 0xFFFFE396u;    /* (ladder_copy) */
	character = AT16(ladder_copy(variant_x2), -1);
	saved_stage_index_p2 = object->spawn_param;
	cycles(94);
	row_width = tile_row_blit_bank_pick(tiles, bank, side, character);
}

/* State SHOW, by its substate (the table at 0x06D728): brightens, then waits and makes the next picture.
   'result_word' takes the low word its substate's handler leaves (the original's D1). */
void ending_obj_96::show(uint32_t &result_word, uint32_t &next_picture)
{
	uint32_t dispatch_word = ending_obj_96_step_state_2_table[object->substate / 2u];

	cycles(40);
	switch (object->substate)
	{
	case BRIGHTEN:
		dispatch_word = brighten(dispatch_word);
		break;
	case WAIT:
		wait_then_next(dispatch_word, next_picture);
		break;
	default:
		invalid_jump(ending_obj_96_step_state_2_table_ADDRESS + (int16_t)dispatch_word);
	}
	set_low_word(result_word, dispatch_word);
}

/* Adds 'by' to each of the 128 colours of its palette page (from 'colours'). */
void ending_obj_96::palette_add(uint32_t colours, uint16_t by)
{
	uint16_t left = 0x7Fu;

	cycles(8);
	do
	{
		mem_write16(colours, mem_read16(colours) + by);
		left--;
		colours += 2u;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
}

/* Seven frames of eight, brightens its palette page a step (0x1000 on each colour); when its first colour
   is at 0xE000 or above, waits 0x104 frames (substate WAIT). 'brightness' the first colour's brightness, handed back (the original's D1). */
uint32_t ending_obj_96::brighten(uint32_t brightness)
{
	cycles(((frame_number & 7u) == 0u) ? 30 : 28);
	if ((frame_number & 7u) == 0u)
	{
		cycles(16);
		return brightness;
	}

	const uint32_t colours = ((uint32_t)object->owner << 16u) | object->owner_low;
	brightness = mem_read16(colours);
	brightness = brightness & ~0xFFFu;
	cycles((brightness >= 0xE000u) ? 50 : 48);
	if (brightness >= 0xE000u)
	{
		object->timer = 1u;
		object->timer_b = 4u;
		object->substate += 2u;
		cycles(32);
	}
	else
		palette_add(colours, 0x1000u);
	cycles(16);
	return brightness;
}

/* Waits; then moves on (state DARKEN) and makes the next picture: an object of its type with the next
   variant, the other palette page and its step index as spawn parameter. After the last (variant 0xB), or
   with no free slot, the pictures are done (ending_pictures_done). 'next_page' the new picture's step index in its low byte (the
   original's D1). 'next_picture' the new picture (the original's A4). */
void ending_obj_96::wait_then_next(uint32_t &next_page, uint32_t &next_picture)
{
	const uint16_t wait = ((uint32_t)object->timer << 8u) | object->timer_b;
	const uint32_t wait_left = wait - 1u;
	object->timer = (uint8_t)(wait_left >> 8u);
	object->timer_b = (uint8_t)wait_left;
	cycles((wait != 1u) ? 26 : 24);
	if (wait != 1u)
	{
		cycles(16);
		return;
	}

	object->state += 2u;
	object->substate = 0u;
	cycles((object->variant == 0xBu) ? 58 : 56);
	if (object->variant != 0xBu)
	{
		uint32_t ignored = 0;
		bool none_free = false;
		cycles(18);
		obj8_alloc(ignored, next_picture, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			const ram_ptr<struct object> next = pointer_to(next_picture);
			next->active = 1u;
			next->obj_type = OBJ_ENDING_OBJ_96;
			uint8_t page = object->step_index;
			next->spawn_param = page;
			page = (page + 1u) & 1u;
			next->step_index = page;
			next->variant = object->variant;
			next->variant++;
			cycles(132);
			set_low_byte(next_page, page);
			return;
		}
	}
	ending_pictures_done = 1u;
	cycles(16);
	cycles(16);
}

/* Every other frame, darkens its palette page a step (0x1000 off each colour); when its first colour's
   brightness is 0, moves on (state CLEAR). 'brightness' the first colour's brightness in its low word, handed back
   (the original's D1). */
uint32_t ending_obj_96::darken(uint32_t brightness)
{
	cycles((frame_number & 1u) == 0u ? 26 : 24);
	if ((frame_number & 1u) == 0u)
	{
		cycles(16);
		return brightness;
	}

	const uint32_t colours = ((uint32_t)object->owner << 16u) | object->owner_low;
	set_low_word(brightness, mem_read16(colours));
	set_low_word(brightness, brightness & 0xF000u);
	cycles(((uint16_t)brightness == 0u) ? 42 : 40);
	if ((uint16_t)brightness == 0u)
	{
		object->state += 2u;
		cycles(16);
	}
	else
		palette_add(colours, (uint16_t)-0x1000);
	cycles(16);
	return brightness;
}

/* Clears its block of tiles (but for a negative variant, which drew none) and frees its slot. 'tiles_spent' the
   row's tile count spent (0xFFFF) (the original's D2). 'rows_spent' the row count spent (0xFFFF) (the original's
   D3). 'row_width' the tiles a row less one (6) (the original's D4). */
void ending_obj_96::clear_and_free(uint32_t &tiles_spent, uint32_t &rows_spent, uint32_t &row_width)
{
	cycles((int8_t)object->variant < 0 ? 22 : 20);
	if ((int8_t)object->variant >= 0)
	{
		cycles(34);
		panel_clear(object->motion_data, tiles_spent, rows_spent, row_width);
	}
	obj_free();
}
