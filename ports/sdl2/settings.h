/**
 *    Name:        settings.h
 *    Description: what the window port keeps between runs: the graphics options, the sound's board, and each
 *                 player's controls
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    The options screen (options.c) changes them; settings.ini in SDL's folder for the game's own files keeps
 *    them, one "name=value" a line. A control is bound to a key and a game controller's button or a half of one
 *    of its axes, each optional; a player takes the controls of one game controller (the first plugged in for
 *    player 1, the second for player 2, or one chosen by its place among those plugged in, or none).
 */
#ifndef SSF2T_SDL2_SETTINGS_H
#define SSF2T_SDL2_SETTINGS_H

#include "display.h"
#include "training.h"
#include "sound/board.h"

#include <stdbool.h>
#include <stdint.h>

#define PLAYERS 2
#define TURBOS 5
#define DIFFICULTIES 8
/* the set's own defaults (the settings record 0x008558 gives this region): Turbo 1, 2. Very easy */
#define SETTINGS_TURBO_DEFAULT       1
#define SETTINGS_DIFFICULTY_DEFAULT  1

typedef enum
{
	DISPLAY_WINDOWED, DISPLAY_FULLSCREEN, DISPLAY_BORDERLESS, DISPLAY_MODES
} display_mode;

typedef enum
{
	ASPECT_4_3,       /* the arcade monitor's shape */
	ASPECT_PIXELS,    /* square pixels: the board's 384 x 224 as they are */
	ASPECT_STRETCH,   /* 16:9: the picture stretched across */
	ASPECT_FILL,      /* the whole window, whatever its shape */
	ASPECTS
} aspect_kind;

/* the controls of a player: the stick, the six buttons (punches and kicks), start and the coin slot */
enum
{
	ACTION_UP, ACTION_DOWN, ACTION_LEFT, ACTION_RIGHT,
	ACTION_LP, ACTION_MP, ACTION_HP, ACTION_LK, ACTION_MK, ACTION_HK,
	ACTION_START, ACTION_COIN,
	ACTIONS
};

/* A game controller's input: a button (SDL_GameControllerButton), or with PAD_AXIS an axis's half: its
   SDL_GameControllerAxis shifted left by one, and 1 for the negative half; PAD_UNBOUND for none */
#define PAD_UNBOUND   (-1)
#define PAD_AXIS      0x100
#define PAD_AXIS_HALF(axis, negative) (PAD_AXIS | (axis) << 1 | ((negative) ? 1 : 0))

/* The game controller a player takes: whichever is free, none, or one chosen by what it is (gamepad_id), so that it
   is the same one whatever order the controllers are found in, and after it is plugged in again */
#define GAMEPAD_AUTO   (-1)    /* the controllers the other player has not chosen: player 1 the first, player 2 the
                                  next (controls.h) */
#define GAMEPAD_NONE   (-2)
#define GAMEPAD_CHOSEN 0
#define GAMEPAD_ID_SIZE 48

typedef struct
{
	int key;    /* an SDL_Scancode, SDL_SCANCODE_UNKNOWN for none */
	int pad;    /* PAD_UNBOUND, a button, or an axis's half */
} binding;

typedef enum
{
	MENU_FONT_GAME,      /* the arcade's own letters (its 8x8 text font, the name entry's 16x16 for titles) */
	MENU_FONT_MODERN,    /* font.bmp (Kenney Mini) */
	MENU_FONTS
} menu_font_kind;

typedef struct
{
	display_mode display;
	int width, height;    /* the window's size, or the full screen's mode; 0 for the default */
	aspect_kind aspect;
	int integer_scale;    /* the picture a whole number of times the game's lines (and with square pixels its
	                         columns too), a border round it; not with Fill */
	sound_board_kind sound;    /* the board the sound program runs on, from the next start */
	display_kind renderer;          /* the display's backend (display.h), from the next start */
	display_shader shader;          /* the game pass's */
	display_present_mode present;   /* (Vulkan) low latency or vsync */
	menu_font_kind menu_font;       /* the menus' letters: the game's own, or font.bmp */
	int stage_fixes;   /* Ryu's stage's navy filler at its corners filled from its own tiles (game/video.h); off as
	                      the arcade draws it */
	int turbo;         /* the game's speed setting (the service menu's): Turbo 0-3, or 4 the players choose it */
	int difficulty;    /* the game's difficulty setting, 0-7 (the service menu's 1-8) */
	int skip_boot;     /* the boot's screens (the checks, the version, the warning) run unseen, to the attract */
	int attract_sound; /* the service menu's Demo Sound: the attract's sound and music */
	int random_ladder; /* Arcade order: the first eight opponents at random (game/ladder.h), not the game's orders */
	int arcade_timing; /* the 68000's own time (game/program.h's cycle timing): the board's pace, which the Turbo
	                      speeds and the slowdown come from; 0 frame timing */
	int reduced_frame_delay; /* Frame delay: Reduced, a frame's picture a frame sooner (game/frame_delay.h); 0 the
	                            original's */
	int runahead;            /* Run-ahead: the frames run ahead and shown offline (main.cpp's run_ahead), 0-2 */
	int ai_reaction_delay;   /* AI reaction delay: the frames the computer player takes to react (game/ai_reaction.h),
	                            0 (the original's at once), 5, 10, 15 or 20 */
	int replay_countdown;    /* Takeover countdown: the seconds before a player takes over a replay's side, 0-10 */
	int long_select_time;    /* Select time: the character select's clock started at 60 (game/select_time.h); 0 the
	                            original's 25 */
	/* The DSP panel's mixing (game/audio_tweaks.h, dsp_editor.h): percentages of the chip's own, 100 its own */
	int dsp_on;                 /* 0: the chip's own sound, the rest unused */
	unsigned dsp_voices_off;    /* a bit a voice (0-18): silenced */
	int dsp_pan_width;          /* 0 centred, 100 the board's placing */
	int dsp_filter_off;         /* the wet bus unfiltered */
	int dsp_echo_feedback;
	int dsp_echo_length;
	int dsp_wet;
	int dsp_dry;
	int dsp_volume;
	/* Training Mode's panel (training.h), kept so that a session starts where the last one left off */
	training_options training;
	char netplay_address[128];    /* the last address joined ("host:port") */
	int netplay_port;             /* the port hosted on */
	int netplay_delay;            /* frames of input delay, 0-8 */
	int netplay_mode;             /* the Online screen's mode: 0 host a room, 1 join with a code, 2 direct (IP) */
	int update_check;             /* Check for updates (update_check.h): GitHub asked at most once a day */
	long long update_checked;     /* when it last was (seconds since 1970), 0 never */
	char update_latest[24];       /* the latest release it was told ("v0.3.0"), "" none yet */
	char shadow_profile[32];      /* the Shadow's profile: what your play is learnt into ("default") */
	int shadow_readout;           /* the Shadow's readout over the match (what it chose and why) */
	int shadow_reaction;          /* the frames the Shadow's view of the opponent is late (8; a profile.ini may say) */
	int shadow_surprise;          /* the chance in a hundred of another chunk than the best (20; likewise) */
	char netplay_name[32];        /* the online name: a room's, the other player's in a direct match, and in the replays'
	                                 file names (24 characters at most; none: Player in a room, P1 or P2 in a replay) */
	int netplay_room_port;        /* the UDP port a room's game uses (47744; another when it is taken) */
	int netplay_port_mapping;     /* ask the router to open the port (PCP, NAT-PMP, UPnP) */
	int netplay_stun;             /* ask public STUN servers for the public address when the router maps nothing */
	int netplay_akuma;            /* hosting: Akuma may be chosen in the matches (1) or not (0), for both players */
	int gamepad[PLAYERS];                         /* GAMEPAD_AUTO, _NONE or _CHOSEN */
	char gamepad_id[PLAYERS][GAMEPAD_ID_SIZE];    /* the chosen one's: controls_pad_id */
	binding bindings[PLAYERS][ACTIONS];
} settings;

extern settings port_settings;

void settings_defaults(settings *into);
void settings_default_controls(settings *into, int player);

/* Reads the file over the defaults; false if there is none (the defaults stay) */
bool settings_file_load(const char *path);
bool settings_file_save(const char *path);

/* Names for the options screen */
const char *settings_action_name(int action);
const char *settings_display_name(display_mode display);
const char *settings_aspect_name(aspect_kind aspect);
const char *settings_sound_name(sound_board_kind sound);
const char *settings_turbo_name(int turbo);              /* the service menu's words */
const char *settings_menu_font_name(menu_font_kind font);
const char *settings_difficulty_name(int difficulty);
const char *settings_timing_name(int arcade_timing);
const char *settings_key_name(int key);    /* "-" for none */
const char *settings_pad_name(int pad);    /* "-" for none */

/* The host's options for a netplay match or a room's matches, the same on both peers (and a room's spectators): turbo
   (bits 0-3), difficulty (4-7), arcade timing (8), reduced frame delay (9), long select time (10), and Akuma not
   allowed (11: set, so that an older host's options read as Akuma allowed) */
uint32_t settings_host_options(void);

#endif
