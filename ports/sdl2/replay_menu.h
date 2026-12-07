/**
 *    Name:        replay_menu.h
 *    Description: the Replays screen: the netplay matches kept as replays (replay.h), newest first, one chosen to
 *                 watch or deleted
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    Over the paused game, as the Online screen is: Up and Down choose, Enter (or a punch) watches, Delete deletes
 *    (asked again), Escape (or a kick) goes back. A controller works it by each player's bindings.
 */
#ifndef SSF2T_SDL2_REPLAY_MENU_H
#define SSF2T_SDL2_REPLAY_MENU_H

#include <string>

/* The screen until a replay is chosen (true, its file in 'chosen') or the player goes back (false); 'folder' the
   replays' */
bool replay_menu_run(const std::string &folder, std::string &chosen);

#endif
