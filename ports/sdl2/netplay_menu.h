/**
 *    Name:        netplay_menu.h
 *    Description: the Online screen: host a room or join one with its invite code (netplay_room.h), or a direct match
 *                 hosted on a port or joined at an address; the name, the input delay and the room's network options
 *    Version:     0.2.0
 *    Created:     16-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef SSF2T_SDL2_NETPLAY_MENU_H
#define SSF2T_SDL2_NETPLAY_MENU_H

#include <stdbool.h>

typedef enum
{
	NETPLAY_DIRECT,       /* a match hosted on a port or joined at an address (run_netplay) */
	NETPLAY_HOST_ROOM,    /* a room hosted, its invite code shown (netplay_room.h) */
	NETPLAY_JOIN_ROOM     /* the room of an invite code joined */
} netplay_kind;

#define NETPLAY_CODE_SIZE 640    /* an invite code's text, with room to spare */

typedef struct netplay_request
{
	netplay_kind kind;
	/* direct */
	bool host;              /* host on the port, or join the address */
	char address[128];
	int port;
	int delay;
	/* rooms */
	char name[32];
	char code[NETPLAY_CODE_SIZE];
	int room_port;
	bool port_mapping, stun, spectate;
} netplay_request;

/* The screen over the paused game until the player starts (true, 'request' filled) or goes back (false) */
bool netplay_menu_run(netplay_request *request);

/* A line of text centred over the game's last frame, darkened, for the netplay screens that wait (connecting) */
void netplay_menu_show_status(const char *title, const char *line, const char *hint);

/* The invite code screen: the code pasted (the clipboard, Ctrl+V) or typed into 'code', checked; true when it is
   accepted, false when the player goes back. 'problem': a first error to show (or NULL) */
bool netplay_menu_code(char *code, int size, const char *problem);

/* Why an invite code is refused, in the player's words (NULL: it is good) */
const char *netplay_code_problem(const char *code);
#endif
