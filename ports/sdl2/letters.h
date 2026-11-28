/**
 *    Name:        letters.h
 *    Description: the options screen's letters: Kenney Mini (Kenney Fonts, CC0), drawn with SDL
 *    Version:     0.1.0
 *    Created:     04-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    font.bmp (font/, with its license): a 16 x 16 cell a character from 20h, each as wide as its lit columns.
 *    With letters_draw_at, text drawn from a left edge.
 */
#ifndef SSF2T_SDL2_LETTERS_H
#define SSF2T_SDL2_LETTERS_H

#include <SDL.h>

#include "display.h"

#define LETTERS_CELL 16

typedef struct letters
{
	display_image *sheet;
	int cell;                        /* a glyph's cell in the sheet, its pixels (16 rows of 16 a row from 20h) */
	int magnify;                     /* the sheet's pixels drawn this many times larger */
	int top;                         /* the sheet's rows the letters are drawn lower (the game's, to sit as font.bmp's) */
	int spacing;                     /* the sheet's pixels between two characters, past the lit columns */
	int left[0x7E - 0x20 + 1];       /* each character's first lit column in its cell */
	int widths[0x7E - 0x20 + 1];     /* and its lit columns' width (a space's: the gap a space leaves) */
} letters;

/* font.bmp from the folder 'base' (with its separator): 0 when it is not there */
int letters_load(const char *base, letters *font);

/* The game's own letters from its graphics (game/data.h's regions, which the window loads first): the 8x8 font of its
   text layer (tile 0x20000 + the character), or with 'large' the name entry's 16x16 (object tile 0x8080 + the
   character); their shading as a ramp of brightness the colour tints, a character as wide as its lit columns */
int letters_load_game(letters *font, int large);

void letters_free(letters *font);

/* How wide a line of text is, its pixels at 'scale' (16 pixels tall at 1, whatever the font) */
int letters_width(const letters *font, const char *text, int scale);

/* A line of text, its pixels at 'scale', centred across 'width' pixels with its top at y */
void letters_draw(const letters *font, const char *text, int y, int scale, SDL_Color colour, int width);

/* A line of text, its pixels at 'scale', its top left at (x, y) */
void letters_draw_at(const letters *font, const char *text, int x, int y, int scale, SDL_Color colour);

#endif
