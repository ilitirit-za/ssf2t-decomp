/**
 *    Name:        colour_editor.h
 *    Description: the colour editor, from the title menu: a character and one of its colours (or a custom colour of
 *                 the player's own) chosen, its palettes' colours changed over the character drawn large in any frame
 *                 of its animations, and kept as its colour set (colours.h); custom colours made, named and removed
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    A screen of its own over the paused game. The character is drawn from the game's data (character_art.h), not
 *    from the game, so any character, colour and frame can be shown at once, in its own colours or in the game's.
 *    The mouse works all of it (a click on the character picks the colour under the pointer); so do the keyboard and
 *    the players' controls, with a frame round the part they work (Tab, or Heavy Punch and Heavy Kick, moves it).
 */
#ifndef SSF2T_SDL2_COLOUR_EDITOR_H
#define SSF2T_SDL2_COLOUR_EDITOR_H

/* The colour editor until the player leaves it (true) or quits (false) */
bool colour_editor_run(void);

#endif
