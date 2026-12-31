/**
 *    Name:        training_aids.h
 *    Description: Training Mode's aids in a match: the dummy (player 2 standing, crouching, jumping, walking towards
 *                 player 1 or away, guarding, recording and replaying, answering with a move or a recording), the
 *                 damage readout, the input display, the frame data and the game's own boxes over the picture
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Training Mode's aids in the window: they read the players' records between frames and write nothing the game reads but player 2's
 *    controls, which the dummy works. What is drawn is drawn over the picture, after the game's frame.
 */
#ifndef SSF2T_SDL2_TRAINING_AIDS_H
#define SSF2T_SDL2_TRAINING_AIDS_H
#include <SDL.h>

#include "moves.h"

#include <stdbool.h>
#include <stdint.h>

/* What player 2 does */
enum
{
	DUMMY_OFF,           /* player 2's own controls */
	DUMMY_STAND, DUMMY_CROUCH, DUMMY_JUMP,
	DUMMY_RECORD,        /* player 1's controls work player 2, and what they do goes into the slot */
	DUMMY_REPLAY,        /* the slot's recording over and over */
	DUMMY_REPLAY_ANY,    /* a filled slot's at random, each time */
	DUMMY_WALK_FORWARD, DUMMY_WALK_BACK,    /* towards player 1, away from it */
	DUMMIES
};

/* When player 2 answers, as soon as it can act again: after a hit, a guarded hit, or a knockdown or a throw */
enum
{
	REVERSAL_ON_HIT, REVERSAL_ON_GUARD, REVERSAL_ON_WAKE, REVERSAL_TRIGGERS
};
enum
{
	REVERSAL_OFF, REVERSAL_ON, REVERSAL_RANDOM, REVERSAL_MODES    /* (Random: one time in two) */
};

/* When player 2 guards, while player 1 attacks: never, always, from the first hit it takes until it is let alone,
   or each attack at random */
enum
{
	GUARD_OFF, GUARD_ALWAYS, GUARD_AFTER_FIRST_HIT, GUARD_RANDOM, GUARDS
};

/* How player 2 guards: crouching but standing against a jump-in, always standing (a low attack hits), always
   crouching (a jump-in hits), or standing or crouching at random for each attack */
enum
{
	GUARD_STYLE_AUTO, GUARD_STYLE_STANDING, GUARD_STYLE_CROUCHING, GUARD_STYLE_RANDOM, GUARD_STYLES
};

#define AIDS_SLOTS 8

/* What a trigger answers with: one of the chosen moves (moves.h, player 2's character's list, a bit each) and
   filled recordings, at random when there are several */
typedef struct
{
	int mode;               /* REVERSAL_* */
	uint64_t moves;
	uint8_t recordings;
} reversal_choice;

/* The panel's choices the aids work by */
typedef struct
{
	int dummy;           /* DUMMY_* */
	int slot;            /* the recording Record makes and Replay plays, 0 to AIDS_SLOTS-1 */
	reversal_choice reversals[REVERSAL_TRIGGERS];
	int guard;           /* GUARD_* */
	int guard_style;     /* GUARD_STYLE_* */
	bool damage, inputs, frames, boxes;    /* the readouts shown */
} aids_choices;

/* A session begins: everything counted cleared (the recordings are kept: they are what a session is for) */
void aids_reset(void);
/* The session is over: the game's reversal left to the game */
void aids_stop(void);
/* A round begins: a recording being answered or replayed starts again from its beginning */
void aids_round(void);
/* The session wrote this player's life itself (the health option): not a hit */
void aids_life_set(int player);
/* In a match, before each frame, with player 1's Start already taken off its controls: the records read, the
   dummy's controls into player 2's, and what both are given into the input display */
void aids_before_frame(const aids_choices *choices);
/* Player 2's character's moves (moves.h), and what tells them apart from another character's (its id, old,
   Akuma), -1 out of a match */
int aids_moves(move *out, int most, int *character);
/* Whether the recording slot has anything in it */
bool aids_recorded(int slot);
/* Over the picture (its place in the window), after the game's frame */
void aids_draw(const aids_choices *choices, SDL_Rect place);
/* The player's attack box as the frame shown has it, its bottom and top as heights over the floor (the Shadow's view
   of an attack): false when the frame has none */
bool aids_attack_box(int player, int *bottom, int *top);
#endif
