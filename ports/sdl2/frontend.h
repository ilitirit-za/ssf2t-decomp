/**
 *    Name:        frontend.h
 *    Description: what the window (main.c) shares with the options screen (options.c)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef SSF2T_SDL2_FRONTEND_H
#define SSF2T_SDL2_FRONTEND_H

#include "letters.h"

#include <SDL.h>

#include <stdbool.h>

extern SDL_Window *frontend_window;
extern letters frontend_font;          /* (no sheet when no letters can be had: the options screen cannot be shown) */
extern letters frontend_title_font;    /* (the pages' titles: the game's name entry font, with the game's letters) */
/* The menus' letters as the settings have them (Game: the arcade's own; Modern: font.bmp) */
void frontend_load_fonts(void);

/* A paused menu's picture to the screen: it counts as a frame for the test aids (--key, --screenshot) */
void frontend_present_menu(void);

/* The last frame into the window as the settings show it, not yet presented */
void frontend_draw_game(void);

/* The window as the settings' graphics options have it: its mode, its size or the full screen's */
void frontend_apply_display(void);

/* The full screen (the borderless one) or the window, F11 or Alt+Enter */
void frontend_toggle_full_screen(void);

/* The settings into settings.ini */
void frontend_save_settings(void);

#endif
