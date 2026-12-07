/**
 *    Name:        akuma_choice.h
 *    Description: Akuma on the character select screen: his own place, right of M. Bison's, chosen as any other
 *    Version:     0.1.0
 *    Created:     30-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    The game's own way to Akuma is its code (scenes/select.cpp): the cursor held a second each on Ryu, T. Hawk,
 *    Guile, Cammy and Ryu arms it (akuma_code_state 1), Start then chooses (state 2) and the three punches pressed
 *    together within half a second make the chooser Akuma. This rule gives him a place of his own instead
 *    (akuma_place.h draws it, a column right of M. Bison's, the grid's last) and leaves the rest to the game: while a
 *    player chooses with the cursor on M. Bison (and does not hold Select, the custom colours' button), Right puts it
 *    on Akuma's place: the player's character Ryu (his record is Ryu's), its colour 0xA (Akuma's: the game's large
 *    portrait is then his, the silhouette), the code armed, the cursor's sound; the game's cursor stands there
 *    (game/select_place.h). From there Left goes back to M. Bison, Up or Down to Sagat above, Right on to Ken, the
 *    row's first, as from M. Bison's. On his place the button that chooses is handed to the game as Start, and the
 *    next frame the three punches pressed together, so the game's code makes the player Akuma (Ryu's record,
 *    char_akuma, colour 0xA: 0xB against a human Akuma), with its own sound; the select's clock running out there
 *    chooses him too. The game's own code works as ever.
 *    A netplay host may not allow Akuma (its options' bit 11, settings_host_options): then there is no place (Right
 *    from M. Bison wraps to Ken as in the arcade), and at each frame's start the game's own code, armed or chosen
 *    (akuma_code_state 1 or 2), is taken back to none, so that no way makes a player Akuma.
 *    As palette_choice.h's rule it runs at each frame's start on the game's state and the frame's inputs alone, so it
 *    comes out the same on every peer of a netplay match and in a rollback (its state is the port's, saved with the
 *    game's). While on his place, the custom colours the player steps through and is shown are Akuma's. Nothing here
 *    uses SDL.
 */
#ifndef SSF2T_SDL2_AKUMA_CHOICE_H
#define SSF2T_SDL2_AKUMA_CHOICE_H

#include "game/runner.h"

#include <stdint.h>

enum
{
	AKUMA_CHOICE_NONE,
	AKUMA_CHOICE_ARMED,      /* on Akuma's place: the game's code armed, the choice to come */
	AKUMA_CHOICE_CHOSEN,     /* the choosing button handed to the game as Start: the punches next */
	AKUMA_CHOICE_PUNCHED     /* the three punches pressed: released next, and done */
};

typedef struct akuma_choice_state
{
	uint8_t phase[2];        /* AKUMA_CHOICE_* of each side */
	uint16_t last_pad[2];    /* each side's controls last frame (for their presses) */
	uint16_t held_back[2];   /* directions the rule took: kept from the game until they are let go (or the game
	                            would take them, still held the next frame, as presses of its own) */
	uint8_t banned;          /* the host's options: Akuma not allowed (0, allowed: offline, and as zeroed) */
} akuma_choice_state;

void akuma_choice_start(akuma_choice_state *state);

/* The rule at a frame's start (after palette_choice_frame's, which takes the directions away while Select is held) */
void akuma_choice_frame(akuma_choice_state *state, game_inputs *inputs);

/* The state the picture shows (the match's, online; the window's own, else) */
void akuma_choice_use(const akuma_choice_state *state);
const akuma_choice_state *akuma_choice_current(void);

/* Whether the side is on Akuma's place (in the state the picture shows, which is the rule's own: the match's online),
   so that its custom colours are Akuma's while it is (palette_choice.h, select_colours.h) */
bool akuma_choice_armed(int side);

#endif
