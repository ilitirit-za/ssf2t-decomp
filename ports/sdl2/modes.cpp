/**
 *    Name:        modes.c
 *    Description: the window's game modes: free play always, the speed and the difficulty from the settings, and
 *                 the title screen's menu
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    A PC takes no coins, so the board is always on free play: the coinage setting the service menu calls Free
 *    Play (0x12), with what settings_record_apply makes of it (free_play, the coinage words), is written into the
 *    work RAM after every frame, with the options screen's speed and difficulty. The service menu's own values
 *    are passed over; the EEPROM keeps whatever the game last saved. So is Demo Sound, the attract's sound and
 *    music (the Sound page's Attract sound). The boot's screens (the checks, the version, the warning) run unseen
 *    and as fast as they go, to the attract, unless the Game page's Boot screens says Show: the same frames run,
 *    only not shown. They are the frames from the board's start until the boot is done (boot_pending set, then
 *    cleared): the RAM and ROM checks come before the boot sets it. The attract's blinking FREE PLAY is left out
 *    (game/blink.h): the menu is there instead. With the Game page's Arcade order at Random, a one-player game's
 *    first eight opponents are eight of the regular characters other than the player's own, in a random order, in
 *    place of the game's prepared orders (game/ladder.h); the four bosses follow as ever.
 *
 *    The menu is up during the attract (the title, the attract demo, the rankings; not the continue or the game
 *    over), over the game's picture; the players' controls work it and reach the game only once a mode is chosen.
 *    Each mode is started the way a player would on the board, by Start:
 *      Arcade Mode     player 1's Start: player 1 against the ladder; player 2 may still join with Start
 *      VS Mode         both Starts: both choose a character; then the online match's rules (match_rules.h): the
 *                      next match at once with the same characters on another stage, or the character choice
 *                      again after the match when a player held Start a second (Select takes it back). Should a
 *                      player drop out all the same, their Start brings them back in
 *      Training Mode   training.c
 *      Online          a match against a player elsewhere (netplay_menu.c, rollback netplay)
 *      Colour Editor   the characters' colour sets (colour_editor.cpp)
 *      Options         the options screen
 *    A mode lasts until nobody is in play again (the game over, or a training session's Exit to title), or until
 *    the options' Exit to main menu or Restart (the board started again, and with Restart the mode chosen again).
 */
#include "modes.h"

#include "board_io.h"
#include "controls.h"
#include "frontend.h"
#include "match_rules.h"
#include "settings.h"
#include "shadow.h"
#include "training.h"
#include "update_check.h"

#include "game/blink.h"
#include "game/ladder.h"

#include <algorithm>
#include <random>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JOIN_FRAMES_MOST  4000    /* the most a mode's Start presses may take before it gives up */
#define PRESS_FRAMES      6       /* of every PRESS_PERIOD frames: the game sees each press start and end */
#define PRESS_PERIOD      16

enum
{
	MENU_ARCADE, MENU_VERSUS, MENU_SHADOW_BATTLE, MENU_TRAINING, MENU_ONLINE, MENU_REPLAYS, MENU_COLOURS,
	MENU_OPTIONS, MENU_ROWS
};

static game_mode mode = MODE_NONE;
static game_mode wanted = MODES;      /* --mode's, chosen as soon as the menu is up */
static bool wanted_colours;           /* --mode colours: the colour editor, as soon as the menu is up */
static int row;
static bool joining;                  /* the mode's Start presses, until its players are in */
static int join_frames;
static bool was_in_play;              /* somebody was in play since the mode began */
static uint16_t last_menu_pad;        /* the menu's controls last frame, for their edges */
static bool options_wanted, online_wanted, replays_wanted, colours_wanted, shadow_battle_wanted, enter_key;
static bool disabled;
static match_rules_state versus_rules;    /* VS Mode's: the online match's rules (match_rules.h) */
static bool leave_wanted;              /* the options' Restart or Exit to main menu */

/* ---- the board's controls by player ---- */

uint16_t pad_read(int player)
{
	const uint16_t in0 = (uint16_t)~cps2_board.in0, in1 = (uint16_t)~cps2_board.in1,
		in2 = (uint16_t)~cps2_board.in2;
	uint16_t pad = (uint16_t)((in0 >> (8 * player)) & 0x7F);

	if (player == 0)
	{
		pad |= (uint16_t)((in1 & CPS2_P1_BUTTON4 ? PAD_LK : 0) | (in1 & CPS2_P1_BUTTON5 ? PAD_MK : 0)
			| (in1 & CPS2_P1_BUTTON6 ? PAD_HK : 0) | (in2 & CPS2_START1 ? PAD_START : 0)
			| (in2 & CPS2_COIN1 ? PAD_COIN : 0));
	}
	else
	{
		pad |= (uint16_t)((in1 & CPS2_P2_BUTTON4 ? PAD_LK : 0) | (in1 & CPS2_P2_BUTTON5 ? PAD_MK : 0)
			| (in2 & CPS2_P2_BUTTON6 ? PAD_HK : 0) | (in2 & CPS2_START2 ? PAD_START : 0)
			| (in2 & CPS2_COIN2 ? PAD_COIN : 0));
	}
	return pad;
}

static void put_bit(uint16_t *port, uint16_t bit, bool pressed)
{
	*port = pressed ? (uint16_t)(*port & ~bit) : (uint16_t)(*port | bit);
}

void pad_write(int player, uint16_t pad)
{
	const int shift = 8 * player;

	cps2_board.in0 = (uint16_t)((cps2_board.in0 & ~(0x7F << shift)) | ((~pad & 0x7F) << shift));
	put_bit(&cps2_board.in1, player == 0 ? CPS2_P1_BUTTON4 : CPS2_P2_BUTTON4, pad & PAD_LK);
	put_bit(&cps2_board.in1, player == 0 ? CPS2_P1_BUTTON5 : CPS2_P2_BUTTON5, pad & PAD_MK);
	put_bit(player == 0 ? &cps2_board.in1 : &cps2_board.in2, player == 0 ? CPS2_P1_BUTTON6 : CPS2_P2_BUTTON6,
		pad & PAD_HK);
	put_bit(&cps2_board.in2, player == 0 ? CPS2_START1 : CPS2_START2, pad & PAD_START);
	put_bit(&cps2_board.in2, player == 0 ? CPS2_COIN1 : CPS2_COIN2, pad & PAD_COIN);
}

/* ---- the settings ---- */

/* Free play, the speed and the difficulty, as settings_record_apply would have them from a record with these */
void modes_apply_game_settings(int turbo, int difficulty)
{
	const uint16_t coinage = cps2_read16(ROM_COINAGE_TABLE + COINAGE_FREE_PLAY, 0xFFFFu);

	set_ram8(RAM_REGION8_OPTION, COINAGE_FREE_PLAY);
	set_ram16(RAM_COINAGE_1, coinage);
	set_ram16(RAM_COINAGE_2, coinage);
	set_ram8(RAM_START_COST_LESS_1, 0);
	set_ram8(RAM_FREE_PLAY, 1);
	set_ram8(RAM_TURBO, (uint8_t)turbo);
	set_ram16(RAM_DIFFICULTY_SETTING, (uint16_t)((ram16(RAM_DIFFICULTY_SETTING) & 0xFF00u) | (uint8_t)difficulty));
}

/* (and the attract's sound: the window's alone, so not in what a netplay match applies) */
static void apply_settings(void)
{
	modes_apply_game_settings(port_settings.turbo, port_settings.difficulty);
	set_ram8(RAM_DEMO_SOUND, port_settings.attract_sound ? 1 : 0);
}

/* (netplay) VS Mode's joins as a rule of the game's state alone: while the two players are not both in (once the boot
   is done: the attract demo included, which a Start ends), the missing Start pressed six frames of every sixteen by
   the board's frame count */
void modes_versus_joins(uint16_t *in2)
{
	const uint8_t in_play = ram8(RAM_PLAYERS_IN_PLAY);

	if (in_play == 3 || ram8(RAM_BOOT_PENDING) != 0 || cps2_board.frame % 16 >= 6)
		return;
	if (!(in_play & 1))
		*in2 = (uint16_t)(*in2 & ~CPS2_START1);
	if (!(in_play & 2))
		*in2 = (uint16_t)(*in2 & ~CPS2_START2);
}

/* ---- the modes ---- */

static bool menu_up(void)
{
	/* (the attract's: demo_input_mode is set from its title on, and not on the continue, the game over or the name
	   entry, where nobody is in play either) */
	return !disabled && mode == MODE_NONE && ram8(RAM_PLAYERS_IN_PLAY) == 0 && ram8(RAM_SERVICE_MODE_ENABLE) == 0
		&& ram8(RAM_BOOT_PENDING) == 0 && ram8(RAM_DEMO_INPUT_MODE) != 0
		&& (cps2_board.in2 & CPS2_TEST) != 0;
}

bool modes_menu_up(void)
{
	return menu_up();
}

static void begin(game_mode chosen)
{
	mode = chosen;
	joining = chosen != MODE_TRAINING;
	join_frames = 0;
	was_in_play = false;
	match_rules_start(&versus_rules, MATCH_RULES_REVISION);
	if (chosen == MODE_VERSUS)
		match_rules_hook(&versus_rules);    /* (its rules at every step) */
	if (chosen == MODE_TRAINING)
		training_start();
}

/* The menu's rows: its own, and with a newer version known (update_check.h) a row more, that opens its page */
static int menu_rows(void)
{
	return MENU_ROWS + (update_newer() ? 1 : 0);
}

static void choose(void)
{
	if (row == MENU_ROWS)
		update_open_page();
	else if (row == MENU_OPTIONS)
		options_wanted = true;
	else if (row == MENU_ONLINE)
		online_wanted = true;
	else if (row == MENU_REPLAYS)
		replays_wanted = true;
	else if (row == MENU_COLOURS)
		colours_wanted = true;
	else if (row == MENU_SHADOW_BATTLE)
		shadow_battle_wanted = true;
	else
		begin(row == MENU_ARCADE ? MODE_ARCADE : row == MENU_VERSUS ? MODE_VERSUS : MODE_TRAINING);
}

/* The menu worked by either player's controls (the stick, a punch or Start to choose) and the Enter key; none of
   them reaches the game */
static void menu_frame(void)
{
	const uint16_t pad = (uint16_t)(pad_read(0) | pad_read(1));
	const uint16_t pressed = (uint16_t)(pad & ~last_menu_pad);

	last_menu_pad = pad;
	pad_write(0, 0);
	pad_write(1, 0);
	if (wanted_colours)
	{
		wanted_colours = false;
		row = MENU_COLOURS;
		choose();
		return;
	}
	if (wanted != MODES)
	{
		row = wanted == MODE_ARCADE ? MENU_ARCADE : wanted == MODE_VERSUS ? MENU_VERSUS : MENU_TRAINING;
		wanted = MODES;
		choose();
		return;
	}
	if (row >= menu_rows())
		row = MENU_OPTIONS;    /* (the update's row gone: Check for updates turned off) */
	if (pressed & PAD_UP)
		row = (row + menu_rows() - 1) % menu_rows();
	if (pressed & PAD_DOWN)
		row = (row + 1) % menu_rows();
	/* (Start, Enter, or the controllers' menu choice: Cross or A, as every menu has it) */
	if ((controls_menu_actions() & MENU_CHOOSE) || (pressed & PAD_START) || enter_key)
		choose();
	enter_key = false;
}

/* The Start presses that bring the mode's players in: player 1's for Arcade Mode, both for VS Mode (and, once a
   match is lost, the loser's again) */
static void join_frame(void)
{
	const uint8_t in_play = ram8(RAM_PLAYERS_IN_PLAY);
	const bool press = join_frames % PRESS_PERIOD < PRESS_FRAMES;
	const uint8_t want = mode == MODE_VERSUS ? 3 : 1;

	if ((in_play & want) == want || join_frames++ > JOIN_FRAMES_MOST)
	{
		joining = false;
		join_frames = 0;
		return;
	}
	pad_write(0, 0);
	pad_write(1, 0);
	if (press && !(in_play & 1))
		pad_write(0, PAD_START);
	if (press && mode == MODE_VERSUS && !(in_play & 2))
		pad_write(1, PAD_START);
}

void modes_frame(void)
{
	uint8_t in_play;

	if (disabled)
		return;
	if (ram8(RAM_SERVICE_MODE_ENABLE) == 0)
		apply_settings();
	if (menu_up())
	{
		menu_frame();
		return;
	}
	last_menu_pad = 0xFFFF;    /* (a button held as the menu comes up does not choose) */
	enter_key = false;
	in_play = ram8(RAM_PLAYERS_IN_PLAY);
	if (mode == MODE_NONE)
	{
		/* (a game started without the menu, by the board's own Start: a control script's) */
		if (in_play && ram8(RAM_DEMO_INPUT_MODE) == 0)
			shadow_frame(false);
		return;
	}
	if (in_play)
		was_in_play = true;
	else if (was_in_play)
	{
		/* nobody in play: the game is over, and the menu comes back */
		if (mode == MODE_TRAINING)
			training_stop();
		else
			shadow_stop();
		if (mode == MODE_VERSUS)
			match_rules_hook(NULL);
		mode = MODE_NONE;
		return;
	}
	if (mode == MODE_TRAINING)
	{
		training_frame();
		return;
	}
	shadow_frame(mode == MODE_VERSUS);    /* (watching the people playing; in VS Mode perhaps playing a side) */
	if (mode == MODE_VERSUS && !joining)
	{
		/* (as online: the next match at once on another stage, or the choice again when a player held Start) */
		game_inputs inputs = { cps2_board.in0, cps2_board.in1, cps2_board.in2 };

		match_rules_frame(&versus_rules, &inputs);
		cps2_board.in0 = inputs.in0;
		cps2_board.in1 = inputs.in1;
		cps2_board.in2 = inputs.in2;
	}
	if (joining)
		join_frame();
	else if (mode == MODE_VERSUS && in_play != 3 && ram8(RAM_DEMO_INPUT_MODE) == 0)
		joining = true;    /* (a player lost the match: back in, to choose again) */
}

bool modes_key(const SDL_KeyboardEvent *key)
{
	if (!menu_up() || key->repeat)
		return false;
	switch (key->keysym.sym)
	{
	case SDLK_RETURN: case SDLK_KP_ENTER:
		if (key->keysym.mod & KMOD_ALT)
			return false;
		enter_key = true;
		return true;
	default:
		return false;
	}
}

/* (the boot: from the board's start, its checks, then while boot_pending is set) */
static bool boot_begun, boot_over;

/* game/blink.h: the attract's FREE PLAY (the credit prompt: the blink task's object, item 0x11) left out while the
   menus run */
#define BLINK_OBJECT       1
#define FREE_PLAY_PROMPT   0x11

static bool blink_filter(int kind, uint8_t item)
{
	return disabled || ram8(RAM_DEMO_INPUT_MODE) == 0 || kind != BLINK_OBJECT || item != FREE_PLAY_PROMPT;
}

/* game/ladder.h: with Arcade order at Random, eight of the twelve regular characters (the bosses, M. Bison 8 to
   Vega 11, left out) other than the player's own, shuffled; the window's own random numbers, so the game's are
   untouched. They come from the board's frame count as the character is chosen (as match_rules.cpp's stage does):
   a player's press falls on any frame, and a control script's run is the same each time. (A test aid:
   SSF2T_PROBE_LADDER logs each order made.) */
#define BOSS_FIRST  8
#define BOSS_LAST   11
#define CHARACTERS  16

static bool ladder_choice(uint8_t character, uint8_t opponents[8])
{
	std::seed_seq seed{ (uint32_t)cps2_board.frame, (uint32_t)(cps2_board.frame >> 32), (uint32_t)character };
	std::mt19937 random_numbers(seed);
	uint8_t pool[CHARACTERS];
	int count = 0;

	if (disabled || !port_settings.random_ladder)
		return false;
	for (int each = 0; each < CHARACTERS; each++)
		if ((each < BOSS_FIRST || each > BOSS_LAST) && each != character)
			pool[count++] = (uint8_t)each;
	std::shuffle(pool, pool + count, random_numbers);
	memcpy(opponents, pool, 8);
	if (getenv("SSF2T_PROBE_LADDER"))
	{
		printf("ladder for %d:", character);
		for (int index = 0; index < 8; index++)
			printf(" %d", opponents[index]);
		printf("\n");
		fflush(stdout);
	}
	return true;
}

void modes_board_started(void)
{
	boot_begun = boot_over = false;
	game_blink_hook = blink_filter;
	game_ladder_hook = ladder_choice;
}

bool modes_fast(void)
{
	const bool pending = ram8(RAM_BOOT_PENDING) != 0;

	boot_begun = boot_begun || pending;
	boot_over = boot_over || (boot_begun && !pending);
	/* (the boot's screens: the same frames, run as fast as they go and not shown) */
	if (!disabled && port_settings.skip_boot && !boot_over)
		return true;
	return mode == MODE_TRAINING && training_fast();
}

bool modes_take_options(void)
{
	const bool taken = options_wanted;

	options_wanted = false;
	return taken;
}

bool modes_take_replays(void)
{
	const bool taken = replays_wanted;

	replays_wanted = false;
	return taken;
}

const match_rules_state *modes_versus_rules(void)
{
	return !disabled && mode == MODE_VERSUS ? &versus_rules : NULL;
}

bool modes_in_training(void)
{
	return !disabled && mode == MODE_TRAINING;
}

bool modes_take_online(void)
{
	const bool taken = online_wanted;

	online_wanted = false;
	return taken;
}

bool modes_take_shadow_battle(void)
{
	const bool taken = shadow_battle_wanted;

	shadow_battle_wanted = false;
	return taken;
}

bool modes_take_colour_editor(void)
{
	const bool taken = colours_wanted;

	colours_wanted = false;
	return taken;
}

bool modes_take_restart(void)
{
	const bool taken = leave_wanted;

	leave_wanted = false;
	return taken || (mode == MODE_TRAINING && training_take_restart());
}

void modes_leave(bool again)
{
	if (again && mode != MODE_NONE)
		wanted = mode;
	leave_wanted = true;
}

void modes_restarted(void)
{
	if (mode == MODE_TRAINING)
		training_stop();
	else if (mode != MODE_NONE)
		shadow_stop();
	if (mode == MODE_VERSUS)
		match_rules_hook(NULL);
	mode = MODE_NONE;
	joining = false;
	last_menu_pad = 0xFFFF;
}

void modes_choose(game_mode chosen)
{
	wanted = chosen;
}

void modes_choose_colour_editor(void)
{
	wanted_colours = true;
}

game_mode modes_parse(const char *name)
{
	static const char *const names[MODES] = { "", "arcade", "vs", "training" };

	for (int index = MODE_ARCADE; index < MODES; index++)
		if (!SDL_strcasecmp(name, names[index]))
			return (game_mode)index;
	return MODES;
}

game_mode modes_current(void)
{
	return mode;
}

void modes_disable(void)
{
	disabled = true;
}

void modes_enable(bool on)
{
	disabled = !on;
}

/* ---- the menu's letters ---- */

void modes_draw(void)
{
	static const char *const names[MENU_ROWS] = { "ARCADE MODE", "VS MODE", "AI BATTLE", "TRAINING MODE",
		"ONLINE", "REPLAYS", "COLOUR EDITOR", "OPTIONS" };
	static const SDL_Color normal = { 220, 220, 220, 255 }, chosen = { 255, 210, 40, 255 };
	int out_width = 0, out_height = 0, scale, line, top;

	if (!menu_up() || !frontend_font.sheet)
		return;
	display_output_size(&out_width, &out_height);
	scale = SDL_max(1, (out_height + 200) / 400);
	line = 20 * scale;
	/* the rows in the lower middle of the picture (raised as far as a row more needs, to stay on it) */
	const int rows = menu_rows();
	top = SDL_min(out_height * 62 / 100, out_height - rows * line - line / 2);
	for (int index = 0; index < MENU_ROWS; index++)
		letters_draw(&frontend_font, names[index], top + index * line, scale,
			index == row ? chosen : normal, out_width);
	if (rows > MENU_ROWS)
	{
		static const SDL_Color news = { 120, 220, 255, 255 };
		char text[48];

		SDL_snprintf(text, sizeof(text), "%s AVAILABLE", update_newer());
		for (char *at = text; *at; at++)
			*at = (char)SDL_toupper((unsigned char)*at);
		letters_draw(&frontend_font, text, top + MENU_ROWS * line, scale, row == MENU_ROWS ? chosen : news, out_width);
	}
}
