/**
 *    Name:        shadow_battle.h
 *    Description: the Shadow Battle screen: a character to play, then a Shadow of someone's that was learnt
 *                 against it, and VS Mode starts as that fight
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *
 *    license:BSD-3-Clause
 *    The models a profile keeps are of one character against one other (shadow.h: ryu_vs_ken is that profile's Ryu
 *    as it played against a Ken), so a model is a fight rather than an opponent on its own. The screen asks for the
 *    character to play first - every character some model was learnt against, with how many there are to fight -
 *    and then for the fight: each model of that character's opponents, whose profile it is in brackets and how many
 *    situations it holds, the fullest first. What is chosen is handed to shadow_force_battle, and VS Mode starts
 *    with the Shadow on player 2: both cursors are worked on the select screen for the two characters the model is
 *    of (an old version's code tapped out, Akuma from his own place), so the fight is the one the model is of and
 *    nothing is chosen by hand. Where the neural Ryu's network is there (neural.h), it comes first: Ryu against
 *    your Ryu, the network playing player 2.
 *    Over the paused game, as the Replays screen is: Up and Down choose, Enter (or a punch) goes on, Escape (or a
 *    kick) goes back a step and then out.
 */
#ifndef SSF2T_SDL2_SHADOW_BATTLE_H
#define SSF2T_SDL2_SHADOW_BATTLE_H

#include <stdbool.h>

/* The screen until a fight is chosen (true: shadow_force_battle has it, VS Mode is to start) or the player goes
   back (false, and no battle is in force) */
bool shadow_battle_run(void);

#endif
