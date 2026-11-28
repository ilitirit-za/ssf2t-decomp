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
 *      players kept human, the stage in the ladder's entry the select walks to and then in the stage word.
 *    The stage is random, by the board's frame count, and none of the last three played.
 */
#include "match_rules.h"

#include "board_io.h"
#include "cps2/pads.h"

#include <string.h>

/* the player's fields a choice is: character, colour (colours), char_old, char_akuma, human_controlled,
   formerly_human */
static const uint32_t choice_fields[MATCH_RULES_FIELDS] = { 0x391, 0x3B1, 0x3B6, 0x3BD, 0x38E, 0x3AE };

#define PLAYER_ROUNDS_WON     0x390u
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

void match_rules_start(match_rules_state *state)
{
	memset(state, 0, sizeof(*state));
	state->stage = -1;
	state->recent[0] = state->recent[1] = state->recent[2] = -1;
}

static bool recent(const match_rules_state *state, int stage)
{
	return state->recent[0] == stage || state->recent[1] == stage || state->recent[2] == stage;
}

/* A stage none of the last three, by the board's frame count (the frame the match was decided in) */
static int8_t draw_stage(const match_rules_state *state)
{
	uint32_t mixed = (uint32_t)cps2_board.frame * 2654435761u;
	int choices[STAGES], count = 0;

	for (int stage = 0; stage < STAGES; stage++)
		if (!recent(state, stage))
			choices[count++] = stage;
	mixed ^= mixed >> 15;
	return (int8_t)choices[mixed % (uint32_t)count];
}

static void enter_play_scene_again(void)
{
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

/* the stage: in the ladder's entry while the select runs, in the stage word once it has walked */
static void put_stage(const match_rules_state *state)
{
	const uint8_t select = ram8(RAM_SELECT_STATE), step = ram8(RAM_SELECT_POST_STEP);

	if (state->stage < 0)
		return;
	if (select == 2 || (select == 4 && step == 0))
		set_ram16(RAM_LADDER + 2u * ram16(RAM_LADDER_INDEX), (uint16_t)state->stage);
	else if (select == 4 || select == 6)
		set_ram16(RAM_STAGE_NUMBER, (uint16_t)state->stage);
}

void match_rules_frame(match_rules_state *state, game_inputs *inputs)
{
	const uint16_t gamestate = ram16(RAM_CURR_GAMESTATE);
	const bool both_in = ram8(RAM_PLAYERS_IN_PLAY) == 3;

	/* the players' own buttons: Start held asks for the character choice, Select (the coin) takes it back */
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

	switch (state->phase)
	{
	case MATCH_RULES_FIGHTING:
		/* who plays what, as the fight has it (the match's end makes the loser the computer's) */
		if (gamestate >= GS_FIGHT && gamestate <= GS_RESULT && both_in)
		{
			for (int player = 0; player < 2; player++)
				for (int field = 0; field < MATCH_RULES_FIELDS; field++)
					state->choice[player][field] = ram8(RAM_PLAYER(player) + choice_fields[field]);
			state->sides = ram8(RAM_PLAYER_SIDES);
			state->chosen = 1;
		}
		/* the match decided: the next one */
		if (gamestate == GS_RESULT && both_in && state->chosen
			&& (ram8(RAM_PLAYER(0) + PLAYER_ROUNDS_WON) >= 2 || ram8(RAM_PLAYER(1) + PLAYER_ROUNDS_WON) >= 2))
		{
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
				enter_play_scene_again();
			else
				enter_match_again(state);
		}
		break;
	case MATCH_RULES_REMATCH:
		inputs->in0 = inputs->in1 = CPS2_IN_IDLE;
		inputs->in2 = CPS2_IN_IDLE;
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
