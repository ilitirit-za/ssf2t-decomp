/**
 *    Name:        match_rules.cpp
 *    Description: an online match's own rules (match_rules.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    A match is decided in the frame that shows its last round's result (curr_gamestate 0x0E) with a player at two
 *    rounds: the next frame would end it (0x12), make the loser the computer's and start the loser's continue. Instead:
 *    - A rematch: the match scene (scene_substep 4) from its first gamestate, as the select leaves it, the stage chosen
 *      in the stage word and each player's choice as it was in the fight (the character, its colours, old or new,
 *      Akuma, human) kept in place. The match's reset (gamestate 0) runs; its VS screen (2) is left out for the step
 *      of gamestate 4 that starts the task loading the stage (0xC1C: the picture fades to black, the stage is drawn
 *      and fades in), and the stage intro and the round's start follow as the game has them. About three and a half
 *      seconds from the decided match to the next one's FIGHT.
 *    - Back to the choice (a player asked): the play scene entered again, as Training Mode goes back
 *      to the character choice (the scene word to 0, the select's own steps to 0, both choice flags cleared), both
 *      players kept human, the stage in the ladder's entry the select walks to and then in the stage word. From
 *      revision 2 the screen is faded out first, as the game's own way to the choice leaves it (board_io.h).
 *    The stage is random, by the board's frame count, and none of the last three played; or one fixed for every
 *    match (match_rules_fix_stage: the browser's series, on the stage pack's training stage).
 *    The match is decided in a step of its own (gamestate 0x0E lasts one step), and at the speeds past normal a frame
 *    may run two steps, so a check between frames can miss it (the loser then goes to its continue). The rules'
 *    first revision (online's until it, and its replays') was checked between frames, and a drawn game (the fifth
 *    round drawn) ended the game for both; from revision 1 (match_rules.h) they are checked at the start of every
 *    step (match_rules_hook: the game's input hook, which the rules' state, saved with the game's, keeps
 *    deterministic under rollbacks), and a drawn game is rematched too.
 */
#include "match_rules.h"

#include "board_io.h"
#include "cps2/pads.h"
#include "game/input_hook.h"
#include "game/stage_pack.h"

#include <string.h>

/* the player's fields a choice is: character, colour (colours), char_old, char_akuma, human_controlled,
   formerly_human */
static const uint32_t choice_fields[MATCH_RULES_FIELDS] = { 0x391, 0x3B1, 0x3B6, 0x3BD, 0x38E, 0x3AE };

#define PLAYER_ROUNDS_WON     0x390u
#define RAM_MATCH_ROUND       0xFF8D50u    /* u16: the round being fought, 0 the first */
#define RAM_ROUND_WINNER      0xFF8DD2u    /* u8: the round's winner, negative a draw */
#define DRAWN_ROUND           4            /* a draw in it is a drawn game */
#define RAM_PLAYER_SIDES      0xFF82E5u
#define RAM_GAME_TIMER_B      0xFF800Eu
#define RAM_GAME_STEP_C       0xFF8010u
#define SCENE_SUBSTEP_MATCH   4
#define GS_MATCH_RESET        0x00
#define GS_VERSUS             0x02
#define GS_STAGE_LOAD         0x04
#define GS_STAGE_LOAD_SPAWN   4    /* (its step that starts the task loading the stage) */
#define GS_FIGHT              0x0A
#define GS_RESULT             0x0E
#define STAGES                16
#define STAGE_PACK_REFERENCE  0x03 /* Guile's: the stage the stage pack's is walked to in the select (its rows) */

match_rules_match_decided_fn match_rules_match_decided;

void match_rules_start(match_rules_state *state, int revision)
{
	memset(state, 0, sizeof(*state));
	state->revision = (uint8_t)revision;
	state->stage = -1;
	state->recent[0] = state->recent[1] = state->recent[2] = -1;
	state->fixed_stage = -1;
}

void match_rules_fix_stage(match_rules_state *state, int stage)
{
	state->fixed_stage = (int8_t)stage;
}

static bool recent(const match_rules_state *state, int stage)
{
	return state->recent[0] == stage || state->recent[1] == stage || state->recent[2] == stage;
}

/* A stage none of the last three, by the board's frame count (the frame the match was decided in) */
static int8_t draw_stage(const match_rules_state *state)
{
	if (state->fixed_stage >= 0)
		return state->fixed_stage;
	uint32_t mixed = (uint32_t)cps2_board.frame * 2654435761u;
	int choices[STAGES], count = 0;

	for (int stage = 0; stage < STAGES; stage++)
		if (!recent(state, stage))
			choices[count++] = stage;
	mixed ^= mixed >> 15;
	return (int8_t)choices[mixed % (uint32_t)count];
}

static void enter_play_scene_again(const match_rules_state *state)
{
	if (state->revision >= 2)
		screen_faded_out();
	set_ram16(RAM_SCENE, 0);
	set_ram16(RAM_SCENE_SUBSTEP, 0);
	set_ram16(RAM_CURR_GAMESTATE, 0);
	set_ram16(RAM_SCENE_WORD_C, 0);
	set_ram8(RAM_SELECT_STATE, 0);
	set_ram8(RAM_SELECT_POST_STEP, 0);
	for (int player = 0; player < 2; player++)
	{
		set_ram8(RAM_PLAYER(player) + PLAYER_SELECT_CHOSEN, 0);
		set_ram8(RAM_PLAYER(player) + PLAYER_SELECT_LOCKED, 0);
	}
}

/* The match from its start, as the select leaves it, on the stage chosen */
static void enter_match_again(const match_rules_state *state)
{
	set_ram16(RAM_SCENE_SUBSTEP, SCENE_SUBSTEP_MATCH);
	set_ram16(RAM_CURR_GAMESTATE, GS_MATCH_RESET);
	set_ram16(RAM_SCENE_WORD_C, 0);
	set_ram16(RAM_GAME_STEP_C, 0);
	set_ram16(RAM_STAGE_NUMBER, (uint16_t)state->stage);
}

/* each player's choice as the fight had it (all of it, or only who is human) */
static void put_back(const match_rules_state *state, bool whole)
{
	for (int player = 0; player < 2; player++)
		for (int field = whole ? 0 : 4; field < MATCH_RULES_FIELDS; field++)
			set_ram8(RAM_PLAYER(player) + choice_fields[field], state->choice[player][field]);
	set_ram8(RAM_PLAYER_SIDES, state->sides);
}

/* the stage: in the ladder's entry while the select runs, in the stage word once it has walked (the stage pack's
   walked to as its reference stage: the select indexes the stage's own tables by the ladder's entry) */
static void put_stage_word(int stage)
{
	const uint8_t select = ram8(RAM_SELECT_STATE), step = ram8(RAM_SELECT_POST_STEP);
	const uint16_t walked = stage == GAME_STAGE_PACK_ID ? STAGE_PACK_REFERENCE : (uint16_t)stage;

	if (stage < 0)
		return;
	if (select == 2 || (select == 4 && step == 0))
		set_ram16(RAM_LADDER + 2u * ram16(RAM_LADDER_INDEX), walked);
	else if (select == 4 || select == 6)
		set_ram16(RAM_STAGE_NUMBER, (uint16_t)stage);
}

static void put_stage(const match_rules_state *state)
{
	put_stage_word(state->stage);
}

/* The players' own buttons: Start held asks for the character choice, Select (the coin) takes it back */
static void read_buttons(match_rules_state *state, game_inputs *inputs)
{
	for (int player = 0; player < 2; player++)
	{
		const uint16_t pad = cps2_pad_from_inputs(player, inputs->in0, inputs->in1, inputs->in2);

		if (pad & CPS2_PAD_START)
		{
			if (state->start_held[player] < MATCH_RULES_HOLD_FRAMES)
				state->start_held[player]++;
			if (state->start_held[player] == MATCH_RULES_HOLD_FRAMES)
				state->wants_select[player] = 1;
		}
		else
			state->start_held[player] = 0;
		if (pad & CPS2_PAD_COIN)
			state->wants_select[player] = 0;
	}
	inputs->in2 = (uint16_t)(inputs->in2 | CPS2_COIN1 | CPS2_COIN2);    /* (no coins: free play) */
}

/* The rules' own steps on the game's state ('inputs', when given, left out while a rematch sets itself up) */
static void advance(match_rules_state *state, game_inputs *inputs)
{
	const uint16_t gamestate = ram16(RAM_CURR_GAMESTATE);
	const bool both_in = ram8(RAM_PLAYERS_IN_PLAY) == 3;

	switch (state->phase)
	{
	case MATCH_RULES_FIGHTING:
	{
		/* (a fixed stage for the first match's select too, until a fight has been seen) */
		if (state->fixed_stage >= 0 && !state->chosen)
			put_stage_word(state->fixed_stage);
		/* who plays what, as the fight has it (the match's end makes the loser the computer's) */
		if (gamestate >= GS_FIGHT && gamestate <= GS_RESULT && both_in)
		{
			for (int player = 0; player < 2; player++)
				for (int field = 0; field < MATCH_RULES_FIELDS; field++)
					state->choice[player][field] = ram8(RAM_PLAYER(player) + choice_fields[field]);
			state->sides = ram8(RAM_PLAYER_SIDES);
			state->chosen = 1;
		}
		/* the match decided (revision 1: a drawn game too, the fifth round drawn): the next one */
		if (gamestate == GS_RESULT && both_in && state->chosen
			&& (ram8(RAM_PLAYER(0) + PLAYER_ROUNDS_WON) >= 2 || ram8(RAM_PLAYER(1) + PLAYER_ROUNDS_WON) >= 2
				|| (state->revision >= 1 && ram16(RAM_MATCH_ROUND) == DRAWN_ROUND
					&& (int8_t)ram8(RAM_ROUND_WINNER) < 0)))
		{
			/* (a series listening for the decision counts it before the next match replaces the round wins) */
			if (match_rules_match_decided)
			{
				const int first = ram8(RAM_PLAYER(0) + PLAYER_ROUNDS_WON);
				const int second = ram8(RAM_PLAYER(1) + PLAYER_ROUNDS_WON);

				match_rules_match_decided(first >= 2 && second < 2 ? 0 : second >= 2 && first < 2 ? 1 : -1);
			}
			/* (the stage just played is the latest of the recent ones) */
			const int8_t played = (int8_t)(ram16(RAM_STAGE_NUMBER) & 0x0F);

			if (!recent(state, played))
			{
				state->recent[2] = state->recent[1];
				state->recent[1] = state->recent[0];
				state->recent[0] = played;
			}
			state->stage = draw_stage(state);
			state->phase = state->wants_select[0] || state->wants_select[1] ? MATCH_RULES_SELECT : MATCH_RULES_REMATCH;
			state->wants_select[0] = state->wants_select[1] = 0;
			if (state->phase == MATCH_RULES_SELECT)
				enter_play_scene_again(state);
			else
				enter_match_again(state);
		}
		break;
	}
	case MATCH_RULES_REMATCH:
		if (inputs)
		{
			inputs->in0 = inputs->in1 = CPS2_IN_IDLE;
			inputs->in2 = CPS2_IN_IDLE;
		}
		put_back(state, true);
		set_ram16(RAM_STAGE_NUMBER, (uint16_t)state->stage);
		/* (the VS screen and the step after it left out: straight to the stage's own start) */
		if (gamestate == GS_VERSUS)
		{
			set_ram16(RAM_CURR_GAMESTATE, GS_STAGE_LOAD);
			set_ram16(RAM_SCENE_WORD_C, GS_STAGE_LOAD_SPAWN);
			set_ram16(RAM_GAME_TIMER_B, 1);
			set_ram16(RAM_GAME_STEP_C, 0);
		}
		if (gamestate == GS_FIGHT)
		{
			state->phase = MATCH_RULES_FIGHTING;
			state->stage = -1;
		}
		break;
	case MATCH_RULES_SELECT:
		/* (both players choose; both stay human) */
		if (ram8(RAM_SELECT_STATE) == 2 || ram8(RAM_SELECT_STATE) == 4 || ram8(RAM_SELECT_STATE) == 6)
			put_back(state, false);
		put_stage(state);
		if (gamestate == GS_FIGHT)
		{
			state->phase = MATCH_RULES_FIGHTING;
			state->stage = -1;
		}
		break;
	}
}

int match_rules_cover(const match_rules_state *state, int *frames)
{
	if (!state || state->phase != MATCH_RULES_REMATCH || ram16(RAM_CURR_GAMESTATE) != GS_STAGE_LOAD)
	{
		*frames = 0;
		return 0;
	}
	if (*frames < MATCH_RULES_COVER_FRAMES)
		++*frames;
	return 255 * *frames / MATCH_RULES_COVER_FRAMES;
}

void match_rules_frame(match_rules_state *state, game_inputs *inputs)
{
	read_buttons(state, inputs);
	if (state->revision == 0)
		advance(state, inputs);    /* (the first revision's: between frames) */
	else if (state->phase == MATCH_RULES_REMATCH)
	{
		inputs->in0 = inputs->in1 = CPS2_IN_IDLE;
		inputs->in2 = CPS2_IN_IDLE;
	}
}

static match_rules_state *hooked;

/* (game/input_hook.h, at each of the game's steps' start) */
static void on_step(int player, uint16_t *input)
{
	(void)input;
	if (player == 0 && hooked && hooked->revision >= 1)
		advance(hooked, NULL);
}

void match_rules_hook(match_rules_state *state)
{
	hooked = state;
	if (state)
		game_input_hook = on_step;
	else if (game_input_hook == on_step)
		game_input_hook = NULL;
}
