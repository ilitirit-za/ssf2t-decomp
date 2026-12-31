/**
 *    Name:        main.c
 *    Description: the game in a window: SDL2 shows its screen, plays its sound, reads the controls and keeps
 *                 the board's pace, around the decompiled program on the board model
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Usage: ssf2t [--assets FOLDER | --rom FOLDER or ZIP] [--script FILE [--fast]] [--frames N] [--hashes FILE]
 *                 [--plain | --mode arcade|vs|training|colours] [--shadow off|player2|both] [--learn-side 1|2]
 *                 [--learn-capture FILE] [--profile NAME] [--screenshot FRAME FILE.bmp]... [--key FRAME KEY]... [--resize FRAME WxH|max] [--shader NAME]
 *                 [--record BASE] [--replay FILE]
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
 *    --mode chooses a mode as soon as the menu is up, --shadow puts VS Mode's Shadow (shadow.h) as given, the
 *    settings' passed over, --learn-side has the Shadow learn from that side of a replay watched (--replay), whatever
 *    the replay's names, --learn-capture has it learn from a capture of a match played elsewhere (shadow.h) and quit,
 *    --profile names the Shadow's profile for the run, --screenshot writes the window's picture after a frame
 *    (SDL_VIDEODRIVER=offscreen runs it with no window), --key presses a key (by SDL's name) after a frame,
 *    --replay watches a replay (replay.h) from the start, saying whether it played as recorded (with --fast the window
 *    quits after it, else the game goes on);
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
#include "game/ai_reaction.h"
#include "palette_choice.h"
#include "akuma_choice.h"
#include "akuma_place.h"
#include "soundtrack.h"
#include "update_check.h"
#include "neural.h"
#include "shadow.h"
#include "shadow_battle.h"

#include <vector>
#include "build_info.h"
#include "game/stage_pack.h"
#include "select_colours.h"
#include "controls.h"
#include "frontend.h"
#include "board_io.h"
#include "modes.h"
#include "netplay_menu.h"
#include "netplay_room.h"
#include "replay.h"
#include "replay_menu.h"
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
#include <iterator>
#include <map>
#include <time.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SSF2T_STRING_OF(x) #x
#define SSF2T_STRING(x)    SSF2T_STRING_OF(x)
#ifndef TITLE    /* (the build can give another) */
#define TITLE               "Super Street Fighter II Turbo " SSF2T_VERSION_TEXT
#endif
#define OUTPUT_RATE         48000      /* the sound's rate as it is heard: the chip's (cs_mix_rate) taken to it */
#define QUEUE_FRAMES_MAX    6          /* sound queued beyond this many frames is dropped */
#define QUEUE_FRAMES_PANEL  2          /* and while the DSP panel is up (dsp_editor.h), beyond these */
/* the board's refresh: 8 MHz pixels, 512 a line, 262 lines */
#define FRAME_RATE_NUMERATOR    CPS2_PIXEL_CLOCK
#define FRAME_RATE_DENOMINATOR  ((uint64_t)CPS2_LINE_PIXELS * CPS2_LINES)

#define USAGE "Usage: ssf2t [--rom FOLDER or ZIP] [--script FILE [--fast]] [--frames N] [--hashes FILE]\n" \
	"             [--plain | --mode arcade|vs|training|colours] [--shadow off|player2|both] [--learn-side 1|2]\n" \
	"             [--learn-capture FILE] [--profile NAME] [--screenshot FRAME FILE.bmp]... [--key FRAME KEY]... [--resize FRAME WxH|max] [--shader NAME]\n" \
	"             [--record BASE] [--replay FILE]\n" \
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
static bool replay_pending;           /* a replay to watch, once the program has stopped (replay_wanted) */
static bool neural_pending;           /* a battle against the neural Ryu, once the program has stopped */
static std::string replay_capture;    /* --replay-capture: the replay watched written out as a capture too */
static std::string replay_wanted;
static std::string capture_wanted;    /* --learn-capture: a capture learnt from, then the window quits */
static bool replay_aid;               /* --replay: watched from the start (with --fast, a test's, the window quits
                                         after it) */
static bool runahead_pending;         /* (run-ahead) the frames ahead to run, once the program has stopped */
static std::vector<uint8_t> runahead_state;    /* the state they start from, put back after them */
static std::string replays_folder(void);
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
static struct
{
	const char *rows[4];    /* a replay's takeover panel: its rows (none: not up) and the chosen one */
	int count, chosen;
	char big[8];            /* the takeover's countdown, large in the middle */
} replay_panel;
static uint64_t run_frame;            /* the frames since the window began, across the board's restarts (the
                                         board's own count until the first) */
/* the test aids: a frame's picture into a file, and a key pressed (an SDL event) after a frame */
static struct
{
	uint64_t frame;
	const char *text;
} screenshots[AIDS_MAX], keys[AIDS_MAX];
static int screenshot_count, key_count;
static int forced_shader = -1;    /* --shader: the display shader for this run, -1 the settings' */
static char *own_folder;              /* SDL's folder for the game's own files, with its separator */
static char settings_path[1100], eeprom_path[1100];

/* ---- the picture ---- */

/* The picture's place in the window: as large as it fits, in the settings' shape; or with Fill the whole window. With
   Integer scaling as large as fits a whole number of times the game's lines (with square pixels its columns too, so
   every pixel is the same size; else the width keeps the shape), a border round it; a window too small for once
   its size takes the picture as large as it fits */
static SDL_Rect picture_place(int out_width, int out_height)
{
	const double shape = port_settings.aspect == ASPECT_4_3 ? 4.0 / 3.0
		: port_settings.aspect == ASPECT_STRETCH ? 16.0 / 9.0 : (double)VIDEO_WIDTH / VIDEO_HEIGHT;
	SDL_Rect place;

	if (port_settings.aspect == ASPECT_FILL)
		return SDL_Rect{ 0, 0, out_width, out_height };
	if (port_settings.integer_scale)
	{
		int times = out_height / VIDEO_HEIGHT;
		const auto width_at = [&](int n) {
			return port_settings.aspect == ASPECT_PIXELS ? VIDEO_WIDTH * n : (int)(VIDEO_HEIGHT * n * shape + 0.5);
		};
		while (times > 0 && width_at(times) > out_width)
			times--;
		if (times > 0)
		{
			place.w = width_at(times);
			place.h = VIDEO_HEIGHT * times;
			place.x = (out_width - place.w) / 2;
			place.y = (out_height - place.h) / 2;
			return place;
		}
	}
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
	shadow_draw(place);    /* (the Shadow's readout, when asked for) */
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

/* --record BASE: each frame shown, its picture (raw ARGB8888 at the window's size) onto BASE.argb and its sound as
   heard (16-bit stereo at OUTPUT_RATE, the custom music in it) onto BASE.pcm, frame for frame, so the two stay together as the board's 59.64
   frames a second run; a paused menu's frame has a frame's silence (a test aid, for footage) */
/* (a frame heard: queue_sound) the frame's sound as it is heard: the board's at OUTPUT_RATE, with the custom music
   mixed in (soundtrack.h), for the queue and for --record */
static std::vector<int16_t> heard;
static SDL_AudioStream *to_output;    /* the chip's rate to OUTPUT_RATE, a frame at a time */

static FILE *record_picture, *record_sound;
static double record_owed;    /* (a paused menu's silence: the samples a frame owes, carried between frames) */
static bool record_held;      /* (a replay held still: its frames are silent in the window, so in the recording) */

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

		record_owed += (double)OUTPUT_RATE * FRAME_RATE_DENOMINATOR / FRAME_RATE_NUMERATOR;
		const size_t pairs = SDL_min((size_t)record_owed, sizeof(silence) / sizeof(silence[0]) / 2);
		record_owed -= pairs;
		fwrite(silence, sizeof(int16_t), pairs * 2, record_sound);
		return;
	}
	fwrite(heard.data(), sizeof(int16_t), heard.size(), record_sound);    /* (the frame as heard: queue_sound) */
}

/* (a room's match) the line at the top of the window, on a dark band */
static void draw_banner(void)
{
	static const SDL_Color yellow = { 255, 220, 64, 255 }, shade = { 0, 0, 0, 160 };
	int width = 0, height = 0;

	if (!netplay_banner[0] || !frontend_font.sheet)
		return;
	display_output_size(&width, &height);
	const int scale = SDL_max(1, height / 540);    /* (larger in a large window, as the version's) */
	const int text_width = letters_width(&frontend_font, netplay_banner, scale);
	const SDL_Rect band = { (width - text_width) / 2 - 6 * scale, 2 * scale, text_width + 12 * scale,
		(LETTERS_CELL + 4) * scale };

	display_fill(band, shade);
	letters_draw(&frontend_font, netplay_banner, 4 * scale, scale, yellow, width);
}

/* The match score: each side's matches won, as the top line's band (draw_banner) but at the foot of the window, in
   VS Mode (a Shadow's battle too) and the neural AI's battle. Counted from the match rules' decisions
   (match_rules_match_decided), not online: a rollback decides a match again. It starts again with the mode or the
   battle, and when the characters are chosen again */
#define SCORE_FIRST_STATE  0x06    /* curr_gamestate from the stage's load on (the round's start) to its result */
#define SCORE_LAST_STATE   0x0E
static int score_wins[2];
static bool neural_battle_running;    /* run_neural_battle's loop: its rules are netplay_rules */

static const match_rules_state *score_rules(void)
{
	if (neural_battle_running)
		return netplay_rules;
	return netplay_rules ? NULL : modes_versus_rules();
}

static void score_match_decided(int winner)
{
	if (score_rules() && (winner == 0 || winner == 1))
		score_wins[winner]++;
}

static void draw_match_score(void)
{
	static const SDL_Color yellow = { 255, 220, 64, 255 }, shade = { 0, 0, 0, 160 };
	const match_rules_state *rules = score_rules();

	if (!rules || !rules->chosen || rules->phase == MATCH_RULES_SELECT)
	{
		score_wins[0] = score_wins[1] = 0;    /* (a new mode, battle or choice of characters: a new score) */
		return;
	}
	const uint16_t gamestate = ram16(RAM_CURR_GAMESTATE);
	if (rules->phase != MATCH_RULES_FIGHTING || gamestate < SCORE_FIRST_STATE || gamestate > SCORE_LAST_STATE
		|| ram8(RAM_PLAYERS_IN_PLAY) != 3 || !frontend_font.sheet)
		return;
	char text[24];
	snprintf(text, sizeof(text), "%d : %d", score_wins[0], score_wins[1]);
	int width = 0, height = 0;
	display_output_size(&width, &height);
	const int scale = SDL_max(1, height / 540);    /* (as the top line's) */
	const int text_width = letters_width(&frontend_font, text, scale);
	const int y = height - (LETTERS_CELL + 2) * scale;
	const SDL_Rect band = { (width - text_width) / 2 - 6 * scale, y - 2 * scale, text_width + 12 * scale,
		(LETTERS_CELL + 4) * scale };

	display_fill(band, shade);
	letters_draw(&frontend_font, text, y, scale, yellow, width);
}

/* (a replay) the takeover panel's rows on a dark box in the middle, or its countdown large */
static void draw_replay_panel(void)
{
	static const SDL_Color white = { 255, 255, 255, 255 }, yellow = { 255, 220, 64, 255 }, shade = { 0, 0, 0, 190 };
	int width = 0, height = 0;

	if ((!replay_panel.count && !replay_panel.big[0]) || !frontend_font.sheet)
		return;
	display_output_size(&width, &height);
	const int scale = SDL_max(1, height / 360), line = (LETTERS_CELL + 6) * scale;
	if (replay_panel.count)
	{
		int widest = 0;
		for (int row = 0; row < replay_panel.count; row++)
			widest = SDL_max(widest, letters_width(&frontend_font, replay_panel.rows[row], scale));
		const int top = (height - replay_panel.count * line) / 2;
		display_fill(SDL_Rect{ (width - widest) / 2 - 12 * scale, top - 8 * scale, widest + 24 * scale,
			replay_panel.count * line + 12 * scale }, shade);
		for (int row = 0; row < replay_panel.count; row++)
			letters_draw(&frontend_font, replay_panel.rows[row], top + row * line, scale,
				row == replay_panel.chosen ? yellow : white, width);
	}
	if (replay_panel.big[0] && frontend_title_font.sheet)
	{
		const int big = SDL_max(2, height / 120);
		letters_draw(&frontend_title_font, replay_panel.big, (height - LETTERS_CELL * big) / 2, big, yellow, width);
	}
}

/* (the title and attract screens) the version and build number in the picture's bottom left corner, small and dim */
static void draw_version(void)
{
	static const SDL_Color dim = { 170, 170, 170, 255 }, shade = { 0, 0, 0, 120 };
	int width = 0, height = 0;

	if (!modes_menu_up() || !frontend_font.sheet)
		return;
	display_output_size(&width, &height);
	const SDL_Rect place = picture_place(width, height);
	const int scale = SDL_max(1, place.h / 540), margin = place.h / 100 + 2;
	const char *text = "v" SSF2T_VERSION " build " SSF2T_STRING(SSF2T_BUILD) " " SSF2T_COMMIT;
	const int text_width = letters_width(&frontend_font, text, scale);
	const SDL_Rect band = { place.x + margin - 3 * scale, place.y + place.h - margin - LETTERS_CELL * scale - 2 * scale,
		text_width + 6 * scale, LETTERS_CELL * scale + 4 * scale };

	display_fill(band, shade);
	letters_draw_at(&frontend_font, text, place.x + margin, place.y + place.h - margin - LETTERS_CELL * scale, scale,
		dim);
}

static void show_frame(void)
{
	frontend_draw_game();
	{
		int out_width = 0, out_height = 0;
		display_output_size(&out_width, &out_height);
		const SDL_Rect place = picture_place(out_width, out_height);

		{
			/* (a rematch's stage load, online or in VS Mode: taken to black before the old stage's layers go) */
			static int cover_frames;
			const int cover = match_rules_cover(netplay_rules ? netplay_rules : modes_versus_rules(), &cover_frames);

			if (cover)
			{
				const SDL_Color black = { 0, 0, 0, (Uint8)cover };

				display_fill(place, black);
			}
		}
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
	}
	{
		/* (a player who asked to choose characters again after this match, online or in VS Mode: on their side, at
		   the bottom) */
		const match_rules_state *rules = netplay_rules ? netplay_rules : modes_versus_rules();
		int width = 0, height = 0;

		display_output_size(&width, &height);
		for (int player = 0; player < 2 && rules && frontend_font.sheet; player++)
			if (rules->wants_select[player])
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
	draw_match_score();
	draw_banner();
	draw_replay_panel();
	draw_version();
	for (int index = 0; index < screenshot_count; index++)
		if (screenshots[index].frame == run_frame)
			save_screenshot(screenshots[index].text);
	record_frame(record_held);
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
	display_settings(forced_shader >= 0 ? (display_shader)forced_shader : port_settings.shader,
		port_settings.present);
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
	wanted.freq = OUTPUT_RATE;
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

	/* (the chip's samples to OUTPUT_RATE: SDL's resampler, its state carried from frame to frame) */
	if (!to_output)
		to_output = SDL_NewAudioStream(AUDIO_S16SYS, 2, (int)cs_mix_rate(), AUDIO_S16SYS, 2, OUTPUT_RATE);
	heard.clear();
	if (to_output && count && SDL_AudioStreamPut(to_output, samples, (int)(count * sizeof(int16_t))) == 0)
	{
		heard.resize((size_t)SDL_AudioStreamAvailable(to_output) / sizeof(int16_t) & ~(size_t)1);
		if (!heard.empty())
			SDL_AudioStreamGet(to_output, heard.data(), (int)(heard.size() * sizeof(int16_t)));
	}
	count = heard.size();
	if (count)
		soundtrack_frame(heard.data(), count);
	if (!audio || !count || fast)
		return;
	if (SDL_GetQueuedAudioSize(audio) > frames_ahead * count * sizeof(int16_t))
		return;
	SDL_QueueAudio(audio, heard.data(), (Uint32)(count * sizeof(int16_t)));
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
	options_result result;

	options_wanted = false;
	if (audio)
	{
		SDL_PauseAudioDevice(audio, 1);
		SDL_ClearQueuedAudio(audio);
	}
	/* (Restart in Arcade Mode; Exit to main menu in any mode: the board started again, below) */
	result = options_run(modes_current() == MODE_ARCADE, modes_current() != MODE_NONE);
	if (result == OPTIONS_RESTART || result == OPTIONS_TITLE)
		modes_leave(result == OPTIONS_RESTART);
	apply_timing();
	if (audio)
		SDL_PauseAudioDevice(audio, 0);
	next_frame = 0;
	return result != OPTIONS_QUIT;
}

/* The Shadow Battle screen (shadow_battle.h), the game paused under it as under the options screen: a fight
   chosen there starts VS Mode, with the Shadow playing the model and both characters chosen for the players.
   A run a script is driving opens none of the screens at all, this one included (see the frame's end). */
static bool run_shadow_battle(void)
{
	bool fighting;

	if (audio)
	{
		SDL_PauseAudioDevice(audio, 1);
		SDL_ClearQueuedAudio(audio);
	}
	fighting = shadow_battle_run();
	apply_timing();
	if (audio)
		SDL_PauseAudioDevice(audio, 0);
	next_frame = 0;
	if (fighting && shadow_neural_battle())
	{
		/* (the neural Ryu's battle is an online match of its own, from the board's power-on: run_neural_battle) */
		shadow_force_battle(NULL, NULL);
		neural_pending = true;
		return false;
	}
	if (fighting)
		modes_choose(MODE_VERSUS);
	return true;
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
static akuma_choice_state local_akuma;       /* (and Akuma by Left on Ryu: akuma_choice.h) */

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
	akuma_choice_frame(&local_akuma, &inputs);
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

/* Run-ahead (the Game page's): at a frame's end, with the next frame's inputs read, the state is saved, the next
   frames are run on those inputs (the same inputs held: what a player does next is not known), unheard and only the
   last drawn, and that last one's picture is shown; then the state is put back and the frame runs as ever, heard.
   The game itself plays as it did, a state saved and loaded changing nothing; what is seen is 1 or 2 frames sooner,
   with Reduced frame delay too (each takes frames off a different part of the lag). Offline only, and not in
   Training Mode (its aids keep their own state frame by frame), --plain, --record (its sound is the real frames'),
   or without save states (the timed sound board). A control script's run plays the same with it as without (its
   state hashes the same: an integration test holds it to that), and its screenshots are the pictures shown */
static void on_frame_done(void);

static bool runahead_wanted(bool unseen)
{
	return port_settings.runahead > 0 && !unseen && !plain_run && !record_picture && !netplay_running
		&& !modes_in_training() && game_state_supported();
}

static void ahead_frame_done(void)
{
	cs_end_frame(cps2_board.cycles);    /* (the frame's sound closed, not queued: only the real frames are heard) */
	program_stop();
}

static void run_ahead(void)
{
	const size_t size = game_state_save(NULL, 0);
	if (runahead_state.size() < size)
		runahead_state.resize(size);
	game_state_save(runahead_state.data(), size);
	program_frame_done = ahead_frame_done;
	const int frames = SDL_clamp(port_settings.runahead, 1, 2);
	for (int frame = 1; frame <= frames; frame++)
	{
		const bool last = frame == frames;
		program_vblank_start = last ? video_draw : NULL;
		program_raster_line = last ? video_draw_to_line : NULL;
		program_run();
	}
	show_frame();
	game_state_load(runahead_state.data());
	program_frame_done = on_frame_done;
	program_vblank_start = video_draw;
	program_raster_line = video_draw_to_line;
}

static void on_frame_done(void)
{
	const uint64_t frame = cps2_board.frame;
	bool unseen;

	run_frame++;
	cs_end_frame(cps2_board.cycles);
	queue_sound();
	update_check_frame();
	if (hashes)
		fprintf(hashes, "%" PRIu64 " %016" PRIx64 "\n", frame, cps2_state_hash());
	unseen = modes_fast();
	const bool ahead = runahead_wanted(unseen);    /* (run-ahead: the picture shown is a frame ahead's, below) */
	if ((!unseen || screenshot_due()) && !ahead)
		show_frame();
	if (modes_take_options())
		options_wanted = true;
	/* A run a script is driving opens none of the window's screens. A script works the board's controls, and the
	   menu takes those too, so a long enough run walks the menu and would stop at the first screen that waits on
	   the window's own keys - as the Shadow's test did, on Shadow Battle and then on Online. The rows that begin
	   a mode still work, which is all a script has ever wanted of the menu. */
	if (script)
	{
		modes_take_replays();
		modes_take_online();
		modes_take_colour_editor();
		modes_take_shadow_battle();
		options_wanted = false;
	}
	if (modes_take_replays())
	{
		if (audio)
			SDL_PauseAudioDevice(audio, 1);
		std::string chosen;
		const bool start = replay_menu_run(replays_folder(), chosen);
		if (audio)
			SDL_PauseAudioDevice(audio, 0);
		next_frame = 0;
		if (start)
		{
			replay_wanted = chosen;
			replay_pending = true;
			program_stop();
			return;
		}
	}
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
		|| (modes_take_shadow_battle() && !run_shadow_battle())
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
	if (ahead)
	{
		runahead_pending = true;    /* (the frames ahead run from the window's own task: run_ahead) */
		program_stop();
	}
}

/* The board as the window starts it, and again for a restart (the EEPROM's cells kept, or the ones given) */
/* The 68000's timing as the settings have it (the Game page's Timing; --plain: frame timing, the checkers') */

static void apply_timing(void)
{
	program_cycle_timing(!plain_run && port_settings.arcade_timing ? 2 : 0);
	game_frame_delay_reduced = !plain_run && port_settings.reduced_frame_delay;    /* (game/frame_delay.h) */
	game_select_time_long = !plain_run && port_settings.long_select_time;          /* (game/select_time.h) */
	game_ai_reaction_delay = plain_run || netplay_running ? 0 : port_settings.ai_reaction_delay;    /* (offline) */
	dsp_editor_apply(netplay_running);    /* (the DSP panel's mixing: none of it in a netplay match) */
}

static void start_board(bool again, const uint16_t *given_cells = NULL)
{
	uint16_t cells[CPS2_EEPROM_WORDS];

	memcpy(cells, given_cells ? given_cells : cps2_board.eeprom.cells, sizeof(cells));
	modes_board_started();
	akuma_place_enable(!plain_run);    /* (Akuma's place on the select screen: the window's, not the arcade's) */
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

/* An online match's own state beside the game's (saved and loaded with it, in its checksum): its rules, the players'
   custom colour steps on the select screen, and Akuma's choice. Rooms keep the same and more (netplay_room.cpp) */
struct netplay_port_state
{
	match_rules_state rules;
	palette_choice_state palettes;
	akuma_choice_state akuma;
};

/* The port's state at a match's start for the host's options */
static void netplay_port_start(netplay_port_state &port, uint32_t options, int revision = MATCH_RULES_REVISION)
{
	memset(&port, 0, sizeof(port));
	match_rules_start(&port.rules, revision);
	palette_choice_start(&port.palettes);
	akuma_choice_start(&port.akuma);
	port.akuma.banned = (uint8_t)(options >> 11 & 1u);    /* (the host's Akuma) */
}

/* The online match's rules at a frame's start: the host's turbo and difficulty, the colour steps, Akuma's choice, the
   match's own rules (the next match at once, or the choice again when asked) and the joins. A room's matches run the
   same (netplay_room.cpp's before_frame), and so does a replay */
static void netplay_rules_frame(netplay_port_state &port, uint32_t options, game_inputs &inputs)
{
	modes_apply_game_settings((int)(options & 0xF), (int)(options >> 4 & 0xF));
	palette_choice_frame(&port.palettes, &inputs);
	akuma_choice_frame(&port.akuma, &inputs);
	match_rules_frame(&port.rules, &inputs);
	modes_versus_joins(&inputs.in2);
}

/* A direct match's attachment: this player's name (0xFE, its length, its bytes), then their colour sets */
#define NAME_MARK 0xFE
static std::vector<uint8_t> named_attachment(void)
{
	const size_t length = SDL_min(strlen(port_settings.netplay_name), (size_t)24);
	std::vector<uint8_t> out = { NAME_MARK, (uint8_t)length };

	out.insert(out.end(), port_settings.netplay_name, port_settings.netplay_name + length);
	const std::vector<uint8_t> colours = colours_encode();
	out.insert(out.end(), colours.begin(), colours.end());
	return out;
}

/* The other player's attachment taken apart: their name (empty without one) and their colour sets */
static void split_attachment(const std::vector<uint8_t> &got, std::string &name, std::vector<uint8_t> &colours)
{
	if (got.size() >= 2 && got[0] == NAME_MARK && got.size() >= 2u + got[1])
	{
		name.assign(got.begin() + 2, got.begin() + 2 + got[1]);
		colours.assign(got.begin() + 2 + got[1], got.end());
	}
	else
	{
		name.clear();
		colours = got;
	}
}

/* ---- replays (replay.h) ---- */

static std::string replays_folder(void)
{
	return std::string(own_folder ? own_folder : "") + "replays";
}

void frontend_save_replay(replay_data &replay)
{
	replay.game_id = MATCH_RULES_GAME_ID(NETPLAY_GAME_ID ^ game_assets_variant());
	replay.build = SSF2T_VERSION_TEXT;
	replay.made = (uint64_t)time(NULL);
	std::string path, problem;
	if (replay.frames() == 0)
		return;
	if (replay_save(replay, replays_folder(), path, problem))
		fprintf(stderr, "replay: saved %s (%d frames)\n", path.c_str(), replay.frames());
	else
		fprintf(stderr, "replay: %s\n", problem.c_str());
}

/* The frames a match's recording keeps: those every player's input is known for (a mispredicted frame past them is
   left out) */
static void replay_trim(replay_data &replay, int32_t confirmed)
{
	const size_t frames = confirmed >= 0 ? (size_t)confirmed + 1 : 0;
	if (replay.inputs.size() > frames * 4)
		replay.inputs.resize(frames * 4);
	for (auto at = replay.hashes.begin(); at != replay.hashes.end();)
		at = at->first > confirmed ? replay.hashes.erase(at) : std::next(at);
}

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
	setup.game_id = MATCH_RULES_GAME_ID(NETPLAY_GAME_ID ^ game_assets_variant());    /* (changed tables, or other match rules: another game) */
	setup.options = settings_host_options();
	setup.attachment = named_attachment();    /* (this player's name and colour sets, for the other's picture) */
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
	game_ai_reaction_delay = 0;    /* (no computer player online: the original's, on both sides) */
	/* (the match's own rules: the next match at once with the same characters, or the choice again when asked) */
	/* (and the players' custom colour choices on the select screen, by their steps alone: palette_choice.h) */
	(void)turbo;
	(void)difficulty;
	static netplay_port_state port;
	static match_rules_state &rules = port.rules;
	const uint32_t options = session->options();
	netplay_port_start(port, options);
	colours_choice_state(&port.palettes);
	akuma_choice_use(&port.akuma);
	game.port_state = &port;
	game.port_state_size = sizeof(port);
	game.before_frame = [options](game_inputs &inputs) { netplay_rules_frame(port, options, inputs); };
	/* (the match kept as a replay: the frames before it, then every frame's inputs and a hash now and then) */
	replay_data replay;
	replay.options = options;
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
			replay.preroll++;
			if (frame % 8 == 0)
				session->poll(netplay::clock::now());
		}
		game_runner_drawing(1);
		game.frame = 0;
		game.input_log = &replay.inputs;
		game.hash_log = &replay.hashes;
		fprintf(stderr, "netplay: the match starts with players in play %u, demo %u, select %u\n",
			ram8(RAM_PLAYERS_IN_PLAY), ram8(RAM_DEMO_INPUT_MODE), ram8(RAM_SELECT_STATE));
	}

	/* the match */
	netplay_rules = &rules;
	const match_rules_hooked rules_hooked(&rules);    /* (its rules at every step: match_rules.h) */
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
		static std::vector<uint8_t> peer_colours;
		std::string peer_name;
		if (const std::vector<uint8_t> *got = session->peer_attachment())
		{
			split_attachment(*got, peer_name, peer_colours);
			colours_side_from(1 - setup.local_player, &peer_colours);
			replay.names[1 - setup.local_player] = peer_name;
			replay.colours[1 - setup.local_player] = peer_colours;
		}
		else
			colours_side_from(1 - setup.local_player, NULL);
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
	game.input_log = NULL;
	game.hash_log = NULL;
	replay.names[setup.local_player] = port_settings.netplay_name;
	replay.colours[setup.local_player] = colours_encode();
	replay_trim(replay, session->stats().confirmed);
	frontend_save_replay(replay);
	colours_side_local(0, 0);
	colours_side_local(1, 1);
	colours_choice_state(&local_choice);
	akuma_choice_use(&local_akuma);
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

/* A replay's way back (stepping and rewinding): the state before every REPLAY_KEY_INTERVAL'th frame, kept as the
   replay first runs it, and the states before each frame of the stretch last gone back into, so that going back a
   frame at a time is a state loaded (the first step into a stretch runs it from its key, unseen) */
#define REPLAY_KEY_INTERVAL 60
struct replay_history
{
	std::map<int32_t, std::vector<uint8_t>> keys;
	int32_t stretch_base = -1;
	std::vector<std::vector<uint8_t>> stretch;
};

/* A replay watched: the board from its power-on with the host's options, the frames before the match run unseen,
   then the match's frames on the players' recorded inputs, each in its player's colours, the board's state hash
   compared where the replay has one (a build that runs otherwise is told where it parted). Space pauses, Tab held
   runs fast, Left held rewinds, and paused Left and Right step a frame back and on; Escape asks whether to end it
   (Y or N). Enter opens the takeover panel (1 and 2 take over at once): after the Takeover countdown setting's
   seconds the player plays that side from there with their controls (either player's bindings), the other side on
   the replay's inputs while they last, until Escape (asked too). A game controller works it by the bindings: Start
   the panel (which can end the replay too), a light attack pauses, Left and Right step. The board starts again
   offline afterwards */
static void run_replay(const std::string &path)
{
	replay_data replay;
	std::string problem;

	if (!replay_load(path, replay, problem))
	{
		netplay_message("REPLAY", ("The replay " + problem).c_str(), 4);
		quit_wanted |= replay_aid && fast;
		return;
	}
	/* (a replay played by the rules its version names, replay.h: an older one by its older rules) */
	const int revision = replay_rules_revision(replay.version);
	if (replay.game_id != MATCH_RULES_GAME_ID_OF(NETPLAY_GAME_ID ^ game_assets_variant(), revision))
		fprintf(stderr, "replay: made by another build (%s): it may run otherwise\n", replay.build.c_str());
	uint16_t own_cells[CPS2_EEPROM_WORDS];
	memcpy(own_cells, cps2_board.eeprom.cells, sizeof(own_cells));
	frontend_online_power_on(replay.options);
	netplay_running = true;
	dsp_editor_apply(netplay_running);
	modes_enable(false);
	static netplay_port_state port;
	static std::vector<uint8_t> colours[2];
	const uint32_t options = replay.options;
	const bool test_fight = (replay.flags & REPLAY_FLAG_TEST_FIGHT) != 0;
	netplay_port_start(port, options, revision);
	/* (a series fought on the stage pack's stage, every match: the browser's) */
	if (replay.flags & REPLAY_FLAG_STAGE_PACK)
	{
		if (!game_stage_pack_available())
			fprintf(stderr, "replay: fought on a stage pack, and none is here: it will run otherwise\n");
		match_rules_fix_stage(&port.rules, GAME_STAGE_PACK_ID);
	}
	colours_choice_state(&port.palettes);
	akuma_choice_use(&port.akuma);
	for (int side = 0; side < 2; side++)
	{
		colours[side] = replay.colours[side];
		colours_side_from(side, colours[side].empty() ? NULL : &colours[side]);
	}
	ssf2t_netplay_game game;
	game.port_state = &port;
	game.port_state_size = sizeof(port);
	game.before_frame = [options, test_fight](game_inputs &inputs) {
		netplay_rules_frame(port, options, inputs);
		/* (the rooms' test aid, as the room ran it: player 2's life at its last point now and then in a round) */
		if (test_fight && ram16(RAM_CURR_GAMESTATE) == 0x0A && cps2_board.frame % 120 == 0)
			set_ram16(RAM_PLAYER(1) + PLAYER_LIFE, 0xFFFF);
	};
	{
		const uint8_t none[4] = { 0, 0, 0, 0 };
		game_runner_drawing(0);
		for (int32_t frame = 0; frame < replay.preroll; frame++)
			game.advance(none, false);
		game_runner_drawing(1);
		game.frame = 0;
	}
	netplay_rules = &port.rules;
	const match_rules_hooked rules_hooked(&port.rules);    /* (by the replay's revision: match_rules.h) */
	const std::string who = replay_name(replay, 0) + " vs " + replay_name(replay, 1);
	/* (the Shadow learns from the sides that are this player's: --learn-side's, or those with their netplay name) */
	int learn = shadow_forced_learn() ? 1 << (shadow_forced_learn() - 1) : 0;
	if (!learn && port_settings.netplay_name[0])
		for (int side = 0; side < 2; side++)
			if (!SDL_strcasecmp(replay.names[side].c_str(), port_settings.netplay_name))
				learn |= 1 << side;
	if (learn)
		fprintf(stderr, "shadow: learning from %s of the replay\n", learn == 3 ? "both sides" : learn == 1 ? "player 1" : "player 2");
	else
		fprintf(stderr, "shadow: no side of the replay is %s: nothing learnt from it (--learn-side 1|2 to choose)\n",
			port_settings.netplay_name[0] ? port_settings.netplay_name : "named");
	/* (--replay-capture: every frame as it is first run, as a capture of the match, a line a frame) */
	FILE *captured = replay_capture.empty() ? NULL : fopen(replay_capture.c_str(), "w");
	if (captured)
	{
		char head[512];

		shadow_capture_head(head, (int)sizeof(head), replay_name(replay, 0).c_str(), replay_name(replay, 1).c_str());
		fputs(head, captured);
	}
	const int32_t frames = replay.frames();
	int checked = 0, parted_at = -1;
	int32_t frame = 0, reached = 0;    /* the next frame to run, and the furthest the replay has been */
	int taker = -1;                    /* the side a player has taken over, once they play it */
	replay_history history;

	/* frame 'frame' run on its recorded inputs, or with the player's controls on the side they took over */
	auto step = [&]() {
		uint8_t inputs[4] = { 0, 0, 0, 0 };
		if (frame < frames)
			memcpy(inputs, &replay.inputs[(size_t)frame * 4], 4);
		if (taker >= 0)
		{
			const uint16_t pad = controls_pad(0) | controls_pad(1);    /* (either player's bindings) */
			inputs[taker * 2] = (uint8_t)pad;
			inputs[taker * 2 + 1] = (uint8_t)(pad >> 8);
		}
		else if (frame % REPLAY_KEY_INTERVAL == 0 && !history.keys.count(frame))
			game.save(history.keys[frame]);
		if (learn && frame >= reached)
			shadow_replay_frame(learn, (uint16_t)(inputs[0] | inputs[1] << 8), (uint16_t)(inputs[2] | inputs[3] << 8));
		game.advance(inputs, false);
		if (captured && frame >= reached)
		{
			char line[512];

			shadow_capture_line(line, (int)sizeof(line));
			fprintf(captured, "%s\n", line);
		}
		const auto expected = replay.hashes.find(frame);
		if (taker < 0 && expected != replay.hashes.end())
		{
			checked += frame >= reached;
			if (expected->second != cps2_state_hash() && parted_at < 0)
			{
				parted_at = frame;
				fprintf(stderr, "replay: out of step at frame %d (the build plays it otherwise)\n", frame);
			}
		}
		frame++;
		reached = SDL_max(reached, frame);
	};
	/* the replay back (or on, to where it has been) to 'target' frames run, its picture drawn: the state before the
	   frame before from the stretch's, made from the key before it where it has none yet */
	auto go_to = [&](int32_t target) {
		const int32_t before = target - 1, base = before / REPLAY_KEY_INTERVAL * REPLAY_KEY_INTERVAL;
		if (history.stretch_base != base)
		{
			history.stretch_base = base;
			history.stretch.clear();
		}
		if ((size_t)(before - base) < history.stretch.size())
		{
			game.load(history.stretch[(size_t)(before - base)]);
			frame = before;
		}
		else
		{
			if (history.stretch.empty())
			{
				game.load(history.keys[base]);
				frame = base;
			}
			else
			{
				game.load(history.stretch.back());
				frame = base + (int32_t)history.stretch.size() - 1;
			}
			game_runner_drawing(0);
			for (;;)
			{
				if ((size_t)(frame - base) == history.stretch.size())
					game.save(history.stretch.emplace_back());
				if (frame == before)
					break;
				step();
			}
		}
		game_runner_drawing(1);
		step();
	};

	static const char *const takeover_rows[] = { "Take over Player 1", "Take over Player 2", "End the replay",
		"Back to the replay" };
	static const char *const asking_rows[] = { "End the replay?", "Yes (Y)", "No (N)" };
	bool going = true, paused = false, choosing = false, asking = false;
	int counting = -1;      /* the side a countdown is for */
	int count_frames = 0;    /* (the countdown's frames shown, 60 a second: the board's pace) */
	next_frame = 0;
	controls_menu_reset();
	while ((frame < frames || taker >= 0) && going && !quit_wanted)
	{
		SDL_Event event;
		int stepping = 0, take = -1, answer = -1;    /* (take: a panel row chosen; answer: 1 ends, 0 keeps on) */
		bool ask = false;
		push_keys();
		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit_wanted = true;
			else if (event.type == SDL_KEYDOWN)
			{
				const SDL_Keycode key = event.key.keysym.sym;
				const bool fresh = !event.key.repeat;
				if (key == SDLK_F11 || (key == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT)))
				{
					if (fresh)
					{
						frontend_toggle_full_screen();
						frontend_save_settings();
					}
				}
				else if (asking)
				{
					if (key == SDLK_UP || key == SDLK_DOWN)
						replay_panel.chosen = 3 - replay_panel.chosen;
					else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) && fresh)
						answer = replay_panel.chosen == 1;
					else if (key == SDLK_y && fresh)
						answer = 1;
					else if ((key == SDLK_n || key == SDLK_ESCAPE) && fresh)
						answer = 0;
				}
				else if (taker >= 0)
					ask |= key == SDLK_ESCAPE && fresh;
				else if (counting >= 0)
				{
					if (key == SDLK_ESCAPE && fresh)
						counting = -1;
				}
				else if (choosing)
				{
					if (key == SDLK_UP || key == SDLK_DOWN)
						replay_panel.chosen = (replay_panel.chosen + (key == SDLK_UP ? 3 : 1)) % 4;
					else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) && fresh)
						take = replay_panel.chosen;
					else if (key == SDLK_ESCAPE && fresh)
						take = 3;
					else if ((key == SDLK_1 || key == SDLK_2) && fresh)
						take = key == SDLK_1 ? 0 : 1;
				}
				else if (key == SDLK_ESCAPE && fresh)
					ask = true;
				else if (key == SDLK_SPACE && fresh)
					paused = !paused;
				else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && fresh)
				{
					choosing = true;
					replay_panel.chosen = 0;
				}
				else if ((key == SDLK_1 || key == SDLK_2) && fresh)
					take = key == SDLK_1 ? 0 : 1;
				else if (paused && (key == SDLK_RIGHT || key == SDLK_PERIOD))
					stepping = 1;
				else if (paused && (key == SDLK_LEFT || key == SDLK_COMMA))
					stepping = -1;
			}
		}
		if (taker < 0 || asking)
		{
			/* (a game controller's, by the players' bindings: Start the panel, a punch pauses, Left and Right step;
			   in a panel the directions move, a light attack chooses and a medium one goes back) */
			const unsigned actions = controls_menu_actions();
			if (asking)
			{
				if (actions & (MENU_UP | MENU_DOWN))
					replay_panel.chosen = 3 - replay_panel.chosen;
				if (actions & (MENU_CHOOSE | MENU_START))
					answer = replay_panel.chosen == 1;
				else if (actions & MENU_BACK)
					answer = 0;
			}
			else if (counting >= 0)
				counting = (actions & MENU_BACK) ? -1 : counting;
			else if (choosing)
			{
				if (actions & (MENU_UP | MENU_DOWN))
					replay_panel.chosen = (replay_panel.chosen + ((actions & MENU_UP) ? 3 : 1)) % 4;
				if (actions & (MENU_CHOOSE | MENU_START))
					take = replay_panel.chosen;
				else if (actions & MENU_BACK)
					take = 3;
			}
			else if (actions & MENU_START)
			{
				choosing = true;
				replay_panel.chosen = 0;
			}
			else if (actions & MENU_CHOOSE)
				paused = !paused;
			else if (paused && (actions & (MENU_LEFT | MENU_RIGHT)))
				stepping = (actions & MENU_RIGHT) ? 1 : -1;
		}
		if (take >= 0)
		{
			choosing = false;
			if (take < 2)
			{
				counting = take;
				count_frames = 0;
			}
			ask |= take == 2;
		}
		if (ask)
		{
			asking = true;
			replay_panel.chosen = 2;    /* (No, at first) */
			controls_menu_reset();
		}
		if (answer >= 0)
		{
			asking = false;
			going = answer == 0;
			controls_menu_reset();
		}
		if (counting >= 0
			&& count_frames >= port_settings.replay_countdown * 60)
		{
			taker = counting;
			counting = -1;
			paused = false;
			controls_menu_reset();
			fprintf(stderr, "replay: player %d taken over at frame %d\n", taker + 1, frame);
		}
		const Uint8 *held = SDL_GetKeyboardState(NULL);
		const bool hurrying = taker < 0 && held[SDL_SCANCODE_TAB] != 0;
		const bool held_still = paused || choosing || asking || counting >= 0;
		const bool rewinding = taker < 0 && !held_still && held[SDL_SCANCODE_LEFT] != 0;
		if (taker < 0 && (stepping < 0 || rewinding))
		{
			if (frame > 1)
				go_to(frame - 1);
		}
		else if (stepping > 0 || !held_still)
		{
			step();
			if (!hurrying && !held_still)
				queue_sound();
		}
		run_frame++;    /* (still, as a menu's frames count: --key and --screenshot go by them) */
		replay_panel.count = asking ? 3 : choosing ? 4 : 0;
		for (int row = 0; row < replay_panel.count; row++)
			replay_panel.rows[row] = asking ? asking_rows[row] : takeover_rows[row];
		replay_panel.big[0] = '\0';
		if (counting >= 0)
		{
			const int left = port_settings.replay_countdown - count_frames++ / 60;
			snprintf(replay_panel.big, sizeof(replay_panel.big), "%d", SDL_clamp(left, 1, 99));
		}
		const int seconds = (int)(SDL_min(frame, frames) / 60), total = (int)(frames / 60);
		if (taker >= 0)
			snprintf(netplay_banner, sizeof(netplay_banner), "PLAYER %d: YOU  PLAYER %d: %s  Escape stops",
				taker + 1, 2 - taker, frame < frames ? "THE REPLAY" : "IDLE");
		else if (counting >= 0)
			snprintf(netplay_banner, sizeof(netplay_banner), "TAKING OVER PLAYER %d  Escape cancels", counting + 1);
		else
			snprintf(netplay_banner, sizeof(netplay_banner), "%s %s  %d:%02d / %d:%02d%s",
				paused ? "PAUSED" : rewinding ? "REWIND" : "REPLAY", who.c_str(), seconds / 60, seconds % 60,
				total / 60, total % 60, parted_at >= 0 ? "  (out of step)" : "");
		record_held = held_still;
		if (!hurrying || frame % 4 == 0 || held_still)
			show_frame();
		if (frames_wanted && (uint64_t)frame >= frames_wanted)
			break;
		if (!fast && !hurrying)
			wait_for_frame();
		else if (held_still)
			SDL_Delay(16);
	}
	replay_panel.count = 0;
	replay_panel.big[0] = '\0';
	record_held = false;
	fprintf(stderr, "replay: %s, %d frames, %d hashes checked, %s\n", who.c_str(), frames, checked,
		parted_at < 0 ? "all matched" : "out of step");
	if (captured)
	{
		fclose(captured);
		fprintf(stderr, "replay: written as a capture to %s\n", replay_capture.c_str());
	}
	if (replay_aid && fast)
		quit_wanted = true;
	netplay_banner[0] = '\0';
	netplay_rules = NULL;
	if (learn)
		shadow_stop();
	colours_side_local(0, 0);
	colours_side_local(1, 1);
	colours_choice_state(&local_choice);
	akuma_choice_use(&local_akuma);
	netplay_running = false;
	dsp_editor_apply(netplay_running);
	modes_enable(true);
	memcpy(cps2_board.eeprom.cells, own_cells, sizeof(own_cells));
	if (audio)
		SDL_ClearQueuedAudio(audio);
	start_board(true);
	program_frame_done = on_frame_done;
	program_vblank_start = video_draw;
	program_raster_line = video_draw_to_line;
}

/* A battle against the neural Ryu (neural.h; Shadow Battle's first row), run as an online match is: the board from
   its power-on with this player's options, the online match's rules at every frame (the next match at once on another
   stage, the choice again when Start is held), player 1 this player's controls and player 2 the network's, and every
   frame's controls kept as a replay, the network's with them. So the battle is in Replays to be watched again (the
   network is not needed to play it back: what it pressed is kept), and the learner can make its frames again from
   the file, frame for frame, whatever it shows the network by then. Escape pauses it, with Resume and Exit to
   Main Menu (the game held, nothing recorded while it is up; a game controller's Back or Start works the menu). */
static void run_neural_battle(void)
{
	char problem[512];

	if (!neural_load(NULL, problem, (int)sizeof(problem)))
	{
		netplay_message("NEURAL AI", problem, 4);
		return;
	}
	uint16_t own_cells[CPS2_EEPROM_WORDS];
	memcpy(own_cells, cps2_board.eeprom.cells, sizeof(own_cells));
	const uint32_t options = settings_host_options();
	frontend_online_power_on(options);
	netplay_running = true;
	dsp_editor_apply(netplay_running);
	modes_enable(false);
	static netplay_port_state port;
	netplay_port_start(port, options);
	colours_choice_state(&port.palettes);
	akuma_choice_use(&port.akuma);
	ssf2t_netplay_game game;
	game.port_state = &port;
	game.port_state_size = sizeof(port);
	game.before_frame = [options](game_inputs &inputs) { netplay_rules_frame(port, options, inputs); };
	replay_data replay;
	replay.options = options;
	{
		/* (to the players' own character choice: both in, no attract demo, as an online match begins) */
		const uint8_t none[4] = { 0, 0, 0, 0 };
		game_runner_drawing(0);
		for (int frame = 0; frame < 4000 && !(ram8(RAM_SELECT_STATE) == 2 && ram8(RAM_PLAYERS_IN_PLAY) == 3
			&& ram8(RAM_DEMO_INPUT_MODE) == 0); frame++)
		{
			game.advance(none, false);
			replay.preroll++;
		}
		game_runner_drawing(1);
		game.frame = 0;
		game.input_log = &replay.inputs;
		game.hash_log = &replay.hashes;
	}
	netplay_rules = &port.rules;
	const match_rules_hooked rules_hooked(&port.rules);
	fprintf(stderr, "neural: a battle against the neural Ryu, recorded as a replay\n");
	bool going = true, paused = false;
	static const char *const pause_rows[2] = { "RESUME", "EXIT TO MAIN MENU" };
	next_frame = 0;
	controls_menu_reset();
	neural_battle_running = true;
	while (going && !quit_wanted)
	{
		SDL_Event event;
		int pause_take = -1;    /* (the pause menu's row chosen) */

		push_keys();
		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit_wanted = true;
			else if (event.type == SDL_KEYDOWN && !event.key.repeat)
			{
				const SDL_Keycode key = event.key.keysym.sym;

				if (key == SDLK_F11 || (key == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT)))
				{
					frontend_toggle_full_screen();
					frontend_save_settings();
				}
				else if (key == SDLK_ESCAPE)
				{
					if (paused)
						pause_take = 0;
					else
					{
						paused = true;
						replay_panel.chosen = 0;
						controls_menu_reset();
					}
				}
				else if (paused && (key == SDLK_UP || key == SDLK_DOWN))
					replay_panel.chosen = 1 - replay_panel.chosen;
				else if (paused && (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE))
					pause_take = replay_panel.chosen;
			}
		}
		if (paused)
		{
			/* (a game controller's, by the players' bindings: up and down, a choice, Back or Start resumes) */
			const unsigned menu = controls_menu_actions();

			if (menu & (MENU_UP | MENU_DOWN))
				replay_panel.chosen = 1 - replay_panel.chosen;
			if (menu & MENU_CHOOSE)
				pause_take = replay_panel.chosen;
			if (menu & (MENU_BACK | MENU_START))
				pause_take = 0;
			if (pause_take == 1)
				going = false;
			else if (pause_take == 0)
			{
				paused = false;
				next_frame = 0;    /* (on from now, not catching up the time paused) */
				controls_menu_reset();
			}
		}
		if (paused || !going)
		{
			/* (the game held under the menu: no frame worked, none recorded) */
			replay_panel.rows[0] = pause_rows[0];
			replay_panel.rows[1] = pause_rows[1];
			replay_panel.count = going ? 2 : 0;
			run_frame++;    /* (a paused picture counts as a frame, as the other paused menus' do) */
			show_frame();
			replay_panel.count = 0;
			if (!going)
				break;
			if (!fast)
				wait_for_frame();
			continue;
		}
		const uint16_t pad1 = controls_pad(0), pad2 = neural_controls(1);
		const uint8_t inputs[4] = { (uint8_t)pad1, (uint8_t)(pad1 >> 8), (uint8_t)pad2, (uint8_t)(pad2 >> 8) };
		/* (the Shadow learns this player's play, as in any fight; the training data file is kept as before too) */
		shadow_replay_frame(1, pad1, pad2);
		neural_record_frame(pad1, pad2);
		game.advance(inputs, false);
		queue_sound();
		run_frame++;
		show_frame();
		if (frames_wanted && (uint64_t)game.frame >= frames_wanted)
			break;
		if (!fast)
			wait_for_frame();
	}
	neural_battle_running = false;
	replay_panel.count = 0;
	shadow_stop();
	neural_record_close();
	replay.names[0] = port_settings.netplay_name;
	replay.names[1] = !strcmp(neural_chosen(), "ryu_vs_ryu") ? std::string("Neural Ryu")
		: std::string("Neural ") + neural_chosen();
	replay.colours[0] = colours_encode();
	frontend_save_replay(replay);
	netplay_banner[0] = '\0';
	netplay_rules = NULL;
	colours_side_local(0, 0);
	colours_side_local(1, 1);
	colours_choice_state(&local_choice);
	akuma_choice_use(&local_akuma);
	netplay_running = false;
	dsp_editor_apply(netplay_running);
	modes_enable(true);
	memcpy(cps2_board.eeprom.cells, own_cells, sizeof(own_cells));
	if (audio)
		SDL_ClearQueuedAudio(audio);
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
	game_ai_reaction_delay = 0;    /* (no computer player online: the original's, on every side) */
}

void frontend_online_end(void)
{
	colours_side_local(0, 0);
	colours_side_local(1, 1);
	colours_choice_state(&local_choice);
	akuma_choice_use(&local_akuma);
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
		else if (!strcmp(argv[index], "--replay") && has_value)
		{
			replay_wanted = argv[++index];
			replay_pending = replay_aid = true;
		}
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
		else if (!strcmp(argv[index], "--learn-capture") && has_value)
			capture_wanted = argv[++index];
		else if (!strcmp(argv[index], "--profile") && has_value)
			shadow_force_profile(argv[++index]);
		else if (!strcmp(argv[index], "--learn-side") && has_value)
		{
			const int side = atoi(argv[++index]);

			shadow_force_learn(side < 0 ? 0 : side > 2 ? 2 : side);
		}
		else if (!strcmp(argv[index], "--shadow") && has_value)
		{
			const char *choice = argv[++index];

			shadow_force(!strcmp(choice, "player2") ? SHADOW_PLAYER2 : !strcmp(choice, "both") ? SHADOW_BOTH : SHADOW_OFF);
		}
		/* (the Shadow Battle screen's own choice, made from the command line: a test aid, and a way to a known
		   fight without the menu) */
		else if (!strcmp(argv[index], "--shadow-battle") && index + 2 < argc)
		{
			const char *profile = argv[++index], *wanted = argv[++index];
			std::vector<shadow_model_item> models(SHADOW_MODELS_MOST);
			const int count = shadow_models(models.data(), SHADOW_MODELS_MOST);
			bool found = false;

			for (int each = 0; each < count && !found; each++)
			{
				const shadow_model_item &model = models[(size_t)each];
				char name[SHADOW_PROFILE_SIZE * 2];

				SDL_snprintf(name, sizeof(name), "%s", shadow_model_name(&model));
				if (!strcmp(model.profile, profile) && !strcmp(name, wanted))
				{
					shadow_force_battle(&model, NULL);
					modes_choose(MODE_VERSUS);
					found = true;
				}
			}
			if (!found)
				SDL_Log("shadow battle: %s has no model %s", profile, wanted);
		}
		/* (a replay watched written out as a capture too, frame by frame: what the Shadow and the learner read) */
		else if (!strcmp(argv[index], "--replay-capture") && has_value)
			replay_capture = argv[++index];
		/* (which of the networks in neural/ a battle is against: neural.h's neural_choose) */
		else if (!strcmp(argv[index], "--neural-net") && has_value)
			neural_choose(argv[++index]);
		/* (the neural Ryu, as the screen's first row: a test aid) */
		else if (!strcmp(argv[index], "--neural-battle"))
		{
			char problem[512];

			if (neural_load(NULL, problem, (int)sizeof(problem)))
				neural_pending = true;
			else
				SDL_Log("neural battle: %s", problem);
		}
		/* (two Shadows set against each other, as the screen's Shadow vs Shadow does: a test aid) */
		else if (!strcmp(argv[index], "--shadow-vs") && index + 4 < argc)
		{
			const char *profiles[2] = { argv[index + 1], argv[index + 3] };
			const char *wanted[2] = { argv[index + 2], argv[index + 4] };
			std::vector<shadow_model_item> models(SHADOW_MODELS_MOST);
			const int count = shadow_models(models.data(), SHADOW_MODELS_MOST);
			const shadow_model_item *sides[2] = { NULL, NULL };

			index += 4;
			for (int each = 0; each < count; each++)
				for (int side = 0; side < 2; side++)
					if (!strcmp(models[(size_t)each].profile, profiles[side])
						&& !strcmp(shadow_model_name(&models[(size_t)each]), wanted[side]) && !sides[side])
						sides[side] = &models[(size_t)each];
			if (sides[0] && sides[1])
			{
				shadow_force_battle(sides[0], sides[1]);
				modes_choose(MODE_VERSUS);
			}
			else
				SDL_Log("shadow battle: %s %s or %s %s is not a model there is", profiles[0], wanted[0], profiles[1],
					wanted[1]);
		}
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
		else if (!strcmp(argv[index], "--shader") && index + 1 < argc)
		{
			/* (a test's: the display shader by its name, the settings' passed over, so that two of them can be
			   had from the same run of the same frames) */
			for (int which = 0; which < DISPLAY_SHADERS; which++)
				if (!SDL_strcasecmp(argv[index + 1], display_shader_name((display_shader)which)))
					forced_shader = which;
			if (forced_shader < 0)
			{
				fprintf(stderr, "%s is not a shader's name\n", argv[index + 1]);
				return 1;
			}
			index++;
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
	video_stage_fixes(port_settings.stage_fixes);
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
		akuma_choice_use(&local_akuma);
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
	display_settings(forced_shader >= 0 ? (display_shader)forced_shader : port_settings.shader,
		port_settings.present);
	fprintf(stderr, "display: %s\n", display_kind_name(display_kind_open()));
	frontend_load_fonts();
	match_rules_match_decided = score_match_decided;    /* (the match score's count) */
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
	soundtrack_start(own_folder, OUTPUT_RATE);    /* (custom music: music.ini and music/ beside settings.ini) */
	soundtrack_enable(!plain_run);
	/* (the check for updates: in a person's session, not a script's, a test's or a replay's run; SSF2T_UPDATE_URL, a
	   test's, has it anyway) */
	if ((!fast && !plain_run && !script_path && !frames_wanted && !replay_aid) || getenv("SSF2T_UPDATE_URL"))
		update_check_start();
	program_vblank_start = video_draw;
	program_raster_line = video_draw_to_line;
	program_frame_done = on_frame_done;
	if (!capture_wanted.empty())
	{
		/* (--learn-capture: the capture learnt from, both sides unless --learn-side says, and the window done) */
		char problem[128];
		const int learn = shadow_forced_learn() ? 1 << (shadow_forced_learn() - 1) : 3;

		if (!shadow_learn_capture(capture_wanted.c_str(), learn, problem, sizeof(problem)))
			fprintf(stderr, "shadow: the capture %s %s\n", capture_wanted.c_str(), problem);
		quit_wanted = true;
	}
	else if (!netplay_pending && !replay_pending && !neural_pending)
		program_run();    /* (--host, --join, --replay and --neural-battle go straight to the match) */
	while ((restart_pending || netplay_pending || state_pending || replay_pending || runahead_pending || neural_pending)
		&& !quit_wanted)
	{
		if (neural_pending)
		{
			neural_pending = false;
			if (audio)
				SDL_ClearQueuedAudio(audio);
			run_neural_battle();
			if (quit_wanted || (frames_wanted && fast))
				break;
			modes_restarted();
			next_frame = 0;
			program_run();
			continue;
		}
		if (runahead_pending)
		{
			runahead_pending = false;
			run_ahead();
			program_run();    /* (on with the real frame, from where it stopped) */
			continue;
		}
		if (replay_pending)
		{
			replay_pending = false;
			if (audio)
				SDL_ClearQueuedAudio(audio);
			run_replay(replay_wanted);
			if (quit_wanted)
				break;
			modes_restarted();
			next_frame = 0;
			program_run();
			continue;
		}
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

	shadow_stop();    /* (what the Shadow was watching, kept) */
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
