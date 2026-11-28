/**
 *    Name:        match_rules.h
 *    Description: an online match's own rules, beside the game's: after a match, a new one at once with the same
 *                 characters on a random stage (none of the last three), and a player's way back to the character
 *                 choice (Start held a second asks for it, Select takes it back)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    The rules run at each frame's start on the game's state and the frame's inputs alone, and keep their own state
 *    in match_rules_state, which the netplay game saves and loads with the game's (a rollback runs them again): so
 *    they come out the same on both sides. Nothing here uses SDL.
 */
#ifndef SSF2T_SDL2_MATCH_RULES_H
#define SSF2T_SDL2_MATCH_RULES_H

#include "game/runner.h"

#include <stdint.h>

#define MATCH_RULES_FIELDS 6    /* what a player's choice is: the character, its colours, old or new, Akuma, human */

typedef struct match_rules_state
{
	uint8_t phase;                    /* MATCH_RULES_FIGHTING, _REMATCH or _SELECT */
	uint8_t choice[2][MATCH_RULES_FIELDS];
	uint8_t sides;                    /* player_sides, as the fight had it */
	int8_t stage;                     /* the next match's, -1 while none is chosen */
	int8_t recent[3];                 /* the last three stages played, the latest first (-1 none) */
	uint8_t wants_select[2];          /* the player asked to go back to the character choice */
	uint8_t start_held[2];            /* frames Start has been held (to 60) */
	uint8_t chosen;                   /* a choice was seen in a fight (choice[] holds it) */
} match_rules_state;

enum
{
	MATCH_RULES_FIGHTING,    /* nothing of the rules' own running */
	MATCH_RULES_REMATCH,     /* the match scene from its start, the same characters, the stage chosen */
	MATCH_RULES_SELECT       /* the play scene entered again for both players to choose */
};

#define MATCH_RULES_HOLD_FRAMES 60    /* Start held this long asks for the character choice */

/* The rules' state as a session starts */
void match_rules_start(match_rules_state *state);

/* The rules at a frame's start: on the work RAM as the last frame left it and this frame's inputs (which they may
   change: the Select button is theirs, the players' controls are left out while a rematch sets itself up) */
void match_rules_frame(match_rules_state *state, game_inputs *inputs);

#endif
