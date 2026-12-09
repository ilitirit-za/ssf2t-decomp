/**
 *    Name:        shadow.h
 *    Description: the Shadow: an opponent that plays as the players it has watched, after Killer Instinct's
 *                 Shadow AI (case-based: the situation now looked up among the situations a player was in, and
 *                 what that player did next done again), one model for each character against each opponent
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    A prototype. It learns from every side a person controls in Arcade Mode and VS Mode (not Training Mode, where
 *    player 2 does not fight back, nor online), and in VS Mode it can take player 2's side, or both (the Shadow
 *    against itself). What it learns is kept in a shadow folder beside settings.ini, a file for each character
 *    against each opponent (ryu_vs_ken.dat). A person's play adds to the model; the Shadow's own play changes only
 *    how much what it did is thought of (what worked, more often; what was punished, less).
 */
#ifndef SSF2T_SDL2_SHADOW_H
#define SSF2T_SDL2_SHADOW_H

#include <stdbool.h>

/* VS Mode's sides the Shadow plays: none, player 2, or both (the settings' shadow, or --shadow's) */
enum
{
	SHADOW_OFF, SHADOW_PLAYER2, SHADOW_BOTH, SHADOW_CHOICES
};

/* The window's --shadow (a test's): the settings' choice passed over; -1 the settings' again */
void shadow_force(int choice);
/* The choice in force (the settings', or --shadow's) */
int shadow_choice(void);
/* (the modes, each frame of Arcade Mode or VS Mode, after the controls are read into the board's inputs) the sides
   a person controls watched, the Shadow's controls into its sides ('versus': VS Mode, where it may play) */
void shadow_frame(bool versus);
/* The mode is over (or the window closes): what is being watched finished, and the models written */
void shadow_stop(void);
#endif
