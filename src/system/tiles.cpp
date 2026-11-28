/**
 *    Name:        system/tiles.cpp
 *    Description: the tile layers' objects: a position's address in a scroll layer's tile map, the
 *                 on-screen tests, the tile animations and the blits of their blocks of tiles
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The tile map address of a position in layer A (scroll 1, 8-pixel tiles, at 0x90C000): x by 8 picks the
   column (0x80 bytes each), the inverted y by 8 the tile in it and its bit 8 the half of the map. Hands
   back the address (A0), the column's offset (D1) and the tile's (D2). 'y_offset' the y, then the tile's offset in
   the map (the original's D1). 'tile_in_column' the tile's offset in its column (the original's D2). 'map_at' the
   tile map address (the original's A0). */
uint32_t tile_slice_layer_a(uint16_t pos_x, uint32_t &y_offset, uint32_t &tile_in_column)
{
	uint32_t map_at = 0;
	const uint16_t up = (uint16_t)~(uint16_t)y_offset;
	const uint16_t tile = (up & 0xF8u) >> 1;
	const uint16_t offset = (uint16_t)(((up & 0x100u) << 5) + tile);

	map_at = 0x90C000u + (int16_t)(((pos_x & 0x1F8u) << 4) + offset);
	cycles(114);
	set_low_word(y_offset, offset);
	set_low_word(tile_in_column, tile);
	return map_at;
}

/* The tile map address of a position (x in pos_x, y in D1) in the main layer (scroll 2, 16-pixel tiles, at
   0x904000): x by 16 picks the column (0x40 bytes each), the inverted y by 16 the tile in it and its bits
   8-9 the quarter of the map. Hands back the address (A0), the column's offset (D1) and the tile's (D2). 'y_offset'
   the y, then the tile's offset in the map (the original's D1). 'tile_in_column' the tile's offset in its column
   (the original's D2). 'map_at' the tile map address (the original's A0). */
uint32_t tile_slice_main(uint16_t pos_x, uint32_t &y_offset, uint32_t &tile_in_column)
{
	uint32_t map_at = 0;
	const uint16_t up = (uint16_t)~(uint16_t)y_offset;
	const uint16_t tile = (up & 0xF0u) >> 2;
	const uint16_t offset = (uint16_t)(((up & 0x300u) << 4) + tile);

	map_at = 0x904000u + (int16_t)(((pos_x & 0x3F0u) << 2) + offset);
	cycles(110);
	set_low_word(y_offset, offset);
	set_low_word(tile_in_column, tile);
	return map_at;
}

/* The tile map address of a position in layer B (scroll 3, 32-pixel tiles, at 0x908000): x by 32 picks the
   column (0x20 bytes each), the inverted y by 32 the tile in it and its bits 8-10 the eighth of the map.
   Hands back the address (A0), the column's offset (D1) and the tile's (D2). 'y_offset' the y, then the tile's
   offset in the map (the original's D1). 'tile_in_column' the tile's offset in its column (the original's D2).
   'map_at' the tile map address (the original's A0). */
uint32_t tile_slice_layer_b(uint16_t pos_x, uint32_t &y_offset, uint32_t &tile_in_column)
{
	uint32_t map_at = 0;
	const uint16_t up = (uint16_t)~(uint16_t)y_offset;
	const uint16_t tile = (up & 0xE0u) >> 3;
	const uint16_t offset = (uint16_t)(((up & 0x700u) << 3) + tile);

	map_at = 0x908000u + (int16_t)((pos_x & 0x7E0u) + offset);
	cycles(100);
	set_low_word(y_offset, offset);
	set_low_word(tile_in_column, tile);
	return map_at;
}

/* Whether the object is near enough layer A's camera to be drawn: zero set when it is, with D1's low word
   left at its y from the camera; zero clear and D1 = 1 when it is not. The camera's y is read 0x7200 bytes
   before the object's record, as the original does. 'near_y' the y from the camera when near, else 1 (the original's
   D1). */
void object_methods::tile_on_screen_layer_a(uint32_t &near_y, bool &p_zero)
{
	const uint32_t high = near_y & ~0xFFFFu;

	const uint16_t from_x = (uint16_t)((uint16_t)object->pos_x - stage_cam_x0 + 0x40u);
	cycles(from_x > 0x200u ? 50 : 48);
	if (from_x > 0x200u)
	{
		p_zero = false;
		near_y = 1u;
		cycles(20);
		return;
	}
	const uint16_t from_y = (uint16_t)((uint16_t)object->pos_y - OBJECT(address_of(object) - 0x7200u)->stray_y + 0x80u);
	cycles(from_y > 0x200u ? 50 : 48);
	if (from_y > 0x200u)
	{
		p_zero = false;
		near_y = 1u;
		cycles(20);
		return;
	}
	p_zero = true;
	near_y = high | from_y;
	cycles(20);
}

/* Whether the object is near enough the main layer's camera to be drawn: zero set and D1 = 0 when it is,
   zero clear and D1 = 1 when it is not. 'off_screen' 1 when off screen, else 0 (the original's D1). */
uint32_t object_methods::tile_on_screen_main(bool &p_zero)
{
	uint32_t off_screen = 0;
	const uint16_t from_x = (uint16_t)(object->pos_x - screen_x + 0x80u);
	cycles((from_x > 0x280u) ? 50 : 48);
	if (from_x > 0x280u)
	{
		off_screen = 1u;
		cycles(20);
		p_zero = false;
		return off_screen;
	}
	const uint16_t from_y = (uint16_t)(object->pos_y - screen_y + 0x80u);
	cycles((from_y > 0x200u) ? 50 : 48);
	if (from_y > 0x200u)
	{
		off_screen = 1u;
		cycles(20);
		p_zero = false;
		return off_screen;
	}
	off_screen = 0u;
	cycles(20);
	p_zero = true;
	return off_screen;
}

/* Whether the object is near enough layer B's camera to be drawn, as tile_on_screen_main. 'off_screen' 1 when off
   screen, else 0 (the original's D1). */
uint32_t object_methods::tile_on_screen_layer_b(bool &p_zero)
{
	uint32_t off_screen = 0;
	const uint16_t from_x = (uint16_t)(object->pos_x - stage_cam_x1 + 0x80u);
	cycles((from_x > 0x280u) ? 50 : 48);
	if (from_x > 0x280u)
	{
		off_screen = 1u;
		cycles(20);
		p_zero = false;
		return off_screen;
	}
	const uint16_t from_y = (uint16_t)(object->pos_y - stage_cam_y1 + 0x80u);
	cycles((from_y > 0x200u) ? 50 : 48);
	if (from_y > 0x200u)
	{
		off_screen = 1u;
		cycles(20);
		p_zero = false;
		return off_screen;
	}
	off_screen = 0u;
	cycles(20);
	p_zero = true;
	return off_screen;
}

/* Starts the tile animation the table at anim_table gives for entry (its word, an offset from the table)
   and draws its first frame. 'tile_offset' the tile blit's map offset scratch (the original's D1). 'blit_count' the
   tile blit's count (the original's D2). 'tile_columns' the frame's columns of tiles (the original's D3).
   'tile_rows' the frame's rows of tiles (the original's D4). */
void object_methods::tile_anim_pick(uint8_t entry, uint32_t anim_table, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	uint32_t count = blit_count;
	uint32_t columns = 0, rows = 0;

	anim_table += (int16_t)mem_read16(anim_table + (int16_t)((int8_t)entry * 2u));
	cycles(34);
	tile_anim_first_frame(anim_table, tile_offset, count, columns, rows);
	set_low_word(blit_count, count);
	set_low_word(tile_columns, columns);
	set_low_word(tile_rows, rows);
}

/* Starts the tile animation at anim_ptr: its first record's frame count and frame, and draws it. 'tile_offset' the
   tile blit's map offset scratch (the original's D1). 'blit_count' the tile blit's count (the original's D2).
   'tile_columns' the frame's columns of tiles (the original's D3). 'tile_rows' the frame's rows of tiles (the
   original's D4). */
void object_methods::tile_anim_first_frame(uint32_t anim_ptr, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	uint32_t count = blit_count;
	uint32_t columns = 0, rows = 0;

	object->anim_ptr = anim_ptr;
	object->anim_frames_left = mem_read16(anim_ptr);
	object->anim_frame = mem_read16(anim_ptr + 2u);
	cycles(66);
	tile_anim_geometry(tile_offset, count, columns, rows);
	set_low_word(blit_count, count);
	set_low_word(tile_columns, columns);
	set_low_word(tile_rows, rows);
}

/* Counts down the tile animation's frame; at its end steps to the next record (8 bytes on; a record whose
   frame is negative loops: the long it holds is the record to go back to) and draws it. 'tile_offset' the tile
   blit's map offset scratch (the original's D1). 'tile_columns' the frame's columns of tiles (the original's D3).
   'tile_rows' the frame's rows of tiles (the original's D4). */
void tile_anim_tick(ram_ptr<struct object> object, uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t frames_left = object->anim_frames_left;
	object->anim_frames_left = frames_left - 1u;
	cycles((frames_left != 1u) ? 26 : 24);
	if (frames_left != 1u)
	{
		cycles(16);
		return;
	}
	uint32_t record = object->anim_ptr;
	const uint16_t frame = ANIM_RECORD(record)->frame;
	record += 8u;
	cycles((int16_t)frame >= 0 ? 50 : 48);
	if ((int16_t)frame < 0)
	{
		record = AT32(ANIM_RECORD(record - 0x8u)->vuln_box0, -3);
		cycles(16);
	}
	object->anim_ptr = record;
	object->anim_frames_left = mem_read16(record);
	object->anim_frame = mem_read16(record + 2u);
	cycles(66);

	tile_columns = 0; tile_rows = 0;
	object_methods(object).tile_anim_geometry(tile_offset, count, tile_columns, tile_rows);
}

namespace {

/* The scroll layer a tile object draws on: its plane_sel / 2 (3 to 5 as 0 to 2, where its jump tables
   have them). */
enum tile_layer : uint8_t
{
	TILE_LAYER_MAIN = 0,   /* scroll 2 */
	TILE_LAYER_A = 1,      /* scroll 1 */
	TILE_LAYER_B = 2       /* scroll 3 */
};

/* The address of the object's position in the layer's tile map (and the column's offset, D1). */
uint32_t layer_origin(ram_ptr<struct object> object, tile_layer layer, uint32_t &object_y)
{
	uint32_t origin = 0;

	if (layer == TILE_LAYER_A)
		origin = gfxram::tileaddr_from_pos_scroll1(object, object_y);
	else if (layer == TILE_LAYER_MAIN)
		origin = gfxram::tileaddr_from_pos_scroll2(object, object_y);
	else
		origin = gfxram::tileaddr_from_pos_scroll3(object, object_y);
	return origin;
}

/* By layer: the bytes from one column of tiles to the next, and what is added to each tile's word. */
constexpr uint32_t LAYER_COLUMN_BYTES[3] = { 0x40u, 0x80u, 0x20u };
constexpr uint16_t LAYER_TILE_BASE[3] = { 0x2000u, 0x0000u, 0x5600u };

/* Writes count_2 (D3) columns of D4 tiles' words from tiles into the tile map at origin, into every other
   word (the tiles' attributes are left), skipping the negative ones. Hands back the loops' counts as they
   end. 'row_count' the rows a column, less one on return (the original's D4). */
void blit_words(uint32_t origin, uint32_t tiles, tile_layer layer, uint32_t &p_count, uint32_t &p_count_2, uint32_t &row_count)
{
	uint16_t columns_left = (uint16_t)p_count_2;
	uint16_t rows = (uint16_t)row_count;
	uint16_t rows_left = 0, more_rows = 0, more_columns = 0;

	columns_left--;
	rows--;
	cycles(8);
	do
	{
		uint32_t cell = origin;
		rows_left = rows;
		cycles(8);
		do
		{
			const uint16_t tile = mem_read16(tiles);
			tiles += 2u;
			cycles((int16_t)tile < 0 ? 18 : 16);
			if ((int16_t)tile >= 0)
			{
				io_write16(cell, tile + LAYER_TILE_BASE[layer]);
				cycles(16);
			}
			more_rows = rows_left - 1u;
			rows_left = more_rows;
			cell += 4u;
			cycles((more_rows != 0xFFFFu) ? 18 : 22);
		} while (more_rows != 0xFFFFu);
		origin += LAYER_COLUMN_BYTES[layer];
		more_columns = columns_left - 1u;
		columns_left = more_columns;
		cycles((more_columns != 0xFFFFu) ? 18 : 22);
	} while (more_columns != 0xFFFFu);
	cycles(20);
	set_low_word(p_count, rows_left);
	set_low_word(p_count_2, columns_left);
	set_low_word(row_count, rows);
}

/* As blit_words, with each tile a pair of words (the tile and its attributes), a negative tile skipped
   with its attributes. 'row_count' the rows a column, less one on return (the original's D4). */
void blit_pairs(uint32_t origin, uint32_t tiles, tile_layer layer, uint32_t &p_count, uint32_t &p_count_2, uint32_t &row_count)
{
	uint16_t columns_left = (uint16_t)p_count_2;
	uint16_t rows = (uint16_t)row_count;
	uint16_t rows_left = 0, more_rows = 0, more_columns = 0;

	columns_left--;
	rows--;
	cycles(8);
	do
	{
		uint32_t cell = origin;
		rows_left = rows;
		cycles(8);
		do
		{
			const uint16_t tile = mem_read16(tiles);
			tiles += 2u;
			cycles((int16_t)tile < 0 ? 18 : 16);
			if ((int16_t)tile < 0)
			{
				cell += 4u;
				tiles += 2u;
				cycles(26);
			}
			else
			{
				io_write16(cell, tile + LAYER_TILE_BASE[layer]);
				const uint32_t attributes = tiles;
				tiles += 2u;
				cell += 2u;
				io_write16(cell, mem_read16(attributes));
				cell += 2u;
				cycles(28);
			}
			more_rows = rows_left - 1u;
			rows_left = more_rows;
			cycles((more_rows != 0xFFFFu) ? 10 : 14);
		} while (more_rows != 0xFFFFu);
		origin += LAYER_COLUMN_BYTES[layer];
		more_columns = columns_left - 1u;
		columns_left = more_columns;
		cycles((more_columns != 0xFFFFu) ? 18 : 22);
	} while (more_columns != 0xFFFFu);
	cycles(20);
	set_low_word(p_count, rows_left);
	set_low_word(p_count_2, columns_left);
	set_low_word(row_count, rows);
}

/* Draws the object's frame of tiles (words, or pairs) at its position in the layer (the six blits
   0x0055C2, 0x0055F0, 0x005624, 0x005652, 0x005686 and 0x0056B4 of the original, one for each layer and
   kind). Hands back the column's offset in D1's low word and the loops' counts. 'column_offset' the column's offset
   in the layer's tile map, in its low word (the original's D1). */
uint32_t blit_frame(ram_ptr<struct object> object, tile_layer layer, bool pairs, uint32_t tiles, uint32_t &row_count, uint32_t &p_count, uint32_t &p_count_2)
{
	uint32_t column_offset = 0;
	column_offset = 0;

	cycles(18);
	const uint32_t origin = layer_origin(object, layer, column_offset);
	if (pairs)
		blit_pairs(origin, tiles, layer, p_count, p_count_2, row_count);
	else
		blit_words(origin, tiles, layer, p_count, p_count_2, row_count);
	return column_offset;
}

/* Draws the object's frame as blit_frame when it is near enough the layer's camera (the six tests
   0x0055BC, 0x0055EA, 0x00561E, 0x00564C, 0x005680 and 0x0056AE of the original). 'column_offset' the on-screen
   test's result, then the column's offset in the tile map (the original's D1). 'blit_count' the blit's rows left, in
   its low word (the original's D2). 'tile_columns' the caller's columns word, left untouched (the original's D3).
   'row_count' the rows a column, less one on return (the original's D4). */
void blit_frame_on_screen(ram_ptr<struct object> object, tile_layer layer, bool pairs, uint32_t tiles, uint32_t &column_offset, uint32_t &blit_count, uint32_t &row_count, uint32_t &p_count_2)
{
	uint32_t blit_left = blit_count;
	uint32_t count = p_count_2;
	uint32_t rows = row_count;
	bool on_screen = false;

	cycles(18);
	if (layer == TILE_LAYER_A)
		object_methods(object).tile_on_screen_layer_a(column_offset, on_screen);
	else if (layer == TILE_LAYER_MAIN)
		column_offset = object_methods(object).tile_on_screen_main(on_screen);
	else
		column_offset = object_methods(object).tile_on_screen_layer_b(on_screen);
	cycles((!on_screen) ? 10 : 8);
	if (!on_screen)
		cycles(16);
	else
		column_offset = blit_frame(object, layer, pairs, tiles, rows, blit_left, count);
	set_low_word(blit_count, blit_left);
	set_low_word(p_count_2, count);
	set_low_word(row_count, rows);
}

}  /* namespace */

/* Draws the tile animation's frame: its record's sprite list gives the block's columns (D3) and rows (D4)
   and whether its tiles are pairs; plane_sel the layer, and list_index whether it is drawn as it is (set)
   or only when on screen (clear). A plane_sel the jump tables do not have stops the program (only even
   ones are set). 'tile_offset' the tile blit's map offset scratch (the original's D1). 'tile_columns' the frame's
   columns of tiles (the original's D3). 'tile_rows' the frame's rows of tiles (the original's D4). */
void object_methods::tile_anim_geometry(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	uint32_t column_offset = tile_offset;

	uint32_t list = ANIM_RECORD(object->anim_ptr)->sprite_list;
	uint32_t columns = mem_read16(list);
	list += 2u;
	uint32_t rows = mem_read16(list);
	list += 2u;
	const uint16_t pairs = mem_read16(list);
	list += 2u;
	cycles((pairs != 0u) ? 66 : 64);
	if (pairs != 0u)
	{
		const int16_t layer = (int16_t)(uint16_t)(int8_t)object->plane_sel / 2;
		const uint8_t always = object->list_index;
		cycles((always != 0u) ? 38 : 36);
		if (always != 0u)
		{
			column_offset = (column_offset & ~0xFFFFu) | tile_anim_geometry_table_4[layer];
			cycles(28);
			if (layer < TILE_LAYER_MAIN || layer > TILE_LAYER_B)
				invalid_jump(tile_anim_geometry_table_4_ADDRESS + (int16_t)column_offset);
			column_offset = blit_frame(object, (tile_layer)layer, true, list, rows, count, columns);
		}
		else
		{
			column_offset = (column_offset & ~0xFFFFu) | tile_anim_geometry_table_3[layer];
			cycles(28);
			if (layer < TILE_LAYER_MAIN || layer > TILE_LAYER_B + 3)
				invalid_jump(tile_anim_geometry_table_3_ADDRESS + (int16_t)column_offset);
			blit_frame_on_screen(object, (tile_layer)(layer % 3), true, list, column_offset, count, rows, columns);
		}
	}
	else
	{
		const int16_t layer = (int16_t)(uint16_t)(int8_t)object->plane_sel / 2;
		const uint8_t always = object->list_index;
		cycles((always != 0u) ? 38 : 36);
		if (always != 0u)
		{
			column_offset = (column_offset & ~0xFFFFu) | tile_anim_geometry_table_2[layer];
			cycles(28);
			if (layer < TILE_LAYER_MAIN || layer > TILE_LAYER_B)
				invalid_jump(tile_anim_geometry_table_2_ADDRESS + (int16_t)column_offset);
			column_offset = blit_frame(object, (tile_layer)layer, false, list, rows, count, columns);
		}
		else
		{
			column_offset = (column_offset & ~0xFFFFu) | tile_anim_geometry_table[layer];
			cycles(28);
			if (layer < TILE_LAYER_MAIN || layer > TILE_LAYER_B + 3)
				invalid_jump(tile_anim_geometry_table_ADDRESS + (int16_t)column_offset);
			blit_frame_on_screen(object, (tile_layer)(layer % 3), false, list, column_offset, count, rows, columns);
		}
	}
	tile_offset = column_offset;
	set_low_word(tile_columns, columns);
	set_low_word(tile_rows, rows);
}

/* Draws the object's frame of tiles in the main layer if it is on screen (0x00561E; honda_stage_09 calls
   it). 'tiles' the frame's tile words (the original's A1). 'column_offset' the on-screen test's result, then the
   column's offset in the tile map (the original's D1). 'blit_count' the blit's rows left, in its low word (the
   original's D2). 'row_count' the rows a column, less one on return (the original's D4). */
void object_methods::tile_blit_test(uint32_t tiles, uint32_t &column_offset, uint32_t &blit_count, uint32_t &count_2, uint32_t &row_count)
{
	blit_frame_on_screen(object, TILE_LAYER_MAIN, false, tiles, column_offset, blit_count, row_count, count_2);
}

/* Draws the object's frame of tile pairs in layer A (0x0055F0; contact_effect_18 calls it). 'tiles' the frame's tile
   pairs (the original's A1). 'column_offset' the column's offset in the layer's tile map, in its low word (the
   original's D1). */
uint32_t object_methods::tile_blit_layer_a_pairs_address(uint32_t tiles, uint32_t &row_count, uint32_t &p_count, uint32_t &p_count_2)
{
	uint32_t column_offset = 0;
	column_offset = blit_frame(object, TILE_LAYER_A, true, tiles, row_count, p_count, p_count_2);
	return column_offset;
}

/* Draws a block of count_2 columns of D4 tile pairs from 'tiles' into the main layer's map at 'origin' (0x005656). 'origin' the
   address in the main layer's map to draw at (the original's A0). 'tiles' the tile pairs to draw (the original's
   A1). 'last_pair' set to 0 (the mirrored blit leaves its last tile pair there) (the original's D0). 'row_count' the
   block's rows of tile pairs (the original's D4). */
uint32_t tile_blit_pairs_counts(uint32_t origin, uint32_t tiles, uint32_t &p_count, uint32_t &p_count_2, uint32_t &row_count)
{
	uint32_t last_pair = 0;
	blit_pairs(origin, tiles, TILE_LAYER_MAIN, p_count, p_count_2, row_count);
	last_pair = 0u;
	return last_pair;
}

/* Draws the count-by-d4 block of 32-bit tile pairs at 'tiles' into a0, mirrored (each tile's 0x20 bit
   flipped) when 'mirrored' is set; 'mirrored' clear hands it to tile_blit_pairs_counts. 'mirrored' set to draw the block mirrored
   (the original's D1). 'origin' the tile map address to draw at (the original's A0). 'tiles' the tile pairs to draw
   (the original's A1). 'last_pair' the last tile pair written, 0 on return (the original's D0). 'blit_count' the
   blit's rows left, in its low word (the original's D2). 'tile_columns' the caller's columns word, left untouched
   (the original's D3). 'row_count' the rows a column, less one on return (the original's D4). */
void tile_blit_pairs_mirrored(uint16_t mirrored, uint32_t origin, uint32_t tiles, uint32_t &blit_count, uint32_t &row_count, uint32_t &p_count)
{
	uint32_t last_pair = 0;
	uint32_t blit_left = blit_count;
	uint32_t count = p_count;
	uint32_t rows = row_count;
	uint32_t written_pair = 0;

	cycles((uint16_t)mirrored == 0u ? 14 : 16);
	if ((uint16_t)mirrored == 0u)
		written_pair = tile_blit_pairs_counts(origin, tiles, blit_left, count, rows);
	else
	{
		uint16_t rows_left = 0, more_rows = 0, more_columns = 0;

		cycles(mulu_cycles((uint16_t)count));
		tiles += (int16_t)((rows * count) << 2);
		count = (uint16_t)(count - 1u);
		rows = (uint16_t)(rows - 1u);
		origin = origin + 4u + (int16_t)(rows << 2);
		cycles(98);
		do
		{
			uint32_t cell = origin;
			rows_left = (uint16_t)rows;
			cycles(8);
			do
			{
				tiles -= 4u;
				const uint32_t pair = mem_read32(tiles);
				written_pair = pair;
				cycles((int32_t)pair < 0 ? 24 : 22);
				if ((int32_t)pair < 0)
				{
					cell -= 4u;
					cycles(26);
				}
				else
				{
					written_pair = (written_pair + 0x20000000u) ^ 0x20u;
					cell -= 4u;
					io_write16(cell + 2u, written_pair);
					io_write16(cell, written_pair >> 16);
					cycles(36);
				}
				more_rows = rows_left - 1u;
				rows_left = more_rows;
				cycles((more_rows != 0xFFFFu) ? 10 : 14);
			} while (more_rows != 0xFFFFu);
			more_columns = count - 1u;
			count = more_columns;
			origin += 0x40u;
			cycles((more_columns != 0xFFFFu) ? 26 : 30);
		} while (more_columns != 0xFFFFu);
		written_pair = 0u;
		cycles(20);
	}
	last_pair = written_pair;
	set_low_word(blit_count, blit_left);
	set_low_word(p_count, count);
	set_low_word(row_count, rows);
}

/* Draws the count-by-'row_count' block of tile pairs at 'tiles' into 'origin' as words with 0x2000 added to each first word,
   mirrored when 'mirrored' is set. 'mirrored' set to draw the block mirrored (the original's D1). 'origin' the tile map
   address to draw at (the original's A0). 'tiles' the tile pairs to draw (the original's A1). 'last_pair' the last
   tile pair written, 0 on return (the original's D0). 'blit_count' the caller's count word, left untouched (the
   original's D2). 'tile_columns' the caller's columns word, left untouched (the original's D3). 'row_count' the rows
   a column, less one on return (the original's D4). */
void tile_blit_words_offset_mirrored(uint16_t mirrored, uint32_t origin, uint32_t tiles, uint32_t &row_count, uint32_t &p_count, uint32_t &p_count_2)
{
	uint32_t last_pair = 0;
	uint16_t count = (uint16_t)p_count;
	uint16_t count_2 = (uint16_t)p_count_2;
	uint16_t rows = (uint16_t)row_count;
	uint32_t written_pair = 0;
	uint16_t more = 0;

	cycles((mirrored == 0u) ? 14 : 16);
	if (mirrored == 0u)
	{
		count_2--;
		rows--;
		cycles(8);
		do
		{
			uint32_t cell = origin;
			count = rows;
			cycles(8);
			do
			{
				io_write16(cell, mem_read16(tiles) + 0x2000u);
				cell += 2u;
				tiles += 2u;
				io_write16(cell, mem_read16(tiles));
				cell += 2u;
				more = count - 1u;
				count = more;
				tiles += 2u;
				cycles((more != 0xFFFFu) ? 46 : 50);
			} while (more != 0xFFFFu);
			origin += 0x40u;
			more = count_2 - 1u;
			count_2 = more;
			cycles((more != 0xFFFFu) ? 18 : 22);
		} while (more != 0xFFFFu);
		written_pair = 0u;
		cycles(20);
	}
	else
	{
		uint16_t rows_left = 0;

		cycles(mulu_cycles((uint16_t)count_2));
		tiles += (int16_t)(((uint32_t)rows * count_2) << 2);
		count_2--;
		rows--;
		origin = origin + 4u + (int16_t)((uint32_t)rows << 2);
		cycles(98);
		do
		{
			uint32_t cell = origin;
			rows_left = rows;
			cycles(8);
			do
			{
				tiles -= 4u;
				written_pair = mem_read32(tiles) + 0x20000000u;
				written_pair = written_pair ^ 0x20u;
				cell -= 4u;
				io_write16(cell + 2u, written_pair);
				io_write16(cell, written_pair >> 16);
				more = rows_left - 1u;
				rows_left = more;
				cycles((more != 0xFFFFu) ? 60 : 64);
			} while (more != 0xFFFFu);
			more = count_2 - 1u;
			count_2 = more;
			origin += 0x40u;
			cycles((more != 0xFFFFu) ? 26 : 30);
		} while (more != 0xFFFFu);
		written_pair = 0u;
		cycles(20);
	}
	last_pair = written_pair;
	set_low_word(p_count, count);
	set_low_word(p_count_2, count_2);
	set_low_word(row_count, rows);
}
