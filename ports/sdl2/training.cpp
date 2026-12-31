/**
 *    Name:        training.c
 *    Description: Training Mode in the window
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    A session starts at the character choice: both players' Start buttons are worked unseen, with the picture
 *    fast-forwarded, until both are in and the select is up. Player 1 then chooses both characters from its own
 *    controls: once player 1's choice is made, its stick, buttons and Start work player 2's cursor (what was held
 *    as player 1 chose is passed on only once let go, or the button that chose for player 1 would choose for
 *    player 2 at once). The match is fought on the stage the panel names, Cammy's to begin with (or the stage
 *    pack's, game/stage_pack.h, when one was found and the panel names it): its id is put in the ladder's entry the
 *    game walks to while the choice is made, so the game's own walk takes it (the plane's flight included), and in
 *    the stage word once the walk is done. The clock is held for the whole session.
 *
 *    In a match, player 1's Start pauses the game under the panel, its options in seven tabs (after Street Fighter
 *    6's training menu); up and down the rows, left and right a value, Tab or Heavy Punch / Heavy Kick the tabs:
 *      BASIC
 *        Infinite health   each player's life is a pool of 0x7FFF, which the game's signed KO tests never see run
 *                          out, so every hit keeps its reaction, and the bar is drawn from it, a point of the bar for
 *                          each point of damage (144 when full). Three seconds (180 frames) after a player's last hit,
 *                          standing or crouching in the fight, the pool fills again. Turned off, both lives go back to
 *                          a full 144
 *        Infinite super meter  the super meter full after every frame
 *        Stage             the stage of the next match, or the ladder's own, or the stage pack's (game/stage_pack.h;
 *                          Cammy's when none was found). Changed in a match to another stage than the one fought on,
 *                          it is loaded as the panel closes: the match from its start on it, the same characters, as
 *                          VS Mode's rematch does it (match_rules.cpp: the VS screen left out, the load covered)
 *        Music             the stage's, or another stage's (or Akuma's): from the round's opening (game/music.h's
 *                          hook in the game's own choice), and at once when it is changed in a match
 *        Position reset    in a match, player 1's Select let go puts both players back: where the round started, or
 *                          with Left or Right held, in that corner, the player the row names against the wall. They
 *                          are walked there in frames worked unseen, a lead on the side the camera has to go, so that
 *                          the camera and the stage's background scroll as they do in a fight
 *        Back to character select   the play scene entered again: both choose again
 *        Exit to title     the board started again
 *      DUMMY
 *        Action            player 2's own controls, or the dummy: standing, crouching, jumping, walking towards
 *                          player 1 or away from it
 *      GUARD
 *        Guard             Off, Always, After first hit (from a hit taken until player 2 is let alone half a second)
 *                          or Random (each attack its own): back held while player 1 attacks within reach or its
 *                          projectile comes on within reach, as the game's own guard test has it
 *        Guard style       Auto (crouching, but standing while player 1 is in the air), Standing, Crouching, or
 *                          Random (each attack its own)
 *      RECORD
 *        Recording         Off; Record (player 1's controls work player 2, and what they do is kept in the slot, up to
 *                          twenty seconds, the standing about before the first press and after the last cut off);
 *                          Replay (the slot's, over and over, a second apart) and Replay any (a filled slot's at
 *                          random each time). The session's own: Off as a session starts
 *        Slot              which of eight recordings Record makes and Replay plays
 *      REVERSAL
 *        On hit, On guard, On wake-up   each Off, On or Random (one time in two), and Enter opens its page: the
 *                          moves of player 2's character (moves.h) and the recordings, each chosen or not, one of
 *                          those chosen at random each time (training_aids.cpp: a special or a super by the game's
 *                          own reversal, a normal pressed on the stun's last frame, a recording from the first free
 *                          one). The session's own
 *      DISPLAY
 *        Damage, Inputs, Frame data, Boxes   the readouts over the match (training_aids.cpp)
 *      STATES
 *        State slot, Save state, Load state   three slots of the whole game (game/state.h), kept in memory until
 *                          the window closes
 *        Shortcuts         in a match, Select and a punch saves into the slot, Select and a kick loads it
 *    The options but Recording and the reversals are kept in settings.ini (training.h's training_options), so that a
 *    session starts where the last one left off.
 *    With infinite health on a match is never won (the pool does not run out and the clock is held). With it off, a
 *    match won does not go on to the game's continue screen: the session keeps a state of each match's first round
 *    as it starts (the window's state slot 3, apart from the panel's three), and when a match is decided and the game
 *    moves on from its result it loads it, so the same match starts again from round 1.
 *    The game's addresses are named after the decompiled program's names for them.
 */
#include "training.h"

#include "game/stage_pack.h"

#include "board_io.h"
#include "training_aids.h"
#include "controls.h"
#include "frontend.h"
#include "settings.h"

#include "game/life_bar.h"
#include "game/music.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BOOT_FRAMES_MOST  4000
#define PRESS_FRAMES      6
#define PRESS_PERIOD      16
#define CAMMY_STAGE       TRAINING_CAMMY_STAGE    /* (training.h's) */
#define STAGES            16
#define STAGE_PACK_WORD   (STAGES + 1)    /* the panel's Stage after the 16: the stage pack's (GAME_STAGE_PACK_ID) */
#define SELECT_REFERENCE_STAGE 0x03       /* Guile's: the stage the packed one is walked to in the select (its rows) */
#define MATCH_RUNNING     0x0A        /* curr_gamestate while a round is fought */
#define SELECT_CHOOSING   2
#define SELECT_AFTER      4
#define SELECT_FINISH     6
#define REFILL_FRAMES     180
#define FULL_LIFE         0x90        /* the bar's full value: both players start a round with 144 */
#define LIFE_POOL         0x7FFF
#define FULL_METER        0x30
#define RAM_MATCH_ROUND   0xFF8D50u   /* u16: the round being fought, 0 the first (match_round) */
#define PLAYER_ROUNDS_WON 0x390u      /* u8: the rounds the player has won in the match */
#define RESULT_STATE      0x0E        /* curr_gamestate showing a round's result */
#define ROUND_ONE_SLOT    3           /* the window's state slot the session keeps the first round in */
#define AKUMA_MUSIC       0xD5        /* the music the game posts for Akuma (sound_req_d5_if_akuma) */
#define RAM_SOUND_WRITE   0xFF0A7Au   /* u16: the sound requests' ring, where the next goes (sound_req_write) */
#define RAM_SOUND_RING    0xFF0A7Eu   /* 16 bytes each: the sound id, the pan and a third long (sound_req_ring) */
#define RAM_BOUND_X_MIN   0xFF8C54u   /* u16: the camera's leftmost place on the stage (stage_bound_x_min) */
#define RAM_BOUND_X_MAX   0xFF8C56u   /* u16: its rightmost (stage_bound_x_max) */
#define SCREEN_WIDTH      0x180
#define RESET_FRAMES_MOST 300         /* a reset's frames worked unseen, at the most */
#define CAMERA_STEP       6           /* the camera's most in a frame (camera.cpp), near enough to the round's place */
#define BEYOND            0x40        /* past the screen's edge: the game's own clamp puts a player back on it */

/* the stages' music, by the stage (the game's table, src/table.cpp) */
extern const void *sound_req_d5_if_akuma_data_data;

static const char *const stage_names[STAGES] = {
	"Ryu", "E. Honda", "Blanka", "Guile", "Ken", "Chun-Li", "Zangief", "Dhalsim", "M. Bison", "Sagat", "Balrog",
	"Vega", "Cammy", "T. Hawk", "Fei Long", "Dee Jay"
};

/* What player 2 does, and what the recording does over it (aids_choices' dummy is the two together) */
enum
{
	ACTION_PLAYER2, ACTION_STAND, ACTION_CROUCH, ACTION_JUMP, ACTION_WALK_FORWARD, ACTION_WALK_BACK, ACTIONS_DUMMY
};
enum
{
	RECORDING_OFF, RECORDING_RECORD, RECORDING_REPLAY, RECORDING_REPLAY_ANY, RECORDINGS
};

static bool active, booting, choosing_two, panel_wanted, restart_wanted, was_matching;
static int boot_frames;
static uint16_t held_over, last_p1;

/* The panel's options: the settings' own (settings.h, training.h's training_options), so that they outlast the
   game; named here as they always were. Recording is the session's alone */
static training_options &options = port_settings.training;
static int &infinite_health = options.infinite_health;
static int &infinite_meter = options.infinite_meter;
static int &stage = options.stage;                /* (0 the ladder's) */
static int &dummy_action = options.dummy_action;
static int &guard_mode = options.guard_mode;
static int &show_damage = options.show_damage;
static int &show_inputs = options.show_inputs;
static int &show_frames = options.show_frames;
static int &show_boxes = options.show_boxes;
static int &state_slot = options.state_slot;
static int &state_shortcuts = options.state_shortcuts;
static int recording_mode;
static bool round_one_kept, match_decided;    /* (the match's first round's state kept; a match won) */
/* the stage changed in the panel being loaded: the match from its start, each player's choice put back meanwhile
   (character, colour, old, Akuma, human, formerly human: match_rules.cpp's fields) and the sides */
static bool stage_reloading, stage_reload_ok;
static int stage_cover_frames;
static uint8_t reload_choice[2][6], reload_sides;
static const uint32_t reload_fields[6] = { 0x391u, 0x3B1u, 0x3B6u, 0x3BDu, 0x38Eu, 0x3AEu };
static bool round_one_loading;                /* (the first round's state asked back: its lives to set after) */
static int &music = options.music;
static int &cornered = options.cornered;
static int &guard_style = options.guard_style;
static uint16_t game_music;    /* (the music the game chose for the round, before the hook's answer) */
static int state_request, state_request_slot;    /* (1 save, 2 load: the window does it between frames) */
static aids_choices aids;

/* A value from the settings file held inside what the panel's row has (a file of someone's own making, or one an
   older build wrote) */
static void hold(int *value, int count)
{
	if (*value < 0 || *value >= count)
		*value = 0;
}

static void hold_options(void)
{
	hold(&infinite_health, 2);
	hold(&infinite_meter, 2);
	hold(&stage, STAGE_PACK_WORD + 1);
	hold(&music, STAGES + 2);
	hold(&cornered, 2);
	hold(&dummy_action, ACTIONS_DUMMY);
	hold(&guard_mode, GUARDS);
	hold(&guard_style, GUARD_STYLES);
	hold(&show_damage, 2);
	hold(&show_inputs, 2);
	hold(&show_frames, 2);
	hold(&show_boxes, 2);
	hold(&state_slot, 3);
	hold(&state_shortcuts, 2);
	hold(&options.recording_slot, AIDS_SLOTS);
}

static void page_load(void);

/* SSF2T_TRAINING_STAGE, for the tests: the panel's Stage for the session over the settings' (0 the ladder's, 1-16
   the ROM's stages' ids + 1, 17 the stage pack's) */
static void stage_from_env(void)
{
	const char *wanted = getenv("SSF2T_TRAINING_STAGE");

	if (wanted && *wanted)
		stage = SDL_clamp(atoi(wanted), 0, STAGE_PACK_WORD);
}

/* The panel's values into what the aids work by */
static void sync_choices(void)
{
	static const int actions[ACTIONS_DUMMY] = { DUMMY_OFF, DUMMY_STAND, DUMMY_CROUCH, DUMMY_JUMP, DUMMY_WALK_FORWARD,
		DUMMY_WALK_BACK };
	static const int recordings[RECORDINGS] = { DUMMY_OFF, DUMMY_RECORD, DUMMY_REPLAY, DUMMY_REPLAY_ANY };

	aids.slot = options.recording_slot;
	aids.dummy = recording_mode != RECORDING_OFF ? recordings[recording_mode] : actions[dummy_action];
	aids.guard = guard_mode;
	aids.guard_style = guard_style;
	aids.damage = show_damage != 0;
	aids.inputs = show_inputs != 0;
	aids.frames = show_frames != 0;
	aids.boxes = show_boxes != 0;
}

/* game/life_bar.h: with infinite health on, the bars are the session's (set from the pool after every frame), so
   the game's own step down toward the life (which the pool is always far above) is held; else it would take a
   point off on each of the frame's ticks, and the bar's end would jump with the ticks a frame has */
static bool life_bar_hold(int player)
{
	(void)player;
	return infinite_health != 0;
}

/* the health rule's own */
static int hit_countdown[2];
static uint16_t last_life[2];
static bool health_was_on;

static uint32_t player_field(int player, uint32_t field)
{
	return RAM_PLAYER(player) + field;
}

static bool matching(void)
{
	return ram16(RAM_CURR_GAMESTATE) == MATCH_RUNNING;
}

static bool selecting(void)
{
	return ram8(RAM_SELECT_STATE) == SELECT_CHOOSING;
}

/* ---- the music ---- */

/* The sound id of the panel's music choice (1-16 the stages', the last Akuma's) */
static uint16_t music_id(int choice)
{
	if (choice == STAGES + 1)
		return AKUMA_MUSIC;
	return ((const uint16_t *)sound_req_d5_if_akuma_data_data)[choice - 1];
}

/* game/music.h: the round's music as the panel has it */
static uint16_t music_choice(uint16_t sound_id)
{
	game_music = sound_id;
	if (getenv("SSF2T_PROBE_MUSIC"))    /* (the test aid's log: the game's choice, and what is posted) */
		printf("music game %04x posted %04x\n", sound_id, music ? music_id(music) : sound_id);
	return music ? music_id(music) : sound_id;
}

/* A sound request put in the game's ring as its sound_req_ring_put does (the sound board takes it as it takes the
   game's own) */
static void post_sound(uint16_t sound_id)
{
	const uint16_t write = ram16(RAM_SOUND_WRITE);
	const uint32_t at = RAM_SOUND_RING + write;

	for (uint32_t word = 0; word < 6; word++)
		set_ram16(at + 2u * word, 0);
	set_ram16(at + 2u, sound_id);
	set_ram16(RAM_SOUND_WRITE, (uint16_t)((write + 0x10u) & 0xFF0u));
}

/* ---- the position reset ---- */

enum
{
	RESET_NONE, RESET_START, RESET_LEFT, RESET_RIGHT
};
static int resetting, reset_frames;
static bool reset_placed, select_held, select_used;
static int select_direction;
static int16_t start_x[2], start_screen_x;

static int16_t position(int player)
{
	return (int16_t)ram16(player_field(player, PLAYER_X));
}

static void place(int player, int x)
{
	set_ram16(player_field(player, PLAYER_X), (uint16_t)x);
}

/* A frame of the reset, worked unseen with both players' controls let go: while the camera is not where the reset
   wants it, both players by the screen's edge on the side it has to go (the lead past it, so that the game's clamp
   holds it on the edge, the other the round's start apart), which the camera follows as it follows a fight; then the
   players where the reset puts them (in a corner, the one against the wall past it, and the other placed from where
   the clamp left it a frame later) */
static void reset_frame(void)
{
	const int screen = (int16_t)ram16(RAM_SCREEN_X), gap = SDL_max(SDL_abs(start_x[1] - start_x[0]), 0x40);
	const int target = resetting == RESET_LEFT ? (int16_t)ram16(RAM_BOUND_X_MIN)
		: resetting == RESET_RIGHT ? (int16_t)ram16(RAM_BOUND_X_MAX) : start_screen_x;
	/* (who is on the wall's side: in a corner the row's choice, else whoever started on the left) */
	const int walled = resetting == RESET_START ? (start_x[0] <= start_x[1] ? 0 : 1) : cornered ? 0 : 1;
	const int other = 1 - walled;
	const bool there = resetting == RESET_START ? SDL_abs(target - screen) <= CAMERA_STEP : screen == target;

	pad_write(0, 0);
	pad_write(1, 0);
	if (reset_placed)
	{
		/* (a corner's second frame: the other player the round's start apart from the one the clamp put back) */
		place(other, position(walled) + (resetting == RESET_LEFT ? gap : -gap));
		resetting = RESET_NONE;
		return;
	}
	if (there || ++reset_frames > RESET_FRAMES_MOST)
	{
		if (resetting == RESET_START)
		{
			for (int player = 0; player < 2; player++)
				place(player, start_x[player] + (screen - start_screen_x));
			resetting = RESET_NONE;
			return;
		}
		place(walled, resetting == RESET_LEFT ? screen - BEYOND : screen + SCREEN_WIDTH + BEYOND);
		place(other, resetting == RESET_LEFT ? screen + gap : screen + SCREEN_WIDTH - gap);
		reset_placed = true;
		return;
	}
	{
		/* (the camera led: towards the left, the wall's player past the left edge and the other to its right) */
		const bool leftwards = target < screen;
		const int lead = resetting == RESET_START ? (leftwards == (start_x[0] <= start_x[1]) ? 0 : 1) : walled;

		place(lead, leftwards ? screen - BEYOND : screen + SCREEN_WIDTH + BEYOND);
		place(1 - lead, leftwards ? screen + gap : screen + SCREEN_WIDTH - gap);
	}
}

static void reset_start(int kind)
{
	resetting = kind;
	reset_frames = 0;
	reset_placed = false;
}

/* Player 1's Select in a match: with a punch pressed while it is held the state saved (Shortcuts), with a kick
   loaded; let go with neither, the position reset, by the direction last held with it. The game sees none of what
   player 1 holds with Select */
static uint16_t select_frame(uint16_t p1, uint16_t last)
{
	const uint16_t pressed = (uint16_t)(p1 & ~last);

	if (!(p1 & PAD_COIN))
	{
		if (select_held && !select_used)
			reset_start(select_direction);
		select_held = false;
		return p1;
	}
	if (!select_held)
	{
		select_held = true;
		select_used = false;
		select_direction = RESET_START;
	}
	if (p1 & PAD_LEFT)
		select_direction = RESET_LEFT;
	else if (p1 & PAD_RIGHT)
		select_direction = RESET_RIGHT;
	if (state_shortcuts && (pressed & (PAD_LP | PAD_MP | PAD_HP | PAD_LK | PAD_MK | PAD_HK)))
	{
		state_request = (pressed & (PAD_LP | PAD_MP | PAD_HP)) ? 1 : 2;
		state_request_slot = state_slot;
		select_used = true;
	}
	return (uint16_t)(p1 & ~(PAD_STICK | PAD_BUTTONS | PAD_COIN));
}

void training_start(void)
{
	hold_options();    /* (the settings' own: what a file holds may not be a row's) */
	stage_from_env();
	recording_mode = RECORDING_OFF;    /* (the session's own: its slots hold nothing yet) */
	active = booting = true;
	boot_frames = 0;
	resetting = RESET_NONE;
	select_held = false;
	round_one_kept = match_decided = stage_reloading = false;
	game_music_hook = music_choice;
	game_life_bar_hook = life_bar_hold;
	choosing_two = panel_wanted = restart_wanted = false;
	health_was_on = false;
	hit_countdown[0] = hit_countdown[1] = 0;
	was_matching = false;
	aids_reset();
	sync_choices();
	/* (test aids: SSF2T_PROBE_REVERSAL=<move> puts every trigger On with that move of player 2's list, "all" with
	   each special in turn, and logs each reversal; with SSF2T_PROBE_ATTACK player 1 walks at player 2 and hits
	   it; SSF2T_PROBE_VERSION=old or akuma makes player 2's choice that; SSF2T_PROBE_GUARD=<n> the Guard choice,
	   and logs each hit and guard player 2 takes) */
	if (getenv("SSF2T_PROBE_REVERSAL"))
		for (int trigger = 0; trigger < REVERSAL_TRIGGERS; trigger++)
		{
			aids.reversals[trigger].mode = REVERSAL_ON;
			aids.reversals[trigger].moves = !strcmp(getenv("SSF2T_PROBE_REVERSAL"), "all") ? ~(uint64_t)0
				: (uint64_t)1 << atoi(getenv("SSF2T_PROBE_REVERSAL"));
		}
	if (getenv("SSF2T_PROBE_REVERSAL"))
		infinite_meter = 1;
	if (getenv("SSF2T_PROBE_GUARD"))
		guard_mode = atoi(getenv("SSF2T_PROBE_GUARD"));
	if (getenv("SSF2T_PROBE_GUARD_STYLE"))
		guard_style = atoi(getenv("SSF2T_PROBE_GUARD_STYLE"));
	if (getenv("SSF2T_PROBE_MUSIC"))
		music = atoi(getenv("SSF2T_PROBE_MUSIC"));
	sync_choices();
}

void training_stop(void)
{
	active = booting = choosing_two = panel_wanted = false;
	resetting = RESET_NONE;
	game_music_hook = NULL;
	game_life_bar_hook = NULL;
	aids_stop();
}

bool training_fast(void)
{
	return active && (booting || resetting != RESET_NONE);
}

/* ---- to the character choice ---- */

/* Both Start buttons in presses, until both players are in; then nothing held until the select is up (it takes a
   newly pressed Start for a choice, so a press left down would choose the characters on its first frame) */
static void boot(void)
{
	const bool press = boot_frames % PRESS_PERIOD < PRESS_FRAMES;

	pad_write(0, 0);
	pad_write(1, 0);
	if (selecting() || boot_frames++ > BOOT_FRAMES_MOST)
	{
		booting = false;
		return;
	}
	if (ram8(RAM_PLAYERS_IN_PLAY) == 3)
		return;
	if (press)
	{
		pad_write(0, PAD_START);
		pad_write(1, PAD_START);
	}
}

/* Player 1's choice made and player 2's not: player 1's controls work player 2's cursor */
static void choose_both(void)
{
	const uint16_t held = (uint16_t)(pad_read(0) & (PAD_STICK | PAD_BUTTONS | PAD_START));

	held_over = choosing_two ? (uint16_t)(held_over & held) : held;
	choosing_two = true;
	pad_write(1, (uint16_t)(pad_read(1) | (held & ~held_over)));
	pad_write(0, (uint16_t)(pad_read(0) & (PAD_START | PAD_COIN)));
}

/* Whether the panel names the stage pack (its last word), and there is one to load */
static bool stage_packed(void)
{
	return stage == STAGE_PACK_WORD && game_stage_pack_available();
}

/* The panel's stage word as the game's stage id: the stage pack's for its last word (Cammy's when no pack was found:
   the game has no stage there), else the character's stage */
static uint16_t stage_id(void)
{
	if (stage == STAGE_PACK_WORD)
		return stage_packed() ? GAME_STAGE_PACK_ID : CAMMY_STAGE;
	return (uint16_t)(stage - 1);
}

/* The panel's stage: in the ladder's entry the game walks to while the choice is made, and in the stage word
   once it has walked */
static void choose_stage(void)
{
	const uint8_t state = ram8(RAM_SELECT_STATE);
	const uint16_t wanted = stage_id();

	if (stage == 0)
		return;
	/* (the select screen indexes the stage's own tables by its ladder's entry -- the previews it spawns -- so a
	   stage the ROM has no rows for is walked to as the reference stage and put in the stage word only once the
	   walk is done) */
	const uint16_t walked = stage_packed() ? SELECT_REFERENCE_STAGE : wanted;

	if (state == SELECT_CHOOSING || (state == SELECT_AFTER && ram8(RAM_SELECT_POST_STEP) == 0))
		set_ram16(RAM_LADDER + 2u * ram16(RAM_LADDER_INDEX), walked);
	else if ((state == SELECT_AFTER || state == SELECT_FINISH) && !matching())
		set_ram16(RAM_STAGE_NUMBER, wanted);
}

/* ---- the stage changed in a match ---- */

#define RAM_PLAYER_SIDES     0xFF82E5u
#define RAM_GAME_TIMER_B     0xFF800Eu
#define RAM_GAME_STEP_C      0xFF8010u
#define SCENE_SUBSTEP_MATCH  4
#define GS_VERSUS            0x02
#define GS_STAGE_LOAD        0x04
#define GS_STAGE_LOAD_SPAWN  4        /* (its step that starts the task loading the stage) */
#define STAGE_COVER_FRAMES   20       /* (match_rules.h's MATCH_RULES_COVER_FRAMES) */

static void put_choices_back(void)
{
	for (int player = 0; player < 2; player++)
		for (int field = 0; field < 6; field++)
			set_ram8(player_field(player, reload_fields[field]), reload_choice[player][field]);
	set_ram8(RAM_PLAYER_SIDES, reload_sides);
}

/* The panel's stage, when it names one and the match is fought on another: the match's start entered again (its
   reset), as VS Mode's rematch does (match_rules.cpp's enter_match_again), with the choices kept to put back */
static void reload_stage_if_changed(void)
{
	if (!matching() || stage == 0 || state_request || ram16(RAM_STAGE_NUMBER) == stage_id())
		return;
	for (int player = 0; player < 2; player++)
		for (int field = 0; field < 6; field++)
			reload_choice[player][field] = ram8(player_field(player, reload_fields[field]));
	reload_sides = ram8(RAM_PLAYER_SIDES);
	set_ram16(RAM_SCENE_SUBSTEP, SCENE_SUBSTEP_MATCH);
	set_ram16(RAM_CURR_GAMESTATE, 0);
	set_ram16(RAM_SCENE_WORD_C, 0);
	set_ram16(RAM_GAME_STEP_C, 0);
	set_ram16(RAM_STAGE_NUMBER, stage_id());
	stage_reloading = true;
	resetting = RESET_NONE;
	match_decided = false;
}

/* A frame of the reload: the choices and the stage kept, the VS screen and the step after it left out (straight to
   the stage's own start), until the new match's first round is fought; the players' controls let alone meanwhile */
static void stage_reload_frame(void)
{
	const uint16_t gamestate = ram16(RAM_CURR_GAMESTATE);

	pad_write(0, 0);
	pad_write(1, 0);
	put_choices_back();
	set_ram16(RAM_STAGE_NUMBER, stage_id());
	if (gamestate == GS_VERSUS)
	{
		set_ram16(RAM_CURR_GAMESTATE, GS_STAGE_LOAD);
		set_ram16(RAM_SCENE_WORD_C, GS_STAGE_LOAD_SPAWN);
		set_ram16(RAM_GAME_TIMER_B, 1);
		set_ram16(RAM_GAME_STEP_C, 0);
	}
	if (gamestate == MATCH_RUNNING)
		stage_reloading = false;
}

/* The play scene entered again: the scene word to 0, so that the game enters the play scene again itself, the
   select's own steps to 0, and both players' choice flags cleared, so that both are asked again; the screen faded
   out first, as the game's own way to the select leaves it (board_io.h), or the select's fade in stops dark */
static void back_to_select(void)
{
	screen_faded_out();
	set_ram16(RAM_SCENE, 0);
	set_ram16(RAM_SCENE_SUBSTEP, 0);
	set_ram16(RAM_CURR_GAMESTATE, 0);
	set_ram16(RAM_SCENE_WORD_C, 0);
	set_ram8(RAM_SELECT_STATE, 0);
	set_ram8(RAM_SELECT_POST_STEP, 0);
	for (int player = 0; player < 2; player++)
	{
		set_ram8(player_field(player, PLAYER_SELECT_CHOSEN), 0);
		set_ram8(player_field(player, PLAYER_SELECT_LOCKED), 0);
	}
}

/* ---- the match's aids ---- */

static void set_pool(int player)
{
	set_ram16(player_field(player, PLAYER_LIFE), LIFE_POOL);
	set_ram16(player_field(player, PLAYER_LIFE_BACKUP), LIFE_POOL);
	set_ram16(player_field(player, PLAYER_LIFE_HUD), FULL_LIFE);
	last_life[player] = LIFE_POOL;
	aids_life_set(player);
}

static void health_frame(void)
{
	if (!infinite_health)
	{
		if (health_was_on)
			for (int player = 0; player < 2; player++)
			{
				set_ram16(player_field(player, PLAYER_LIFE), FULL_LIFE);
				set_ram16(player_field(player, PLAYER_LIFE_BACKUP), FULL_LIFE);
				set_ram16(player_field(player, PLAYER_LIFE_HUD), FULL_LIFE);
				aids_life_set(player);
			}
		health_was_on = false;
		return;
	}
	if (!matching())
		return;
	for (int player = 0; player < 2; player++)
	{
		uint16_t life = ram16(player_field(player, PLAYER_LIFE));
		int bar;

		if (!health_was_on || life <= FULL_LIFE || (life & 0x8000u))
		{
			/* (the round's bring-up writes 144, the full bar: a fresh pool, not damage) */
			set_pool(player);
			hit_countdown[player] = REFILL_FRAMES;
			life = LIFE_POOL;
		}
		if (life < last_life[player])
			hit_countdown[player] = REFILL_FRAMES;
		else if (hit_countdown[player] > 0)
			hit_countdown[player]--;
		if (hit_countdown[player] == 0 && ram8(player_field(player, PLAYER_STATE_PHASE)) == 2 && life < LIFE_POOL)
		{
			const uint8_t state = ram8(player_field(player, PLAYER_STATE));

			if (state == 0 || state == 2)
			{
				set_pool(player);
				life = LIFE_POOL;
			}
		}
		/* the bar from the pool, after every frame: the game's own drawing only lowers it towards the life */
		bar = FULL_LIFE - (LIFE_POOL - life);
		set_ram16(player_field(player, PLAYER_LIFE_HUD), (uint16_t)SDL_clamp(bar, 0, FULL_LIFE));
		last_life[player] = life;
	}
	health_was_on = true;
}

/* (a test aid: SSF2T_PROBE_RESET=KIND:N[,KIND:N]... with KIND start, left or right resets so N frames into each
   round, and logs where the players and the camera are once each is done) */
static int probe_reset_frames;

static void probe_reset(void)
{
	const char *probe = getenv("SSF2T_PROBE_RESET");
	static bool logging;

	probe_reset_frames++;
	for (const char *at = probe; at && *at; at = strchr(at, ',') ? strchr(at, ',') + 1 : NULL)
	{
		const char *colon = strchr(at, ':');

		if (colon && atoi(colon + 1) == probe_reset_frames)
		{
			reset_start(!strncmp(at, "left", 4) ? RESET_LEFT : !strncmp(at, "right", 5) ? RESET_RIGHT : RESET_START);
			logging = true;
		}
	}
	if (logging && resetting == RESET_NONE)
	{
		printf("reset done x %d,%d screen %d bounds %d,%d start %d,%d screen %d frames %d\n", position(0), position(1),
			(int16_t)ram16(RAM_SCREEN_X), (int16_t)ram16(RAM_BOUND_X_MIN), (int16_t)ram16(RAM_BOUND_X_MAX), start_x[0],
			start_x[1], start_screen_x, reset_frames);
		fflush(stdout);
		logging = false;
	}
}

/* (a test aid: SSF2T_PROBE_PAD=N:BITS[,N:BITS]... holds player 1's controls BITS (board_io.h's PAD_*, hex) from N
   frames into each round to the next entry; with SSF2T_PROBE_RESET's log, where the players are) */
static uint16_t probe_pad(void)
{
	const char *probe = getenv("SSF2T_PROBE_PAD");
	uint16_t held = 0;

	for (const char *at = probe; at && *at; at = strchr(at, ',') ? strchr(at, ',') + 1 : NULL)
	{
		const char *colon = strchr(at, ':');

		if (colon && atoi(at) <= probe_reset_frames)
			held = (uint16_t)strtoul(colon + 1, NULL, 16);
	}
	if (probe && (probe_reset_frames == 105 || probe_reset_frames == 199 || probe_reset_frames == 215 || probe_reset_frames == 400))
		printf("probe pad frame %d x %d,%d\n", probe_reset_frames, position(0), position(1));
	return held;
}

void training_frame(void)
{
	uint16_t p1;

	if (!active)
		return;
	if (booting)
	{
		boot();
		return;
	}
	/* (a test aid: SSF2T_PROBE_PICK presses player 1's Light Punch in pulses while the characters are chosen) */
	if (getenv("SSF2T_PROBE_PICK") && selecting() && (boot_frames++ % PRESS_PERIOD) < PRESS_FRAMES)
		pad_write(0, (uint16_t)(pad_read(0) | PAD_LP));
	if (selecting() && ram8(player_field(0, PLAYER_SELECT_CHOSEN)) && !ram8(player_field(1, PLAYER_SELECT_CHOSEN)))
		choose_both();
	else
		choosing_two = false;
	choose_stage();
	if (stage_reloading)
		stage_reload_frame();
	/* (a test aid: player 2's choice its old version or Akuma, written as the rematch writes it) */
	if (getenv("SSF2T_PROBE_VERSION") && !matching() && ram8(player_field(1, PLAYER_SELECT_CHOSEN)))
	{
		const bool akuma = !strcmp(getenv("SSF2T_PROBE_VERSION"), "akuma");

		set_ram8(player_field(1, 0x3B6u), akuma ? 0 : 1);
		set_ram8(player_field(1, 0x3BDu), akuma ? 1 : 0);
	}
	/* (the first round's state back: it was kept with whatever the health rule had made of the lives then, the pool
	   perhaps; with infinite health off now, both lives full, as a round starts) */
	if (round_one_loading && !state_request)
	{
		round_one_loading = false;
		if (!infinite_health)
			for (int player = 0; player < 2; player++)
			{
				set_ram16(player_field(player, PLAYER_LIFE), FULL_LIFE);
				set_ram16(player_field(player, PLAYER_LIFE_BACKUP), FULL_LIFE);
				set_ram16(player_field(player, PLAYER_LIFE_HUD), FULL_LIFE);
				aids_life_set(player);
			}
		health_was_on = false;
	}
	health_frame();
	p1 = pad_read(0);
	if (matching())
	{
		/* (the round's start: where a position reset puts the players back) */
		if (!was_matching && ram16(RAM_MATCH_ROUND) == 0 && !state_request)
		{
			/* (a match's first round: its state kept, for the match to start again from once it is won) */
			state_request = 1;
			state_request_slot = ROUND_ONE_SLOT;
			round_one_kept = true;
		}
		if (!was_matching)
		{
			start_x[0] = position(0);
			start_x[1] = position(1);
			start_screen_x = (int16_t)ram16(RAM_SCREEN_X);
			probe_reset_frames = 0;
		}
		/* player 1's Start is the panel's (the game's fight takes no Start), Select the reset's and the shortcuts' */
		if ((p1 & PAD_START) && !(last_p1 & PAD_START))
			panel_wanted = true;
		probe_reset();
		/* (a test aid: SSF2T_PROBE_PANEL=N opens the panel N frames into the first round, once a session) */
		static bool probe_panel_done;
		if (getenv("SSF2T_PROBE_PANEL") && !probe_panel_done && probe_reset_frames == atoi(getenv("SSF2T_PROBE_PANEL")))
		{
			panel_wanted = true;
			probe_panel_done = true;
		}
		p1 = (uint16_t)(p1 | probe_pad());
		pad_write(0, select_frame((uint16_t)(p1 & ~PAD_START), last_p1));
		set_ram8(RAM_ROUND_TIMER_DIV, 0x28);    /* the clock held: its next second never comes */
		if (infinite_meter)
			for (int player = 0; player < 2; player++)
				set_ram8(player_field(player, PLAYER_SPECIAL_METER), FULL_METER);
		if (!was_matching)
		{
			page_load();
			aids_round();
		}
		if (resetting != RESET_NONE)
		{
			reset_frame();
			if (resetting == RESET_NONE)
				aids_round();
		}
		else
			aids_before_frame(&aids);
	}
	else
	{
		resetting = RESET_NONE;
		/* a match won: once the game moves on from its result (to the versus screen and the continue), the first
		   round again */
		if (ram16(RAM_CURR_GAMESTATE) == RESULT_STATE && (ram8(player_field(0, PLAYER_ROUNDS_WON)) >= 2
			|| ram8(player_field(1, PLAYER_ROUNDS_WON)) >= 2))
			match_decided = true;
		if (match_decided && ram16(RAM_CURR_GAMESTATE) != RESULT_STATE && round_one_kept && !state_request)
		{
			match_decided = false;
			state_request = 2;
			state_request_slot = ROUND_ONE_SLOT;
			round_one_loading = true;
		}
	}
	was_matching = matching();
	last_p1 = p1;
}

void training_draw(SDL_Rect place)
{
	/* (the stage changed in the panel: its load taken to black, as VS Mode's rematch has it, main.cpp) */
	if (active && stage_reloading && ram16(RAM_CURR_GAMESTATE) == GS_STAGE_LOAD)
	{
		const SDL_Color black = { 0, 0, 0, (Uint8)(255 * SDL_min(++stage_cover_frames, STAGE_COVER_FRAMES)
			/ STAGE_COVER_FRAMES) };

		display_fill(place, black);
	}
	else
		stage_cover_frames = 0;
	if (active && !booting && matching())
		aids_draw(&aids, place);
}

bool training_take_panel(void)
{
	const bool taken = panel_wanted;

	panel_wanted = false;
	return taken;
}

bool training_take_restart(void)
{
	const bool taken = restart_wanted;

	restart_wanted = false;
	return taken;
}

bool training_take_state_request(int *save, int *slot)
{
	const int request = state_request;

	state_request = 0;
	*save = request == 1;
	*slot = state_request_slot;
	return request != 0;
}

/* ---- the panel ---- */

/* The panel's tabs, after Street Fighter 6's training menu: a row is a value stepped by left and right, an action
   run by choosing it, or a feature still to come (shown, dimmed, and passed over) */
enum
{
	ROW_VALUE, ROW_ACTION, ROW_LATER, ROW_REVERSAL    /* (a trigger: its mode stepped, its page opened) */
};
enum
{
	DO_RESUME, DO_SELECT, DO_EXIT, DO_SAVE, DO_LOAD
};
typedef struct
{
	const char *name;
	int kind;
	int *value;                  /* (ROW_VALUE) */
	int count;
	const char *const *words;    /* (NULL: Off and On) */
	int action;                  /* (ROW_ACTION) */
	const char *hint;
} panel_row;

#define TAB_ROWS_MOST 8

typedef struct
{
	const char *name;
	panel_row rows[TAB_ROWS_MOST];
	int count;
} panel_tab;

static const char *const off_on[2] = { "Off", "On" };
static const char *const stage_words[STAGE_PACK_WORD + 1] = { "The ladder's", "Ryu", "E. Honda", "Blanka", "Guile", "Ken",
	"Chun-Li", "Zangief", "Dhalsim", "M. Bison", "Sagat", "Balrog", "Vega", "Cammy", "T. Hawk", "Fei Long", "Dee Jay",
	"Stage pack" };
static const char *const action_words[ACTIONS_DUMMY] = { "Player 2", "Stand", "Crouch", "Jump", "Walk forward",
	"Walk back" };
static const char *const recording_words[RECORDINGS] = { "Off", "Record", "Replay", "Replay any" };
static const char *const slot_words[AIDS_SLOTS] = { "1", "2", "3", "4", "5", "6", "7", "8" };
static const char *const guard_words[GUARDS] = { "Off", "Always", "After first hit", "Random" };
static const char *const mode_words[REVERSAL_MODES] = { "Off", "On", "Random" };
static const char *const trigger_names[REVERSAL_TRIGGERS] = { "ON HIT", "ON GUARD", "ON WAKE-UP" };
static const char *const state_words[3] = { "1", "2", "3" };
static const char *const music_words[STAGES + 2] = { "The stage's", "Ryu", "E. Honda", "Blanka", "Guile", "Ken",
	"Chun-Li", "Zangief", "Dhalsim", "M. Bison", "Sagat", "Balrog", "Vega", "Cammy", "T. Hawk", "Fei Long", "Dee Jay",
	"Akuma" };
static const char *const cornered_words[2] = { "Player 2 cornered", "Player 1 cornered" };
static const char *const guard_style_words[GUARD_STYLES] = { "Auto", "Standing", "Crouching", "Random" };

static panel_tab tabs[] = {
	{ "BASIC", {
		{ "Resume", ROW_ACTION, NULL, 0, NULL, DO_RESUME, "Start or Escape goes back to the match" },
		{ "Infinite health", ROW_VALUE, &infinite_health, 2, NULL, 0, "The life fills again three seconds after a hit" },
		{ "Infinite super meter", ROW_VALUE, &infinite_meter, 2, NULL, 0, "The super meter full after every frame" },
		{ "Stage", ROW_VALUE, &stage, STAGE_PACK_WORD + 1, stage_words, 0, "Another stage than the match's loads as the panel closes" },
		{ "Music", ROW_VALUE, &music, STAGES + 2, music_words, 0, "Changes at once, and for every round after" },
		{ "Position reset", ROW_VALUE, &cornered, 2, cornered_words, 0,
			"Select: the round's start. Select + Left / Right: that corner" },
		{ "Back to character select", ROW_ACTION, NULL, 0, NULL, DO_SELECT, "Both players choose again" },
		{ "Exit to title", ROW_ACTION, NULL, 0, NULL, DO_EXIT, "The board started again" } }, 8 },
	{ "DUMMY", {
		{ "Action", ROW_VALUE, &dummy_action, ACTIONS_DUMMY, action_words, 0, "Player 2: its own controls" } }, 1 },
	{ "GUARD", {
		{ "Guard", ROW_VALUE, &guard_mode, GUARDS, guard_words, 0,
			"While player 1 attacks: crouching, standing against a jump-in" },
		{ "Guard style", ROW_VALUE, &guard_style, GUARD_STYLES, guard_style_words, 0,
			"Auto: crouching, standing against a jump-in" } }, 2 },
	{ "RECORD", {
		{ "Recording", ROW_VALUE, &recording_mode, RECORDINGS, recording_words, 0,
			"Record: player 1's controls work player 2" },
		{ "Slot", ROW_VALUE, &state_slot, 0, NULL, 0, NULL } }, 2 },    /* (set below: the aids' slot) */
	{ "REVERSAL", {
		{ "On hit", ROW_REVERSAL, NULL, REVERSAL_MODES, mode_words, REVERSAL_ON_HIT,
			"As player 2 comes out of a hit: Enter chooses what" },
		{ "On guard", ROW_REVERSAL, NULL, REVERSAL_MODES, mode_words, REVERSAL_ON_GUARD,
			"As player 2 comes out of a guarded hit: Enter chooses what" },
		{ "On wake-up", ROW_REVERSAL, NULL, REVERSAL_MODES, mode_words, REVERSAL_ON_WAKE,
			"As player 2 gets up from a knockdown or a throw: Enter chooses what" } }, 3 },
	{ "DISPLAY", {
		{ "Damage", ROW_VALUE, &show_damage, 2, NULL, 0, "What hits have done" },
		{ "Inputs", ROW_VALUE, &show_inputs, 2, NULL, 0, "What each player holds, newest first" },
		{ "Frame data", ROW_VALUE, &show_frames, 2, NULL, 0, "The last move's startup / active / recovery" },
		{ "Boxes", ROW_VALUE, &show_boxes, 2, NULL, 0, "The boxes the game itself tests" } }, 4 },
	{ "STATES", {
		{ "State slot", ROW_VALUE, &state_slot, 3, state_words, 0, NULL },
		{ "Save state", ROW_ACTION, NULL, 0, NULL, DO_SAVE, "The whole game as it is now, into the slot" },
		{ "Load state", ROW_ACTION, NULL, 0, NULL, DO_LOAD, "The slot's game put back" },
		{ "Shortcuts", ROW_VALUE, &state_shortcuts, 2, NULL, 0, "In a match: Select + a punch saves, Select + a kick loads" } }, 4 },
};
#define TABS ((int)(sizeof(tabs) / sizeof(tabs[0])))
#define TAB_RECORDING 3

static int tab, row;
static bool leaving, quitting;

/* a trigger's page: its mode, then player 2's character's moves and the recordings, each chosen or not */
#define PAGE_ROWS 8    /* (under the page's own title) */
static int page = -1, page_row, page_top, page_moves, page_character = -1;
static move page_list[MOVES_MOST];

static int page_count(void)
{
	return 1 + page_moves + AIDS_SLOTS;
}

/* Player 2's character's list; what was chosen is let go when the character is another */
static void page_load(void)
{
	int character = -1;

	page_moves = aids_moves(page_list, MOVES_MOST, &character);
	if (character != page_character && page_character != -1)
		for (int trigger = 0; trigger < REVERSAL_TRIGGERS; trigger++)
			aids.reversals[trigger].moves = 0;
	page_character = character;
}

static void page_open(int trigger)
{
	page_load();
	page = trigger;
	page_row = page_top = 0;
}

static void page_move(int delta)
{
	page_row = (page_row + delta + page_count()) % page_count();
	if (page_row < page_top)
		page_top = page_row;
	else if (page_row >= page_top + PAGE_ROWS)
		page_top = page_row - PAGE_ROWS + 1;
}

/* The page's row: chosen or not (the mode stepped) */
static void page_step(int delta)
{
	reversal_choice *choice = &aids.reversals[page];

	if (page_row == 0)
		choice->mode = (choice->mode + delta + REVERSAL_MODES) % REVERSAL_MODES;
	else if (page_row <= page_moves)
		choice->moves ^= (uint64_t)1 << (page_row - 1);
	else
		choice->recordings ^= (uint8_t)(1u << (page_row - 1 - page_moves));
}

static bool page_chosen(int index)
{
	const reversal_choice *choice = &aids.reversals[page];

	if (index <= page_moves)
		return ((choice->moves >> (index - 1)) & 1u) != 0;
	return ((choice->recordings >> (index - 1 - page_moves)) & 1u) != 0;
}

static void page_name(int index, char *name, size_t size)
{
	if (index == 0)
		snprintf(name, size, "Mode");
	else if (index <= page_moves)
		snprintf(name, size, "%s", page_list[index - 1].name);
	else
		snprintf(name, size, "Recording %d%s", index - page_moves, aids_recorded(index - 1 - page_moves) ? ""
			: " (empty)");
}

static const char *page_hint(void)
{
	static char hint[96];
	const move *m;

	if (page_row == 0)
		return "Random: one time in two. Several chosen: one of them at random";
	if (page_row > page_moves)
		return "Plays the recording from the moment player 2 can act";
	m = &page_list[page_row - 1];
	if (m->flags & MOVE_NORMAL)
		return "Pressed the moment player 2 can act";
	{
		/* (the command: its directions, and its button where the command does not name it) */
		const bool named = strchr(m->motion, 'P') || strchr(m->motion, 'K');
		const char *button = named ? "" : (m->buttons & (PAD_LK | PAD_MK | PAD_HK)) ? " K" : " P";

		snprintf(hint, sizeof(hint), "%s%s: started by the game's own reversal", m->motion, button);
	}
	if (m->flags & MOVE_SUPER)
		snprintf(hint, sizeof(hint), "%s: needs a full super meter (Infinite super meter)", m->motion);
	return hint;
}

/* A trigger's row: its mode and what it answers with */
static void reversal_summary(int trigger, char *text, size_t size)
{
	const reversal_choice *choice = &aids.reversals[trigger];
	int count = 0, last = -1;

	for (int index = 0; index < page_moves; index++)
		if ((choice->moves >> index) & 1u)
		{
			count++;
			last = index;
		}
	for (int slot = 0; slot < AIDS_SLOTS; slot++)
		if ((choice->recordings >> slot) & 1u)
		{
			count++;
			last = MOVES_MOST + slot;
		}
	if (choice->mode == REVERSAL_OFF)
		snprintf(text, size, "Off");
	else if (count == 0)
		snprintf(text, size, "%s: nothing chosen", mode_words[choice->mode]);
	else if (count > 1)
		snprintf(text, size, "%s: %d moves", mode_words[choice->mode], count);
	else if (last >= MOVES_MOST)
		snprintf(text, size, "%s: Recording %d", mode_words[choice->mode], last - MOVES_MOST + 1);
	else
		snprintf(text, size, "%s: %s", mode_words[choice->mode], page_list[last].name);
}

static void hook_recording_slot(void)
{
	/* the recording tab's Slot row works the aids' own slot (eight) */
	panel_row *slot = &tabs[TAB_RECORDING].rows[1];

	slot->value = &options.recording_slot;    /* (kept with the rest: training.h) */
	slot->count = AIDS_SLOTS;
	slot->words = slot_words;
	slot->hint = "Which recording Record makes and Replay plays";
}

static const panel_row *chosen_row(void)
{
	return &tabs[tab].rows[row];
}

static void move_row(int delta)
{
	const int count = tabs[tab].count;

	if (page >= 0)
	{
		page_move(delta);
		return;
	}
	for (int tries = 0; tries < count; tries++)
	{
		row = (row + delta + count) % count;
		if (tabs[tab].rows[row].kind != ROW_LATER)
			return;
	}
}

static void move_tab(int delta)
{
	page = -1;
	tab = (tab + delta + TABS) % TABS;
	row = 0;
	if (tabs[tab].rows[0].kind == ROW_LATER)
		move_row(1);
}

static void step(int delta)
{
	const panel_row *at = chosen_row();

	if (page >= 0)
	{
		page_step(delta);
		return;
	}
	if (at->kind == ROW_REVERSAL)
	{
		int *mode = &aids.reversals[at->action].mode;

		*mode = (*mode + delta + REVERSAL_MODES) % REVERSAL_MODES;
		return;
	}
	if (at->kind != ROW_VALUE || !at->value || at->count <= 0)
		return;
	*at->value = (*at->value + delta + at->count) % at->count;
	sync_choices();
	if (at->value == &music && matching() && (music || game_music))
		post_sound(music ? music_id(music) : game_music);
}

static void choose(void)
{
	const panel_row *at = chosen_row();

	if (page >= 0)
	{
		step(1);
		return;
	}
	if (at->kind == ROW_REVERSAL)
	{
		page_open(at->action);
		return;
	}
	if (at->kind == ROW_VALUE)
	{
		step(1);
		return;
	}
	if (at->kind != ROW_ACTION)
		return;
	switch (at->action)
	{
	case DO_RESUME:
		leaving = true;
		break;
	case DO_SELECT:
		back_to_select();
		stage_reload_ok = false;
		leaving = true;
		break;
	case DO_EXIT:
		restart_wanted = true;
		stage_reload_ok = false;
		leaving = true;
		break;
	case DO_SAVE:
	case DO_LOAD:
		state_request = at->action == DO_SAVE ? 1 : 2;
		state_request_slot = state_slot;
		leaving = true;
		break;
	default:
		break;
	}
}

/* Back: from a trigger's page to its tab, from a tab to the match */
static void back(void)
{
	if (page >= 0)
		page = -1;
	else
		leaving = true;
}

static void key_down(const SDL_KeyboardEvent *key)
{
	const SDL_Scancode start = (SDL_Scancode)port_settings.bindings[0][ACTION_START].key;

	if (key->repeat && key->keysym.sym != SDLK_UP && key->keysym.sym != SDLK_DOWN)
		return;
	if (key->keysym.scancode == start && start != SDL_SCANCODE_UNKNOWN)
	{
		leaving = true;
		return;
	}
	switch (key->keysym.sym)
	{
	case SDLK_UP: move_row(-1); break;
	case SDLK_DOWN: move_row(1); break;
	case SDLK_LEFT: step(-1); break;
	case SDLK_RIGHT: step(1); break;
	case SDLK_TAB: move_tab((key->keysym.mod & KMOD_SHIFT) ? -1 : 1); break;
	case SDLK_PAGEUP: case SDLK_LEFTBRACKET: move_tab(-1); break;
	case SDLK_PAGEDOWN: case SDLK_RIGHTBRACKET: move_tab(1); break;
	case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: choose(); break;
	case SDLK_ESCAPE: case SDLK_BACKSPACE: back(); break;
	default: break;
	}
}

/* The game controllers' actions (controls.h: by each player's bindings, a fightstick's too) */
static void menu_actions(void)
{
	const unsigned actions = controls_menu_actions();

	if (actions & MENU_TAB_PREV)
		move_tab(-1);
	if (actions & MENU_TAB_NEXT)
		move_tab(1);
	if (actions & MENU_UP)
		move_row(-1);
	if (actions & MENU_DOWN)
		move_row(1);
	if (actions & MENU_LEFT)
		step(-1);
	if (actions & MENU_RIGHT)
		step(1);
	if (actions & MENU_CHOOSE)
		choose();
	else if (actions & MENU_BACK)
		back();
	else if (actions & MENU_START)
		leaving = true;
}

static void draw(void)
{
	static const SDL_Color white = { 255, 255, 255, 255 }, normal = { 200, 200, 200, 255 },
		chosen = { 255, 210, 40, 255 }, dim = { 110, 110, 110, 255 }, strip = { 60, 60, 90, 255 };
	const panel_tab *at = &tabs[tab];
	int out_width = 0, out_height = 0, scale, line, top, left, width, cell;

	frontend_draw_game();
	display_output_size(&out_width, &out_height);
	{
		const SDL_Rect whole = { 0, 0, out_width, out_height };
		const SDL_Color shade = { 0, 0, 0, 170 };

		display_fill(whole, shade);
	}
	/* (the title, the tabs, the most rows a tab has and the hint) */
	scale = SDL_max(1, SDL_min(out_height / (16 * 20), out_width / 600));
	line = 20 * scale;
	width = SDL_min(out_width - 16 * scale, 560 * scale);
	left = (out_width - width) / 2;
	top = (out_height - 16 * line) / 2 + 4 * line;
	letters_draw(&frontend_title_font, "TRAINING", top - 4 * line, scale, white, out_width);
	/* the tab strip: the names spread across the panel, the chosen one on its own ground */
	cell = width / TABS;
	for (int index = 0; index < TABS; index++)
	{
		const int x = left + index * cell, name_width = letters_width(&frontend_font, tabs[index].name, scale);
		const int y = top - 2 * line;

		if (index == tab)
		{
			const SDL_Rect box = { x + 2 * scale, y - 3 * scale, cell - 4 * scale, line };
			display_fill(box, strip);
		}
		letters_draw_at(&frontend_font, tabs[index].name, x + (cell - name_width) / 2, y, scale,
			index == tab ? chosen : normal);
	}
	for (int index = 0; page >= 0 && index <= PAGE_ROWS; index++)
	{
		const int entry = page_top + index - 1, y = top + index * line;
		char name[48], shown[48];

		if (index == 0)
		{
			snprintf(name, sizeof(name), "%s  %d / %d", trigger_names[page], page_row + 1, page_count());
			letters_draw(&frontend_font, name, y, scale, white, out_width);
			continue;
		}
		if (entry >= page_count())
			break;
		page_name(entry, name, sizeof(name));
		if (entry == 0)
			snprintf(shown, sizeof(shown), entry == page_row ? "< %s >" : "%s", mode_words[aids.reversals[page].mode]);
		else
			snprintf(shown, sizeof(shown), "%s", page_chosen(entry) ? "On" : "Off");
		letters_draw_at(&frontend_font, name, left + width * 8 / 100, y, scale, entry == page_row ? chosen : normal);
		letters_draw_at(&frontend_font, shown, left + width * 70 / 100, y, scale,
			entry == page_row ? chosen : entry == 0 || page_chosen(entry) ? normal : dim);
	}
	for (int index = 0; page < 0 && index < at->count; index++)
	{
		const panel_row *r = &at->rows[index];
		const int y = top + index * line;
		const SDL_Color colour = r->kind == ROW_LATER ? dim : index == row ? chosen : normal;

		if (r->kind == ROW_ACTION)
		{
			letters_draw(&frontend_font, r->name, y, scale, colour, out_width);
			continue;
		}
		letters_draw_at(&frontend_font, r->name, left + width * 8 / 100, y, scale, colour);
		{
			char shown[64], summary[48];
			const char *word = summary;

			if (r->kind == ROW_LATER)
				word = "Later";
			else if (r->kind == ROW_REVERSAL)
				reversal_summary(r->action, summary, sizeof(summary));
			else
				word = (r->words ? r->words : off_on)[SDL_clamp(*r->value, 0, r->count - 1)];
			snprintf(shown, sizeof(shown), index == row && r->kind != ROW_LATER ? "< %s >" : "%s", word);
			letters_draw_at(&frontend_font, shown, left + width * 58 / 100, y, scale, colour);
		}
	}
	{
		const char *hint = page >= 0 ? page_hint() : chosen_row()->hint;

		letters_draw(&frontend_font, hint ? hint : "", top + (TAB_ROWS_MOST + 1) * line, scale, dim, out_width);
		letters_draw(&frontend_font, page >= 0 ? "Enter or Left / Right: on or off, Escape: back"
			: "Heavy Punch / Heavy Kick or Tab: the tabs", top + (TAB_ROWS_MOST + 2) * line, scale, dim, out_width);
	}
	frontend_present_menu();
}

bool training_panel_run(void)
{
	if (!frontend_font.sheet)
		return true;
	hook_recording_slot();
	page_load();
	page = -1;
	if (chosen_row()->kind == ROW_LATER)
		move_row(1);
	leaving = quitting = false;
	stage_reload_ok = true;
	controls_menu_reset();    /* (the Start that opened the panel is still down) */
	while (!leaving && !quitting)
	{
		SDL_Event event;

		draw();
		if (SDL_WaitEventTimeout(&event, 16))
			do
			{
				controls_event(&event);
				if (event.type == SDL_QUIT)
					quitting = true;
				else if (event.type == SDL_KEYDOWN)
					key_down(&event.key);
			} while (!leaving && !quitting && SDL_PollEvent(&event));
		if (!leaving && !quitting)
			menu_actions();
	}
	/* (the Start that closed the panel is still down: it must not open it again) */
	last_p1 |= PAD_START;
	if (!quitting && stage_reload_ok)
		reload_stage_if_changed();
	return !quitting;
}
