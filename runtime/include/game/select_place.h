/**
 *    Name:        select_place.h
 *    Description: a port's way into the character select's cursor: a side's cursor shown at a place past the grid's
 *                 last, right of M. Bison's (the window's Akuma place)
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    The cursor is the picked character's object (player_pick_by_side's state 2, src/scenes/select.cpp), which stands
 *    each frame at its player's character's place on the grid (player_pick_by_side_state_2_data and
 *    select_player_pick_by_side_run_pos_y). The hook is asked there with the side; true puts the object a column, 0x20
 *    pixels, right of M. Bison's place, the bottom row's last, where the port draws a place of its own. NULL, as in
 *    every run but the window's, the game is as it was: the hook takes no time of the 68000's. Its answer must come
 *    from the game's state and the port's (saved with it) alone, so that every peer of a netplay match and every
 *    rollback puts the cursor in the same place.
 */
#ifndef GAME_SELECT_PLACE_H
#define GAME_SELECT_PLACE_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Asked with the side (0 the first player, 1 the second): whether its cursor stands at the place past the grid */
typedef bool (*game_select_place_choice)(int side);
extern game_select_place_choice game_select_place_hook;

#ifdef __cplusplus
}
#endif
#endif
