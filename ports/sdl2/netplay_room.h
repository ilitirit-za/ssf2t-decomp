/**
 *    Name:        netplay_room.h
 *    Description: the window's netplay room (netplay/room.h): the host's discovery and invite code, the room's
 *                 screen (members, connectivity, the winner-stays queue, the host's controls), and its matches
 *                 played or spectated in the window
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    netplay_room_run takes the board over (as run_netplay does a direct match: from its power-on with a blank EEPROM,
 *    through the frontend_online_* calls main.cpp gives it) until the room ends for this window, then the window
 *    starts the board again offline.
 */
#ifndef SSF2T_SDL2_NETPLAY_ROOM_H
#define SSF2T_SDL2_NETPLAY_ROOM_H

#include "netplay_menu.h"

#include <SDL.h>

#include <stdbool.h>
#include <stdint.h>

/* The test aids (main.cpp's command line) */
typedef struct netplay_room_aids
{
	const char *code_file;    /* --code-file: the host writes its code there; --join-code - reads it from there */
	int wait_members;         /* --wait-members N: the host lets matches start once N are in (itself among them) */
	int matches;              /* --room-matches N: the host ends the room after N matches; any window quits (rather
	                             than going back to the menu) when its room ends */
	bool local;               /* --room-local: 127.0.0.1 the only address (one machine, no router, no STUN) */
	bool test_fight;          /* --room-test-fight: the players' controls a rule of the game's state (choose,
	                             player 1 walks in punching) and player 2's life at its last point now and then
	                             (every window of the room must have it: it is part of the game's frames) */
	uint64_t picture_hash_at; /* --picture-hash N: the picture's hash at frame N of a match played or watched */
} netplay_room_aids;

extern netplay_room_aids netplay_room_test;

/* The room: hosted or joined as 'request' says, until it ends for this window. False when the window is to close */
bool netplay_room_run(const netplay_request *request);

/* ---- what main.cpp gives it ---- */

/* The board taken for the room (the player's EEPROM kept), and given back offline at its end */
void frontend_online_begin(void);
void frontend_online_end(void);
/* The board from its power-on, a blank EEPROM, run a frame at a time (game/runner.h), the options' timing */
void frontend_online_power_on(uint32_t options);

/* A match kept as a replay into the replays' folder (replay.h: the build's game id and version, and when, set here) */
struct replay_data;
void frontend_save_replay(replay_data &replay);
/* The wait for the next frame's time ('between' about every millisecond meanwhile), unless the window runs fast */
void frontend_online_wait(void (*between)(void));
/* A match's frame just run, shown: its sound queued, the game's picture with 'bottom' (centred at the bottom) and
   'top' (centred at the top) over it, each on a dark band (NULL or "": none); 'rules' the match rules' state (a
   player's CHAR SELECT mark), or NULL. Counts as a frame for the test aids */
void frontend_online_show(const char *top, const char *bottom, const void *rules);
/* The same picture again, nothing run (waiting): no sound queued */
void frontend_online_show_still(const char *top, const char *bottom);
/* A window key (F11, Alt+Enter: the full screen): true when it took it */
bool frontend_online_window_key(const SDL_Event *event);
#endif
