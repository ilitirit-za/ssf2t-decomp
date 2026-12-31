/**
 *    Name:        match_rules.h
 *    Description: an online match's own rules, beside the game's: after a match, a new one at once with the same
 *                 characters on a random stage (none of the last three), and a player's way back to the character
 *                 choice (Start held a second asks for it, Select takes it back)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    08-12-2026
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
	uint8_t revision;                 /* the rules' revision played by (MATCH_RULES_REVISION; 0 the first's) */
	int8_t fixed_stage;               /* every match's stage when not -1 (match_rules_fix_stage) */
} match_rules_state;

/* The rules' revision: 0 the first, checked between frames (a match decided in a step that falls between two missed:
   the loser to its continue), a drawn game the game's end; 1 checked at every step (match_rules_hook), and a drawn
   game rematched too; 2 the screen faded out before the character choice is entered again (board_io.h's
   screen_faded_out: without it the choice fades in from the result's bright palette and stays dim). Online it is
   part of the game's id, so that builds playing by other rules do not meet; a replay plays by its own (replay.h's
   version) */
#define MATCH_RULES_REVISION 2
/* The online game's id with a rules' revision in it, and with this build's */
#define MATCH_RULES_GAME_ID_OF(base, revision) ((uint32_t)(base) ^ ((uint32_t)(revision) << 24))
#define MATCH_RULES_GAME_ID(base) MATCH_RULES_GAME_ID_OF(base, MATCH_RULES_REVISION)

enum
{
	MATCH_RULES_FIGHTING,    /* nothing of the rules' own running */
	MATCH_RULES_REMATCH,     /* the match scene from its start, the same characters, the stage chosen */
	MATCH_RULES_SELECT       /* the play scene entered again for both players to choose */
};

#define MATCH_RULES_HOLD_FRAMES 60    /* Start held this long asks for the character choice */

/* A match just decided (the side that won it, or -1 for a drawn match), before the next match is set up.
   The online match's own rules do not need it; a mode built on them (the browser's first-to-five or first-to-ten series) can count
   the matches without looking between frames, where revision 1's step-level check may already have started the next
   one. Not part of match_rules_state and not saved with it: it observes the game, it does not change it. */
typedef void (*match_rules_match_decided_fn)(int winner);
extern match_rules_match_decided_fn match_rules_match_decided;

/* The rules' state as a session starts, played by the revision given */
void match_rules_start(match_rules_state *state, int revision);

/* Every match on 'stage' from now on (the first match's select included), not a random one; the stage pack's
   (GAME_STAGE_PACK_ID) is walked to in the select as its reference stage, as Training Mode does. -1 puts the random
   stages back */
void match_rules_fix_stage(match_rules_state *state, int stage);

/* The rules at a frame's start: on the work RAM as the last frame left it and this frame's inputs (which they may
   change: the Select button is theirs, the players' controls are left out while a rematch sets itself up) */
void match_rules_frame(match_rules_state *state, game_inputs *inputs);
/* How dark the picture is to be shown (0-255) while a rematch sets itself up, the frames counted by the caller in
   'frames' (the display's alone: nothing of the game's). The stage's load (gamestate 4) clears the old stage's layers
   some frames before its fade is done, the players and the stage's objects still drawn on black: so the picture is
   taken to black a little sooner, over its first MATCH_RULES_COVER_FRAMES, and held there until the new stage's start */
#define MATCH_RULES_COVER_FRAMES 20
int match_rules_cover(const match_rules_state *state, int *frames);

/* From revision 1, the rules' own steps are taken at the start of each of the game's steps (the game's input hook,
   game/input_hook.h), not between frames (match_rules_frame keeps the buttons): the rules whose state this is are
   hooked in so for as long as they are played (NULL: unhooked) */
void match_rules_hook(match_rules_state *state);

#ifdef __cplusplus
/* The rules hooked in for a scope's length */
struct match_rules_hooked
{
	explicit match_rules_hooked(match_rules_state *state) { match_rules_hook(state); }
	~match_rules_hooked() { match_rules_hook(nullptr); }
	match_rules_hooked(const match_rules_hooked &) = delete;
	match_rules_hooked &operator=(const match_rules_hooked &) = delete;
};
#endif

#endif
