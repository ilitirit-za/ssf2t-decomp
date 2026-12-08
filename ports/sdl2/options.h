/**
 *    Name:        options.h
 *    Description: the options screen: the graphics options, and each player's controls, over the paused game
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef SSF2T_SDL2_OPTIONS_H
#define SSF2T_SDL2_OPTIONS_H

#include <stdbool.h>

typedef enum
{
	OPTIONS_RESUME,     /* back to the game */
	OPTIONS_RESTART,    /* Restart: Arcade Mode started again */
	OPTIONS_TITLE,      /* Exit to main menu: the board started again, the title menu up */
	OPTIONS_QUIT
} options_result;

/* The options screen until the player leaves it; 'restart' offers Restart (Arcade Mode's), 'title' Exit to main
   menu (a mode is on) */
options_result options_run(bool restart, bool title);

#endif
