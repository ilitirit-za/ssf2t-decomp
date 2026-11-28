/**
 *    Name:        objects/attract/attract_intro_16.cpp
 *    Description: the attract intro's object of type 0x16 (class 0x08): a picture of tiles that fades in, its
 *                 sixteen colours at a time in two palettes brightened every other frame
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The picture's two palettes of sixteen colours (eight long words each) in the graphics RAM. */
constexpr uint32_t PALETTE = GFX_RAM_924120;
constexpr uint32_t PALETTE_2 = GFX_RAM_924820;

/* Writes a long word of two colours as the original does: its low word first, then its high word. */
void colours_write(uint32_t address, uint32_t colours)
{
	io_write16(address + 2u, colours);
	io_write16(address, colours >> 16);
}

/* Blacks the sixteen colours at palette out (each colour's brightness, its top four bits, to 0). */
void colours_black_out(uint32_t palette)
{
	for (uint32_t address = palette; address < palette + 0x20u; address += 4u)
		colours_write(address, io_read32(address) & 0xFFF0FFFu);
}

/* Brightens the sixteen colours at palette a step (each colour's brightness by 1). */
void colours_brighten(uint32_t palette)
{
	for (uint32_t address = palette; address < palette + 0x20u; address += 4u)
		colours_write(address, io_read32(address) + 0x10001000u);
}

/* Writes a column of ten tiles of the picture, from first_tile in steps of 0x10, each with the attribute 1,
   at address on. */
void tile_column_write(uint32_t address, uint16_t first_tile)
{
	uint16_t tile = first_tile;
	uint16_t count = 9u;

	cycles(12);
	do
	{
		io_write16(address, tile);
		io_write16(address + 2u, 1u);
		address += 4u;
		tile += 0x10u;
		count--;
		cycles((count != 0xFFFFu) ? 38 : 42);
	} while (count != 0xFFFFu);
}
}

/* State INIT (the first entry of attract_intro_16_scene_step's table, 0x02F5E2), by its substate: sets up,
   waits and blacks its first palette out, then copies it to the second and writes the picture's tiles. 'jump_offset'
   step's jump-table offset handed back (the original's D1). */
void attract_intro_16::init(uint32_t state, uint32_t &jump_offset, uint32_t &columns_spent, uint32_t &next_tile)
{
	uint32_t offset = jump_offset;
	const uint16_t substate = object->substate;

	set_low_word(offset, attract_intro_16_scene_step_state_0_table[substate / 2u]);
	cycles(40);
	switch (substate)
	{
	case SET_UP:
		set_up();
		break;
	case BLACK_OUT:
		offset = black_out(offset);
		break;
	case TILES:
		tiles_write(offset, columns_spent, next_tile);
		break;
	default:
		invalid_jump(attract_intro_16_scene_step_state_0_table_ADDRESS + (int16_t)offset);
	}
	jump_offset = offset;
}

/* Substate SET_UP: a wait of 0x130 frames, on list 6. */
void attract_intro_16::set_up(void)
{
	object->substate += 2u;
	object->timer = 1u;
	object->timer_b = 0x30u;
	object->plane_sel = 0xFFu;
	object->list_index = 6u;
	cycles(80);
}

/* Substate BLACK_OUT: at the wait's end, blacks the first palette out, ends the tile layer's lists (0xFFFF at
   0x924FE2), sets the second and third layers' cameras to (0, 0x100), installs its animation and is drawn.
   'jump_offset' jump offset handed to the class dispatch (the original's D1). */
uint32_t attract_intro_16::black_out(uint32_t jump_offset)
{
	const bool ran_out = timer_ran_out();
	cycles(ran_out ? 24 : 26);
	if (!ran_out)
	{
		cycles(16);
		return jump_offset;
	}
	object->substate += 2u;
	colours_black_out(PALETTE);
	io_write16(GFX_RAM_924FE2, 0xFFFFu);
	layer2_cam_x = 0u;
	layer2_cam_y = 0x100u;
	layer3_cam_x = 0u;
	layer3_cam_y = 0x100u;
	cycles(362);
	anim::install_resolved(rom_pointer(attract_intro_16_init_draw_anim_record_ADDRESS), object);
	cycles(10);
	return obj_class_dispatch(jump_offset);
}

/* Substate TILES: copies the first palette to the second and blacks it out, writes the picture (sixteen columns of
   tiles from 0xC040 and eight from 0xC0E0, a tile on in each column, at 0x91A018 on), moves on to RUN and is drawn.
   'dispatch_word' the draw dispatch's jump table word in its low word (the original's D1). 'columns_spent' the second
   loop's spent count (0xFFFF) (the original's D2). 'next_tile' the tile after the last column's first, in its low
   word (the original's D3). */
void attract_intro_16::tiles_write(uint32_t &dispatch_word, uint32_t &columns_spent, uint32_t &next_tile)
{
	for (uint32_t offset = 0u; offset < 0x20u; offset += 4u)
	{
		io_write32(PALETTE_2 + offset, io_read32(PALETTE + offset));
		colours_write(PALETTE_2 + offset, io_read32(PALETTE_2 + offset) & 0xFFF0FFFu);
	}

	uint32_t column = 0x91A018u;
	uint16_t first_tile = 0xC040u;
	uint16_t columns_left = 0xFu;
	cycles(534);
	do
	{
		tile_column_write(column, first_tile);
		first_tile++;
		column += 0x40u;
		columns_left--;
		cycles((columns_left != 0xFFFFu) ? 26 : 30);
	} while (columns_left != 0xFFFFu);

	first_tile = 0xC0E0u;
	columns_left = 7u;
	cycles(12);
	do
	{
		tile_column_write(column, first_tile);
		first_tile++;
		column += 0x40u;
		columns_left--;
		cycles((columns_left != 0xFFFFu) ? 22 : 26);
	} while (columns_left != 0xFFFFu);

	object->state += 2u;
	object->substate = 0u;
	cycles(42);
	/* (the dispatch takes the word the tile loop left in the original's D1: its count spent) */
	dispatch_word = obj_class_dispatch(0xFFFFu);
	columns_spent = columns_left;
	set_low_word(next_tile, first_tile);
}

/* State RUN, by its substate: fades the picture in, then idles; is drawn. 'jump_offset' step's jump-table offset
   handed to the class dispatch (the original's D1). */
uint32_t attract_intro_16::run(uint32_t state, uint32_t jump_offset)
{
	const uint16_t substate = object->substate;

	set_low_word(jump_offset, attract_intro_16_scene_step_state_2_table[substate / 2u]);
	cycles(48);
	switch (substate)
	{
	case FADE_IN:
		fade_in();
		break;
	case SHOWN:
		idle();
		break;
	default:
		invalid_jump(attract_intro_16_scene_step_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(10);
	return obj_class_dispatch(jump_offset);
}

/* Substate FADE_IN: every other frame, brightens both palettes a step; when the second palette's last colour
   is at full brightness, it is shown. */
void attract_intro_16::fade_in(void)
{
	object->timer++;
	cycles(((object->timer & 1u) != 0u) ? 46 : 44);
	if ((object->timer & 1u) != 0u)
	{
		idle();
		return;
	}
	colours_brighten(PALETTE);
	colours_brighten(PALETTE_2);
	const uint16_t brightness = io_read16(GFX_RAM_92483C) & ~0xFFFu;
	cycles((brightness != 0xF000u) ? 506 : 504);
	if (brightness == 0xF000u)
	{
		object->substate += 2u;
		cycles(16);
	}
	idle();
}

/* Substate SHOWN: does nothing. */
void attract_intro_16::idle(void)
{
	cycles(16);
}

/* State FREE: frees its slot. */
void attract_intro_16::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
