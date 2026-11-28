/**
 *    Name:        select_time.h
 *    Description: a port's choice of how long the character select screen gives the players: the original's, or
 *                 longer
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    The select screen starts its clock at 25 (char_select_timer, two BCD digits) and takes one off each 0x3C
 *    frames (scenes/select.cpp's timer_tick); the step that would take it below 00 ends the choice, and each player
 *    who has not chosen takes the character under the cursor. So the original gives 26 steps, about 26.2 seconds at
 *    the board's 59.64 frames a second.
 *    Longer: the clock starts at 60 instead, its steps the same length, which is 61 of them: about 61.4 seconds. It
 *    is the starting value alone that changes, at the two places the game sets it (the screen's start, and a second
 *    player joining); no cycles are charged and nothing else of the game's logic is touched, so with it off the
 *    state is the original's (the checkers run with it off, and netplay's peers take the host's).
 *    0 (the default): the original's 25.
 */
#ifndef GAME_SELECT_TIME_H
#define GAME_SELECT_TIME_H

#ifdef __cplusplus
extern "C" {
#endif

extern int game_select_time_long;

#ifdef __cplusplus
}
#endif

#endif
