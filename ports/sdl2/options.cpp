/**
 *    Name:        options.c
 *    Description: the options screen: the graphics options, the sound's, and each player's controls, over the
 *                 paused game
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Five pages, over the game's last frame darkened:
 *      OPTIONS     Resume, Restart (in Arcade Mode: the board started again, Arcade Mode chosen again), Exit to
 *                  main menu (in a mode: the board started again, the title menu up), Game, Graphics, Sound,
 *                  Player 1 controls, Player 2 controls, Quit
 *      GAME        the game's own speed (Turbo 0-3, or Free select: the players choose it at the character
 *                  choice) and difficulty (1. Easiest to 8. Hardest), as its service menu has them; written
 *                  into the game after every frame (modes.c), so the speed takes effect from the next match;
 *                  and the timing: Arcade, the 68000's own pace (game/program.h's cycle timing), which the Turbo
 *                  speeds count and the slowdown comes from, or Fixed, a frame's work taking no time (the
 *                  checkers'). Free play is always on and is no option
 *      GRAPHICS    the display mode (a window, the full screen in a mode of the display's, or the full screen
 *                  as the desktop has it, borderless), the window's size or the full screen's mode, the
 *                  picture's shape (the arcade monitor's 4:3, or square pixels), each applied as it changes; the
 *                  renderer (display.h: Auto, Vulkan or SDL's, from the next start), the game's shader (sharp,
 *                  nearest, scanlines, CRT, Jinc2, MMPX, Tube), the presenting (low latency or vsync, Vulkan's),
 *                  the menu font, and the stage fixes (game/video.h: Ryu's stage's corners; off unless chosen)
 *      SOUND       the board the sound program runs on (sound/board.h): the sequencer, or the Z80's timing;
 *                  from the next start (the board runs from the game's start); the attract's sound; Music
 *      MUSIC       custom music (soundtrack.h, music.ini): the mode (Original, Custom or Mute), what a stage whose
 *                  file cannot be played has, the custom music's volume, each stage's music (Original, Random, or
 *                  a file in the music folder), and the folder looked at again; written to music.ini as the
 *                  screen closes
 *      PLAYER N    Configure: the first button pressed (or key) says the device, which the player then takes, and
 *                  each control in turn (Up, Down, Left, Right, the punches, the kicks, Start, Select) takes the
 *                  next input from it, Start and Select included; then Accept keeps them, or Reset (or Escape,
 *                  at any point) puts back what there was. Below it,
 *                  the game controller the player takes, and each control's key and game controller input:
 *                  Enter on one waits for a key (or for a button, a trigger or a stick pushed, in the
 *                  gamepad's column), Escape stops waiting, Delete (or Heavy Punch or Kick) unbinds it. A key or
 *                  input bound to one control is taken from the player's others (a key from the other
 *                  player's too: one key cannot be both players')
 *    The keyboard's arrows, Enter and Escape move through them, or either player's game controller as its bindings
 *    have it (controls.h's menu actions: the stick, the controller's Cross or A to choose, Circle or B to go
 *    back); Escape (or Start, or Guide) on the first page goes back to the game. The settings are saved when the screen closes.
 */
#include "options.h"

#include "controls.h"
#include "frontend.h"
#include "settings.h"
#include "shadow.h"
#include "soundtrack.h"

#include "game/video.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum
{
	PAGE_MAIN, PAGE_GAME, PAGE_GRAPHICS, PAGE_SOUND, PAGE_CONTROLS, PAGE_MUSIC
} page_kind;

enum
{
	MAIN_RESUME, MAIN_RESTART, MAIN_TITLE, MAIN_GAME, MAIN_GRAPHICS, MAIN_SOUND, MAIN_PLAYER1, MAIN_PLAYER2, MAIN_QUIT,
	MAIN_ROWS
};
enum
{
	GAME_TURBO, GAME_DIFFICULTY, GAME_AI_REACTION, GAME_TIMING, GAME_FRAME_DELAY, GAME_RUNAHEAD, GAME_COUNTDOWN,
	GAME_SELECT_TIME, GAME_BOOT, GAME_LADDER, GAME_SHADOW_PROFILE, GAME_SHADOW_REACTION, GAME_SHADOW_SURPRISE, GAME_SHADOW_READOUT,
	GAME_UPDATES, GAME_BACK,
	GAME_ROWS
};
enum
{
	GRAPHICS_DISPLAY, GRAPHICS_RESOLUTION, GRAPHICS_ASPECT, GRAPHICS_INTEGER, GRAPHICS_RENDERER, GRAPHICS_SHADER, GRAPHICS_PRESENT,
	GRAPHICS_FONT, GRAPHICS_STAGE_FIXES, GRAPHICS_BACK, GRAPHICS_ROWS
};
enum
{
	SOUND_BOARD, SOUND_ATTRACT, SOUND_MUSIC, SOUND_BACK, SOUND_ROWS
};
/* PLAYER N: Configure, the gamepad, the controls, then these (while a configuration waits to be kept: Accept and
   Reset in their places) */
enum
{
	CONTROLS_CONFIGURE = 0, CONTROLS_GAMEPAD = 1, CONTROLS_FIRST = 2, CONTROLS_DEFAULTS = CONTROLS_FIRST + ACTIONS, CONTROLS_BACK,
	CONTROLS_ROWS
};

#define AXIS_BINDS     24000    /* of 32767: a stick or trigger pushed this far binds its half */
#define AXIS_RESTS     8000     /* and back under this, it can bind again */
#define RESOLUTIONS_MAX 64

static const SDL_Color white = { 255, 255, 255, 255 }, normal = { 200, 200, 200, 255 },
	chosen = { 255, 210, 40, 255 }, dim = { 110, 110, 110, 255 };

static page_kind page;
static int row, column;           /* the row chosen, and on a control's row its column: 0 the key, 1 the gamepad */
static int player;                /* PLAYER N's */
static bool waiting;              /* for the key or the gamepad's input of the control chosen */
static bool leaving, quitting, changed;
static options_result result;
static int main_shown[MAIN_ROWS], main_count;    /* the first page's rows shown (Restart, Exit to main menu as offered) */
static bool music_changed;    /* (music.ini, written as the screen closes) */

/* The Music page's rows: the mode, on error, the volume, the stages, the folder looked at again, Back */
enum
{
	MUSIC_MODE, MUSIC_ON_ERROR, MUSIC_VOLUME, MUSIC_FIRST_STAGE,
	MUSIC_RESCAN = MUSIC_FIRST_STAGE + SOUNDTRACK_STAGES, MUSIC_BACK, MUSIC_ROWS
};

/* Configure: the first input says the device (a game controller, or the keyboard), then each control in turn
   takes the next input from it, then Accept keeps them or Reset puts back what there was */
typedef enum
{
	CONFIGURE_OFF, CONFIGURE_DEVICE, CONFIGURE_CONTROLS, CONFIGURE_KEEP
} configure_stage;

static configure_stage configuring;
static int configure_action;               /* the control waiting for its input */
static bool configure_keyboard;            /* the device: the keyboard, or the game controller below */
static SDL_JoystickID configure_pad;
static int configure_axis = -1;            /* an axis that has bound: it must come back before another can */
static int configure_choice;               /* 0 Accept, 1 Reset */
static binding configure_saved[PLAYERS][ACTIONS];    /* what Reset puts back (a key may be taken from the other) */
static int configure_saved_gamepad[PLAYERS];
static char configure_saved_id[PLAYERS][GAMEPAD_ID_SIZE];

/* ---- the resolutions: the display's modes, and the usual sizes no larger than the desktop ---- */

typedef struct
{
	int width, height;
} size;

static size resolutions[RESOLUTIONS_MAX];
static int resolution_count;

static int compare_sizes(const void *left, const void *right)
{
	const size *a = (const size *)left, *b = (const size *)right;

	return a->width != b->width ? a->width - b->width : a->height - b->height;
}

static void add_resolution(int width, int height)
{
	if (resolution_count == RESOLUTIONS_MAX || width < 320 || height < 224)
		return;
	for (int index = 0; index < resolution_count; index++)
		if (resolutions[index].width == width && resolutions[index].height == height)
			return;
	resolutions[resolution_count].width = width;
	resolutions[resolution_count++].height = height;
}

static void find_resolutions(void)
{
	static const size usual[] = {
		{ 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 720 }, { 1280, 960 }, { 1366, 768 },
		{ 1440, 1080 }, { 1600, 900 }, { 1600, 1200 }, { 1920, 1080 }, { 1920, 1440 }, { 2560, 1440 },
		{ 2880, 2160 }, { 3840, 2160 }
	};
	const int display = SDL_max(0, SDL_GetWindowDisplayIndex(frontend_window));
	SDL_DisplayMode desktop;

	resolution_count = 0;
	for (int mode = 0; mode < SDL_GetNumDisplayModes(display); mode++)
	{
		SDL_DisplayMode found;

		if (SDL_GetDisplayMode(display, mode, &found) == 0)
			add_resolution(found.w, found.h);
	}
	if (SDL_GetDesktopDisplayMode(display, &desktop) == 0)
		for (size_t index = 0; index < SDL_arraysize(usual); index++)
			if (usual[index].width <= desktop.w && usual[index].height <= desktop.h)
				add_resolution(usual[index].width, usual[index].height);
	add_resolution(port_settings.width, port_settings.height);
	qsort(resolutions, (size_t)resolution_count, sizeof(resolutions[0]), compare_sizes);
}

static int resolution_index(void)
{
	for (int index = 0; index < resolution_count; index++)
		if (resolutions[index].width == port_settings.width && resolutions[index].height == port_settings.height)
			return index;
	return 0;
}

/* ---- the pages' rows ---- */

static int rows_of(page_kind kind)
{
	return kind == PAGE_MAIN ? main_count : kind == PAGE_GAME ? (int)GAME_ROWS : kind == PAGE_GRAPHICS ? (int)GRAPHICS_ROWS
		: kind == PAGE_SOUND ? (int)SOUND_ROWS : kind == PAGE_MUSIC ? (int)MUSIC_ROWS : (int)CONTROLS_ROWS;
}

static void open_page(page_kind kind, int first_row)
{
	page = kind;
	row = first_row;
	column = 0;
	waiting = false;
	configuring = CONFIGURE_OFF;
	if (kind == PAGE_GRAPHICS)
		find_resolutions();
	if (kind == PAGE_MUSIC)
		soundtrack_rescan();    /* (the folder's files as they are now) */
}

/* The first page's row of 'kind' (its place among those shown) */
static int main_row(int kind)
{
	for (int index = 0; index < main_count; index++)
		if (main_shown[index] == kind)
			return index;
	return 0;
}

static void back(void)
{
	if (page == PAGE_MAIN)
		leaving = true;
	else if (page == PAGE_MUSIC)
		open_page(PAGE_SOUND, SOUND_MUSIC);
	else
		open_page(PAGE_MAIN, main_row(page == PAGE_GAME ? MAIN_GAME : page == PAGE_GRAPHICS ? MAIN_GRAPHICS
			: page == PAGE_SOUND ? MAIN_SOUND : MAIN_PLAYER1 + player));
}

/* PLAYER N takes the game controller at 'index': chosen by what it is, and given up by the other if it had chosen it
   (who then takes whichever is free) */
static void choose_gamepad(int index)
{
	char id[GAMEPAD_ID_SIZE];

	controls_pad_id(index, id, sizeof(id));
	if (port_settings.gamepad[1 - player] == GAMEPAD_CHOSEN && !strcmp(port_settings.gamepad_id[1 - player], id))
		port_settings.gamepad[1 - player] = GAMEPAD_AUTO;
	port_settings.gamepad[player] = GAMEPAD_CHOSEN;
	SDL_strlcpy(port_settings.gamepad_id[player], id, sizeof(port_settings.gamepad_id[player]));
}

/* The gamepad PLAYER N takes, one step on: Auto, None, then each plugged in */
static void step_gamepad(int step)
{
	const int count = controls_pad_count() + 2;
	const int gamepad = port_settings.gamepad[player];
	/* Auto 0, None 1, the game controllers from 2 (a chosen one not plugged in: as None) */
	const int chosen = gamepad == GAMEPAD_CHOSEN ? controls_pad_find(port_settings.gamepad_id[player]) : -1;
	int place = gamepad == GAMEPAD_AUTO ? 0 : chosen >= 0 ? chosen + 2 : 1;

	place = (place + step + count) % count;
	if (place >= 2)
		choose_gamepad(place - 2);
	else
		port_settings.gamepad[player] = place == 0 ? GAMEPAD_AUTO : GAMEPAD_NONE;
	changed = true;
}

/* A graphics option one step on (left -1, right or Enter 1) */
static void step_graphics(int step)
{
	switch (row)
	{
	case GRAPHICS_DISPLAY:
		port_settings.display = (display_mode)((port_settings.display + step + DISPLAY_MODES) % DISPLAY_MODES);
		break;
	case GRAPHICS_RESOLUTION:
		if (port_settings.display == DISPLAY_BORDERLESS || !resolution_count)
			return;
		{
			const int index = (resolution_index() + step + resolution_count) % resolution_count;

			port_settings.width = resolutions[index].width;
			port_settings.height = resolutions[index].height;
		}
		break;
	case GRAPHICS_ASPECT:
		port_settings.aspect = (aspect_kind)((port_settings.aspect + step + ASPECTS) % ASPECTS);
		break;
	case GRAPHICS_INTEGER:
		if (port_settings.aspect == ASPECT_FILL)
			return;
		port_settings.integer_scale = !port_settings.integer_scale;
		break;
	case GRAPHICS_RENDERER:
		port_settings.renderer = (display_kind)((port_settings.renderer + step + DISPLAY_KINDS) % DISPLAY_KINDS);
		changed = true;
		return;    /* (from the next start: the window is made for its backend) */
	case GRAPHICS_SHADER:
		port_settings.shader = (display_shader)((port_settings.shader + step + DISPLAY_SHADERS) % DISPLAY_SHADERS);
		display_settings(port_settings.shader, port_settings.present);
		changed = true;
		return;    /* (the window's size and mode are not this option's: they stay as they are) */
	case GRAPHICS_PRESENT:
		port_settings.present = (display_present_mode)((port_settings.present + step + DISPLAY_PRESENTS)
			% DISPLAY_PRESENTS);
		display_settings(port_settings.shader, port_settings.present);
		changed = true;
		return;
	case GRAPHICS_FONT:
		port_settings.menu_font = (menu_font_kind)((port_settings.menu_font + step + MENU_FONTS) % MENU_FONTS);
		frontend_load_fonts();
		changed = true;
		return;
	case GRAPHICS_STAGE_FIXES:
		port_settings.stage_fixes = !port_settings.stage_fixes;
		video_stage_fixes(port_settings.stage_fixes);
		changed = true;
		return;
	default:
		return;
	}
	changed = true;
	frontend_apply_display();
}

/* A game option one step on (the game's own settings, which the window keeps: modes.c writes them) */
static void step_game(int step)
{
	if (row == GAME_TURBO)
		port_settings.turbo = (port_settings.turbo + step + TURBOS) % TURBOS;
	else if (row == GAME_DIFFICULTY)
		port_settings.difficulty = (port_settings.difficulty + step + DIFFICULTIES) % DIFFICULTIES;
	else if (row == GAME_AI_REACTION)
		port_settings.ai_reaction_delay = (port_settings.ai_reaction_delay + step * 5 + 25) % 25;
	else if (row == GAME_TIMING)
		port_settings.arcade_timing = !port_settings.arcade_timing;
	else if (row == GAME_FRAME_DELAY)
		port_settings.reduced_frame_delay = !port_settings.reduced_frame_delay;
	else if (row == GAME_RUNAHEAD)
		port_settings.runahead = (port_settings.runahead + step + 3) % 3;
	else if (row == GAME_COUNTDOWN)
		port_settings.replay_countdown = (port_settings.replay_countdown + step + 11) % 11;
	else if (row == GAME_SELECT_TIME)
		port_settings.long_select_time = !port_settings.long_select_time;
	else if (row == GAME_BOOT)
		port_settings.skip_boot = !port_settings.skip_boot;
	else if (row == GAME_LADDER)
		port_settings.random_ladder = !port_settings.random_ladder;
	else if (row == GAME_SHADOW_PROFILE)
	{
		/* (the profiles there are, in their order) */
		char names[SHADOW_PROFILES_MOST][SHADOW_PROFILE_SIZE];
		const int count = shadow_profiles(names, SHADOW_PROFILES_MOST);
		char *chosen = port_settings.shadow_profile;
		const int own = 0;
		int at = 0;

		for (int index = 0; index < count; index++)
			if (!strcmp(names[index], chosen))
				at = index + own;
		at = (at + step + count + own) % (count + own);
		if (at < own)
			chosen[0] = '\0';
		else
			snprintf(chosen, SHADOW_PROFILE_SIZE, "%s", names[at - own]);
	}
	else if (row == GAME_SHADOW_REACTION)
		port_settings.shadow_reaction = (port_settings.shadow_reaction + step * 4 + 32) % 32;
	else if (row == GAME_SHADOW_SURPRISE)
		port_settings.shadow_surprise = (port_settings.shadow_surprise + step * 10 + 110) % 110;
	else if (row == GAME_SHADOW_READOUT)
		port_settings.shadow_readout = !port_settings.shadow_readout;
	else if (row == GAME_UPDATES)
		port_settings.update_check = !port_settings.update_check;
	else
		return;
	changed = true;
}

/* The sound's board one step on (there are two): only a build with both can change it */
static void step_sound(void)
{
	if (row == SOUND_ATTRACT)
	{
		port_settings.attract_sound = !port_settings.attract_sound;    /* (modes.c writes it after every frame) */
		changed = true;
		return;
	}
#ifdef SSF2T_SOUND_BOARDS
	port_settings.sound = port_settings.sound == SOUND_SEQUENCER ? SOUND_TIMED_BOARD : SOUND_SEQUENCER;
	changed = true;
#endif
}

/* ---- Music ---- */

/* A stage's music as the page cycles it: 0 Original, 1 Random, then the folder's files in order; -1 a random list of
   music.ini's own, -2 a file that is not in the folder (each kept until the row is changed) */
static int stage_choice(int stage)
{
	const soundtrack_stage &choice = soundtrack.stages[stage];
	const std::vector<std::string> &files = soundtrack_files();

	if (choice.kind == SOUNDTRACK_STAGE_ORIGINAL)
		return 0;
	if (choice.kind == SOUNDTRACK_STAGE_RANDOM)
		return choice.files.empty() ? 1 : -1;
	for (size_t at = 0; at < files.size(); at++)
		if (!choice.files.empty() && files[at] == choice.files[0])
			return 2 + (int)at;
	return -2;
}

static void step_music(int step)
{
	if (row == MUSIC_MODE)
		soundtrack.mode = (soundtrack_mode)(soundtrack.mode == SOUNDTRACK_ORIGINAL ? (step > 0 ? SOUNDTRACK_CUSTOM : SOUNDTRACK_MUTE)
			: soundtrack.mode == SOUNDTRACK_CUSTOM ? (step > 0 ? SOUNDTRACK_MUTE : SOUNDTRACK_ORIGINAL)
			: (step > 0 ? SOUNDTRACK_ORIGINAL : SOUNDTRACK_CUSTOM));
	else if (row == MUSIC_ON_ERROR)
		soundtrack.error_mutes = !soundtrack.error_mutes;
	else if (row == MUSIC_VOLUME)
		soundtrack.volume = SDL_clamp(soundtrack.volume / 10 * 10 + 10 * step, 0, 200);
	else if (row >= MUSIC_FIRST_STAGE && row < MUSIC_RESCAN)
	{
		const int stage = row - MUSIC_FIRST_STAGE;
		const std::vector<std::string> &files = soundtrack_files();
		const int count = 2 + (int)files.size();
		int at = stage_choice(stage);
		/* (a list of music.ini's own or a missing file: from Random, or Original) */
		at = at == -1 ? 1 : at == -2 ? 0 : at;
		at = (at + step + count) % count;
		soundtrack_stage &choice = soundtrack.stages[stage];
		choice.files.clear();
		choice.kind = at == 0 ? SOUNDTRACK_STAGE_ORIGINAL : at == 1 ? SOUNDTRACK_STAGE_RANDOM : SOUNDTRACK_STAGE_FILE;
		if (at >= 2)
			choice.files.push_back(files[(size_t)(at - 2)]);
	}
	else
		return;
	music_changed = true;
	soundtrack_changed();
}

/* ---- Configure ---- */

static void configure_start(void)
{
	memcpy(configure_saved, port_settings.bindings, sizeof(configure_saved));
	memcpy(configure_saved_gamepad, port_settings.gamepad, sizeof(configure_saved_gamepad));
	memcpy(configure_saved_id, port_settings.gamepad_id, sizeof(configure_saved_id));
	configuring = CONFIGURE_DEVICE;
	configure_axis = -1;
	controls_menu_reset();
}

/* Reset (or Escape, or Guide): the controls as they were before Configure */
static void configure_reset(void)
{
	memcpy(port_settings.bindings, configure_saved, sizeof(configure_saved));
	memcpy(port_settings.gamepad, configure_saved_gamepad, sizeof(configure_saved_gamepad));
	memcpy(port_settings.gamepad_id, configure_saved_id, sizeof(configure_saved_id));
	configuring = CONFIGURE_OFF;
	controls_menu_reset();    /* (what is held now is not the menus') */
}

static void configure_accept(void)
{
	configuring = CONFIGURE_OFF;
	changed = true;
	controls_menu_reset();
}

/* The device the first input came from: its column of this player's controls cleared, to be filled in turn */
static void configure_device(bool keyboard, SDL_JoystickID pad)
{
	configure_keyboard = keyboard;
	configure_pad = pad;
	if (!keyboard)
	{
		/* this player takes the game controller, by what it is (the other, on Auto, then passes it over) */
		const int index = controls_pad_index(pad);

		if (index < 0)
			return;
		choose_gamepad(index);
	}
	for (int action = 0; action < ACTIONS; action++)
		if (keyboard)
			port_settings.bindings[player][action].key = SDL_SCANCODE_UNKNOWN;
		else
			port_settings.bindings[player][action].pad = PAD_UNBOUND;
	configure_action = 0;
	configuring = CONFIGURE_CONTROLS;
}

static void configure_next(void)
{
	if (++configure_action < ACTIONS)
		return;
	configuring = CONFIGURE_KEEP;
	configure_choice = 0;
	controls_menu_reset();    /* (the input that bound the last control is still down) */
}

/* The waiting control takes the key: one this player's earlier controls have is passed over (pressed twice) */
static void configure_key(SDL_Scancode key)
{
	for (int action = 0; action < configure_action; action++)
		if (port_settings.bindings[player][action].key == (int)key)
			return;
	for (int each = 0; each < ACTIONS; each++)
		if (port_settings.bindings[1 - player][each].key == (int)key)
			port_settings.bindings[1 - player][each].key = SDL_SCANCODE_UNKNOWN;    /* (one key is one player's) */
	port_settings.bindings[player][configure_action].key = key;
	configure_next();
}

static void configure_input(int input)
{
	for (int action = 0; action < configure_action; action++)
		if (port_settings.bindings[player][action].pad == input)
			return;
	port_settings.bindings[player][configure_action].pad = input;
	configure_next();
}

/* An event while Configure waits for an input: true if it was Configure's. Start, Select and the rest are
   inputs like any other here: only Escape (or Guide) leaves, putting the controls back */
static bool configure_event(const SDL_Event *event)
{
	if (configuring != CONFIGURE_DEVICE && configuring != CONFIGURE_CONTROLS)
		return false;
	switch (event->type)
	{
	case SDL_KEYDOWN:
		if (event->key.repeat)
			break;
		if (event->key.keysym.sym == SDLK_ESCAPE)
			configure_reset();
		else if (configuring == CONFIGURE_DEVICE)
			configure_device(true, 0);
		else if (configure_keyboard && event->key.keysym.scancode != SDL_SCANCODE_UNKNOWN)
			configure_key(event->key.keysym.scancode);
		break;
	case SDL_CONTROLLERBUTTONDOWN:
		if (event->cbutton.button == SDL_CONTROLLER_BUTTON_GUIDE)
			configure_reset();
		else if (configuring == CONFIGURE_DEVICE)
			configure_device(false, event->cbutton.which);
		else if (!configure_keyboard && event->cbutton.which == configure_pad)
			configure_input(event->cbutton.button);
		break;
	case SDL_CONTROLLERAXISMOTION:
	{
		const int axis = event->caxis.axis, value = event->caxis.value;

		if (axis == configure_axis)
		{
			if (abs(value) < AXIS_RESTS)
				configure_axis = -1;
			break;
		}
		/* (the device is said by a button: a stick or trigger may move by itself) */
		if (abs(value) < AXIS_BINDS || configuring == CONFIGURE_DEVICE)
			break;
		if (!configure_keyboard && event->caxis.which == configure_pad)
		{
			configure_axis = axis;
			configure_input(PAD_AXIS_HALF(axis, value < 0));
		}
		break;
	}
	default:
		break;
	}
	return true;
}

/* Accept or Reset, chosen */
static void configure_keep(void)
{
	if (configure_choice == 0)
		configure_accept();
	else
		configure_reset();
}

static void choose(void)
{
	switch (page)
	{
	case PAGE_MAIN:
	{
		const int kind = main_shown[row];

		if (kind == MAIN_RESUME)
			leaving = true;
		else if (kind == MAIN_RESTART || kind == MAIN_TITLE)
		{
			result = kind == MAIN_RESTART ? OPTIONS_RESTART : OPTIONS_TITLE;
			leaving = true;
		}
		else if (kind == MAIN_GAME)
			open_page(PAGE_GAME, 0);
		else if (kind == MAIN_GRAPHICS)
			open_page(PAGE_GRAPHICS, 0);
		else if (kind == MAIN_SOUND)
			open_page(PAGE_SOUND, 0);
		else if (kind == MAIN_PLAYER1 || kind == MAIN_PLAYER2)
		{
			player = kind - MAIN_PLAYER1;
			open_page(PAGE_CONTROLS, CONTROLS_CONFIGURE);
		}
		else if (kind == MAIN_QUIT)
			quitting = true;
		break;
	}
	case PAGE_GAME:
		if (row == GAME_BACK)
			back();
		else
			step_game(1);
		break;
	case PAGE_GRAPHICS:
		if (row == GRAPHICS_BACK)
			back();
		else
			step_graphics(1);
		break;
	case PAGE_SOUND:
		if (row == SOUND_BACK)
			back();
		else if (row == SOUND_MUSIC)
			open_page(PAGE_MUSIC, MUSIC_MODE);
		else
			step_sound();
		break;
	case PAGE_MUSIC:
		if (row == MUSIC_BACK)
			back();
		else if (row == MUSIC_RESCAN)
			soundtrack_rescan();
		else
			step_music(1);
		break;
	case PAGE_CONTROLS:
		if (row == CONTROLS_CONFIGURE)
			configure_start();
		else if (row == CONTROLS_GAMEPAD)
			step_gamepad(1);
		else if (row == CONTROLS_DEFAULTS)
		{
			settings_default_controls(&port_settings, player);
			changed = true;
		}
		else if (row == CONTROLS_BACK)
			back();
		else
			waiting = true;
		break;
	}
}

static void sideways(int step)
{
	if (page == PAGE_GAME)
		step_game(step);
	else if (page == PAGE_GRAPHICS)
		step_graphics(step);
	else if (page == PAGE_SOUND && (row == SOUND_BOARD || row == SOUND_ATTRACT))
		step_sound();
	else if (page == PAGE_MUSIC && row < MUSIC_RESCAN)
		step_music(step);
	else if (page == PAGE_CONTROLS && row == CONTROLS_GAMEPAD)
		step_gamepad(step);
	else if (page == PAGE_CONTROLS && row >= CONTROLS_FIRST && row < CONTROLS_DEFAULTS)
		column = !column;
}

static void unbind(void)
{
	binding *bound;

	if (page != PAGE_CONTROLS || row < CONTROLS_FIRST || row >= CONTROLS_DEFAULTS)
		return;
	bound = &port_settings.bindings[player][row - CONTROLS_FIRST];
	if (column == 0)
		bound->key = SDL_SCANCODE_UNKNOWN;
	else
		bound->pad = PAD_UNBOUND;
	changed = true;
}

/* The key the control waits for: taken from any other control that has it */
static void bind_key(SDL_Scancode key)
{
	const int action = row - CONTROLS_FIRST;

	for (int other = 0; other < PLAYERS; other++)
		for (int each = 0; each < ACTIONS; each++)
			if (port_settings.bindings[other][each].key == (int)key)
				port_settings.bindings[other][each].key = SDL_SCANCODE_UNKNOWN;
	port_settings.bindings[player][action].key = key;
	waiting = false;
	changed = true;
}

/* The gamepad's input the control waits for: taken from the player's other controls */
static void bind_pad(int input)
{
	const int action = row - CONTROLS_FIRST;

	for (int each = 0; each < ACTIONS; each++)
		if (port_settings.bindings[player][each].pad == input)
			port_settings.bindings[player][each].pad = PAD_UNBOUND;
	port_settings.bindings[player][action].pad = input;
	waiting = false;
	changed = true;
}

static void move(int step)
{
	const int rows = rows_of(page);

	row = (row + step + rows) % rows;
}

/* ---- the events ---- */

static void key_down(const SDL_KeyboardEvent *key)
{
	const SDL_Keycode code = key->keysym.sym;

	if (configuring == CONFIGURE_KEEP)
	{
		if (key->repeat)
			return;
		if (code == SDLK_ESCAPE)
			configure_reset();
		else if (code == SDLK_UP || code == SDLK_DOWN || code == SDLK_LEFT || code == SDLK_RIGHT)
			configure_choice = !configure_choice;
		else if (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_SPACE)
			configure_keep();
		return;
	}
	if (waiting)
	{
		if (key->repeat)
			return;
		if (code == SDLK_ESCAPE)
			waiting = false;
		else if (column == 0 && key->keysym.scancode != SDL_SCANCODE_UNKNOWN)
			bind_key(key->keysym.scancode);
		return;
	}
	if (code == SDLK_F11 || (code == SDLK_RETURN && (key->keysym.mod & KMOD_ALT)))
	{
		frontend_toggle_full_screen();
		changed = true;
		return;
	}
	switch (code)
	{
	case SDLK_UP: move(-1); break;
	case SDLK_DOWN: move(1); break;
	case SDLK_LEFT: sideways(-1); break;
	case SDLK_RIGHT: sideways(1); break;
	case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE:
		if (!key->repeat)
			choose();
		break;
	case SDLK_ESCAPE: case SDLK_BACKSPACE:
		if (!key->repeat)
		{
			if (code == SDLK_BACKSPACE && page == PAGE_CONTROLS && row >= CONTROLS_FIRST && row < CONTROLS_DEFAULTS)
				unbind();
			else
				back();
		}
		break;
	case SDLK_F1:
		if (!key->repeat)
			leaving = true;
		break;
	case SDLK_DELETE:
		unbind();
		break;
	default:
		break;
	}
}

static void button_down(SDL_GameControllerButton button)
{
	if (configuring == CONFIGURE_KEEP)
	{
		if (button == SDL_CONTROLLER_BUTTON_GUIDE)
			configure_reset();
		return;    /* (the rest by the players' bindings, the new ones: menu_actions) */
	}
	if (waiting)
	{
		if (button == SDL_CONTROLLER_BUTTON_GUIDE)
			waiting = false;
		else if (column == 1)
			bind_pad((int)button);
		return;
	}
	/* (the rest by the players' bindings: menu_actions) */
	if (button == SDL_CONTROLLER_BUTTON_GUIDE)
		leaving = true;
}

/* The game controllers' actions (controls.h: by each player's bindings, a fightstick's too) */
static void menu_actions(void)
{
	unsigned actions;

	if (configuring == CONFIGURE_KEEP)
	{
		/* Accept or Reset: the directions move between them, Cross or A chooses; Start and Select do
		   not close the screen here */
		actions = controls_menu_actions();
		if (actions & (MENU_UP | MENU_DOWN | MENU_LEFT | MENU_RIGHT))
			configure_choice = !configure_choice;
		if (actions & MENU_CHOOSE)
			configure_keep();
		return;
	}
	if (waiting || configuring != CONFIGURE_OFF)
	{
		controls_menu_reset();    /* (what is pressed now is to be bound, not taken) */
		return;
	}
	actions = controls_menu_actions();
	if (actions & MENU_UP)
		move(-1);
	if (actions & MENU_DOWN)
		move(1);
	if (actions & MENU_LEFT)
		sideways(-1);
	if (actions & MENU_RIGHT)
		sideways(1);
	if (actions & MENU_CHOOSE)
		choose();
	else if (actions & MENU_BACK)
		back();
	else if (actions & MENU_OTHER)
		unbind();
	else if (actions & MENU_START)
		leaving = true;
}

static void axis_moved(SDL_GameControllerAxis axis, int value)
{
	if (waiting && column == 1 && abs(value) >= AXIS_BINDS)
		bind_pad(PAD_AXIS_HALF(axis, value < 0));
}

static void handle(const SDL_Event *event)
{
	controls_event(event);
	if (configure_event(event))
		return;
	switch (event->type)
	{
	case SDL_QUIT:
		quitting = true;
		break;
	case SDL_KEYDOWN:
		key_down(&event->key);
		break;
	case SDL_CONTROLLERBUTTONDOWN:
		button_down((SDL_GameControllerButton)event->cbutton.button);
		break;
	case SDL_CONTROLLERAXISMOTION:
		axis_moved((SDL_GameControllerAxis)event->caxis.axis, event->caxis.value);
		break;
	default:
		break;
	}
}

/* ---- the drawing ---- */

typedef struct
{
	int scale, line, top, left, width;    /* the letters' scale, a row's height, the first row's top, the panel */
	int out_width, out_height;
} layout;

/* A page of 'rows' rows, 'width' of the font's pixels wide: its letters as large as it fits */
static layout lay_out(int rows, int width)
{
	layout place;
	const int lines = rows + 5;    /* the title, a gap, the rows, a gap, the hint */

	display_output_size(&place.out_width, &place.out_height);
	place.scale = SDL_max(1, SDL_min(place.out_height / (lines * 20), place.out_width / (width + 40)));
	place.line = 20 * place.scale;
	place.width = SDL_min(place.out_width - 16 * place.scale, width * place.scale);
	place.left = (place.out_width - place.width) / 2;
	place.top = (place.out_height - lines * place.line) / 2 + 2 * place.line;
	return place;
}

static void text(const layout *place, const char *line, int x, int y, SDL_Color colour)
{
	letters_draw_at(&frontend_font, line, x, y, place->scale, colour);
}

static void centred(const layout *place, const char *line, int y, SDL_Color colour)
{
	letters_draw(&frontend_font, line, y, place->scale, colour, place->out_width);
}

/* A page's title, in the title's letters (the game's name entry font, with the game's letters) */
static void title(const layout *place, const char *line)
{
	static const SDL_Color white = { 255, 255, 255, 255 };
	letters_draw(&frontend_title_font, line, place->top - 2 * place->line, place->scale, white, place->out_width);
}

/* A cell's dark box behind what is chosen in it */
static void mark(const layout *place, int x, int y, int width)
{
	const SDL_Rect box = { x - 4 * place->scale, y - 2 * place->scale, width + 8 * place->scale, place->line };

	const SDL_Color colour = { 60, 60, 90, 255 };

	display_fill(box, colour);
}

/* A row of a name and its value: "< value >" when it is chosen */
static void option_row(const layout *place, int index, const char *name, const char *value, bool usable,
	int value_percent)
{
	const int y = place->top + index * place->line;
	const bool here = index == row;
	char shown[160];

	text(place, name, place->left, y, !usable ? dim : here ? chosen : normal);
	snprintf(shown, sizeof(shown), here && usable ? "< %s >" : "%s", value);
	text(place, shown, place->left + place->width * value_percent / 100, y, !usable ? dim : here ? chosen : normal);
}

static void plain_row(const layout *place, int index, const char *name)
{
	centred(place, name, place->top + index * place->line, index == row ? chosen : normal);
}

static void draw_main(void)
{
	static const char *const names[MAIN_ROWS] = { "Resume", "Restart", "Exit to main menu", "Game", "Graphics", "Sound",
		"Player 1 controls", "Player 2 controls", "Quit" };
	const layout place = lay_out(main_count, 400);
	const int kind = main_shown[row];

	title(&place, "OPTIONS");
	for (int index = 0; index < main_count; index++)
		plain_row(&place, index, names[main_shown[index]]);
	centred(&place, kind == MAIN_RESTART ? "Arcade Mode from the start: the character select again"
		: kind == MAIN_TITLE ? "The game ended: back to the title menu"
		: "Escape or Start goes back to the game", place.top + (main_count + 1) * place.line, dim);
}

static void draw_game(void)
{
	const layout place = lay_out(GAME_ROWS + 1, 500);

	title(&place, "GAME");
	option_row(&place, GAME_TURBO, "Turbo", settings_turbo_name(port_settings.turbo), true, 45);
	option_row(&place, GAME_DIFFICULTY, "Difficulty", settings_difficulty_name(port_settings.difficulty), true, 45);
	char reaction[16];
	snprintf(reaction, sizeof(reaction), "%d frames", port_settings.ai_reaction_delay);
	option_row(&place, GAME_AI_REACTION, "AI reaction delay", port_settings.ai_reaction_delay ? reaction : "Off", true,
		45);
	option_row(&place, GAME_TIMING, "Timing", settings_timing_name(port_settings.arcade_timing), true, 45);
	option_row(&place, GAME_FRAME_DELAY, "Frame delay", port_settings.reduced_frame_delay ? "Reduced" : "Original", true,
		45);
	option_row(&place, GAME_RUNAHEAD, "Run-ahead", port_settings.runahead == 0 ? "Off"
		: port_settings.runahead == 1 ? "1 frame" : "2 frames", true, 45);
	char countdown[16];
	snprintf(countdown, sizeof(countdown), port_settings.replay_countdown == 1 ? "%d second" : "%d seconds",
		port_settings.replay_countdown);
	option_row(&place, GAME_COUNTDOWN, "Takeover countdown", port_settings.replay_countdown ? countdown : "None", true,
		45);
	option_row(&place, GAME_SELECT_TIME, "Select time", port_settings.long_select_time ? "60 seconds" : "Original",
		true, 45);
	option_row(&place, GAME_BOOT, "Boot screens", port_settings.skip_boot ? "Skip" : "Show", true, 45);
	option_row(&place, GAME_LADDER, "Arcade order", port_settings.random_ladder ? "Random" : "Original", true, 45);
	option_row(&place, GAME_SHADOW_PROFILE, "Shadow profile", port_settings.shadow_profile, true, 45);
	char shadow_reaction[24], shadow_surprise[24];
	snprintf(shadow_reaction, sizeof(shadow_reaction), "%d frames", port_settings.shadow_reaction);
	snprintf(shadow_surprise, sizeof(shadow_surprise), "%d%%", port_settings.shadow_surprise);
	option_row(&place, GAME_SHADOW_REACTION, "Shadow reaction", shadow_reaction, true, 45);
	option_row(&place, GAME_SHADOW_SURPRISE, "Shadow surprise", shadow_surprise, true, 45);
	option_row(&place, GAME_SHADOW_READOUT, "Shadow readout", port_settings.shadow_readout ? "On" : "Off", true, 45);
	option_row(&place, GAME_UPDATES, "Check for updates", port_settings.update_check ? "On" : "Off", true, 45);
	plain_row(&place, GAME_BACK, "Back");
	centred(&place, row == GAME_TURBO ? "The speed: from the next match (Free select: the players choose it)"
		: row == GAME_DIFFICULTY ? "The computer's strength"
		: row == GAME_AI_REACTION ? "Offline: the computer sees attacks, projectiles and jumps that many frames late"
		: row == GAME_TIMING ? "Arcade: the CPU's own pace, which Turbo and the slowdown need"
		: row == GAME_FRAME_DELAY ? "Reduced: each frame shown one frame sooner (online: the host's)"
		: row == GAME_RUNAHEAD ? "Offline: the frames ahead shown, 1 or 2 less lag (with Reduced frame delay too)"
		: row == GAME_COUNTDOWN ? "Replays: the seconds before a player takes over a side"
		: row == GAME_SELECT_TIME ? "60 seconds: longer to choose a character, the game's 25 else (online: the host's)"
		: row == GAME_BOOT ? "Skip: the checks and the warning unseen, straight to the attract"
		: row == GAME_LADDER ? "Random: the first eight opponents at random, no mirror match; then the bosses"
		: row == GAME_SHADOW_PROFILE ? "What your play is learnt into: a folder under shadow (copy a friend's there to fight it)"
		: row == GAME_SHADOW_REACTION ? "How late the Shadow sees what the opponent does (8 is a person's; a profile.ini may say)"
		: row == GAME_SHADOW_SURPRISE ? "How often it does something other than its best choice, not to be read"
		: row == GAME_SHADOW_READOUT ? "Over the match: what the Shadow chose, from how many situations, and why"
		: row == GAME_UPDATES ? "Once a day, GitHub asked for the latest release: a newer one shown on the title menu"
		: "Free play is always on",
		place.top + (GAME_ROWS + 1) * place.line, dim);
}

static void draw_graphics(void)
{
	const layout place = lay_out(GRAPHICS_ROWS, 500);
	const bool borderless = port_settings.display == DISPLAY_BORDERLESS;
	char resolution[32];

	if (borderless)
		snprintf(resolution, sizeof(resolution), "Desktop");
	else
		snprintf(resolution, sizeof(resolution), "%d x %d", port_settings.width, port_settings.height);
	title(&place, "GRAPHICS");
	option_row(&place, GRAPHICS_DISPLAY, "Display mode", settings_display_name(port_settings.display), true, 50);
	option_row(&place, GRAPHICS_RESOLUTION, port_settings.display == DISPLAY_WINDOWED ? "Window size" : "Resolution",
		resolution, !borderless, 50);
	option_row(&place, GRAPHICS_ASPECT, "Aspect ratio", settings_aspect_name(port_settings.aspect), true, 50);
	option_row(&place, GRAPHICS_INTEGER, "Integer scaling", port_settings.integer_scale ? "On" : "Off",
		port_settings.aspect != ASPECT_FILL, 50);
	option_row(&place, GRAPHICS_RENDERER, "Renderer", display_kind_name(port_settings.renderer), true, 50);
	/* (SDL's renderer has the sharp and nearest passes; the presenting is Vulkan's) */
	const bool vulkan = display_kind_open() == DISPLAY_VULKAN;
	option_row(&place, GRAPHICS_SHADER, "Shader", display_shader_name(port_settings.shader),
		vulkan || port_settings.shader <= DISPLAY_NEAREST, 50);
	option_row(&place, GRAPHICS_PRESENT, "Presenting", display_present_name(port_settings.present), vulkan, 50);
	option_row(&place, GRAPHICS_FONT, "Menu font", settings_menu_font_name(port_settings.menu_font), true, 50);
	option_row(&place, GRAPHICS_STAGE_FIXES, "Stage fixes", port_settings.stage_fixes ? "On" : "Off", true, 50);
	plain_row(&place, GRAPHICS_BACK, "Back");
	char hint[96];
	if (row == GRAPHICS_RENDERER)
		snprintf(hint, sizeof(hint), "From the next start (now: %s)", display_kind_name(display_kind_open()));
	else if (row == GRAPHICS_SHADER && !vulkan)
		snprintf(hint, sizeof(hint), "Scanlines, CRT, Jinc2 and MMPX need the Vulkan renderer");
	else if (row == GRAPHICS_INTEGER)
		snprintf(hint, sizeof(hint), port_settings.aspect == ASPECT_FILL ? "Not with Fill"
			: port_settings.aspect == ASPECT_PIXELS ? "A whole number of times 384 x 224: every pixel the same size"
			: "A whole number of times the 224 lines: every line the same height");
	else if (row == GRAPHICS_ASPECT)
		snprintf(hint, sizeof(hint), port_settings.aspect == ASPECT_STRETCH ? "Stretched across a wide screen"
			: port_settings.aspect == ASPECT_FILL ? "The whole window, whatever its shape"
			: port_settings.aspect == ASPECT_PIXELS ? "The board's pixels square" : "The arcade monitor's shape");
	else if (row == GRAPHICS_FONT)
		snprintf(hint, sizeof(hint), port_settings.menu_font == MENU_FONT_GAME ? "The arcade's own letters"
			: "The window's own letters");
	else if (row == GRAPHICS_STAGE_FIXES)
		snprintf(hint, sizeof(hint), port_settings.stage_fixes ? "Ryu's stage: the navy blocks at its corners filled in"
			: "The stages as the arcade draws them");
	else if (row == GRAPHICS_PRESENT)
		snprintf(hint, sizeof(hint), vulkan ? "Low latency: no waiting for the screen, no tearing"
			: "Presenting is the Vulkan renderer's");
	else
		snprintf(hint, sizeof(hint), "Left and right change an option");
	centred(&place, hint, place.top + (GRAPHICS_ROWS + 1) * place.line, dim);
}

static void draw_sound(void)
{
	const layout place = lay_out(SOUND_ROWS + 1, 500);
#ifdef SSF2T_SOUND_BOARDS
	const bool usable = true, waits = port_settings.sound != sound_board_chosen();
#else
	const bool usable = false, waits = false;    /* (the reference's Z80: the sound program is not in this build) */
#endif

	title(&place, "SOUND");
	option_row(&place, SOUND_BOARD, "Sound board", settings_sound_name(port_settings.sound), usable, 45);
	option_row(&place, SOUND_ATTRACT, "Attract sound", port_settings.attract_sound ? "On" : "Off", true, 45);
	option_row(&place, SOUND_MUSIC, "Music", soundtrack.mode == SOUNDTRACK_CUSTOM ? "Custom"
		: soundtrack.mode == SOUNDTRACK_MUTE ? "Mute" : "Original", true, 45);
	plain_row(&place, SOUND_BACK, "Back");
	centred(&place, row == SOUND_ATTRACT ? "The attract's sound effects and music"
		: row == SOUND_MUSIC ? "The stages' music from your own files, or none of the game's"
		: waits ? "Takes effect at the next start" : "Left and right change it",
		place.top + (SOUND_ROWS + 1) * place.line, waits ? chosen : dim);
}

/* 'line' cut to fit 'width' pixels, "..." at its end where it was cut */
static std::string fitted(const layout *place, std::string line, int width)
{
	if (letters_width(&frontend_font, line.c_str(), place->scale) <= width)
		return line;
	while (!line.empty() && letters_width(&frontend_font, (line + "...").c_str(), place->scale) > width)
		line.pop_back();
	return line + "...";
}

static void draw_music(void)
{
	const layout place = lay_out(MUSIC_ROWS + 1, 560);
	const bool custom = soundtrack.mode == SOUNDTRACK_CUSTOM;
	const std::vector<std::string> &files = soundtrack_files();
	const int value_x = place.left + place.width * 40 / 100, value_width = place.width * 60 / 100;
	char line[160];

	title(&place, "MUSIC");
	option_row(&place, MUSIC_MODE, "Mode", custom ? "Custom" : soundtrack.mode == SOUNDTRACK_MUTE ? "Mute" : "Original",
		true, 40);
	option_row(&place, MUSIC_ON_ERROR, "On error", soundtrack.error_mutes ? "Mute" : "Original", custom, 40);
	snprintf(line, sizeof(line), "%d%%", soundtrack.volume);
	option_row(&place, MUSIC_VOLUME, "Music volume", line, custom, 40);
	std::string hint;
	for (int stage = 0; stage < SOUNDTRACK_STAGES; stage++)
	{
		const int index = MUSIC_FIRST_STAGE + stage, choice = stage_choice(stage);
		const soundtrack_stage &chosen_music = soundtrack.stages[stage];
		std::string value;
		if (choice == 0)
			value = "Original";
		else if (choice == 1)
			value = files.empty() ? "Random (no files)" : "Random";
		else if (choice == -1)
		{
			snprintf(line, sizeof(line), "Random (%d files)", (int)chosen_music.files.size());
			value = line;
		}
		else
		{
			const std::string &name = chosen_music.files[0];
			const std::string error = soundtrack_file_error(name);
			value = choice == -2 ? name + " (missing)" : error.empty() ? name : name + " (cannot play)";
		}
		if (index == row)
		{
			/* (the file chosen tried now, and said in full; why it cannot be played if it cannot) */
			if (choice >= 2 || choice == -2)
			{
				const std::string error = soundtrack_check_file(chosen_music.files[0]);
				hint = chosen_music.files[0] + (error.empty() ? "" : ": " + error);
				if (!error.empty() && choice >= 2)
					value = chosen_music.files[0] + " (cannot play)";
			}
			else if (choice == -1)
			{
				hint = "From:";
				for (const std::string &name : chosen_music.files)
					hint += " " + name;
			}
			else if (choice == 1)
				hint = files.empty() ? "No music files in the music folder" : "A file of the music folder's at random";
			else
				hint = "The arcade's music";
		}
		const std::string shown = fitted(&place, index == row && custom ? "< " + value + " >" : value, value_width);
		const int y = place.top + index * place.line;
		const SDL_Color colour = !custom ? dim : index == row ? chosen : normal;
		text(&place, soundtrack_stage_names[stage], place.left, y, colour);
		text(&place, shown.c_str(), value_x, y, colour);
	}
	plain_row(&place, MUSIC_RESCAN, "Look in the music folder again");
	plain_row(&place, MUSIC_BACK, "Back");
	if (row == MUSIC_MODE)
		hint = custom ? "Each stage's music as chosen below" : soundtrack.mode == SOUNDTRACK_MUTE
			? "None of the game's music, anywhere: its sound effects and voices kept" : "The arcade's music";
	else if (row == MUSIC_ON_ERROR)
		hint = "A stage whose file cannot be played: the arcade's music, or none";
	else if (row == MUSIC_VOLUME)
		hint = "How loud your music plays";
	else if (row == MUSIC_RESCAN || row == MUSIC_BACK)
	{
		snprintf(line, sizeof(line), "%d music files in the music folder, beside settings.ini", (int)files.size());
		hint = line;
	}
	centred(&place, fitted(&place, hint, place.out_width - 8 * place.scale).c_str(),
		place.top + (MUSIC_ROWS + 1) * place.line, dim);
}

static void gamepad_text(char *into, size_t size)
{
	const int gamepad = port_settings.gamepad[player], index = controls_player_pad_index(player);

	if (gamepad == GAMEPAD_NONE)
		snprintf(into, size, "None");
	else if (gamepad == GAMEPAD_AUTO)
		snprintf(into, size, index >= 0 ? "Auto (%d: %s)" : "Auto (none free)", index + 1, controls_pad_name(index));
	else if (index >= 0)
		snprintf(into, size, "%d: %s", index + 1, controls_pad_name(index));    /* (two may have one name) */
	else
		snprintf(into, size, "(not plugged in)");
}

static void draw_controls(void)
{
	/* (the columns' names on a line of their own, under the gamepad's) */
	const layout place = lay_out(CONTROLS_ROWS + 1, 520);
	const int key_x = place.left + place.width * 40 / 100, pad_x = place.left + place.width * 70 / 100;
	char line[160];

	const bool binding_now = configuring == CONFIGURE_CONTROLS;
	const char *const press = configuring == CONFIGURE_DEVICE ? "Press any button (or a key)" : NULL;

	snprintf(line, sizeof(line), "PLAYER %d CONTROLS", player + 1);
	title(&place, line);
	centred(&place, press ? press : configuring != CONFIGURE_OFF ? "Configuring" : "Configure",
		place.top + CONTROLS_CONFIGURE * place.line, row == CONTROLS_CONFIGURE || press ? chosen : normal);
	gamepad_text(line, sizeof(line));
	option_row(&place, CONTROLS_GAMEPAD, "Gamepad", line, true, 40);
	text(&place, "Keyboard", key_x, place.top + CONTROLS_FIRST * place.line, dim);
	text(&place, "Gamepad", pad_x, place.top + CONTROLS_FIRST * place.line, dim);
	for (int action = 0; action < ACTIONS; action++)
	{
		const int index = CONTROLS_FIRST + action, y = place.top + (index + 1) * place.line;
		const binding *bound = &port_settings.bindings[player][action];
		/* (while Configure binds: the control waiting is the one marked, in its device's column) */
		const bool here = binding_now ? action == configure_action : configuring == CONFIGURE_OFF && index == row;
		const int marked = binding_now ? (configure_keyboard ? 0 : 1) : column;
		const bool asking = binding_now ? here : here && waiting;
		const char *key = asking && marked == 0 ? "Press a key" : settings_key_name(bound->key);
		const char *pad = asking && marked == 1 ? "Press a button" : settings_pad_name(bound->pad);

		if (here)
			mark(&place, marked == 0 ? key_x : pad_x, y,
				letters_width(&frontend_font, marked == 0 ? key : pad, place.scale));
		text(&place, settings_action_name(action), place.left, y, here ? chosen : normal);
		text(&place, key, key_x, y, here && marked == 0 ? chosen : normal);
		text(&place, pad, pad_x, y, here && marked == 1 ? chosen : normal);
	}
	if (configuring == CONFIGURE_KEEP)
	{
		centred(&place, "Accept", place.top + (CONTROLS_DEFAULTS + 1) * place.line,
			configure_choice == 0 ? chosen : normal);
		centred(&place, "Reset", place.top + (CONTROLS_BACK + 1) * place.line, configure_choice == 1 ? chosen : normal);
	}
	else
	{
		const bool usable = configuring == CONFIGURE_OFF;

		centred(&place, "Reset to defaults", place.top + (CONTROLS_DEFAULTS + 1) * place.line,
			!usable ? dim : row == CONTROLS_DEFAULTS ? chosen : normal);
		centred(&place, "Back", place.top + (CONTROLS_BACK + 1) * place.line,
			!usable ? dim : row == CONTROLS_BACK ? chosen : normal);
	}
	if (binding_now)
		snprintf(line, sizeof(line), "Press %s on the %s (Escape resets)", settings_action_name(configure_action),
			configure_keyboard ? "keyboard" : "controller");
	centred(&place, configuring == CONFIGURE_DEVICE ? "The device pressed is set up in turn (Escape resets)"
		: binding_now ? line
		: configuring == CONFIGURE_KEEP ? "Accept keeps them, Reset or Escape puts back what there was"
		: waiting ? "Escape stops waiting"
		: row == CONTROLS_CONFIGURE ? "Sets every control in turn from one controller (or the keyboard)"
		: "Enter binds, Delete (or Heavy Punch) unbinds",
		place.top + (CONTROLS_ROWS + 2) * place.line, dim);
}

static void draw(void)
{
	int width = 0, height = 0;

	frontend_draw_game();
	display_output_size(&width, &height);
	{
		const SDL_Rect whole = { 0, 0, width, height };
		const SDL_Color shade = { 0, 0, 0, 200 };

		display_fill(whole, shade);
	}
	if (page == PAGE_MAIN)
		draw_main();
	else if (page == PAGE_GAME)
		draw_game();
	else if (page == PAGE_GRAPHICS)
		draw_graphics();
	else if (page == PAGE_SOUND)
		draw_sound();
	else if (page == PAGE_MUSIC)
		draw_music();
	else
		draw_controls();
	frontend_present_menu();
}

options_result options_run(bool restart, bool title)
{
	if (!frontend_font.sheet)
		return OPTIONS_RESUME;    /* (no letters: font.bmp is not beside the executable) */
	main_count = 0;
	for (int kind = 0; kind < MAIN_ROWS; kind++)
		if ((kind != MAIN_RESTART || restart) && (kind != MAIN_TITLE || title))
			main_shown[main_count++] = kind;
	open_page(PAGE_MAIN, main_row(MAIN_RESUME));
	result = OPTIONS_RESUME;
	leaving = quitting = changed = music_changed = false;
	controls_menu_reset();
	while (!leaving && !quitting)
	{
		SDL_Event event;

		draw();
		if (SDL_WaitEventTimeout(&event, 16))
		{
			handle(&event);
			while (!leaving && !quitting && SDL_PollEvent(&event))
				handle(&event);
		}
		if (!leaving && !quitting)
			menu_actions();
	}
	if (changed)
		frontend_save_settings();
	if (music_changed)
	{
		std::string error;
		if (!soundtrack_save(error))
			fprintf(stderr, "music: %s\n", error.c_str());
	}
	return quitting ? OPTIONS_QUIT : result;
}
