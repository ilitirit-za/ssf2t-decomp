/**
 *    Name:        input_hook.h
 *    Description: a port's way into the input each player's record is given on each of the game's steps
 *    Version:     0.1.0
 *    Created:     19-11-2026
 *    Modified:    19-11-2026
 *
 *    license:BSD-3-Clause
 *    The vblank copies the panel's inputs (p1_input, p2_input) once a frame, and each of the game's steps hands them
 *    to the players' records (input_distribute, src/system/input.cpp): at the speeds past normal some frames run two
 *    steps on the one copy. The hook is asked there with each player's word and may change it, for that step only (the
 *    copy is left as it was): Training Mode's dummy guards on the step's own facing so. NULL, as in every run but
 *    Training Mode's, the game is as it was: the hook takes no time of the 68000's.
 */
#ifndef GAME_INPUT_HOOK_H
#define GAME_INPUT_HOOK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Asked on each step with player 'player''s (0 or 1) input as the record is to get it */
typedef void (*game_input_filter)(int player, uint16_t *input);
extern game_input_filter game_input_hook;

#ifdef __cplusplus
}
#endif
#endif
