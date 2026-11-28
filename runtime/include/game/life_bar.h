/**
 *    Name:        life_bar.h
 *    Description: a port's way into the life bars: a player's bar left as the port set it
 *    Version:     0.1.0
 *    Created:     27-11-2026
 *    Modified:    27-11-2026
 *
 *    license:BSD-3-Clause
 *    Before the game draws the life bars, each tick, it steps each player's bar shown (life_hud) one point down
 *    whenever it differs from the life (life_hud_drain, src/objects/hud/hud_meters.cpp): the bar sliding down after
 *    a hit. The hook is asked there with the player (0 or 1); true leaves the bar as it is, for a port that sets the
 *    bar itself (Training Mode's infinite health, whose life is a pool far above the bar). NULL, as in every run but
 *    Training Mode's, the game is as it was.
 */
#ifndef GAME_LIFE_BAR_H
#define GAME_LIFE_BAR_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*game_life_bar_hold)(int player);
extern game_life_bar_hold game_life_bar_hook;

#ifdef __cplusplus
}
#endif
#endif
