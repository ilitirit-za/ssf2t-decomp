/**
 *    Name:        modes.h
 *    Description: the window's game modes: free play always, the speed and the difficulty from the settings, and
 *                 the title screen's menu (Arcade Mode, VS Mode, Training Mode, Online, Colour
 *                 Editor, Options), which starts each by
 *                 working the players' Start buttons for them
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef SSF2T_SDL2_MODES_H
#define SSF2T_SDL2_MODES_H
#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum
{
	MODE_NONE,        /* the title and the attract screens: the menu is up */
	MODE_ARCADE,      /* player 1 against the ladder (player 2 may join, as on the board) */
	MODE_VERSUS,      /* both players in, each choosing a character */
	MODE_TRAINING,    /* training.h */
	MODES
} game_mode;

/* The board as the mode wants it once the frame is done (after the controls are read into the board's inputs,
   before the next frame runs): the settings in the work RAM, the menu's or the mode's own inputs */
void modes_frame(void);
/* The menu's letters over the frame shown (the window draws the game first) */
void modes_draw(void);
/* A key the menu takes (Enter, Escape, the arrows): true if it took it */
bool modes_key(const SDL_KeyboardEvent *key);
/* The frame need not be shown or waited for (a mode's start, worked unseen) */
bool modes_fast(void);

/* Whether the title and attract screens' menu is up (the version is shown under it then) */
bool modes_menu_up(void);
/* The menu chose Options: the window opens the options screen once (and clears it) */
bool modes_take_options(void);
/* The menu chose Online: the window opens the netplay screen once (and clears it) */
bool modes_take_online(void);

/* Whether the title menu's Replays was chosen since the last call */
bool modes_take_replays(void);

/* VS Mode's match rules (match_rules.h: who asked for the character choice), NULL out of VS Mode */
const struct match_rules_state *modes_versus_rules(void);
/* Whether Training Mode is on */
bool modes_in_training(void);
/* The menu chose Colour Editor: the window opens the colour editor once (and clears it) */
bool modes_take_colour_editor(void);
/* The menu chose Shadow Battle: the window opens that screen once (and clears it); a fight chosen there starts
   VS Mode by modes_choose (shadow_battle.h) */
bool modes_take_shadow_battle(void);
/* Free play and these game settings (the service menu's turbo and difficulty) into the work RAM */
void modes_apply_game_settings(int turbo, int difficulty);
/* (netplay) VS Mode's joins as a rule of the game's state alone: the missing players' Start into 'in2' */
void modes_versus_joins(uint16_t *in2);
/* The board is to start again (a training session's Exit to title, the options' Restart or Exit to main menu): the
   window resets it once (and clears it) */
bool modes_take_restart(void);
/* The options' Restart ('again': the mode chosen again as soon as the menu is up) or Exit to main menu */
void modes_leave(bool again);
/* The board started again: no mode, the menu up */
void modes_restarted(void);
/* The board starts from its power-on (every start, the first too): its boot is to come */
void modes_board_started(void);
/* A mode chosen without the menu, as soon as the menu would be up (the window's --mode: a test aid) */
void modes_choose(game_mode mode);
/* The colour editor chosen so, as soon as the menu is up (the window's --mode colours) */
void modes_choose_colour_editor(void);
game_mode modes_parse(const char *name);    /* "arcade", "vs", "training": MODES if none */
game_mode modes_current(void);
/* None of it: the board as the arcade's, its settings its own and no menu (the window's --plain, for comparing its
   hashes with the headless checker's) */
void modes_disable(void);
/* (a netplay match) none of it for a while, then back */
void modes_enable(bool on);
#endif
