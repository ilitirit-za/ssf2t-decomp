/**
 *    Name:        video.cpp
 *    Description: the game's video: the CPS-A/B's three tile layers and the CPS2's objects, drawn from the board
 *                 model's memories and registers into a frame of pixels
 *    Version:     0.1.0
 *    Created:     09-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    What the CPS2 draws, as MAME 0.289 draws it for the "cps2" configuration (src/mame/capcom/cps1_v.cpp and
 *    cps2.cpp, Paul Leaman and others, BSD-3-Clause), written out without MAME's tile map and drawing libraries:
 *
 *    - The graphics ROMs hold 4-bit pixels in planes a byte apart, a row's pixels in groups of 8 four bytes
 *      apart (gfx_cps1): the tiles of 8x8 (two of them in a 16x16's place, its left and its right half), 16x16
 *      and 32x32 pixels. A tile is unpacked into a byte a pixel the first time it is drawn.
 *    - The three tile layers (scroll 1-3) are maps of 64x64 tiles of 8, 16 and 32 pixels in the video RAM, a tile
 *      two words: its code and its attributes (5 bits of color, flips). Each layer scrolls; the second one may
 *      scroll each of its rows on its own (the CPS-A's row scroll table). Pen 15 is transparent.
 *    - The CPS-B orders the layers and the objects (its layer control); the CPS2's priorities (pri_ctrl) put the
 *      objects behind some layers: each layer drawn marks its pixels in a priority buffer (1, 2, 4), and an object
 *      is drawn only over the marks its priority's mask lets through (cps2_state::render_layers' primasks).
 *    - The objects come from the list the board latched at the VBLANK before, up to its end marker, the last
 *      first: once an object has drawn a pixel, none drawn after it covers it. An object may be a block of up
 *      to 16x16 tiles of 16x16 pixels.
 *    - A color is 4 bits of brightness over 4 each of red, green and blue (cps1_build_palette). What no layer
 *      or object covers is color 0xBFF.
 *
 *    The screen is never flipped (CPS-A's video control bit 15), which the game does not ask for.
 *
 *    Stage fixes (video_stage_fixes, off unless asked): Ryu's stage in this game has solid navy filler in the
 *    second layer at both corners, under the roofs' eaves, where the earlier games' dark roofs hid it. With the
 *    fixes, the left corner's navy pixels take the roof's underside's plain color (the floor's corner stays), and
 *    the right corner's take the roof ornament's lower part from the left roof's own (the right roof is its mirror).
 *    The frame's hash is of the pixels as the game draws them, so the fixes never tell two machines apart.
 */
#include "game/video.h"

#include "cps2/machine.h"
#include "game/data.h"
#include "game/usage.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

namespace
{

// the screen (cps1.h: CPS_HTOTAL, CPS_VTOTAL), and the visible area in it (CPS_HBEND, CPS_VBEND)
constexpr int kScreenWidth = 512;
constexpr int kScreenHeight = 262;
constexpr int kLeft = 64;
constexpr int kTop = CPS2_VBLANK_END;
constexpr int kRight = kLeft + VIDEO_WIDTH;     // (past the last column)
constexpr int kBottom = kTop + VIDEO_HEIGHT;    // (past the last line)

constexpr int kTransparent = 15;
constexpr uint16_t kBackground = 0xBFF;

// the CPS2 objects' offsets, in the board's output words (cps2_state: CPS2_OBJ_XOFFS, CPS2_OBJ_YOFFS)
constexpr int kObjXOffset = 0x08 / 2;
constexpr int kObjYOffset = 0x0A / 2;

// the "cps2" configuration's layer enable masks (CPS_B_21_DEF)
constexpr uint16_t kLayerEnable[3] = { 0x02, 0x04, 0x08 };

// A size of tile in the graphics ROMs (gfx_cps1's layouts): where pixel (x, y) of tile 'code' is, in bits
struct tile_set
{
	int size;
	uint32_t first_x;      // the bit of a row's first pixel (the right half of a 16x16's place: 32)
	uint32_t row;          // bits from a row to the next
	uint32_t increment;    // bits from a tile to the next
	uint32_t count;
	std::vector<std::unique_ptr<uint8_t[]>> tiles;    // unpacked, a byte a pixel, as they are first drawn

	tile_set(int size_, uint32_t first_x_)
		: size(size_), first_x(first_x_), row(size_ == 32 ? 4 * 32 : 4 * 16),
		  increment(size_ == 8 ? 64 * 8 : size_ == 16 ? 4 * 16 * 16 : 4 * 32 * 32),
		  count(uint32_t(uint64_t(GAME_GRAPHICS_SIZE) * 8 / increment)), tiles(count)
	{
	}

	// the tile's pixels (a code past the last tile wraps, as MAME's gfx_element takes it)
	const uint8_t *tile(uint32_t code)
	{
		code %= count;
		std::unique_ptr<uint8_t[]> &pixels = tiles[code];
		if (!pixels)
		{
			pixels = std::make_unique<uint8_t[]>(size_t(size) * size);
			for (int y = 0; y < size; y++)
				for (int x = 0; x < size; x++)
				{
					const uint64_t at = uint64_t(code) * increment + uint64_t(y) * row + first_x
						+ uint32_t(x / 8) * 32 + uint32_t(x % 8);
					uint8_t pixel = 0;
					// (the planes 24, 16, 8 and 0 bits on: the first the pixel's high bit)
					for (int plane = 0; plane < 4; plane++)
					{
						const uint64_t bit = at + uint32_t(24 - 8 * plane);
						game_usage_mark(game_usage_graphics, uint32_t(bit / 8));
						if (game_graphics[bit / 8] & (0x80 >> (bit % 8)))
							pixel |= uint8_t(8 >> plane);
					}
					pixels[size_t(y) * size + x] = pixel;
				}
		}
		return pixels.get();
	}
};

tile_set g_8x8(8, 0);
tile_set g_8x8_right(8, 32);
tile_set g_16x16(16, 0);
tile_set g_32x32(32, 0);

uint16_t g_bitmap[kScreenHeight][kScreenWidth];    // colors (palette entries)
uint8_t g_priority[kScreenHeight][kScreenWidth];   // the layers' marks (1, 2, 4), 31 where an object drew
uint32_t g_colors[CPS2_PALETTE_ENTRIES + VIDEO_OVERLAY_COLOURS];    // (the board's, then the overlay's own)
static_assert(VIDEO_OVERLAY_ENTRY == CPS2_PALETTE_ENTRIES, "the overlay's colours follow the board's");
int g_row_scroll[1024];                            // the second layer's rows' scroll, kept from frame to frame
std::vector<uint32_t> g_frame(VIDEO_WIDTH * VIDEO_HEIGHT);

// a word of the video RAM, by byte (0 past its end)
uint16_t video_word(uint32_t offset)
{
	offset &= 0x3FFFEu;
	return offset + 1 < CPS2_GFX_RAM_SIZE ? uint16_t(cps2_board.gfx_ram[offset] << 8 | cps2_board.gfx_ram[offset + 1]) : 0;
}

// a whole number from 0 up to 'size' (the scroll wraps around the layer)
int wrap(int value, int size)
{
	value %= size;
	return value < 0 ? value + size : value;
}

// cps1_build_palette's colors, from the palette the board copied: a brightness of 0 takes a color to a third
void build_colors()
{
	static uint16_t palette[CPS2_PALETTE_ENTRIES];
	const uint16_t *words = cps2_board.palette;

	if (video_colour_hook)
	{
		std::memcpy(palette, cps2_board.palette, sizeof(palette));
		video_colour_hook(palette);
		words = palette;
	}
	for (int entry = 0; entry < CPS2_PALETTE_ENTRIES + VIDEO_OVERLAY_COLOURS; entry++)
	{
		const uint16_t word = entry < CPS2_PALETTE_ENTRIES ? words[entry]
			: video_overlay_colours[entry - CPS2_PALETTE_ENTRIES];
		const int bright = 0x0F + ((word >> 12) << 1);
		const uint32_t r = uint32_t(((word >> 8) & 0x0F) * 0x11 * bright / 0x2D);
		const uint32_t g = uint32_t(((word >> 4) & 0x0F) * 0x11 * bright / 0x2D);
		const uint32_t b = uint32_t((word & 0x0F) * 0x11 * bright / 0x2D);
		g_colors[entry] = r << 16 | g << 8 | b;
	}
}

// A tile layer: its map's place in the video RAM, its scroll, and where its tiles are
struct layer
{
	int size;              // 8, 16 or 32 pixels
	uint32_t map;          // by byte
	int scroll_x, scroll_y;
	bool enabled;
	bool row_scroll;       // (the second layer's: each row by g_row_scroll)

	// the place of the tile at (column, row) in the map (tilemap0_scan, tilemap1_scan, tilemap2_scan)
	uint32_t index(uint32_t column, uint32_t row) const
	{
		switch (size)
		{
		case 8:
			return (row & 0x1F) + ((column & 0x3F) << 5) + ((row & 0x20) << 6);
		case 16:
			return (row & 0x0F) + ((column & 0x3F) << 4) + ((row & 0x30) << 6);
		default:
			return (row & 0x07) + ((column & 0x3F) << 3) + ((row & 0x38) << 6);
		}
	}
};

layer g_layers[3];

// get_tile0_info, get_tile1_info, get_tile2_info with gfxrom_bank_mapper (mapper_cps2: the layers' codes in the
// second bank of 128K units): the tile's pixels, its first color, its flips; no pixels for a code the bank
// does not have
struct tile_info
{
	const uint8_t *pixels;
	uint16_t color;
	bool flip_x, flip_y;
};

tile_info layer_tile(int number, uint32_t index)
{
	const layer &l = g_layers[number];
	int code = video_word(l.map + 4 * index);
	const uint16_t attributes = video_word(l.map + 4 * index + 2);
	const int shift = number == 0 ? 0 : number == 1 ? 1 : 3;
	if (number == 2)
		code &= 0x3FFF;
	code <<= shift;
	tile_info found{};
	found.color = uint16_t(((attributes & 0x1F) + 0x20 * (number + 1)) * 16);
	found.flip_x = attributes & 0x20;
	found.flip_y = attributes & 0x40;
	if (code < 0 || code > 0x1FFFF)
		return found;    // (no pixels: transparent)
	code = (0x20000 + (code & 0x1FFFF)) >> shift;
	tile_set &set = number == 0 ? (index & 0x20 ? g_8x8_right : g_8x8) : number == 1 ? g_16x16 : g_32x32;
	found.pixels = set.tile(uint32_t(code));
	return found;
}

uint32_t layer_index(int number, uint32_t column, uint32_t row)
{
	return g_layers[number].index(column, row);
}

// cps1_get_video_base: the layers' maps, scroll and enables
void read_layers()
{
	const uint16_t *a = cps2_board.cps_a;
	const uint16_t layer_control = cps2_board.cps_b[CPS_B_LAYER_CONTROL];
	const uint16_t video_control = a[CPS_A_VIDEOCONTROL];
	const int sizes[3] = { 8, 16, 32 };
	for (int number = 0; number < 3; number++)
	{
		layer &l = g_layers[number];
		l.size = sizes[number];
		l.map = cps2_gfx_base(CPS_A_SCROLL1_BASE + number, 0x4000);
		l.scroll_x = a[CPS_A_SCROLL1_X + 2 * number];
		l.scroll_y = a[CPS_A_SCROLL1_Y + 2 * number];
		l.enabled = layer_control & kLayerEnable[number];
		l.row_scroll = false;
	}
	g_layers[1].enabled = g_layers[1].enabled && (video_control & 0x04);
	g_layers[2].enabled = g_layers[2].enabled && (video_control & 0x08);
	if (video_control & 0x01)
	{
		// the second layer's row scroll: the table's entries from the CPS-A's offset on, for the 256 lines from
		// the layer's own scroll on
		const uint32_t table = cps2_gfx_base(CPS_A_OTHER_BASE, 0x0800);
		const int offset = a[CPS_A_ROWSCROLL_OFFS];
		layer &second = g_layers[1];
		second.row_scroll = true;
		for (int line = 0; line < 256; line++)
			g_row_scroll[(line + second.scroll_y) & 0x3FF] = second.scroll_x
				+ video_word(table + 2u * uint32_t((line + offset) & 0x3FF));
	}
}

// Ryu's stage's corner fixes (its second layer's map is the same wherever the camera is). They hold while the
// map has the stage's own tiles in the cells below and in the ones the right corner's pixels come from; a fixed
// cell's navy pixels (the first color's pen 13) are the only ones changed
bool g_stage_fixes = false;
constexpr uint16_t kNavy = 0x400 + 13;

struct map_cell
{
	uint8_t column, row;
	uint16_t code, attributes;
};

// the right roof is the left one mirrored: a right roof's pixel at x along the map is the left roof's at
// kMirror - x (the cells the same, flipped)
constexpr int kMirror = 1391;
constexpr int kRoofAbove = 48;    // (the lines from the corner's navy up to the left roof's ornament)

// the left corner's (the floor's first tiles' corner above its edge, and two filler tiles under the eave): each
// navy pixel the roof's underside, its plain color (the floor's corner and its edge stay as they are)
constexpr map_cell kLeftCells[] = {
	{ 17, 60, 0x2024, 0x00 }, { 18, 60, 0x2025, 0x00 }, { 19, 60, 0x2026, 0x00 }, { 20, 60, 0x2027, 0x00 },
	{ 21, 60, 0x2040, 0x00 }, { 22, 60, 0x2041, 0x00 }, { 20, 59, 0x2020, 0x00 }, { 21, 59, 0x2020, 0x00 },
};
// the right corner's (the floor's last tiles, the left's flipped): each navy pixel the roof ornament's lower part,
// from the left roof's (where the ornament would be if the roof's scroll went on down the floor's lines)
constexpr map_cell kRightCells[] = {
	{ 57, 60, 0x2041, 0x20 }, { 58, 60, 0x2040, 0x20 }, { 59, 60, 0x2027, 0x20 }, { 60, 60, 0x2026, 0x20 },
	{ 61, 60, 0x2025, 0x20 }, { 62, 60, 0x2024, 0x20 },
};
// the stage's own: the left roof's ornament the right corner's pixels come from, the eave beside the left filler
// and the underside under it (where the underside's color is taken from), the right roof's eave
constexpr map_cell kStageCells[] = {
	{ 27, 57, 0x20D2, 0x02 }, { 28, 57, 0x20D3, 0x02 }, { 29, 57, 0x20D4, 0x02 }, { 22, 59, 0x20F3, 0x02 },
	{ 23, 59, 0x20F4, 0x02 }, { 57, 59, 0x2132, 0x22 },
};
constexpr int kUndersideX = 369, kUndersideY = 954;    // (in the map: a pixel of the left roof's plain underside)

enum fix_kind
{
	FIX_NONE, FIX_UNDERSIDE, FIX_MIRROR
};

// the pixels the fixes changed this frame (by place in g_bitmap) and what the game drew there, for the hash
struct fixed_pixel
{
	uint32_t at;
	uint16_t drawn, game;
};
std::vector<fixed_pixel> g_fixed;

uint32_t layer_index(int number, uint32_t column, uint32_t row);
tile_info layer_tile(int number, uint32_t index);

bool cell_holds(const map_cell &cell)
{
	const uint32_t at = g_layers[1].map + 4 * layer_index(1, cell.column, cell.row);
	return video_word(at) == cell.code && video_word(at + 2) == cell.attributes;
}

// whether the second layer's map is Ryu's stage's now (and the fixes are on)
bool stage_fixes_hold()
{
	if (!g_stage_fixes)
		return false;
	for (const map_cell &cell : kStageCells)
		if (!cell_holds(cell))
			return false;
	return true;
}

// the fix for the second layer's cell
fix_kind stage_fix_at(uint32_t column, uint32_t row)
{
	for (const map_cell &cell : kLeftCells)
		if (cell.column == column && cell.row == row)
			return cell_holds(cell) ? FIX_UNDERSIDE : FIX_NONE;
	for (const map_cell &cell : kRightCells)
		if (cell.column == column && cell.row == row)
			return cell_holds(cell) ? FIX_MIRROR : FIX_NONE;
	return FIX_NONE;
}

// the second layer's color at (x, y) in its map as drawn (flips and all); false where transparent
bool map_pixel(int x, int y, uint16_t &color)
{
	x = wrap(x, 1024);
	y = wrap(y, 1024);
	const tile_info tile = layer_tile(1, layer_index(1, uint32_t(x / 16), uint32_t(y / 16)));
	if (!tile.pixels)
		return false;
	const int tile_x = x % 16, tile_y = y % 16;
	const uint8_t pixel = tile.pixels[(tile.flip_y ? 15 - tile_y : tile_y) * 16 + (tile.flip_x ? 15 - tile_x : tile_x)];
	color = uint16_t(tile.color + pixel);
	return pixel != kTransparent;
}

// what a fixed cell's navy pixel becomes, at map_y in the map, drawn at column x of the bitmap: false for
// transparent
bool fixed_pixel_color(fix_kind kind, int x, int map_y, uint16_t &color)
{
	if (kind == FIX_MIRROR)
	{
		const layer &l = g_layers[1];
		const int roof_y = map_y - kRoofAbove;
		const int roof_scroll = l.row_scroll ? g_row_scroll[wrap(roof_y, 1024)] : l.scroll_x;
		return map_pixel(kMirror - (x + roof_scroll), roof_y, color);
	}
	return map_pixel(kUndersideX, kUndersideY, color);
}

// a tile layer over the lines [first, after): its pixels that are not transparent, each marked 'mark' in the
// priority buffer
void draw_layer(int number, uint8_t mark, int first, int after)
{
	const layer &l = g_layers[number];
	if (!l.enabled)
		return;
	const int span = 64 * l.size;
	const bool fixes = number == 1 && stage_fixes_hold();
	for (int y = first; y < after; y++)
	{
		const int map_y = wrap(y + l.scroll_y, span);
		const int scroll_x = l.row_scroll ? g_row_scroll[map_y] : l.scroll_x;
		const uint32_t row = uint32_t(map_y / l.size);
		const int tile_y = map_y % l.size;
		uint32_t column = UINT32_MAX;
		tile_info tile{};
		fix_kind fix = FIX_NONE;
		for (int x = kLeft; x < kRight; x++)
		{
			const int map_x = wrap(x + scroll_x, span);
			if (uint32_t(map_x / l.size) != column)
			{
				column = uint32_t(map_x / l.size);
				tile = layer_tile(number, l.index(column, row));
				fix = fixes ? stage_fix_at(column, row) : FIX_NONE;
			}
			if (!tile.pixels)
				continue;
			const int tile_x = map_x % l.size;
			const int source_x = tile.flip_x ? l.size - 1 - tile_x : tile_x;
			const int source_y = tile.flip_y ? l.size - 1 - tile_y : tile_y;
			const uint8_t pixel = tile.pixels[source_y * l.size + source_x];
			if (pixel == kTransparent)
				continue;
			uint16_t color = uint16_t(tile.color + pixel);
			if (fix != FIX_NONE && color == kNavy)
			{
				const uint16_t game = color;
				const bool shows = fixed_pixel_color(fix, x, map_y, color);
				// (transparent: what the layers under it drew stays, as the game's pixel would have hidden it)
				g_fixed.push_back({ uint32_t(y * kScreenWidth + x), shows ? color : g_bitmap[y][x], game });
				if (!shows)
					continue;
			}
			g_bitmap[y][x] = color;
			g_priority[y][x] |= mark;
		}
	}
}

// an object's 16x16 tile at (left, top): drawn only where its priority mask lets it over the layers' marks and
// no object has drawn yet (prio_transpen, whose mask always has bit 31: an object's mark)
void draw_object_tile(uint32_t code, int color, bool flip_x, bool flip_y, int left, int top, uint32_t mask, int first,
	int after)
{
	const uint8_t *pixels = g_16x16.tile(code);
	mask |= 1u << 31;
	for (int y = 0; y < 16; y++)
	{
		const int screen_y = top + y;
		if (screen_y < first || screen_y >= after)
			continue;
		const uint8_t *source = pixels + (flip_y ? 15 - y : y) * 16;
		for (int x = 0; x < 16; x++)
		{
			const int screen_x = left + x;
			if (screen_x < kLeft || screen_x >= kRight)
				continue;
			const uint8_t pixel = source[flip_x ? 15 - x : x];
			if (pixel == kTransparent)
				continue;
			uint8_t &mark = g_priority[screen_y][screen_x];
			if (!((1u << (mark & 0x1F)) & mask))
				g_bitmap[screen_y][screen_x] = uint16_t(color * 16 + pixel);
			mark = 31;
		}
	}
}

// cps2_render_sprites over the lines [first, after), from the object list the board latched (find_last_sprite: up
// to the end marker)
void draw_objects(const uint32_t *masks, int first, int after)
{
	const uint8_t *bytes = cps2_board.obj_buffer;
	auto word = [bytes](int index) { return int(bytes[index * 2] << 8 | bytes[index * 2 + 1]); };
	const int words = CPS2_OBJ_RAM_SIZE / 2;
	int last = words - 4;
	for (int offset = 0; offset < words; offset += 4)
		if (word(offset + 1) >= 0x8000 || word(offset + 3) >= 0xFF00)
		{
			last = offset - 4;
			break;
		}

	const int offset_x = cps2_board.output[kObjXOffset];
	const int offset_y = cps2_board.output[kObjYOffset];
	const int shift_x = 64 - offset_x;
	const int shift_y = 16 - offset_y;
	for (int i = last; i >= 0; i -= 4)
	{
		int x = word(i);
		int y = word(i + 1);
		const int priority = (x >> 13) & 0x07;
		const int code = word(i + 2) + ((y & 0x6000) << 3);
		const int attributes = word(i + 3);
		const int color = attributes & 0x1F;
		const bool flip_x = attributes & 0x20;
		const bool flip_y = attributes & 0x40;
		const uint32_t mask = masks[priority];
		if (attributes & 0x80)
		{
			// (placed relative to the board's offsets)
			x += offset_x;
			y += offset_y;
		}
		if (!(attributes & 0xFF00))
		{
			draw_object_tile(uint32_t(code), color, flip_x, flip_y, (x + shift_x) & 0x3FF, (y + shift_y) & 0x3FF, mask,
				first, after);
			continue;
		}
		// a block of tiles: nx across, ny down, the codes 1 apart across and 16 apart down (flipped, the other
		// way round)
		const int nx = ((attributes & 0x0F00) >> 8) + 1;
		const int ny = ((attributes & 0xF000) >> 12) + 1;
		for (int row = 0; row < ny; row++)
		{
			const int top = (y + row * 16 + shift_y) & 0x3FF;
			const int code_y = 0x10 * (flip_y ? ny - 1 - row : row);
			for (int column = 0; column < nx; column++)
			{
				const int left = (x + column * 16 + shift_x) & 0x3FF;
				int tile;
				if (flip_x)
					tile = code + (nx - 1) - column + code_y;
				else if (flip_y)
					tile = code + column + code_y;
				else
					tile = (code & ~0xF) + ((code + column) & 0xF) + code_y;
				draw_object_tile(uint32_t(tile), color, flip_x, flip_y, left, top, mask, first, after);
			}
		}
	}
}

// screen_update_cps1 with cps2_state::render_layers, over the lines [first, after) with the registers as they are
// (the whole frame, or the part of it a raster interrupt ends: MAME's screen updates in part)
void draw_lines(int first, int after)
{
	read_layers();
	if (first == kTop)
		g_fixed.clear();
	for (int y = first; y < after; y++)
		for (int x = kLeft; x < kRight; x++)
		{
			g_bitmap[y][x] = kBackground;
			g_priority[y][x] = 0;
		}

	// the layers in the CPS-B's order (layer 0 there is the CPS1's objects: the CPS2 draws its own last), and
	// the objects' masks from the CPS2's priorities of the layers
	const uint16_t layer_control = cps2_board.cps_b[CPS_B_LAYER_CONTROL];
	int l0 = (layer_control >> 0x06) & 0x03;
	int l1 = (layer_control >> 0x08) & 0x03;
	int l2 = (layer_control >> 0x0A) & 0x03;
	int l3 = (layer_control >> 0x0C) & 0x03;
	const uint16_t pri_ctrl = cps2_board.pri_ctrl;
	int l0pri = (pri_ctrl >> 4 * l0) & 0x0F;
	int l1pri = (pri_ctrl >> 4 * l1) & 0x0F;
	int l2pri = (pri_ctrl >> 4 * l2) & 0x0F;
	const int l3pri = (pri_ctrl >> 4 * l3) & 0x0F;
	if (l0 == 0) { l0 = l1; l1 = 0; l0pri = l1pri; }
	if (l1 == 0) { l1 = l2; l2 = 0; l1pri = l2pri; }
	if (l2 == 0) { l2 = l3; l3 = 0; l2pri = l3pri; }

	uint32_t masks[8]{};
	uint32_t mask0 = 0xAA;
	uint32_t mask1 = 0xCC;
	if (l0pri > l1pri) mask0 &= ~0x88u;
	if (l0pri > l2pri) mask0 &= ~0xA0u;
	if (l1pri > l2pri) mask1 &= ~0xC0u;
	masks[0] = 0xFF;
	for (int i = 1; i < 8; i++)
	{
		if (i <= l0pri && i <= l1pri && i <= l2pri)
		{
			masks[i] = 0xFE;
			continue;
		}
		if (i <= l0pri) masks[i] |= mask0;
		if (i <= l1pri) masks[i] |= mask1;
		if (i <= l2pri) masks[i] |= 0xF0;
	}

	// (a test aid: SSF2T_DRAW_LAYERS, a mask of what is drawn - 1 the first tile layer, 2 the second, 4 the third,
	//  8 the objects - so that one layer can be looked at alone; everything unless told)
	static const int drawn = [] {
		const char *told = std::getenv("SSF2T_DRAW_LAYERS");
		return told ? int(std::strtol(told, nullptr, 0)) : 0xF;
	}();
	auto draw_ordered = [first, after](int which, uint8_t mark) {
		if (which >= 1 && which <= 3 && (drawn >> (which - 1) & 1))
			draw_layer(which - 1, mark, first, after);
	};
	draw_ordered(l0, 1);
	draw_ordered(l1, 2);
	draw_ordered(l2, 4);
	if (drawn & 8)
		draw_objects(masks, first, after);
}

int g_next_line = kTop;    // the frame's first line not drawn yet

// the frame's pixels from its palette entries
void compose()
{
	build_colors();
	for (int y = 0; y < VIDEO_HEIGHT; y++)
		for (int x = 0; x < VIDEO_WIDTH; x++)
			g_frame[size_t(y) * VIDEO_WIDTH + size_t(x)] = g_colors[g_bitmap[kTop + y][kLeft + x]];
}

// the frame's lines not drawn yet, a port's overlay, then its pixels in the board's colors (the palette as it is at
// VBLANK)
void draw()
{
	if (g_next_line < kBottom)
		draw_lines(g_next_line, kBottom);
	g_next_line = kTop;
	if (video_overlay_hook)
		video_overlay_hook();
	compose();
}

} // namespace

video_palette_filter video_colour_hook;
video_overlay_fn video_overlay_hook;
uint16_t video_overlay_colours[VIDEO_OVERLAY_COLOURS];

extern "C" void video_overlay_put(int x, int y, uint16_t entry)
{
	if (x < 0 || x >= VIDEO_WIDTH || y < 0 || y >= VIDEO_HEIGHT
		|| entry >= CPS2_PALETTE_ENTRIES + VIDEO_OVERLAY_COLOURS)
		return;
	if (g_priority[kTop + y][kLeft + x] == 31)
		return;    // (an object drew there: it stays over the overlay)
	g_bitmap[kTop + y][kLeft + x] = entry;
}

extern "C" uint16_t video_overlay_entry(int x, int y)
{
	if (x < 0 || x >= VIDEO_WIDTH || y < 0 || y >= VIDEO_HEIGHT)
		return 0;
	return g_bitmap[kTop + y][kLeft + x];
}

extern "C" const uint8_t *video_object_tile(uint32_t code)
{
	return g_16x16.tile(code);
}

extern "C" const uint8_t *video_layer2_tile(uint32_t map_code)
{
	// (as layer_tile reads the second layer's code: shifted into the bank's units, then back)
	const uint32_t code = (map_code & 0xFFFFu) << 1;
	if (code > 0x1FFFFu)
		return nullptr;
	return g_16x16.tile((0x20000u + code) >> 1);
}

extern "C" void video_recolour(void)
{
	compose();
}

extern "C" void video_tiles_flush(void)
{
	for (std::unique_ptr<uint8_t[]> &tile : g_8x8.tiles)
		tile.reset();
	for (std::unique_ptr<uint8_t[]> &tile : g_8x8_right.tiles)
		tile.reset();
	for (std::unique_ptr<uint8_t[]> &tile : g_16x16.tiles)
		tile.reset();
	for (std::unique_ptr<uint8_t[]> &tile : g_32x32.tiles)
		tile.reset();
}

extern "C" void video_attach(void)
{
	std::memset(g_row_scroll, 0, sizeof(g_row_scroll));
}

/* (game/state.h) what the drawing keeps from one frame's lines to the next: the line it goes on from, the row scroll */
extern "C" size_t video_state_save(void *into, size_t room)
{
	unsigned char *out = static_cast<unsigned char *>(into);
	const size_t size = sizeof(g_next_line) + sizeof(g_row_scroll);

	if (out && size <= room)
	{
		std::memcpy(out, &g_next_line, sizeof(g_next_line));
		std::memcpy(out + sizeof(g_next_line), g_row_scroll, sizeof(g_row_scroll));
	}
	return size;
}

extern "C" void video_state_load(const void *from)
{
	const unsigned char *in = static_cast<const unsigned char *>(from);

	std::memcpy(&g_next_line, in, sizeof(g_next_line));
	std::memcpy(g_row_scroll, in + sizeof(g_next_line), sizeof(g_row_scroll));
}

extern "C" void video_draw(void)
{
	draw();
}

extern "C" void video_draw_to_line(int line)
{
	// (down to and with the line; the lines of VBLANK, after the frame was drawn, are not the frame's)
	const int after = line + 1 < kBottom ? line + 1 : kBottom;
	if (line > CPS2_VBLANK_START || after <= g_next_line)
		return;
	draw_lines(g_next_line, after);
	g_next_line = after;
}

extern "C" const uint32_t *video_frame(void)
{
	return g_frame.data();
}

extern "C" uint64_t video_frame_hash(void)
{
	// (of the game's own pixels: where a stage fix drew and nothing has drawn over it since, what the game drew)
	uint64_t hash = 0xCBF29CE484222325ull;
	auto fixed = g_fixed.begin();
	for (int y = 0; y < VIDEO_HEIGHT; y++)
		for (int x = 0; x < VIDEO_WIDTH; x++)
		{
			uint32_t pixel = g_frame[size_t(y) * VIDEO_WIDTH + size_t(x)];
			const uint32_t at = uint32_t((kTop + y) * kScreenWidth + kLeft + x);
			while (fixed != g_fixed.end() && fixed->at < at)
				++fixed;
			if (fixed != g_fixed.end() && fixed->at == at && g_bitmap[kTop + y][kLeft + x] == fixed->drawn)
				pixel = g_colors[fixed->game];
			for (int shift = 16; shift >= 0; shift -= 8)
				hash = (hash ^ ((pixel >> shift) & 0xFF)) * 0x100000001B3ull;
		}
	return hash;
}

extern "C" void video_stage_fixes(int on)
{
	g_stage_fixes = on != 0;
}
