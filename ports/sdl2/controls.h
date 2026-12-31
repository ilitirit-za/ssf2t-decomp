/**
 *    Name:        controls.h
 *    Description: the players' controls on the board: the keyboard and the game controllers, as the settings
 *                 bind them, into the CPS2's inputs
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef SSF2T_SDL2_CONTROLS_H
#define SSF2T_SDL2_CONTROLS_H

#include <SDL.h>
#include <stdint.h>

#include <stdbool.h>

#define CONTROLS_PADS_MAX 8

/* The game controllers plugged in when SDL starts, and those plugged in or out later (SDL's events) */
void controls_open(void);
void controls_close(void);
void controls_event(const SDL_Event *event);

/* The game controllers plugged in, in the order they were, and their names */
int controls_pad_count(void);
const char *controls_pad_name(int index);

/* The place in that order of the game controller with SDL's instance id 'id' (its events' 'which'), -1 if none */
int controls_pad_index(SDL_JoystickID id);

/* What the controller at 'index' is, for the settings (GAMEPAD_CHOSEN): its SDL GUID and which of the controllers
   with that GUID it is, counting from 0 in the order they were plugged in ("GUID/N"); and the controller with
   such an id, -1 if none is plugged in */
void controls_pad_id(int index, char *into, size_t size);
int controls_pad_find(const char *id);

/* The game controller a player takes (the settings' gamepad), its place, -1 or NULL if none: a chosen one by what
   it is; Auto the controllers the other player has not chosen, player 1 the first and player 2 the next (the
   first, when player 1 takes none of them) */
int controls_player_pad_index(int player);
SDL_GameController *controls_player_pad(int player);

/* The board's inputs from the keyboard and the game controllers as they are now: each player's controls,
   and the cabinet's own (F2 the test switch, 9 the service coin) */
void controls_apply(void);

/* Player 'player''s controls as they are now as one word (cps2/pads.h), without touching the board */
uint16_t controls_pad(int player);

/* The board's inputs all released */
void controls_release(void);

/* The menus' actions from the players' game controllers: the directions by each player's own bindings (a
   fightstick's lever as the game reads it, the D-pad or the left stick); the controller's own bottom face button
   (Cross, A) to choose and its right one (Circle, B) to go back, whatever the game's bindings; Heavy Punch or Heavy
   Kick the menu's other action (unbind) and its next and previous tab, Start.
   The keyboard is not in them: the menus take its keys as events */
enum
{
	MENU_UP = 0x01, MENU_DOWN = 0x02, MENU_LEFT = 0x04, MENU_RIGHT = 0x08,
	MENU_CHOOSE = 0x10, MENU_BACK = 0x20, MENU_OTHER = 0x40, MENU_START = 0x80,
	MENU_TAB_PREV = 0x100, MENU_TAB_NEXT = 0x200    /* (Heavy Kick, Heavy Punch: a menu's tabs) */
};
/* The actions pressed since the last call (a direction held repeats); a control held as a menu opens counts only
   once it is let go and pressed again: controls_menu_reset as it opens */
unsigned controls_menu_actions(void);
void controls_menu_reset(void);

#endif
