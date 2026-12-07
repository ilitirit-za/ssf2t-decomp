/**
 *    Name:        select_colours.cpp
 *    Description: the character select screen's panel of a player's custom colour (select_colours.h)
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    30-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "select_colours.h"

#include "board_io.h"
#include "character_art.h"
#include "colours.h"
#include "display.h"
#include "frontend.h"
#include "letters.h"
#include "palette_choice.h"
#include "akuma_choice.h"

#include <algorithm>
#include <vector>

#include <stdio.h>

namespace
{

#define PLAYER_CHARACTER  0x391u
#define PLAYER_AKUMA      0x3BDu
#define SPRITE_BOX        112      /* the character's square, in the game's pixels */

const SDL_Color white = { 255, 255, 255, 255 }, chosen = { 255, 210, 40, 255 }, dim = { 170, 170, 180, 255 };

/* With no ground behind them, the letters have a shadow to be read over the game's picture */
void text(const char *line, int x, int y, int scale, SDL_Color colour)
{
	static const SDL_Color shadow = { 0, 0, 0, 255 };

	letters_draw_at(&frontend_font, line, x + scale, y + scale, scale, shadow);
	letters_draw_at(&frontend_font, line, x, y, scale, colour);
}

/* The character standing (its first animation's first frame) in the colours, into 'box' */
void draw_standing(int character, const uint16_t rgb[COLOURS_PALETTES * COLOURS_ENTRIES], SDL_Rect box)
{
	static std::vector<art_tile> tiles;
	static uint16_t canvas[SPRITE_BOX][SPRITE_BOX];
	const auto &animations = art_animations(character, false);

	if (animations.empty() || !art_frame_tiles(animations[0][0].record, character, tiles))
		return;
	int left = 0, right = 0, top = 0, bottom = 0;
	for (const art_tile &tile : tiles)
	{
		left = std::min(left, tile.x);
		right = std::max(right, tile.x + 16);
		top = std::min(top, tile.y);
		bottom = std::max(bottom, tile.y + 16);
	}
	const int shift_x = SPRITE_BOX / 2 - (left + right) / 2, shift_y = SPRITE_BOX - 2 - bottom;
	for (auto &row : canvas)
		for (uint16_t &pixel : row)
			pixel = 0xFFFF;
	for (size_t index = tiles.size(); index-- > 0;)
	{
		const art_tile &tile = tiles[index];
		const uint8_t *pixels = art_tile_pixels(tile.code);
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 16; x++)
			{
				const int at_x = shift_x + tile.x + x, at_y = shift_y + tile.y + y;
				const uint8_t pixel = pixels[(tile.flip_y ? 15 - y : y) * 16 + (tile.flip_x ? 15 - x : x)];
				if (pixel != 15 && at_x >= 0 && at_y >= 0 && at_x < SPRITE_BOX && at_y < SPRITE_BOX)
					canvas[at_y][at_x] = uint16_t(tile.palette << 4 | pixel);
			}
	}
	/* (a run a row of one colour) */
	auto colour_of = [&](uint16_t pixel) {
		const int board = pixel >> 4, index = pixel & 15;
		const uint16_t word = board >= 1 && board <= COLOURS_PALETTES ? rgb[(board - 1) * COLOURS_ENTRIES + index]
			: uint16_t(0);
		return SDL_Color{ Uint8(((word >> 8) & 15) * 0x11), Uint8(((word >> 4) & 15) * 0x11), Uint8((word & 15) * 0x11),
			255 };
	};
	for (int y = 0; y < SPRITE_BOX; y++)
	{
		const int y0 = box.y + y * box.h / SPRITE_BOX, y1 = box.y + (y + 1) * box.h / SPRITE_BOX;
		for (int x = 0; x < SPRITE_BOX;)
		{
			if (canvas[y][x] == 0xFFFF)
			{
				x++;
				continue;
			}
			const SDL_Color colour = colour_of(canvas[y][x]);
			int end = x + 1;
			while (end < SPRITE_BOX && canvas[y][end] != 0xFFFF)
			{
				const SDL_Color next = colour_of(canvas[y][end]);
				if (next.r != colour.r || next.g != colour.g || next.b != colour.b)
					break;
				end++;
			}
			const int x0 = box.x + x * box.w / SPRITE_BOX, x1 = box.x + end * box.w / SPRITE_BOX;
			display_fill(SDL_Rect{ x0, y0, x1 - x0, y1 - y0 }, colour);
			x = end;
		}
	}
}

} // namespace

void select_colours_draw(SDL_Rect place)
{
	const palette_choice_state *state = colours_choice_current();

	if (!frontend_font.sheet || !state)
		return;
	for (int side = 0; side < 2; side++)
	{
		if (!palette_choice_choosing(side))
			continue;
		const int character = ram8(RAM_PLAYER(side) + PLAYER_AKUMA) || akuma_choice_armed(side) ? 16
			: ram8(RAM_PLAYER(side) + PLAYER_CHARACTER);
		/* (only while the side holds Select: the screen is the game's own until it is asked for) */
		if (!state->holding[side] || character >= COLOURS_CHARACTERS)
			continue;
		const int count = colours_side_custom_count(side, character);

		/* where it goes: the lower part of the side's portrait (the game's 384 x 224, scaled), the picture itself
		   left as it is */
		const int scale = std::max(1, place.h / 448);
		const int width = place.w * 30 / 100, height = place.h * 26 / 100;
		const SDL_Rect box = { side ? place.x + place.w - width - place.w / 100 : place.x + place.w / 100,
			place.y + place.h * 31 / 100, width, height };
		uint16_t rgb[COLOURS_PALETTES * COLOURS_ENTRIES];
		const char *name = colours_side_custom(side);
		const SDL_Rect sprite = { box.x + box.w * 2 / 100, box.y + box.h * 4 / 100, box.h * 92 / 100,
			box.h * 92 / 100 };
		if (name && colours_side_custom_rgb(side, rgb))
			draw_standing(character, rgb, sprite);
		const int text_x = sprite.x + sprite.w + box.w * 3 / 100, line = 18 * scale;
		char shown[64];
		text("Colour", text_x, box.y + box.h / 2 - 2 * line + line / 2, scale, dim);
		snprintf(shown, sizeof(shown), "%s", name ? name : count ? "None" : "None saved");
		text(shown, text_x, box.y + box.h / 2 - line / 2, scale, name ? chosen : white);
		text("Select + < >", text_x, box.y + box.h / 2 + line, scale, dim);
	}
}
