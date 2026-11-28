/**
 *    Name:        select_colours.h
 *    Description: the character select screen's panel of a player's custom colour (palette_choice.h): for each side
 *                 choosing a character and holding Select, the colour chosen by name and the character standing in
 *                 it
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    Drawn over the game's picture ('place', where the frame is in the window), over the lower part of the side's
 *    large portrait: no ground of its own, the letters shadowed to be read over whatever is behind them.
 */
#ifndef SSF2T_SDL2_SELECT_COLOURS_H
#define SSF2T_SDL2_SELECT_COLOURS_H

#include <SDL.h>

void select_colours_draw(SDL_Rect place);

#endif
