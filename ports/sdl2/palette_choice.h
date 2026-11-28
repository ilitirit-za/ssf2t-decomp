/**
 *    Name:        palette_choice.h
 *    Description: the players' choice of a custom colour on the character select screen: Select held, Left and Right
 *                 step through the character's custom colours (colours.h) and back to none
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    The rule runs at each frame's start on the game's state and the frame's inputs alone, as an online match's rules
 *    do (match_rules.h), and keeps only how many steps each player has taken for each character, not which colour
 *    they come to: so it comes out the same on every peer of a netplay match, in a rollback too, whether or not a
 *    peer has the other player's colours yet. Which colour the steps come to (from the player's own saved choice, in
 *    the player's own list) is colours.h's to work out as the picture is made.
 *    While a player chooses (the select's choosing step, the player in play and not yet chosen) and holds Select (the
 *    coin), the game sees neither the coin nor the directions of that player: the cursor stays where it is. Nothing
 *    here uses SDL.
 */
#ifndef SSF2T_SDL2_PALETTE_CHOICE_H
#define SSF2T_SDL2_PALETTE_CHOICE_H

#include "game/runner.h"

#include <stdint.h>

#define PALETTE_CHOICE_CHARACTERS 17    /* (colours.h's COLOURS_CHARACTERS) */

typedef struct palette_choice_state
{
	int8_t steps[2][PALETTE_CHOICE_CHARACTERS];    /* each side's steps for each character since the last fold */
	uint8_t last_pad[2];                           /* the directions held last frame (for their edges) */
	uint8_t holding[2];                            /* Select held while choosing */
} palette_choice_state;

void palette_choice_start(palette_choice_state *state);

/* The rule at a frame's start (it may take the coin and the directions out of the inputs): true when a step was
   taken */
bool palette_choice_frame(palette_choice_state *state, game_inputs *inputs);

/* Whether the side is choosing its character now (and so may choose a colour) */
bool palette_choice_choosing(int side);

#endif
