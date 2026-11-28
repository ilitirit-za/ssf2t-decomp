/**
 *    Name:        letters.c
 *    Description: the menus' letters: Kenney Mini (font.bmp), or the game's own (its 8x8 text font and the name
 *                 entry's 16x16), drawn on the display (display.h)
 *    Version:     0.1.0
 *    Created:     04-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    Text drawn centred, or from a left edge (letters_draw_at). Kenney Mini at 16
 *    pixels, white on black, 16 characters a row from 20h; a character is as wide as its last lit column, and
 *    black is see-through. As SegaSonic's and OutRunners' letters.c. The game's are read from its graphics (the tiles
 *    its own text is): pens 7 (dark, at the bottom) to 14 (light, at the top) its shading, 15 see-through.
 */
#include "letters.h"

#include "game/data.h"

#include <stdio.h>
#include <stdlib.h>

#define FONT_FILE     "font.bmp"
#define FONT_FIRST    0x20
#define FONT_LAST     0x7E
#define FONT_ROW      16
#define FONT_SPACING  2        /* pixels between two characters, past the lit columns */
#define SPACE_WIDTH   4

int letters_load(const char *base, letters *font)
{
	char path[1024];
	SDL_Surface *loaded, *sheet;

	snprintf(path, sizeof(path), "%s" FONT_FILE, base ? base : "");
	if (!(loaded = SDL_LoadBMP(path)))
		return 0;
	sheet = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_ARGB8888, 0);
	SDL_FreeSurface(loaded);
	if (!sheet)
		return 0;
	font->cell = LETTERS_CELL;
	font->magnify = 1;
	font->top = 0;
	font->spacing = FONT_SPACING;
	for (int index = 0; index <= FONT_LAST - FONT_FIRST; index++)
	{
		const int left = (index % FONT_ROW) * LETTERS_CELL, top = (index / FONT_ROW) * LETTERS_CELL;

		font->left[index] = 0;
		font->widths[index] = 0;
		for (int y = top; y < top + LETTERS_CELL && y < sheet->h; y++)
			for (int x = left; x < left + LETTERS_CELL && x < sheet->w; x++)
				if (((const Uint32 *)((const Uint8 *)sheet->pixels + y * sheet->pitch))[x] & 0x00FFFFFFu)
					if (x - left + 1 > font->widths[index])
						font->widths[index] = x - left + 1;
	}
	font->widths[0] = SPACE_WIDTH;
	SDL_SetColorKey(sheet, SDL_TRUE, SDL_MapRGB(sheet->format, 0, 0, 0));
	font->sheet = display_image_create(sheet);
	SDL_FreeSurface(sheet);
	return font->sheet != NULL;
}

/* The game's pen at (x, y) of a tile: an 8x8 of the text layer's (tile_set 8, its left half) or a 16x16 object's
   (runtime/src/video.cpp's tile_set, the planes 24, 16, 8 and 0 bits on) */
static int game_pen(uint32_t tile, int size, int x, int y)
{
	const uint64_t at = (uint64_t)tile * (size == 8 ? 512u : 1024u) + (uint64_t)y * 64u + (uint32_t)(x / 8) * 32u
		+ (uint32_t)(x % 8);
	int pen = 0;

	for (int plane = 0; plane < 4; plane++)
	{
		const uint64_t bit = at + (uint32_t)(24 - 8 * plane);
		if (game_graphics[bit / 8] & (0x80 >> (bit % 8)))
			pen |= 8 >> plane;
	}
	return pen;
}

int letters_load_game(letters *font, int large)
{
	const int size = large ? 16 : 8;
	SDL_Surface *sheet = SDL_CreateRGBSurfaceWithFormat(0, FONT_ROW * size, 6 * size, 32, SDL_PIXELFORMAT_ARGB8888);

	if (!sheet)
		return 0;
	font->cell = size;
	/* (at font.bmp's size: its capitals are 10 rows from its cell's third, the 8x8's 7 from its first, the 16x16's 13) */
	font->magnify = 1;
	font->top = large ? 2 : 4;
	font->spacing = 1;
	for (int index = 0; index <= FONT_LAST - FONT_FIRST; index++)
	{
		const uint32_t tile = large ? 0x8080u + (uint32_t)(FONT_FIRST + index) : 0x20000u + (uint32_t)(FONT_FIRST + index);
		const int column = (index % FONT_ROW) * size, row = (index / FONT_ROW) * size;
		int first = size, last = -1;

		for (int y = 0; y < size; y++)
		{
			Uint32 *out = (Uint32 *)((Uint8 *)sheet->pixels + (row + y) * sheet->pitch) + column;
			for (int x = 0; x < size; x++)
			{
				const int pen = game_pen(tile, size, x, y);
				Uint32 pixel = 0;

				if (pen != 15 && pen >= 7)
				{
					/* (the shading: pen 14, the light top, full; pen 7, the dark bottom, half) */
					const int level = 128 + (pen - 7) * 127 / 7;
					pixel = 0xFF000000u | (Uint32)level << 16 | (Uint32)level << 8 | (Uint32)level;
					first = x < first ? x : first;
					last = x > last ? x : last;
				}
				out[x] = pixel;
			}
		}
		font->left[index] = last >= 0 ? first : 0;
		font->widths[index] = last >= 0 ? last - first + 1 : 0;
	}
	font->widths[0] = large ? 6 : 4;    /* (a space) */
	font->sheet = display_image_create(sheet);
	SDL_FreeSurface(sheet);
	return font->sheet != NULL;
}

void letters_free(letters *font)
{
	if (font->sheet)
		display_image_destroy(font->sheet);
	font->sheet = NULL;
}

int letters_width(const letters *font, const char *text, int scale)
{
	int width = 0;

	const int unit = font->magnify * scale;

	for (; *text; text++)
		if (*text >= FONT_FIRST && *text <= FONT_LAST)
			width += (font->widths[*text - FONT_FIRST] + font->spacing) * unit;
	return width > 0 ? width - font->spacing * unit : 0;
}

void letters_draw(const letters *font, const char *text, int y, int scale, SDL_Color colour, int width)
{
	letters_draw_at(font, text, (width - letters_width(font, text, scale)) / 2, y, scale, colour);
}

void letters_draw_at(const letters *font, const char *text, int x, int y, int scale, SDL_Color colour)
{
	const int unit = font->magnify * scale;

	for (; *text; text++)
	{
		SDL_Rect from, to;
		int index;

		if (*text < FONT_FIRST || *text > FONT_LAST)
			continue;
		index = *text - FONT_FIRST;
		from.x = (index % FONT_ROW) * font->cell + font->left[index];
		from.y = (index / FONT_ROW) * font->cell;
		from.w = font->widths[index] > 0 ? font->widths[index] : 1;
		from.h = font->cell;
		to.x = x;
		to.y = y + font->top * unit;
		to.w = from.w * unit;
		to.h = font->cell * unit;
		if (*text != ' ')
			display_image_draw(font->sheet, from, to, colour);
		x += (font->widths[index] + font->spacing) * unit;
	}
}
