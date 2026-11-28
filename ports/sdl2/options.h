/**
 *    Name:        options.h
 *    Description: the options screen: the graphics options, and each player's controls, over the paused game
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef SSF2T_SDL2_OPTIONS_H
#define SSF2T_SDL2_OPTIONS_H

#include <stdbool.h>

/* The options screen until the player goes back to the game (true) or quits (false) */
bool options_run(void);

#endif
