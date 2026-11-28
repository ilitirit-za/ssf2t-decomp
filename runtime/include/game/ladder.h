/**
 *    Name:        ladder.h
 *    Description: a port's way into the arcade ladder: the first eight opponents of a one-player game chosen by the
 *                 port instead of the game's prepared order
 *    Version:     0.1.0
 *    Created:     26-11-2026
 *    Modified:    26-11-2026
 *
 *    license:BSD-3-Clause
 *    The game builds the ladder once a game, as the first character is chosen (build_ladder, src/scenes/
 *    match_setup.cpp): one of the character's eight prepared orders at random, eight regular characters and then the
 *    four bosses (Balrog, Vega, Sagat, M. Bison). The hook is asked there, after the order is copied, with the
 *    player's character; true with eight characters in 'opponents' puts them in place of the order's first eight
 *    (the bosses are kept), in the ladder and its byte copy, and points the map's row of portraits (ladder_record)
 *    at the byte copy. NULL, as in every run but the window's with its Arcade order option, the game is as it
 *    was: the hook takes no time of the 68000's.
 */
#ifndef GAME_LADDER_H
#define GAME_LADDER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*game_ladder_choice)(uint8_t character, uint8_t opponents[8]);
extern game_ladder_choice game_ladder_hook;

#ifdef __cplusplus
}
#endif
#endif
