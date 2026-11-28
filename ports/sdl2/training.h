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

/* The panel's options, which the settings file keeps (settings.h's 'training'), so that a session starts where the
   last one left off. Not here, and the panel's own for a session: Recording (its slots hold nothing at a start)
   and the reversals (what they answer with is player 2's character's own move list) */
typedef struct
{
	int infinite_health, infinite_meter;
	int stage, music, cornered;
	int dummy_action;
	int guard_mode, guard_style;
	int show_damage, show_inputs, show_frames, show_boxes;
	int state_slot, state_shortcuts;
	int recording_slot;    /* which recording Record makes and Replay plays */
} training_options;

#define TRAINING_CAMMY_STAGE 0x0C    /* the stage a session has always started on (the panel's Stage, 0 the ladder's) */

/* The options a first start has (an inline: the port's own unit tests build the settings without the rest of
   Training Mode) */
static inline void training_options_default(training_options *into)
{
	into->infinite_health = 1;
	into->infinite_meter = 0;
	into->stage = TRAINING_CAMMY_STAGE + 1;
	into->music = 0;
	into->cornered = 0;
	into->dummy_action = 0;
	into->guard_mode = 0;
	into->guard_style = 0;
	into->show_damage = 0;
	into->show_inputs = 0;
	into->show_frames = 0;
	into->show_boxes = 0;
	into->state_slot = 0;
	into->state_shortcuts = 1;
	into->recording_slot = 0;
}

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
