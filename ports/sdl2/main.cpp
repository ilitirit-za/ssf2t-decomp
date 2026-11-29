/**
 *    Name:        main.c
 *    Description: the game in a window: SDL2 shows its screen, plays its sound, reads the controls and keeps
 *                 the board's pace, around the decompiled program on the board model
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    Usage: ssf2t [--assets FOLDER | --rom FOLDER or ZIP] [--script FILE [--fast]] [--frames N] [--hashes FILE]
 *                 [--plain | --mode arcade|vs|training|colours] [--screenshot FRAME FILE.bmp]... [--key FRAME KEY]... [--resize FRAME WxH|max]
 *                 [--record BASE]
 *
 *    The 68000 program is the decompiled C (src/) on the board model (cps2/machine.h), as the headless checker
 *    runs it (runtime/src/headless.cpp): this file only wraps it. When each
 *    frame is done (program_frame_done, on the program's own stack) the port reads the controls into the board's
 *    inputs for the next one, queues the frame's sound, shows the frame and waits for its time to pass (the
 *    board's 59.64 frames a second: 8 MHz pixels, 512 a line, 262 lines).
 *
 *    The sound is the decompiled sound program (src/sound) on the board the settings choose (sound/board.h: the
 *    sequencer, the default, or the timed board with the Z80's time), or MAME's Z80 (csound) when src/sound has
 *    not been written. The picture is the game's own video
 *    (game/video.h: the CPS-A/B's tile layers and the CPS2's objects), which draws MAME's frames pixel for pixel.
 *
 *    The ROM set (ssf2t.zip, or a folder of its files): --rom, or 'rom' in the current folder, beside the
 *    executable, or in the folder of the game's own files (SDL's for "ssf2t-decomp/ssf2t"), which also keeps
 *    settings.ini (settings.c) and eeprom.bin (the board's EEPROM: the game's settings and its high scores).
 *
 *    Controls (each bound on the options screen; these are the defaults):
 *      player 1   arrows move; A S D the punches, Z X C the kicks; 1 start, 5 coin
 *      player 2   T F G H move; U I O the punches, J K L the kicks; 2 start, 6 coin
 *      gamepads   D-pad or left stick; X Y RB the punches, A B RT the kicks; Start, Back the coin
 *      Escape, F1 or a gamepad's Guide    the options screen (the game pauses)
 *      F11 or Alt+Enter                   the full screen
 *      F2                                 the board's test switch (the service menu); 9 the service coin
 *      in a training match, player 1's Start           the training panel (the game pauses)
 *    The board is always on free play, and the title screen has the window's menu (modes.c: Arcade Mode, VS
 *    Mode, Training Mode, Options; training.c).
 *    --script plays a control script (cps2/script.h) instead, to its end; --fast runs it without waiting for the
 *    frames' time. --hashes writes each frame's state hash, as the headless checker does; with
 *    --plain (no free play, no menu: the board as the arcade's) they are the headless checker's. The test aids:
 *    --mode chooses a mode as soon as the menu is up, --screenshot writes the window's picture after a frame
 *    (SDL_VIDEODRIVER=offscreen runs it with no window), --key presses a key (by SDL's name) after a frame,
 *    --record writes every frame shown, its picture onto BASE.argb and its sound onto BASE.pcm (footage),
 *    --online-menu opens the Online screen after a frame. A room (netplay_room.h): --host-room, or --join-code CODE
 *    (--spectate to watch only), with --name, --room-port, --no-stun, --no-port-mapping; its test aids --code-file,
 *    --wait-members, --room-matches, --room-local and --room-test-fight. The frames count from the window's start, across the board's restarts, with the paused menus' pictures counted
 *    as frames.
 */
#include "colour_editor.h"
#include "dsp_editor.h"
#include "colours.h"
#include "game/audio_tweaks.h"
#include "game/frame_delay.h"
#include "game/select_time.h"
#include "palette_choice.h"
#include "select_colours.h"
#include "controls.h"
#include "frontend.h"
#include "board_io.h"
#include "modes.h"
#include "netplay_menu.h"
#include "netplay_room.h"
#include "options.h"
#include "settings.h"
#include "training.h"

#include "csound.h"
#include "game/video.h"

#include "cps2/machine.h"
#include "cps2/script.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/program.h"
#include "cps2/pads.h"
#include "game/assets.h"
#include "game/netplay_game.h"
#include "match_rules.h"
#include "game/runner.h"
#include "game/state.h"
#include "netplay/session.h"
#include "netplay/udp_transport.h"

#include <SDL.h>

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TITLE    /* (the build can give another) */
#define TITLE               "Super Street Fighter II Turbo"
#endif
#define QUEUE_FRAMES_MAX    6          /* sound queued beyond this many frames is dropped */
#define QUEUE_FRAMES_PANEL  2          /* and while the DSP panel is up (dsp_editor.h), beyond these */
/* the board's refresh: 8 MHz pixels, 512 a line, 262 lines */
#define FRAME_RATE_NUMERATOR    CPS2_PIXEL_CLOCK
#define FRAME_RATE_DENOMINATOR  ((uint64_t)CPS2_LINE_PIXELS * CPS2_LINES)

#define USAGE "Usage: ssf2t [--rom FOLDER or ZIP] [--script FILE [--fast]] [--frames N] [--hashes FILE]\n" \
	"             [--plain | --mode arcade|vs|training|colours] [--screenshot FRAME FILE.bmp]... [--key FRAME KEY]... [--resize FRAME WxH|max]\n" \
	"             [--record BASE]\n" \
	"             [--host PORT | --join ADDRESS:PORT] [--delay FRAMES] [--picture-hash FRAME]\n" \
	"             [--host-room [--name NAME] | --join-code CODE [--spectate]] [--room-port PORT] [--no-stun]\n" \
	"             [--no-port-mapping]"
#define AIDS_MAX            32    /* --screenshot's and --key's */

SDL_Window *frontend_window;
letters frontend_font;
letters frontend_title_font;

static SDL_AudioDeviceID audio;
static uint64_t next_frame;           /* the performance counter's value the next frame waits for */
static bool options_wanted;
static cps2_script *script;
static uint64_t frames_wanted;
static bool fast;
static FILE *hashes;
static uint16_t scripted[3];          /* the inputs as the script has them (the modes change the board's) */
static bool restart_pending;          /* the board starts again once the program has stopped */
static bool netplay_pending;          /* a netplay match, once the program has stopped (netplay_wanted) */
static bool netplay_running;          /* a netplay match is on: the chip's own sound, whatever the DSP panel says */
static int state_pending;             /* (training) 1 save, 2 load a state, once the program has stopped */
static int state_pending_slot;
static void *states[4];               /* the training panel's saved states, and its own round-1 state (3) */
static netplay_request netplay_wanted;
static bool quit_wanted;              /* the window closed during a netplay match */
static uint64_t picture_hash_at;
static uint64_t online_menu_at;       /* --online-menu: the Online screen opened after that frame (a test aid) */
static const match_rules_state *netplay_rules;    /* during a match: its rules' state (who asked for the choice) */
static char netplay_ping[96];         /* during a match: the round trip to the other player, shown at the bottom */
static char netplay_banner[128];      /* during a room's match: a line at the top (spectating, the result) */
static uint64_t run_frame;            /* the frames since the window began, across the board's restarts (the
                                         board's own count until the first) */
/* the test aids: a frame's picture into a file, and a key pressed (an SDL event) after a frame */
static struct
{
	uint64_t frame;
	const char *text;
} screenshots[AIDS_MAX], keys[AIDS_MAX];
static int screenshot_count, key_count;
static char *own_folder;              /* SDL's folder for the game's own files, with its separator */
static char settings_path[1100], eeprom_path[1100];

/* ---- the picture ---- */

/* The picture's place in the window: as large as it fits, in the settings' shape */
static SDL_Rect picture_place(int out_width, int out_height)
{
	const double shape = port_settings.aspect == ASPECT_4_3 ? 4.0 / 3.0 : (double)VIDEO_WIDTH / VIDEO_HEIGHT;
	SDL_Rect place;

	place.w = out_width;
	place.h = (int)(out_width / shape + 0.5);
	if (place.h > out_height)
	{
		place.h = out_height;
		place.w = (int)(out_height * shape + 0.5);
	}
	place.x = (out_width - place.w) / 2;
	place.y = (out_height - place.h) / 2;
	return place;
}

void frontend_draw_game(void)
{
	int out_width = 0, out_height = 0;

	display_output_size(&out_width, &out_height);
	const SDL_Rect place = picture_place(out_width, out_height);

	display_game(video_frame(), VIDEO_WIDTH, VIDEO_HEIGHT, place);
	training_draw(place);
}

void frontend_load_fonts(void)
{
	char *base = SDL_GetBasePath();

	letters_free(&frontend_font);
	letters_free(&frontend_title_font);
	/* (the game's letters, from its graphics: font.bmp where they cannot be had) */
	if (port_settings.menu_font != MENU_FONT_GAME || !letters_load_game(&frontend_font, 0)
		|| !letters_load_game(&frontend_title_font, 1))
	{
		letters_free(&frontend_font);
		letters_free(&frontend_title_font);
		if (!letters_load(base, &frontend_font) || !letters_load(base, &frontend_title_font))
			fprintf(stderr, "font.bmp is not beside the executable and the game's letters cannot be had: no options"
				" screen\n");
	}
	SDL_free(base);
}

/* The window's icon: ssf2t.bmp beside the executable (ports/sdl2/icon, the same drawing as the application's own
   icon). Without it the window keeps whatever the desktop gives an unnamed program; on Windows the executable
   carries the icon in its resources as well, which is what Explorer and the task bar go by. */
static void load_window_icon(void)
{
	char *base = SDL_GetBasePath();
	char path[1024];
	SDL_Surface *icon;

	snprintf(path, sizeof(path), "%sssf2t.bmp", base ? base : "");
	SDL_free(base);
	if ((icon = SDL_LoadBMP(path)) == NULL)
	{
		fprintf(stderr, "ssf2t.bmp is not beside the executable: the window has no icon of its own\n");
		return;
	}
	SDL_SetWindowIcon(frontend_window, icon);    /* (the window keeps its own copy) */
	SDL_FreeSurface(icon);
}

/* The window's picture into a .bmp, as it is before it is presented */
static void save_screenshot(const char *path)
{
	int width = 0, height = 0;
	SDL_Surface *surface;

	display_output_size(&width, &height);
	surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!surface)
		return;
	if (!display_read(surface) || SDL_SaveBMP(surface, path) != 0)
		fprintf(stderr, "%s cannot be written: %s\n", path, SDL_GetError());
	SDL_FreeSurface(surface);
}

static bool screenshot_due(void)
{
	for (int index = 0; index < screenshot_count; index++)
		if (screenshots[index].frame == run_frame)
			return true;
	return false;
}

/* --record BASE: each frame shown, its picture (raw ARGB8888 at the window's size) onto BASE.argb and its sound
   (16-bit stereo at cs_mix_rate) onto BASE.pcm, frame for frame, so the two stay together as the board's 59.64
   frames a second run; a paused menu's frame has a frame's silence (a test aid, for footage) */
static FILE *record_picture, *record_sound;
static double record_owed;    /* (a paused menu's silence: the samples a frame owes, carried between frames) */

static void record_frame(bool paused)
{
	int width = 0, height = 0;
	SDL_Surface *surface;

	if (!record_picture)
		return;
	display_output_size(&width, &height);
	static int recorded_width, recorded_height;
	if (width != recorded_width || height != recorded_height)
	{
		fprintf(stderr, "record: %dx%d from frame %" PRIu64 "\n", width, height, run_frame);
		recorded_width = width;
		recorded_height = height;
	}
	surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
	if (surface && display_read(surface))
		for (int y = 0; y < height; y++)
			fwrite((const uint8_t *)surface->pixels + (size_t)y * surface->pitch, 4, width, record_picture);
	SDL_FreeSurface(surface);
	if (paused)
	{
		static const int16_t silence[2048] = { 0 };

		record_owed += (double)cs_mix_rate() * FRAME_RATE_DENOMINATOR / FRAME_RATE_NUMERATOR;
		const size_t pairs = SDL_min((size_t)record_owed, sizeof(silence) / sizeof(silence[0]) / 2);
		record_owed -= pairs;
		fwrite(silence, sizeof(int16_t), pairs * 2, record_sound);
		return;
	}
	size_t count;
	const int16_t *samples = cs_frame_mix(&count);
	fwrite(samples, sizeof(int16_t), count, record_sound);
}

/* (a room's match) the line at the top of the window, on a dark band */
static void draw_banner(void)
{
	static const SDL_Color yellow = { 255, 220, 64, 255 }, shade = { 0, 0, 0, 160 };
	int width = 0, height = 0;

	if (!netplay_banner[0] || !frontend_font.sheet)
		return;
	display_output_size(&width, &height);
	const int text_width = letters_width(&frontend_font, netplay_banner, 1);
	const SDL_Rect band = { (width - text_width) / 2 - 6, 2, text_width + 12, LETTERS_CELL + 4 };

	display_fill(band, shade);
	letters_draw(&frontend_font, netplay_banner, 4, 1, yellow, width);
}

static void show_frame(void)
{
	frontend_draw_game();
	{
		int out_width = 0, out_height = 0;
		display_output_size(&out_width, &out_height);
		const SDL_Rect place = picture_place(out_width, out_height);

		select_colours_draw(place);
		dsp_editor_draw(place);    /* (the game goes on under it: dsp_editor.h) */
	}
	modes_draw();
	if (netplay_ping[0] && frontend_font.sheet)
	{
		/* (small, at the bottom of the window, over the picture) */
		static const SDL_Color grey = { 230, 230, 230, 255 };
		int width = 0, height = 0;

		display_output_size(&width, &height);
		{
			/* (on a dark band, to read over any picture) */
			const int text_width = letters_width(&frontend_font, netplay_ping, 1);
			const SDL_Rect band = { (width - text_width) / 2 - 6, height - LETTERS_CELL - 6, text_width + 12,
				LETTERS_CELL + 4 };

			const SDL_Color shade = { 0, 0, 0, 160 };

			display_fill(band, shade);
		}
		letters_draw(&frontend_font, netplay_ping, height - LETTERS_CELL - 4, 1, grey, width);
		/* (a player who asked to choose characters again after this match: on their side, above the ping) */
		for (int player = 0; player < 2 && netplay_rules; player++)
			if (netplay_rules->wants_select[player])
			{
				static const SDL_Color yellow = { 255, 220, 64, 255 };
				const char *text = "CHAR SELECT";
				const int text_width = letters_width(&frontend_font, text, 1);
				const int x = player == 0 ? 8 : width - text_width - 8, y = height - LETTERS_CELL - 4;
				const SDL_Rect band = { x - 6, y - 2, text_width + 12, LETTERS_CELL + 4 };

				const SDL_Color shade = { 0, 0, 0, 160 };

				display_fill(band, shade);
				letters_draw_at(&frontend_font, text, x, y, 1, yellow);
			}
	}
	draw_banner();
	for (int index = 0; index < screenshot_count; index++)
		if (screenshots[index].frame == run_frame)
			save_screenshot(screenshots[index].text);
	record_frame(false);
	display_present();
}

static void push_keys(void);

void frontend_present_menu(void)
{
	for (int index = 0; index < screenshot_count; index++)
		if (screenshots[index].frame == run_frame)
			save_screenshot(screenshots[index].text);
	record_frame(true);
	display_present();
	run_frame++;
	push_keys();
}

/* --key's: the key's press and release, as SDL's events, for whatever reads the events next */
/* --resize FRAME WxH (or max): the window resized or maximised at that frame (a test aid) */
static uint64_t resize_frame;
static int resize_width, resize_height;    /* (0: maximised) */

static void resize_window(void)
{
	if (!resize_frame || run_frame != resize_frame)
		return;
	if (resize_width > 0)
		SDL_SetWindowSize(frontend_window, resize_width, resize_height);
	else
		SDL_MaximizeWindow(frontend_window);
}

static void push_keys(void)
{
	static uint64_t pushed_at = UINT64_MAX;    /* (a paused menu's frame and the game's next share a number) */

	if (pushed_at == run_frame)
		return;
	pushed_at = run_frame;
	for (int index = 0; index < key_count; index++)
	{
		SDL_Event event;

		if (keys[index].frame != run_frame)
			continue;
		SDL_zero(event);
		event.type = SDL_KEYDOWN;
		event.key.state = SDL_PRESSED;
		event.key.keysym.scancode = SDL_GetScancodeFromName(keys[index].text);
		event.key.keysym.sym = SDL_GetKeyFromScancode(event.key.keysym.scancode);
		SDL_PushEvent(&event);
		event.type = SDL_KEYUP;
		event.key.state = SDL_RELEASED;
		SDL_PushEvent(&event);
	}
}

/* ---- the window's graphics options ---- */

/* The default window: the largest usual 4:3 size within most of the desktop */
static void default_size(void)
{
	static const int sizes[][2] = { { 1600, 1200 }, { 1440, 1080 }, { 1152, 864 }, { 1024, 768 }, { 800, 600 },
		{ 640, 480 } };
	SDL_DisplayMode desktop;
	size_t index = 0;

	if (port_settings.width > 0 && port_settings.height > 0)
		return;
	if (SDL_GetDesktopDisplayMode(0, &desktop) == 0)
		while (index + 1 < SDL_arraysize(sizes)
			&& (sizes[index][0] > desktop.w * 9 / 10 || sizes[index][1] > desktop.h * 9 / 10))
			index++;
	else
		index = 2;
	port_settings.width = sizes[index][0];
	port_settings.height = sizes[index][1];
}

void frontend_apply_display(void)
{
	display_settings(port_settings.shader, port_settings.present);
	switch (port_settings.display)
	{
	case DISPLAY_WINDOWED:
		SDL_SetWindowFullscreen(frontend_window, 0);
		SDL_SetWindowSize(frontend_window, port_settings.width, port_settings.height);
		SDL_SetWindowPosition(frontend_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
		break;
	case DISPLAY_FULLSCREEN:
	{
		const SDL_DisplayMode wanted = { 0, port_settings.width, port_settings.height, 0, NULL };
		SDL_DisplayMode mode;
		const int display = SDL_max(0, SDL_GetWindowDisplayIndex(frontend_window));

		/* (the display's mode nearest the size; a full screen already in another mode leaves it first) */
		SDL_SetWindowFullscreen(frontend_window, 0);
		if (SDL_GetClosestDisplayMode(display, &wanted, &mode))
			SDL_SetWindowDisplayMode(frontend_window, &mode);
		SDL_SetWindowFullscreen(frontend_window, SDL_WINDOW_FULLSCREEN);
		break;
	}
	case DISPLAY_BORDERLESS:
	default:
		SDL_SetWindowFullscreen(frontend_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
		break;
	}
}

void frontend_toggle_full_screen(void)
{
	port_settings.display = port_settings.display == DISPLAY_WINDOWED ? DISPLAY_BORDERLESS : DISPLAY_WINDOWED;
	frontend_apply_display();
}

void frontend_save_settings(void)
{
	if (!settings_file_save(settings_path))
		fprintf(stderr, "The settings cannot be written to %s\n", settings_path);
}

/* ---- the EEPROM: the game's own settings and its high scores, big-endian words ---- */

static void load_eeprom(void)
{
	FILE *file = fopen(eeprom_path, "rb");
	uint8_t bytes[CPS2_EEPROM_WORDS * 2];

	if (!file)
		return;
	if (fread(bytes, 1, sizeof(bytes), file) == sizeof(bytes))
		for (int cell = 0; cell < CPS2_EEPROM_WORDS; cell++)
			cps2_board.eeprom.cells[cell] = (uint16_t)(bytes[2 * cell] << 8 | bytes[2 * cell + 1]);
	fclose(file);
}

static void save_eeprom(void)
{
	FILE *file = fopen(eeprom_path, "wb");
	uint8_t bytes[CPS2_EEPROM_WORDS * 2];

	if (!file)
		return;
	for (int cell = 0; cell < CPS2_EEPROM_WORDS; cell++)
	{
		bytes[2 * cell] = (uint8_t)(cps2_board.eeprom.cells[cell] >> 8);
		bytes[2 * cell + 1] = (uint8_t)cps2_board.eeprom.cells[cell];
	}
	fwrite(bytes, 1, sizeof(bytes), file);
	fclose(file);
}

/* ---- the sound: the QSound chip's, left and right in turn ---- */

static void sound_sync(void)
{
	cs_run_until(cps2_board.cycles);
}

static void (*board_sound_reset)(bool held);

/* the Z80, let go, does at once the start-up the 68000 waits for (frame timing) */
static void sound_reset_at_once(bool held)
{
	board_sound_reset(held);
	if (!held && cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE) >= 8000000)
	{
		fprintf(stderr, "The Z80, let go, does not get through its start-up\n");
		exit(3);
	}
}

static void open_audio(void)
{
	SDL_AudioSpec wanted;

	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
	{
		fprintf(stderr, "No sound: %s\n", SDL_GetError());
		return;
	}
	SDL_zero(wanted);
	wanted.freq = (int)cs_mix_rate();
	wanted.format = AUDIO_S16SYS;
	wanted.channels = 2;
	wanted.samples = 1024;
	audio = SDL_OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
	if (audio)
		SDL_PauseAudioDevice(audio, 0);
	else
		fprintf(stderr, "No sound: %s\n", SDL_GetError());
}

static void queue_sound(void)
{
	size_t count;
	const int16_t *samples = cs_frame_mix(&count);

	/* (with the DSP panel up, less is queued ahead: what it changes is heard sooner) */
	const size_t frames_ahead = dsp_editor_open() ? QUEUE_FRAMES_PANEL : QUEUE_FRAMES_MAX;

	if (!audio || !count || fast)
		return;
	if (SDL_GetQueuedAudioSize(audio) > frames_ahead * count * sizeof(int16_t))
		return;
	SDL_QueueAudio(audio, samples, (Uint32)(count * sizeof(int16_t)));
}

/* ---- the frames ---- */

static void read_events(void)
{
	SDL_Event event;

	while (SDL_PollEvent(&event))
	{
		controls_event(&event);
		switch (event.type)
		{
		case SDL_QUIT:
			program_stop();    /* (back to main: the game runs on a stack of its own) */
			return;
		case SDL_KEYDOWN:
			if (event.key.repeat || dsp_editor_key(&event.key) || modes_key(&event.key))
				break;
			if (event.key.keysym.sym == SDLK_F4)
				dsp_editor_toggle();    /* (the DSP panel, the game going on under it: dsp_editor.h) */
			else if (event.key.keysym.sym == SDLK_ESCAPE || event.key.keysym.sym == SDLK_F1)
				options_wanted = true;
			else if (event.key.keysym.sym == SDLK_F11
				|| (event.key.keysym.sym == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT)))
			{
				frontend_toggle_full_screen();
				frontend_save_settings();
			}
			break;
		case SDL_CONTROLLERBUTTONDOWN:
			if (event.cbutton.button == SDL_CONTROLLER_BUTTON_GUIDE)
				options_wanted = true;
			break;
		default:
			break;
		}
	}
	{
		/* (a controller with no Guide button, a fightstick: Start and Select pressed together open the options) */
		static bool both_held;
		bool both = false;

		for (int player = 0; player < 2; player++)
			both |= (controls_pad(player) & (CPS2_PAD_START | CPS2_PAD_COIN)) == (CPS2_PAD_START | CPS2_PAD_COIN);
		if (both && !both_held)
			options_wanted = true;
		both_held = both;
	}
}

/* Waits for the next frame's time; 'between', when given, runs about every millisecond meanwhile (a netplay match's
   network: heard as it comes, not a frame late) */
static void wait_for_frame(void (*between)(void) = NULL)
{
	const uint64_t frequency = SDL_GetPerformanceFrequency();
	const uint64_t period = frequency * FRAME_RATE_DENOMINATOR / FRAME_RATE_NUMERATOR;
	uint64_t now = SDL_GetPerformanceCounter();

	if (next_frame == 0 || now > next_frame + 4 * period)
		next_frame = now;    /* (behind by more than a few frames: the pace starts again from here) */
	next_frame += period;
	while ((now = SDL_GetPerformanceCounter()) < next_frame)
	{
		const uint64_t left_ms = (next_frame - now) * 1000 / frequency;

		if (between)
		{
			between();
			if (left_ms > 1)
				SDL_Delay(1);
		}
		else if (left_ms > 1)
			SDL_Delay((Uint32)(left_ms - 1));
	}
}

/* The options screen over the paused game: the sound stops, and the pace starts again after it */
static void apply_timing(void);

static bool run_options(void)
{
	bool going_on;

	options_wanted = false;
	if (audio)
	{
		SDL_PauseAudioDevice(audio, 1);
		SDL_ClearQueuedAudio(audio);
	}
	going_on = options_run();
	apply_timing();
	if (audio)
		SDL_PauseAudioDevice(audio, 0);
	next_frame = 0;
	return going_on;
}

/* The colour editor, the game paused under it as under the options screen */
static bool run_colour_editor(void)
{
	bool going_on;

	if (audio)
	{
		SDL_PauseAudioDevice(audio, 1);
		SDL_ClearQueuedAudio(audio);
	}
	going_on = colour_editor_run();
	if (audio)
		SDL_PauseAudioDevice(audio, 0);
	next_frame = 0;
	return going_on;
}

/* The training panel over the paused game, as the options screen is */
static bool run_training_panel(void)
{
	bool going_on;

	if (audio)
	{
		SDL_PauseAudioDevice(audio, 1);
		SDL_ClearQueuedAudio(audio);
	}
	going_on = training_panel_run();
	frontend_save_settings();    /* (the panel's options are kept: training.h) */
	if (audio)
		SDL_PauseAudioDevice(audio, 0);
	next_frame = 0;
	return going_on;
}

static bool plain_run;
static palette_choice_state local_choice;    /* (the select screen's custom colours, offline: folded at once) */

/* The players' custom colour choices on the select screen (palette_choice.h), on the board's inputs as the modes
   left them: each step taken into the player's choice at once (colours.h, which writes palettes/chosen.txt) */
static void choose_palettes(void)
{
	game_inputs inputs = { cps2_board.in0, cps2_board.in1, cps2_board.in2 };

	if (script || plain_run)
		return;
	if (palette_choice_frame(&local_choice, &inputs))
		for (int side = 0; side < 2; side++)
			for (int character = 0; character < PALETTE_CHOICE_CHARACTERS; character++)
				if (local_choice.steps[side][character])
				{
					colours_choose_steps(side, character, local_choice.steps[side][character]);
					local_choice.steps[side][character] = 0;
				}
	cps2_board.in0 = inputs.in0;
	cps2_board.in1 = inputs.in1;
	cps2_board.in2 = inputs.in2;
}

/* The controls (or the script's inputs) into the board, and the modes' work on them: for the frame about to run */
static void read_inputs(uint64_t frame)
{
	read_events();
	push_keys();
	resize_window();
	if (script)
	{
		/* (the script's inputs are its own: what the modes made of the last frame's is not kept) */
		cps2_board.in0 = scripted[0];
		cps2_board.in1 = scripted[1];
		cps2_board.in2 = scripted[2];
		cps2_script_apply(script, frame);
		scripted[0] = cps2_board.in0;
		scripted[1] = cps2_board.in1;
		scripted[2] = cps2_board.in2;
	}
	else
		controls_apply();
	display_mark_input();
	modes_frame();
	choose_palettes();
}

static void on_frame_done(void)
{
	const uint64_t frame = cps2_board.frame;
	bool unseen;

	run_frame++;
	cs_end_frame(cps2_board.cycles);
	queue_sound();
	if (hashes)
		fprintf(hashes, "%" PRIu64 " %016" PRIx64 "\n", frame, cps2_state_hash());
	unseen = modes_fast();
	if (!unseen || screenshot_due())
		show_frame();
	if (modes_take_options())
		options_wanted = true;
	if (modes_take_online() || (online_menu_at && run_frame == online_menu_at))
	{
		if (audio)
			SDL_PauseAudioDevice(audio, 1);
		const bool start = netplay_menu_run(&netplay_wanted);
		if (audio)
			SDL_PauseAudioDevice(audio, 0);
		next_frame = 0;
		if (start)
		{
			netplay_pending = true;
			program_stop();
			return;
		}
	}
	if ((options_wanted && !run_options()) || (modes_take_colour_editor() && !run_colour_editor())
		|| (training_take_panel() && !run_training_panel()))
	{
		program_stop();
		return;
	}
	{
		int save = 0, slot = 0;

		if (training_take_state_request(&save, &slot) && game_state_supported())
		{
			/* (a state is saved and loaded from the window's own task, with the program stopped) */
			state_pending = save ? 1 : 2;
			state_pending_slot = slot;
			program_stop();
			return;
		}
	}
	if (modes_take_restart())
	{
		restart_pending = true;
		program_stop();
		return;
	}
	if (frames_wanted && frame >= frames_wanted)
	{
		program_stop();
		return;
	}
	if (!fast && !unseen)
		wait_for_frame();
	/* the next frame's inputs, read after the wait, just before it runs: what they change is on the screen a frame
	   sooner than if they were read before the wait */
	read_inputs(frame);
}

/* The board as the window starts it, and again for a restart (the EEPROM's cells kept, or the ones given) */
/* The 68000's timing as the settings have it (the Game page's Timing; --plain: frame timing, the checkers') */

static void apply_timing(void)
{
	program_cycle_timing(!plain_run && port_settings.arcade_timing ? 2 : 0);
	game_frame_delay_reduced = !plain_run && port_settings.reduced_frame_delay;    /* (game/frame_delay.h) */
	game_select_time_long = !plain_run && port_settings.long_select_time;          /* (game/select_time.h) */
	dsp_editor_apply(netplay_running);    /* (the DSP panel's mixing: none of it in a netplay match) */
}

static void start_board(bool again, const uint16_t *given_cells = NULL)
{
	uint16_t cells[CPS2_EEPROM_WORDS];

	memcpy(cells, given_cells ? given_cells : cps2_board.eeprom.cells, sizeof(cells));
	modes_board_started();
	/* (frame timing: the EEPROM's writes take no time) */
	cps2_board.eeprom_instant = true;
	cps2_reset();
	if (again)
		memcpy(cps2_board.eeprom.cells, cells, sizeof(cells));
	else
		load_eeprom();
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	board_sound_reset = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	video_attach();
	if (script && !again)
		cps2_script_apply(script, 0);
	scripted[0] = cps2_board.in0;
	scripted[1] = cps2_board.in1;
	scripted[2] = cps2_board.in2;
	program_reset();
	apply_timing();
}

/* ---- netplay: a match against a player elsewhere (netplay/, game/netplay_game.h) ---- */

#define NETPLAY_GAME_ID 0x53463254u    /* "SF2T": the build's game; peers of another do not connect */

/* A message over the last frame until a key, a button or 'seconds' */
static void netplay_message(const char *title, const char *line, int seconds)
{
	fprintf(stderr, "netplay: %s\n", line);
	const Uint32 until = SDL_GetTicks() + (Uint32)seconds * 1000u;

	controls_menu_reset();
	while (SDL_GetTicks() < until)
	{
		SDL_Event event;

		netplay_menu_show_status(title, line, "Any key goes back");
		if (controls_menu_actions())
			return;    /* (a game controller's control, by the players' bindings: a fightstick's too) */
		if (SDL_WaitEventTimeout(&event, 16))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
			{
				quit_wanted = true;
				return;
			}
			if (event.type == SDL_KEYDOWN || event.type == SDL_CONTROLLERBUTTONDOWN)
				return;
		}
	}
}

/* The match: connecting, the board from its power-on on both sides (a blank EEPROM, the host's turbo and difficulty),
   the boot run alone to the character choice (it needs no inputs but the joins, the same on both sides), then the
   rollback session a frame at a time until a player leaves. The board starts again offline afterwards */
static void run_netplay(const netplay_request *request)
{
	std::string problem;
	auto socket = netplay::udp_transport::open(request->host ? (uint16_t)request->port : 0, problem);
	char line[200];

	if (!socket)
	{
		netplay_message("ONLINE", problem.c_str(), 5);
		return;
	}
	netplay::settings setup;
	setup.players = 2;
	setup.local_player = request->host ? 0 : 1;
	setup.input_size = ssf2t_netplay_game::input_size;
	setup.input_delay = request->delay;
	setup.game_id = NETPLAY_GAME_ID ^ game_assets_variant();    /* (changed tables: another game) */
	setup.options = (uint32_t)port_settings.turbo | (uint32_t)port_settings.difficulty << 4
		| (uint32_t)(port_settings.arcade_timing != 0) << 8 | (uint32_t)(port_settings.reduced_frame_delay != 0) << 9
		| (uint32_t)(port_settings.long_select_time != 0) << 10;
	setup.attachment = colours_encode();    /* (this player's colour sets, for the other's picture) */
	ssf2t_netplay_game game;
	auto session = netplay::make_session(netplay::engine::rollback, setup, game, socket.get(),
		netplay::peer{ request->host ? std::string() : std::string(request->address), {} });

	/* connecting */
	controls_menu_reset();
	if (request->host)
		snprintf(line, sizeof(line), "Waiting for a player on port %d", request->port);
	else
		snprintf(line, sizeof(line), "Connecting to %s", request->address);
	for (bool connected = false; !connected;)
	{
		SDL_Event event;

		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit_wanted = true;
			if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
			{
				session->leave();
				return;
			}
		}
		/* (a game controller's Back, by the players' bindings) */
		if (controls_menu_actions() & MENU_BACK)
		{
			session->leave();
			return;
		}
		session->poll(netplay::clock::now());
		for (const netplay::event &got : session->take_events())
			connected |= got.kind == netplay::event_kind::connected;
		if (connected)
			fprintf(stderr, "netplay: connected, player %d\n", setup.local_player + 1);
		netplay_menu_show_status("ONLINE", line, "Escape or Back cancels");
		SDL_Delay(16);
	}

	/* the board for the match: from its power-on, a blank EEPROM (each player's own is put back afterwards) */
	uint16_t own_cells[CPS2_EEPROM_WORDS], blank[CPS2_EEPROM_WORDS];
	memcpy(own_cells, cps2_board.eeprom.cells, sizeof(own_cells));
	for (int cell = 0; cell < CPS2_EEPROM_WORDS; cell++)
		blank[cell] = 0xFFFFu;
	start_board(true, blank);
	game_runner_start(1);
	netplay_running = true;    /* (the chip's own sound while it is on: dsp_editor.h) */
	dsp_editor_apply(netplay_running);
	modes_enable(false);
	const int turbo = (int)(session->options() & 0xF), difficulty = (int)(session->options() >> 4 & 0xF);
	program_cycle_timing((session->options() >> 8 & 1u) ? 2 : 0);    /* (the host's timing, as its speed) */
	game_frame_delay_reduced = (int)(session->options() >> 9 & 1u);    /* (and the host's frame delay) */
	game_select_time_long = (int)(session->options() >> 10 & 1u);      /* (and the host's select time) */
	/* (the match's own rules: the next match at once with the same characters, or the choice again when asked) */
	/* (and the players' custom colour choices on the select screen, by their steps alone: palette_choice.h) */
	static struct
	{
		match_rules_state rules;
		palette_choice_state palettes;
	} port;
	static match_rules_state &rules = port.rules;
	memset(&port, 0, sizeof(port));
	match_rules_start(&port.rules);
	palette_choice_start(&port.palettes);
	colours_choice_state(&port.palettes);
	game.port_state = &port;
	game.port_state_size = sizeof(port);
	game.before_frame = [turbo, difficulty](game_inputs &inputs) {
		modes_apply_game_settings(turbo, difficulty);
		palette_choice_frame(&port.palettes, &inputs);
		match_rules_frame(&rules, &inputs);
		modes_versus_joins(&inputs.in2);
	};
	netplay_menu_show_status("ONLINE", "Starting the match", NULL);
	{
		/* (undrawn, and the session kept alive meanwhile: the peer hears from this side as it boots) */
		const uint8_t none[4] = { 0, 0, 0, 0 };
		game_runner_drawing(0);
		/* (to the players' own character choice: both in, no attract demo, whose select screen looks the same) */
		for (int frame = 0; frame < 4000 && !(ram8(RAM_SELECT_STATE) == 2 && ram8(RAM_PLAYERS_IN_PLAY) == 3
			&& ram8(RAM_DEMO_INPUT_MODE) == 0); frame++)
		{
			game.advance(none, false);
			if (frame % 8 == 0)
				session->poll(netplay::clock::now());
		}
		game_runner_drawing(1);
		game.frame = 0;
		fprintf(stderr, "netplay: the match starts with players in play %u, demo %u, select %u\n",
			ram8(RAM_PLAYERS_IN_PLAY), ram8(RAM_DEMO_INPUT_MODE), ram8(RAM_SELECT_STATE));
	}

	/* the match */
	netplay_rules = &rules;
	bool going = true;
	next_frame = 0;
	while (going && !quit_wanted)
	{
		SDL_Event event;

		/* (the wait for the frame's time first: the inputs sampled after it, just before the frame runs) */
		if (!fast)
		{
			static netplay::session *polled;
			polled = session.get();
			wait_for_frame([] { polled->poll(netplay::clock::now()); });
		}
		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit_wanted = true;
			else if (event.type == SDL_KEYDOWN && !event.key.repeat
				&& (event.key.keysym.sym == SDLK_F11
					|| (event.key.keysym.sym == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT))))
			{
				frontend_toggle_full_screen();
				frontend_save_settings();
			}
			else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
				going = false;
		}
		session->poll(netplay::clock::now());
		for (const netplay::event &got : session->take_events())
		{
			if (got.kind == netplay::event_kind::disconnected)
			{
				netplay_message("ONLINE", got.detail.empty() ? "The other player is gone" : got.detail.c_str(), 5);
				going = false;
			}
			else if (got.kind == netplay::event_kind::desynchronized)
			{
				netplay_message("ONLINE", "The two games went out of step: the match ends", 5);
				going = false;
			}
		}
		if (!going)
			break;
		{
			/* the round trip the session's own probes measure, now, on average and at most over the last hundred
			   (every five seconds, datagrams of their own beside the inputs: the game never waits for them) */
			const netplay::statistics stats = session->stats();

			if (stats.round_trip_samples)
				snprintf(netplay_ping, sizeof(netplay_ping), "%d/%d/%dms", (int)(stats.round_trip_ms + 0.5),
					(int)(stats.round_trip_average_ms + 0.5), (int)(stats.round_trip_max_ms + 0.5));
			else
				snprintf(netplay_ping, sizeof(netplay_ping), "--ms");
		}
		/* (each side in its player's colours: the other's as its sets come) */
		colours_side_local(setup.local_player, 0);
		colours_side_from(1 - setup.local_player, session->peer_attachment());
		const uint16_t pad = controls_pad(0);
		const uint8_t input[2] = { (uint8_t)pad, (uint8_t)(pad >> 8) };
		if (session->advance(input) == netplay::advance_result::ran)
		{
			run_frame++;
			queue_sound();
			show_frame();
			if (picture_hash_at && (uint64_t)session->stats().current == picture_hash_at)
				fprintf(stderr, "netplay: picture at %" PRIu64 " %016" PRIx64 "\n", picture_hash_at, video_frame_hash());
			if (frames_wanted && (uint64_t)session->stats().current >= frames_wanted)
			{
				quit_wanted = true;    /* (--frames: a test's run ends) */
				break;
			}
		}
	}
	{
		const netplay::statistics stats = session->stats();
		fprintf(stderr, "netplay: frames %d, confirmed %d, rollbacks %d (%d frames), stalls %d, round trip %.1f ms\n",
			stats.current, stats.confirmed, stats.rollbacks, stats.frames_rolled_back, stats.stalls, stats.round_trip_ms);
	}
	session->leave();
	colours_side_local(0, 0);
	colours_side_local(1, 1);
	colours_choice_state(&local_choice);
	netplay_ping[0] = '\0';
	netplay_rules = NULL;
	netplay_running = false;
	dsp_editor_apply(netplay_running);
	modes_enable(true);
	/* (offline again: the player's own EEPROM, the board from its power-on) */
	memcpy(cps2_board.eeprom.cells, own_cells, sizeof(own_cells));
	start_board(true);
	program_frame_done = on_frame_done;
	program_vblank_start = video_draw;
	program_raster_line = video_draw_to_line;
}

/* ---- netplay rooms (netplay_room.cpp): the board and the window as a room's matches use them ---- */

static uint16_t online_own_cells[CPS2_EEPROM_WORDS];    /* the player's EEPROM, put back after the room */

void frontend_online_begin(void)
{
	memcpy(online_own_cells, cps2_board.eeprom.cells, sizeof(online_own_cells));
	netplay_running = true;    /* (the chip's own sound while it is on: dsp_editor.h) */
	dsp_editor_apply(netplay_running);
	modes_enable(false);
}

void frontend_online_power_on(uint32_t options)
{
	uint16_t blank[CPS2_EEPROM_WORDS];

	for (int cell = 0; cell < CPS2_EEPROM_WORDS; cell++)
		blank[cell] = 0xFFFFu;
	start_board(true, blank);
	game_runner_start(1);
	program_cycle_timing((options >> 8 & 1u) ? 2 : 0);    /* (the host's timing, as its speed) */
	game_frame_delay_reduced = (int)(options >> 9 & 1u);    /* (and the host's frame delay) */
	game_select_time_long = (int)(options >> 10 & 1u);      /* (and the host's select time) */
}

void frontend_online_end(void)
{
	colours_side_local(0, 0);
	colours_side_local(1, 1);
	colours_choice_state(&local_choice);
	netplay_ping[0] = '\0';
	netplay_banner[0] = '\0';
	netplay_rules = NULL;
	netplay_running = false;
	dsp_editor_apply(netplay_running);
	modes_enable(true);
	/* (offline again: the player's own EEPROM, the board from its power-on) */
	memcpy(cps2_board.eeprom.cells, online_own_cells, sizeof(online_own_cells));
	if (audio)
		SDL_ClearQueuedAudio(audio);
	start_board(true);
	program_frame_done = on_frame_done;
	program_vblank_start = video_draw;
	program_raster_line = video_draw_to_line;
}

void frontend_online_wait(void (*between)(void))
{
	if (!fast)
		wait_for_frame(between);
}

static void online_lines(const char *top, const char *bottom)
{
	snprintf(netplay_banner, sizeof(netplay_banner), "%s", top ? top : "");
	snprintf(netplay_ping, sizeof(netplay_ping), "%s", bottom ? bottom : "");
}

void frontend_online_show(const char *top, const char *bottom, const void *rules)
{
	online_lines(top, bottom);
	netplay_rules = (const match_rules_state *)rules;
	run_frame++;
	queue_sound();
	show_frame();
}

void frontend_online_show_still(const char *top, const char *bottom)
{
	online_lines(top, bottom);
	netplay_rules = NULL;
	run_frame++;
	show_frame();
}

bool frontend_online_window_key(const SDL_Event *event)
{
	if (event->type != SDL_KEYDOWN || event->key.repeat)
		return false;
	if (event->key.keysym.sym == SDLK_F11
		|| (event->key.keysym.sym == SDLK_RETURN && (event->key.keysym.mod & KMOD_ALT)))
	{
		frontend_toggle_full_screen();
		frontend_save_settings();
		return true;
	}
	return false;
}

/* ---- the start ---- */

/* The game's data (game/assets.h): the assets asked for, or the first of the places they may be ('assets' here,
   beside the game, in its own folder); where there are none, a ROM set (load_rom_set) is extracted into the own
   folder's 'assets' once, and the game runs from those */
static const char *load_rom_set(const char *asked);

static char assets_used[3300];    /* (the assets' folder the game runs from: its palettes, colours.h) */

static const char *load_assets(const char *asked_assets, const char *asked_rom)
{
	char *base = SDL_GetBasePath();
	char places[3][1100];
	const char *problem = NULL;

	if (asked_assets)
	{
		SDL_free(base);
		snprintf(assets_used, sizeof(assets_used), "%s", asked_assets);
		return game_assets_load(asked_assets);
	}
	if (asked_rom)
	{
		SDL_free(base);
		snprintf(assets_used, sizeof(assets_used), "%sassets", own_folder ? own_folder : "");
		return load_rom_set(asked_rom);    /* (a set asked for: run from it, as before) */
	}
	snprintf(places[0], sizeof(places[0]), "assets");
	snprintf(places[1], sizeof(places[1]), "%sassets", base ? base : "");
	snprintf(places[2], sizeof(places[2]), "%sassets", own_folder ? own_folder : "");
	SDL_free(base);
	for (int index = 0; index < 3; index++)
		if ((problem = game_assets_load(places[index])) == NULL || strncmp(problem, "the tables: ", 12) == 0)
		{
			snprintf(assets_used, sizeof(assets_used), "%s", places[index]);
			return problem;    /* (assets with a table that cannot be read: said, not passed over) */
		}
	if ((problem = load_rom_set(NULL)) != NULL)
		return problem;
	/* (a set, and no assets yet: extracted once, the game from them from now on) */
	if ((problem = game_assets_write(places[2])) != NULL)
		return problem;
	fprintf(stderr, "The game's data was extracted from the ROM set into %s: the set is no longer needed\n", places[2]);
	snprintf(assets_used, sizeof(assets_used), "%s", places[2]);
	return game_assets_load(places[2]);
}

/* The ROM set: the one asked for, or the first of the places it may be that has it */
static const char *load_rom_set(const char *asked)
{
	char *base = SDL_GetBasePath();
	char places[3][1100];
	const char *problem = NULL;

	if (asked)
		return game_rom_set_load(asked);
	snprintf(places[0], sizeof(places[0]), "rom");
	snprintf(places[1], sizeof(places[1]), "%srom", base ? base : "");
	snprintf(places[2], sizeof(places[2]), "%srom", own_folder ? own_folder : "");
	SDL_free(base);
	for (int index = 0; index < 3; index++)
		if ((problem = game_rom_set_load(places[index])) == NULL)
			return NULL;
	return problem;
}

static void fail(const char *what)
{
	fprintf(stderr, "%s\n", what);
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITLE, what, frontend_window);
}

int main(int argc, char **argv)
{
	const char *rom = NULL, *assets = NULL, *script_path = NULL, *hashes_path = NULL;
	char message[1400];
	char *base;
	const char *problem;
	Uint32 flags = SDL_WINDOW_RESIZABLE;
	const char *room_name = NULL;
	int room_port = 0;
	bool room_stun = true, room_mapping = true;

	netplay_wanted.delay = -1;    /* (none given: the settings') */
	for (int index = 1; index < argc; index++)
	{
		const bool has_value = index + 1 < argc;

		if (!strcmp(argv[index], "--assets") && has_value)
			assets = argv[++index];
		else if (!strcmp(argv[index], "--rom") && has_value)
			rom = argv[++index];
		else if (!strcmp(argv[index], "--script") && has_value)
			script_path = argv[++index];
		else if (!strcmp(argv[index], "--frames") && has_value)
			frames_wanted = strtoull(argv[++index], NULL, 10);
		else if (!strcmp(argv[index], "--hashes") && has_value)
			hashes_path = argv[++index];
		else if (!strcmp(argv[index], "--fast"))
			fast = true;
		else if (!strcmp(argv[index], "--plain"))
		{
			modes_disable();
			plain_run = true;
		}
		else if ((!strcmp(argv[index], "--host") || !strcmp(argv[index], "--join")) && has_value)
		{
			netplay_wanted.kind = NETPLAY_DIRECT;
			netplay_wanted.host = argv[index][2] == 'h';
			if (netplay_wanted.host)
				netplay_wanted.port = atoi(argv[++index]);
			else
				snprintf(netplay_wanted.address, sizeof(netplay_wanted.address), "%s", argv[++index]);
			netplay_pending = true;
		}
		else if (!strcmp(argv[index], "--picture-hash") && has_value)
			netplay_room_test.picture_hash_at = picture_hash_at = strtoull(argv[++index], NULL, 10);
		else if (!strcmp(argv[index], "--host-room") || (!strcmp(argv[index], "--join-code") && has_value))
		{
			netplay_wanted.kind = argv[index][2] == 'h' ? NETPLAY_HOST_ROOM : NETPLAY_JOIN_ROOM;
			if (netplay_wanted.kind == NETPLAY_JOIN_ROOM)
				snprintf(netplay_wanted.code, sizeof(netplay_wanted.code), "%s", argv[++index]);
			netplay_pending = true;
		}
		else if (!strcmp(argv[index], "--name") && has_value)
			room_name = argv[++index];
		else if (!strcmp(argv[index], "--room-port") && has_value)
			room_port = atoi(argv[++index]);
		else if (!strcmp(argv[index], "--no-stun"))
			room_stun = false;
		else if (!strcmp(argv[index], "--no-port-mapping"))
			room_mapping = false;
		else if (!strcmp(argv[index], "--spectate"))
			netplay_wanted.spectate = true;
		/* (the rooms' test aids: netplay_room.h) */
		else if (!strcmp(argv[index], "--code-file") && has_value)
			netplay_room_test.code_file = argv[++index];
		else if (!strcmp(argv[index], "--wait-members") && has_value)
			netplay_room_test.wait_members = atoi(argv[++index]);
		else if (!strcmp(argv[index], "--room-matches") && has_value)
			netplay_room_test.matches = atoi(argv[++index]);
		else if (!strcmp(argv[index], "--room-local"))
			netplay_room_test.local = true;
		else if (!strcmp(argv[index], "--online-menu") && has_value)
			online_menu_at = strtoull(argv[++index], NULL, 10);
		else if (!strcmp(argv[index], "--room-test-fight"))
			netplay_room_test.test_fight = true;
		else if (!strcmp(argv[index], "--delay") && has_value)
			netplay_wanted.delay = atoi(argv[++index]);
		else if (!strcmp(argv[index], "--mode") && has_value)
		{
			const game_mode mode = modes_parse(argv[++index]);

			if (!SDL_strcasecmp(argv[index], "colours"))
				modes_choose_colour_editor();
			else if (mode == MODES)
			{
				fprintf(stderr, USAGE "\n");
				return 1;
			}
			else
				modes_choose(mode);
		}
		else if (!strcmp(argv[index], "--record") && has_value)
		{
			char path[1024];

			snprintf(path, sizeof(path), "%s.argb", argv[++index]);
			record_picture = fopen(path, "wb");
			snprintf(path, sizeof(path), "%s.pcm", argv[index]);
			record_sound = fopen(path, "wb");
			if (!record_picture || !record_sound)
			{
				fprintf(stderr, "%s cannot be written\n", path);
				return 1;
			}
		}
		else if (!strcmp(argv[index], "--resize") && index + 2 < argc)
		{
			resize_frame = strtoull(argv[index + 1], NULL, 10);
			if (sscanf(argv[index + 2], "%dx%d", &resize_width, &resize_height) != 2)
				resize_width = resize_height = 0;    /* (max) */
			index += 2;
		}
		else if ((!strcmp(argv[index], "--screenshot") || !strcmp(argv[index], "--key")) && index + 2 < argc)
		{
			const bool picture = argv[index][2] == 's';
			int *count = picture ? &screenshot_count : &key_count;

			if (*count == AIDS_MAX)
			{
				fprintf(stderr, "At most %d of %s\n", AIDS_MAX, argv[index]);
				return 1;
			}
			(picture ? screenshots : keys)[*count].frame = strtoull(argv[index + 1], NULL, 10);
			(picture ? screenshots : keys)[(*count)++].text = argv[index + 2];
			index += 2;
		}
		else
		{
			fprintf(stderr, USAGE "\n");
			return 1;
		}
	}

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0)
	{
		fprintf(stderr, "SDL cannot start: %s\n", SDL_GetError());
		return 1;
	}
	own_folder = SDL_GetPrefPath("ssf2t-decomp", "ssf2t");
	snprintf(settings_path, sizeof(settings_path), "%ssettings.ini", own_folder ? own_folder : "");
	snprintf(eeprom_path, sizeof(eeprom_path), "%seeprom.bin", own_folder ? own_folder : "");
	settings_defaults(&port_settings);
	settings_file_load(settings_path);
	if (netplay_wanted.delay < 0 || netplay_wanted.delay > 8)
		netplay_wanted.delay = port_settings.netplay_delay;
	/* (a room from the command line: the settings' name, port and network options, but the ones given) */
	snprintf(netplay_wanted.name, sizeof(netplay_wanted.name), "%s", room_name ? room_name : port_settings.netplay_name);
	netplay_wanted.room_port = room_port > 0 && room_port < 65536 ? room_port : port_settings.netplay_room_port;
	netplay_wanted.stun = room_stun && port_settings.netplay_stun;
	netplay_wanted.port_mapping = room_mapping && port_settings.netplay_port_mapping;
	default_size();

	if ((problem = load_assets(assets, rom)) != NULL)
	{
		snprintf(message, sizeof(message), "The game's data cannot be read: %s\n\n"
			"Extract it from the ROM set (ssf2t.zip, or a folder of its files) with ssf2t_extract ROMSET assets, or put"
			" the set in a folder 'rom' beside the game or in %s (it is extracted at the next start), or give it with"
			" --rom or the assets with --assets.", problem, own_folder ? own_folder : "the game's folder");
		fail(message);
		SDL_Quit();
		return 1;
	}
	if (!plain_run)
	{
		colours_load(assets_used);    /* (the colour sets: --plain's picture is the board's own) */
		colours_choice_state(&local_choice);
	}
	if (game_assets_tables().tables)
		fprintf(stderr, "Tables: %u read from the assets' tables folder, %u bytes of the program changed\n",
			(unsigned)game_assets_tables().tables, (unsigned)game_assets_tables().changed);
	if (script_path)
	{
		char error[256];

		if ((script = cps2_script_load(script_path, error, sizeof(error))) == NULL)
		{
			fail(error);
			SDL_Quit();
			return 1;
		}
		if (!frames_wanted)
			frames_wanted = cps2_script_frames(script);
	}
	if (hashes_path && (hashes = fopen(hashes_path, "w")) == NULL)
	{
		fprintf(stderr, "%s cannot be written\n", hashes_path);
		SDL_Quit();
		return 1;
	}

	if (port_settings.display == DISPLAY_BORDERLESS)
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	/* (the display's backend: Vulkan where it can be, SDL's renderer else: display.h) */
	frontend_window = SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, port_settings.width,
		port_settings.height, flags | display_window_flags(port_settings.renderer));
	if (!frontend_window && display_window_flags(port_settings.renderer))
		frontend_window = SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, port_settings.width,
			port_settings.height, flags);
	if (!frontend_window || !display_open(frontend_window, port_settings.renderer))
	{
		fprintf(stderr, "The window cannot be made: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	load_window_icon();
	if (port_settings.display == DISPLAY_FULLSCREEN)
		frontend_apply_display();
	base = SDL_GetBasePath();
	display_settings(port_settings.shader, port_settings.present);
	fprintf(stderr, "display: %s\n", display_kind_name(display_kind_open()));
	frontend_load_fonts();
	SDL_free(base);
	controls_open();
	SDL_ShowCursor(SDL_DISABLE);

	/* the board, as the headless checker starts it */
	cps2_state_hash_skip(GAME_STATE_SKIPS, GAME_STATE_SKIP_COUNT);
	cps2_state_hash_unread(game_state_unread);
#ifdef SSF2T_SOUND_BOARDS
	sound_board_choose(port_settings.sound);
#endif
	start_board(false);
	open_audio();
	program_vblank_start = video_draw;
	program_raster_line = video_draw_to_line;
	program_frame_done = on_frame_done;
	if (!netplay_pending)
		program_run();    /* (--host and --join go straight to the match) */
	while ((restart_pending || netplay_pending || state_pending) && !quit_wanted)
	{
		if (state_pending)
		{
			const int slot = SDL_clamp(state_pending_slot, 0, 3);

			if (state_pending == 1)
			{
				const size_t size = game_state_save(NULL, 0);

				free(states[slot]);
				states[slot] = malloc(size);
				if (states[slot])
					game_state_save(states[slot], size);
			}
			else if (states[slot])
				game_state_load(states[slot]);
			state_pending = 0;
			next_frame = 0;
			program_run();    /* (on from where it stopped: the same board, the same mode) */
			continue;
		}
		if (netplay_pending)
		{
			netplay_pending = false;
			if (audio)
				SDL_ClearQueuedAudio(audio);
			/* (each starts the board again offline when it ends) */
			if (netplay_wanted.kind == NETPLAY_DIRECT)
				run_netplay(&netplay_wanted);
			else if (!netplay_room_run(&netplay_wanted))
				quit_wanted = true;
			if (quit_wanted)
				break;
		}
		else
		{
			restart_pending = false;
			if (audio)
				SDL_ClearQueuedAudio(audio);
			start_board(true);
		}
		modes_restarted();
		next_frame = 0;
		program_run();
	}

	save_eeprom();
	frontend_save_settings();
	if (hashes)
		fclose(hashes);
	if (record_picture)
	{
		fclose(record_picture);
		fclose(record_sound);
	}
	cps2_script_free(script);
	controls_close();
	letters_free(&frontend_font);
	if (audio)
		SDL_CloseAudioDevice(audio);
	SDL_free(own_folder);
	display_close();
	SDL_Quit();
	return 0;
}
