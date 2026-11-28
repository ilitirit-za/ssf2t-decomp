/**
 *    Name:        training.h
 *    Description: Training Mode in the window: straight to the
 *                 character choice, player 1 choosing both characters, the match on Cammy's stage with the clock
 *                 held, and a pause panel for the options
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef SSF2T_SDL2_TRAINING_H
#define SSF2T_SDL2_TRAINING_H
#include <SDL.h>

#include <stdbool.h>

/* A session begins (the menu's Training Mode) and ends (nobody in play, or the board started again) */
void training_start(void);
void training_stop(void);
/* The session's part of the frame just done: its inputs for the next one, and the match's aids */
void training_frame(void);
/* The match's readouts and boxes over the picture (its place in the window) */
void training_draw(SDL_Rect place);
/* The session's start is being worked unseen */
bool training_fast(void);
/* Player 1's Start in a match asked for the panel: the window runs it once (and clears it) */
bool training_take_panel(void);
/* The panel over the paused game, until the player goes back to it: false if the window is to close */
bool training_panel_run(void);
/* The panel's Save state or Load state, asked for: whether one is (save: true to save), and its slot (0-2, or 3 the
   session's own state of a match's first round); the window does it between frames, once (and clears it) */
bool training_take_state_request(int *save, int *slot);
/* The panel's Exit to title: the window starts the board again once (and clears it) */
bool training_take_restart(void);
#endif
