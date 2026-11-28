/**
 *    Name:        scenes/rounds.cpp
 *    Description: a round: the frame's round steps (time over, the announcement, the round end), the
 *                 round's result and the match's advance, the round timer and its flash, the round win
 *                 marks and the high score row
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The round's steps after a fight (game_step_b), the order frame_step_dispatch_table 0x00F6E0 runs
   them in. */
enum : uint16_t
{
	TIME_OVER_CHECK = 0,
	TIME_OVER_WAIT = 2,
	ANNOUNCE = 4,
	ANNOUNCE_WAIT = 6,
	ROUND_END_STEPS = 8
};

/* The round timer's flash steps (round_timer_flash_step), round_timer_mode_dispatch_table 0x00FEBA. */
enum : uint8_t
{
	FLASH_START = 0,
	FLASH_BRIGHT = 2,    /* colour 0xE */
	FLASH_DARK = 4       /* colour 0xD, back to FLASH_BRIGHT */
};

/* The players' records, by the address the original reaches them at. */
constexpr uint32_t PLAYER_1_RECORD = 0xFFFF844Eu, PLAYER_2_RECORD = 0xFFFF884Eu;

/* The round-win marks' and the timer's ladder of the defeated, the arcade ladder at 0xFFE18A. */
constexpr uint32_t LADDER = 0xFFFFE18Au;
}

/* The frame's end of the round steps: with the game on (game_step_b not 0) the frame service and the
   announcement's sprite pass, else the plain sprite pass. */
static void round_frame_pass(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t ignored = 0;

	const uint16_t step = game_step_b;
	cycles((step == 0u) ? 22 : 20);
	if (step == 0u)
	{
		cycles(12);
		sprite::pass_arm_latchable(origin_y, attributes, tile_count, scratch, queue_stack);
		return;
	}
	cycles(18);
	origin_y = frame_service_step(attributes, tile_count, scratch, queue_stack);
	cycles(12);
	ignored = overlay_announce_sprite_pass(origin_y, attributes, tile_count, scratch, queue_stack);
}

/* Runs the round's step after a fight (game_step_b through frame_step_dispatch_table 0x00F6E0), then the
   frame's passes; in the slow-down only every frame_skip_reload'th frame has them (the others the sprite
   pass alone). 'jump_entry' work word, left with the step table's entry in its low word (the original's D1).
   'last_position' the round end steps' last position word (the original's D2). 'third' third word handed to the
   round end steps and passes (the original's D3). 'kept_pointer' the object pointer the round end steps and passes
   keep (the original's A4). */
void frame_step_dispatch(uint32_t &jump_entry, uint32_t &last_position, uint32_t &third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;
	jump_entry = (jump_entry & ~0xFFFFu) | frame_step_dispatch_table[(int16_t)step / 2];
	cycles(48);
	switch (step)
	{
	case TIME_OVER_CHECK:
		round_time_over_check(jump_entry, last_position);
		break;
	case TIME_OVER_WAIT:
		round_time_over_wait(jump_entry, last_position);
		break;
	case ANNOUNCE:
		round_end::announce(jump_entry, last_position, third, kept_pointer);
		break;
	case ANNOUNCE_WAIT:
		round_end::wait(jump_entry, last_position, third, kept_pointer);
		break;
	case ROUND_END_STEPS:
		round_end::step_dispatch(jump_entry, last_position, kept_pointer);
		break;
	default:
		invalid_jump(frame_step_dispatch_table_ADDRESS + (int16_t)jump_entry);
	}
	const uint8_t slow = slowdown;
	cycles((slow == 0u) ? 22 : 20);
	if (slow == 0u)
	{
		round_frame_pass(jump_entry, last_position, third, scratch, kept_pointer);
		return;
	}
	slowdown--;
	const uint8_t skip = frame_skip_count;
	frame_skip_count = skip - 1u;
	cycles((skip != 1u) ? 42 : 40);
	if (skip != 1u)
	{
		cycles(12);
		sprite::pass_arm_latchable(jump_entry, last_position, third, scratch, kept_pointer);
		return;
	}
	frame_skip_count = frame_skip_reload;
	cycles(20);
	round_frame_pass(jump_entry, last_position, third, scratch, kept_pointer);
}

/* When the round's time has run out, shows the time over list (0x12) for 0xB4 frames; otherwise goes on
   to the announcement. */
void round_time_over_check(uint32_t &line_attr, uint32_t &last_position)
{
	const uint8_t expired = round_timer_expired;
	cycles((expired == 0u) ? 22 : 20);
	if (expired == 0u)
	{
		game_step_b = ANNOUNCE;
		turbo_mode = 0u;
		cycles(48);
		return;
	}
	game_step_b += 2u;
	game_timer_b = 0xB4u;
	uint32_t list = 0x12u;
	cycles(50);
	last_position = put_list(list, line_attr);
}

/* Waits out the time over, then puts list 0x92 and steps on. */
void round_time_over_wait(uint32_t &line_attr, uint32_t &last_position)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	turbo_mode = 0u;
	uint32_t list = 0x92u;
	cycles(50);
	last_position = put_list(list, line_attr);
}

/* Keeps the round's winner and loser for the scenes after the match (their characters, Akuma marks,
   humans and indexes). */
static void match_result_save(void)
{
	saved_stage_char_p1 = round_winner_char;
	saved_stage_aux_p1 = round_winner_akuma;
	saved_stage_side_p1 = round_winner_human;
	saved_stage_side_p2 = round_loser_human;
	saved_stage_index_p1 = round_winner_index;
	saved_stage_index_p2 = round_loser_index;
}

/* The match won by a human against the computer: adds the round time, keeps the result with the loser
   as the stage's owner, and skips the game state on by 4 (the next fight). */
static void next_fight(void)
{
	total_round_time += round_time_count;
	saved_stage_char_p1 = round_winner_char;
	saved_stage_aux_p1 = round_winner_akuma;
	stage_owner_char = round_loser_char;
	stage_aux = round_loser_akuma;
	saved_stage_side_p1 = round_winner_human;
	saved_stage_side_p2 = round_loser_human;
	saved_stage_index_p1 = round_winner_index;
	saved_stage_index_p2 = round_loser_index;
	curr_gamestate += 4u;
}

/* The match over (the human beaten, or a drawn game): keeps the result and goes back to game state 0
   with scene substep 8. */
static void match_over(void)
{
	match_result_save();
	scene_substep = 8u;
	curr_gamestate = 0u;
}

/* The match goes on: the next round's game state, the round time added, and at round 3 one round won
   each (the final round). */
static void next_round(void)
{
	curr_gamestate += 2u;
	total_round_time += round_time_count;
	const uint16_t round = match_round;
	cycles((round != 3u) ? 78 : 76);
	if (round == 3u)
	{
		players[0]->rounds_won = 1u;
		players[1]->rounds_won = 1u;
		cycles(32);
	}
	cycles(16);
}

/* After a round: a draw goes on to the next round (at round 4 a drawn game, the match over with player
   2's side as the winner); two rounds won ends the match: the ladder's progress and the defeated marks
   (match_hud_rotate), the loser's slot torn down, the versus win streaks (0xB wins: Akuma eligible) and
   the next fight for a human winner against the computer, or the match over when the computer won.
   Hands back A4 as match_hud_rotate leaves it. 'kept_pointer' pointer handed back, or as the HUD rotation leaves it
   (the original's A4). */
uint32_t advance_match_round(uint32_t kept_pointer)
{
	const uint16_t round = match_round;
	cycles((round != 3u) ? 26 : 24);
	if (round == 3u)
	{
		final_round_reached = 1u;
		cycles(16);
	}
	const uint8_t winner = round_winner;
	cycles((int8_t)winner < 0 ? 22 : 20);
	if ((int8_t)winner < 0)
	{
		const uint16_t draw_round = match_round;
		cycles((draw_round == 4u) ? 26 : 24);
		if (draw_round == 4u)
		{
			draw_game = 1u;
			const uint8_t p1_human = players[0]->formerly_human | players[0]->human_controlled;
			cycles((p1_human == 0u) ? 50 : 48);
			if (p1_human == 0u)
			{
				round_winner_index = 1u;
				round_loser_index = 0u;
				stage_owner_char = players[1]->character;
				stage_variant = players[1]->colour;
				stage_screen_side = 1u;
				cycles(88);
			}
			else
			{
				stage_screen_side = 0u;
				round_winner_index = 1u;
				round_loser_index = 0u;
				stage_owner_char = players[0]->character;
				stage_variant = players[0]->colour;
				cycles(98);
			}
			cycles(18);
			player_slot_teardown_p1();
			cycles(18);
			player_slot_teardown_p2();
			cycles(10);
			match_over();
			cycles(168);
			return kept_pointer;
		}
		const uint16_t final_round = match_round;
		cycles((final_round != 3u) ? 26 : 24);
		if (final_round == 3u)
		{
			players[0]->rounds_won = 1u;
			players[1]->rounds_won = 1u;
			cycles(42);
		}
		next_round();
		return kept_pointer;
	}
	const uint8_t p1_rounds = players[0]->rounds_won;
	cycles((p1_rounds == 2u) ? 26 : 28);
	if (p1_rounds == 2u)
	{
		/* player 1 won the match */
		rounds_played++;
		stage_variant = players[1]->colour;
		const uint8_t loser_p2 = 1u;
		cycles(58);
		kept_pointer = match_hud_rotate(loser_p2, kept_pointer);
		cycles(18);
		player_slot_teardown_p2();
		const uint8_t sides = player_sides;
		cycles((sides != 2u) ? 26 : 24);
		if (sides != 2u)
		{
			const uint8_t versus = player_sides;
			cycles((versus != 3u) ? 26 : 24);
			if (versus == 3u)
			{
				players[0]->versus_win_streak++;
				const uint32_t streak = players[0]->versus_win_streak;
				cycles((streak < 0xBu) ? 58 : 56);
				if (streak >= 0xBu)
				{
					players[0]->akuma_eligible = 1u;
					cycles(16);
				}
			}
			players[1]->session_hold = 0u;
			const uint8_t sides_now = player_sides;
			cycles((sides_now & 1u) != 0u ? 42 : 40);
			if ((sides_now & 1u) == 0u)
			{
				const uint8_t akuma = players[0]->char_akuma;
				cycles((akuma != 0u) ? 22 : 24);
				if (akuma == 0u)
				{
					players[1]->versus_win_streak = 0u;
					players[1]->akuma_eligible = 0u;
					cycles(50);
				}
				next_fight();
				cycles(228);
				return kept_pointer;
			}
			players[1]->versus_win_streak = 0u;
			players[1]->akuma_eligible = 0u;
			cycles(50);
			next_fight();
			cycles(228);
			return kept_pointer;
		}
		/* the computer (player 1) beat the human */
		players[1]->opponent_akuma = 0u;
		const uint8_t akuma = players[0]->char_akuma;
		cycles((akuma != 0u) ? 38 : 40);
		if (akuma == 0u)
		{
			players[1]->versus_win_streak = 0u;
			AT32(players[1]->akuma_eligible, -3) = 0u;    /* (a long: the three bytes before it too) */
			cycles(58);
		}
		stage_owner_char = round_loser_char;
		stage_aux = round_loser_akuma;
		cycles(40);
		match_over();
		cycles(168);
		return kept_pointer;
	}
	const uint8_t p2_rounds = players[1]->rounds_won;
	cycles((p2_rounds == 2u) ? 26 : 28);
	if (p2_rounds != 2u)
	{
		next_round();
		return kept_pointer;
	}
	/* player 2 won the match */
	rounds_played++;
	stage_variant = players[0]->colour;
	const uint8_t loser_p1 = 0u;
	cycles(58);
	kept_pointer = match_hud_rotate(loser_p1, kept_pointer);
	cycles(18);
	player_slot_teardown_p1();
	const uint8_t sides = player_sides;
	cycles((sides != 1u) ? 26 : 24);
	if (sides != 1u)
	{
		const uint8_t versus = player_sides;
		cycles((versus != 3u) ? 26 : 24);
		if (versus == 3u)
		{
			players[1]->versus_win_streak++;
			const uint32_t streak = players[1]->versus_win_streak;
			cycles((streak < 0xBu) ? 58 : 56);
			if (streak >= 0xBu)
			{
				players[1]->akuma_eligible = 1u;
				cycles(16);
			}
		}
		players[0]->session_hold = 0u;
		const uint8_t sides_now = player_sides;
		cycles((sides_now & 2u) != 0u ? 42 : 40);
		if ((sides_now & 2u) == 0u)
		{
			/* (player 1's Akuma mark here, the loser's) */
			const uint8_t akuma = players[0]->char_akuma;
			cycles((akuma != 0u) ? 22 : 20);
			if (akuma != 0u)
			{
				next_fight();
				cycles(228);
				return kept_pointer;
			}
		}
		players[0]->versus_win_streak = 0u;
		players[0]->akuma_eligible = 0u;
		cycles(40);
		next_fight();
		cycles(228);
		return kept_pointer;
	}
	/* the computer (player 2) beat the human */
	players[0]->opponent_akuma = 0u;
	const uint8_t akuma = players[1]->char_akuma;
	cycles((akuma != 0u) ? 38 : 40);
	if (akuma == 0u)
	{
		players[0]->versus_win_streak = 0u;
		AT32(players[0]->akuma_eligible, -3) = 0u;    /* (a long: the three bytes before it too) */
		cycles(58);
	}
	stage_owner_char = round_loser_char;
	stage_aux = round_loser_akuma;
	cycles(40);
	match_over();
	cycles(168);
	return kept_pointer;
}

/* The match's loser (`loser_is_p2` 1: player 2) beaten: outside versus, when the winner is human, moves
   the ladder's progress on and marks the loser's character in the ladder and in characters_beaten. In
   versus, once per character not yet beaten: M. Bison only moves the progress on (once, hud_rotated),
   the others move it on and are marked. Hands back A4 as the marking leaves it (or as it came). 'kept_pointer'
   pointer handed back where the defeated record is not taken (the original's A4). */
uint32_t match_hud_rotate(uint8_t loser_is_p2, uint32_t kept_pointer)
{
	ram_ptr<struct player> loser = pointer_to(PLAYER_1_RECORD);
	ram_ptr<struct player> winner = pointer_to(PLAYER_2_RECORD);
	cycles((loser_is_p2 == 0u) ? 30 : 28);
	if (loser_is_p2 != 0u)
	{
		loser = pointer_to(PLAYER_2_RECORD);
		winner = pointer_to(PLAYER_1_RECORD);
		cycles(16);
	}
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 24);
	if (sides != 3u)
	{
		const uint8_t winner_human = winner->formerly_human | winner->human_controlled;
		cycles((winner_human == 0u) ? 34 : 36);
		if (winner_human == 0u)
		{
			cycles(16);
			return kept_pointer;
		}
		ladder_progress++;
		ladder_progress &= 0xFu;
		cycles(54);
		defeated_list_mark(loser);
		cycles(10);
		return record_defeated_char(loser);
	}
	const uint8_t beaten = characters_beaten((uint32_t)(int16_t)(int8_t)loser->character);
	cycles((beaten != 0u) ? 48 : 50);
	if (beaten != 0u)
	{
		cycles(16);
		return kept_pointer;
	}
	const uint8_t character = loser->character;
	cycles((character != CHAR_DICTATOR) ? 26 : 24);
	if (character != CHAR_DICTATOR)
	{
		ladder_progress++;
		ladder_progress &= 0xFu;
		const uint8_t character_now = loser->character;
		cycles((character_now == CHAR_DICTATOR) ? 62 : 60);
		if (character_now == CHAR_DICTATOR)
		{
			cycles(16);
			return kept_pointer;
		}
		cycles(18);
		record_defeated_char(loser);
		cycles(10);
		return defeated_list_mark(loser);
	}
	const uint8_t rotated = hud_rotated;
	cycles((rotated != 0u) ? 22 : 20);
	if (rotated != 0u)
	{
		cycles(16);
		return kept_pointer;
	}
	hud_rotated = 1u;
	cycles(16);
	ladder_progress++;
	ladder_progress &= 0xFu;
	/* (the same test again: M. Bison here, so it always returns) */
	const uint8_t character_now = loser->character;
	cycles((character_now == CHAR_DICTATOR) ? 62 : 60);
	if (character_now == CHAR_DICTATOR)
	{
		cycles(16);
		return kept_pointer;
	}
	cycles(18);
	record_defeated_char(loser);
	cycles(10);
	return defeated_list_mark(loser);
}

/* Marks the player's character fought in the arcade ladder at 0xFFE18A: its entry (a word, the
   character in its low byte) becomes 0xFFFF, which the ladder's walk skips; the ladder ends at 0x20.
   Hands back the entry's address (or the end's). */
uint32_t defeated_list_mark(ram_ptr<struct player> player)
{
	uint32_t entry = LADDER;
	const uint8_t character = player->character;
	cycles(20);
	for (;;)
	{
		const uint8_t at_end = mem_read8(entry + 1u);
		cycles((at_end == 0x20u) ? 26 : 24);
		if (at_end == 0x20u)
		{
			cycles(16);
			return entry;
		}
		const uint8_t entry_character = mem_read8(entry + 1u);
		cycles((character != entry_character) ? 22 : 20);
		if (character == entry_character)
			break;
		entry += 2u;
		cycles(18);
	}
	mem_write16(entry, 0xFFFFu);
	cycles(22);
	cycles(16);
	return entry;
}

/* Sets the player's character's byte in characters_beaten (0xFF8C6D, one a character). Hands back A4 at
   the table. */
uint32_t record_defeated_char(ram_ptr<struct player> player)
{
	characters_beaten((uint32_t)(int16_t)(int8_t)player->character) = 1u;
	cycles(58);
	return 0xFFFF8C6Du;
}

/* Tears a player's slot down at the end of a decided match: a human's character and portrait are kept
   (char_saved), then the slot goes back to Ryu, nobody's. The original has it twice, at 0x00FC14 for
   player 1 and after it for player 2. */
static void player_slot_teardown(ram_ptr<struct player> player)
{
	const uint8_t human = player->formerly_human | player->human_controlled;
	cycles((human == 0u) ? 34 : 32);
	if (human != 0u)
	{
		player->char_saved = player->character;
		player->colour_saved = player->colour;
		cycles(40);
	}
	player->human_controlled = 0u;
	player->formerly_human = 0u;
	player->select_locked = 0u;
	player->character = CHAR_RYU;
	player->credit_wait = 0u;
	player->colour = 0u;
	player->char_old = 0u;
	player->char_akuma = 0u;
	cycles(116);
}

/* Player 1's slot teardown (player_slot_teardown). */
void player_slot_teardown_p1(void)
{
	player_slot_teardown(players[0]);
}

/* Player 2's slot teardown (player_slot_teardown). */
void player_slot_teardown_p2(void)
{
	player_slot_teardown(players[1]);
}

/* Player 2 takes the round: the timer drawn, a round won, and (not in the demos) the round's winner and
   loser kept; a computer's win sets ending_select_2; at the ladder's final fight against the computer
   its second round is the game cleared. 'timer_byte' the round timer's value drawn (the original's D1).
   'digit_started' the digits' leading-zero flag (the original's D2). 'timer_attr' the timer digits' attribute (the
   original's D3). */
static uint32_t p2_wins_round(uint32_t &timer_byte, uint32_t &timer_attr)
{
	uint32_t digit_started = 0;
	cycles(18);
	digit_started = draw_round_timer(timer_byte, timer_attr);
	round_winner = 2u;
	players[1]->rounds_won++;
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 54 : 56);
	if (demo == 0u)
	{
		round_winner_char = players[1]->character;
		round_winner_akuma = players[1]->char_akuma;
		round_loser_char = players[0]->character;
		round_loser_akuma = players[0]->char_akuma;
		const uint8_t winner_human = players[1]->formerly_human | players[1]->human_controlled;
		cycles((winner_human != 0u) ? 114 : 112);
		if (winner_human == 0u)
		{
			ending_select_2 = 1u;
			cycles(16);
		}
		round_winner_human = winner_human;
		round_loser_human = players[0]->formerly_human | players[0]->human_controlled;
		round_winner_index = players[1]->index;
		round_loser_index = players[0]->index;
		round_decided = 1u;
		const uint8_t final_fight = ladder_final_fight;
		cycles((final_fight == 0u) ? 126 : 124);
		if (final_fight != 0u)
		{
			const uint8_t loser_human = players[0]->formerly_human | players[0]->human_controlled;
			cycles((loser_human != 0u) ? 34 : 32);
			if (loser_human == 0u)
			{
				const uint8_t rounds = players[1]->rounds_won;
				cycles((rounds != 2u) ? 26 : 24);
				if (rounds == 2u)
				{
					game_cleared = 1u;
					cycles(16);
				}
			}
		}
	}
	cycles(16);
	return digit_started;
}

/* Player 1 takes the round, as p2_wins_round for player 2 (the original's own code, its cycles
   differing). 'timer_byte' the round timer's value drawn (the original's D1). 'digit_started' the digits'
   leading-zero flag (the original's D2). 'timer_attr' the timer digits' attribute (the original's D3). */
static uint32_t p1_wins_round(uint32_t &timer_byte, uint32_t &timer_attr)
{
	uint32_t digit_started = 0;
	cycles(18);
	digit_started = draw_round_timer(timer_byte, timer_attr);
	round_winner = 1u;
	players[0]->rounds_won++;
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 54 : 56);
	if (demo == 0u)
	{
		round_winner_char = players[0]->character;
		round_winner_akuma = players[0]->char_akuma;
		round_loser_char = players[1]->character;
		round_loser_akuma = players[1]->char_akuma;
		const uint8_t winner_human = players[0]->formerly_human | players[0]->human_controlled;
		round_winner_human = winner_human;
		cycles((winner_human != 0u) ? 126 : 124);
		if (winner_human == 0u)
		{
			ending_select_2 = 1u;
			cycles(16);
		}
		round_loser_human = players[1]->formerly_human | players[1]->human_controlled;
		round_winner_index = players[0]->index;
		round_loser_index = players[1]->index;
		round_decided = 1u;
		const uint8_t final_fight = ladder_final_fight;
		cycles((final_fight == 0u) ? 114 : 112);
		if (final_fight != 0u)
		{
			const uint8_t loser_human = players[1]->formerly_human | players[1]->human_controlled;
			cycles((loser_human != 0u) ? 34 : 32);
			if (loser_human == 0u)
			{
				const uint8_t rounds = players[0]->rounds_won;
				cycles((rounds != 2u) ? 26 : 24);
				if (rounds == 2u)
				{
					game_cleared = 1u;
					cycles(16);
				}
			}
		}
	}
	cycles(16);
	return digit_started;
}

/* A time over with both lives equal: a draw (round_end_selector 1, or 0xFF when the lives are below 0). */
static void time_over_draw(uint16_t life)
{
	round_winner = 0xFFu;
	round_end_selector = 1u;
	cycles((int16_t)life >= 0 ? 46 : 44);
	if ((int16_t)life < 0)
	{
		round_end_selector = 0xFFu;
		cycles(16);
	}
}

/* A double knockout: a draw (round_end_selector 0xFF), the round decided and the timer drawn. 'timer_byte' the round
   timer's value drawn (the original's D1). 'digit_started' the digits' leading-zero flag (the original's D2).
   'timer_attr' the timer digits' attribute (the original's D3). */
static uint32_t double_ko(uint32_t &timer_byte, uint32_t &timer_attr)
{
	uint32_t digit_started = 0;
	round_winner = 0xFFu;
	round_end_selector = 0xFFu;
	round_decided = 1u;
	cycles(58);
	digit_started = draw_round_timer(timer_byte, timer_attr);
	return digit_started;
}

/* Decides the round each frame of the fight. Once decided (round_winner set), only marks the round end
   suppressed when both players are knocked down. Otherwise ticks the timer; at its time over the more
   life wins (equal: a draw, with the link only on its board B); else a knockout: one player's life below
   0 gives the other the round, both a double KO (with the link on board A the higher score wins, player
   1 on equal scores). */
void resolve_round_result(uint32_t &timer_byte, uint32_t &digit_started, uint32_t &timer_attr)
{

	const uint8_t winner = round_winner;
	cycles((winner != 0u) ? 22 : 24);
	if (winner != 0u)
	{
		const uint8_t both_down = players[0]->knockdown_latch & players[1]->knockdown_latch;
		cycles((both_down == 0u) ? 34 : 32);
		if (both_down != 0u)
		{
			round_end_suppress = 1u;
			cycles(16);
		}
		cycles(16);
	}
	else
	{
		cycles(18);
		round_timer_tick(timer_byte, digit_started, timer_attr);
		const uint8_t expired = round_timer_expired;
		cycles((expired != 0u) ? 22 : 24);
		if (expired != 0u)
		{
			/* time over */
			players[0]->life_snapshot = players[0]->life;
			players[1]->life_snapshot = players[1]->life;
			const uint16_t p1_life = players[0]->life;
			const uint16_t p2_life = players[1]->life;
			const bool equal = (uint16_t)(p1_life - p2_life) == 0u;
			cycles((int16_t)p1_life < (int16_t)p2_life ? 74 : 76);
			if ((int16_t)p1_life < (int16_t)p2_life)
				digit_started = p2_wins_round(timer_byte, timer_attr);
			else
			{
				cycles(equal ? 10 : 8);
				if (equal)
				{
					const uint8_t linked = net_link_active;
					cycles((linked == 0u) ? 22 : 20);
					if (linked == 0u)
						time_over_draw(p1_life);
					else
					{
						const uint8_t board_b = net_link_flag_b;
						cycles((board_b == 0u) ? 22 : 20);
						if (board_b != 0u)
							time_over_draw(p1_life);
					}
					cycles(16);
				}
				else
				{
					cycles(10);
					digit_started = p1_wins_round(timer_byte, timer_attr);
				}
			}
		}
		else
		{
			/* a knockout? */
			const uint16_t p2_life = players[1]->life;
			cycles((int16_t)p2_life >= 0 ? 22 : 20);
			if ((int16_t)p2_life >= 0)
			{
				const uint16_t p1_life = players[0]->life;
				cycles((int16_t)p1_life < 0 ? 22 : 24);
				if ((int16_t)p1_life < 0)
					digit_started = p2_wins_round(timer_byte, timer_attr);
				else
					cycles(16);
			}
			else
			{
				const uint16_t p1_life = players[0]->life;
				cycles((int16_t)p1_life >= 0 ? 22 : 20);
				if ((int16_t)p1_life >= 0)
					digit_started = p1_wins_round(timer_byte, timer_attr);
				else
				{
					const uint8_t linked = net_link_active;
					cycles((linked == 0u) ? 22 : 20);
					if (linked == 0u)
						digit_started = double_ko(timer_byte, timer_attr);
					else
					{
						const uint8_t board_b = net_link_flag_b;
						cycles((board_b != 0u) ? 22 : 20);
						if (board_b == 0u)
						{
							const uint32_t p1_score = players[0]->score;
							const uint32_t p2_score = players[1]->score;
							cycles((p1_score < p2_score) ? 44 : 46);
							if (p1_score < p2_score)
								digit_started = p2_wins_round(timer_byte, timer_attr);
							else
							{
								cycles(10);
								digit_started = p1_wins_round(timer_byte, timer_attr);
							}
						}
						else
							digit_started = double_ko(timer_byte, timer_attr);
					}
				}
			}
		}
	}
}

/* The round timer's tick each frame of the fight (the only one counting round_timer down): nothing at 0
   or once held (round_timer_hold) or decided; under 0x15 its flash; the debug switch A 8 stops it. Every
   0x28 frames takes one from its BCD count: past 0 the time is over (the round decided, the timer drawn);
   else counts round_time_count and, unless stopped, draws its two figures at 0x709020. 'timer_byte' handed to the
   flash dispatch and timer draw, left holding the BCD seconds (the original's D1). 'timer_colour' the timer's colour
   word handed to the flash dispatch and timer draw (the original's D3). */
void round_timer_tick(uint32_t &timer_byte, uint32_t &started, uint32_t &timer_colour)
{

	const uint16_t time_left = (((uint32_t)round_timer << 8u) | round_timer_div);
	cycles((time_left == 0u) ? 22 : 20);
	if (time_left == 0u)
		cycles(16);
	else
	{
		const uint8_t held = round_timer_hold | round_winner;
		cycles((held != 0u) ? 34 : 32);
		if (held != 0u)
		{
			cycles(16);
			return;
		}
		const uint16_t flash_below = 0x15u;
		const uint8_t seconds = round_timer;
		cycles((seconds >= 0x15u) ? 30 : 28);
		if (seconds < 0x15u)
		{
			cycles(18);
			round_timer_mode_dispatch(flash_below, timer_byte, timer_colour);
		}
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 22 : 20);
		if (debug != 0u)
		{
			const uint8_t switches = debug_switches_a;
			cycles((switches & 8u) != 0u ? 26 : 24);
			if ((switches & 8u) != 0u)
			{
				cycles(16);
				return;
			}
		}
		const uint8_t divider = round_timer_div;
		round_timer_div = divider - 1u;
		cycles((divider != 1u) ? 26 : 24);
		if (divider != 1u)
		{
			cycles(16);
			return;
		}
		round_timer_div = 0x28u;
		timer_byte = 1u;
		uint8_t bcd = round_timer;
		/* (SBCD #1 with the extend flag clear) */
		const bool borrow = m68k_sbcd_cy(bcd, 1u, 0u) != 0u;
		bcd = m68k_sbcd(bcd, 1u, 0u);
		cycles(borrow ? 68 : 66);
		if (borrow)
		{
			round_timer = 0u;
			round_timer_div = 0u;
			round_decided = 1u;
			round_timer_expired = 1u;
			cycles(58);
			started = draw_round_timer(timer_byte, timer_colour);
			return;
		}
		round_timer = bcd;
		round_time_count++;
		cycles(38);
		const uint8_t stopped = round_timer_stopped;
		cycles((stopped != 0u) ? 22 : 20);
		if (stopped != 0u)
			cycles(16);
		else
		{
			uint32_t header = 0xB0u;
			const uint16_t cel = 0xCFu;
			cycles(34);
			header = sprite::header_e040(header, cel);
			uint8_t figure = round_timer;
			uint32_t at = 0x709020u;
			timer_byte = figure;
			figure = figure >> 4;
			cycles(60);
			round_timer_digit_put_plain(figure, header, at);
			figure = (uint8_t)timer_byte;    /* (the whole byte: the put takes its low figure) */
			cycles(4);
			round_timer_digit_put_plain(figure, header, at);
		}
	}
}

/* Runs the round timer's flash step (round_timer_flash_step through round_timer_mode_dispatch_table
   0x00FEBA). D1's low word is left with the table's offset. 'jump_offset' the flash step's table offset (the
   original's D1). 'timer_colour' the round timer's colour word (the original's D3). */
void round_timer_mode_dispatch(uint32_t flash_below, uint32_t &jump_offset, uint32_t &timer_colour)
{

	const uint8_t step = round_timer_flash_step;
	const uint16_t offset = round_timer_mode_dispatch_table[step / 2u];
	cycles(40);
	switch (step)
	{
	case FLASH_START:
		timer_colour = round_timer_flash_start(timer_colour);
		break;
	case FLASH_BRIGHT:
		timer_colour = round_timer_flash_e(timer_colour);
		break;
	case FLASH_DARK:
		timer_colour = round_timer_flash_d(timer_colour);
		break;
	default:
		invalid_jump(round_timer_mode_dispatch_table_ADDRESS + (int16_t)offset);
	}
	set_low_word(jump_offset, offset);
}

/* Writes the colour `colour` to the round timer's four colour words (its two figures, in the object RAM and
   in its copy). */
static void round_timer_colour_write(uint32_t colour)
{
	io_write16(OBJECT_RAM_709026, colour);
	io_write16(OBJECT_RAM_70902E, colour);
	io_write16(GFX_RAM_910076, colour);
	io_write16(GFX_RAM_91007E, colour);
}

/* Starts the round timer's flash: colour 0xD, then 4 frames. 'colour' word whose low half takes the timer's colour
   (the original's D3). */
uint32_t round_timer_flash_start(uint32_t colour)
{
	round_timer_flash_step += 2u;
	round_timer_flash_timer = 4u;
	set_low_word(colour, 0xDu);
	cycles(50);
	round_timer_colour_write(colour);
	cycles(86);
	objram_copy_req_post();
	return colour;
}

/* After its frames, colour 0xE for 2 frames. 'colour' word whose low half takes the timer's colour (the original's
   D3). */
uint32_t round_timer_flash_e(uint32_t colour)
{
	const uint8_t timer = round_timer_flash_timer;
	round_timer_flash_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return colour;
	}
	round_timer_flash_step += 2u;
	round_timer_flash_timer = 2u;
	set_low_word(colour, 0xEu);
	cycles(50);
	round_timer_colour_write(colour);
	cycles(86);
	objram_copy_req_post();
	return colour;
}

/* After its frames, colour 0xD for 4 frames, back to the 0xE step. 'colour' word whose low half takes the timer's
   colour (the original's D3). */
uint32_t round_timer_flash_d(uint32_t colour)
{
	const uint8_t timer = round_timer_flash_timer;
	round_timer_flash_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return colour;
	}
	round_timer_flash_step = FLASH_BRIGHT;
	round_timer_flash_timer = 4u;
	set_low_word(colour, 0xDu);
	round_timer_colour_write(colour);
	cycles(126);
	objram_copy_req_post();
	return colour;
}

/* Draws the fight's HUD pieces: the round win marks, the life bars' caps, the super bars' frames (with
   the link only on its board B), the name plates and the HUD's objects; without the link the high score
   row and its score at 0x709048; each player's text and score (not in the demos) while their session is
   held. 'kept_word' left as the HUD draws and text puts leave it (the original's D1). 'attr_word' left with 0x4E71
   in its low half (the original's D3). 'left_body_offset' handed through to the super bar frames draw (the
   original's D4). 'kept_pointer' pointer kept, unused here (the original's A4). */
uint32_t high_score_table_draw(uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &p_object)
{
	uint32_t kept_word = 0;
	uint32_t work = kept_word;
	uint32_t draw_attr = attr_word;
	uint32_t ignored = 0;

	cycles(18);
	round_win_marks_draw();
	cycles(18);
	work = hud::life_bar_caps_draw(draw_attr);
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked == 0u)
	{
		cycles(18);
		hud::super_bar_frames_draw(work, draw_attr, left_body_offset);
	}
	else
	{
		const uint8_t board_b = net_link_flag_b;
		cycles((board_b == 0u) ? 22 : 20);
		if (board_b != 0u)
		{
			cycles(18);
			hud::super_bar_frames_draw(work, draw_attr, left_body_offset);
		}
	}
	cycles(18);
	hud::name_plates_draw();
	cycles(20);
	p_object = address_of(hud::objects_spawn_once(pointer_to(p_object)));
	cycles(12);
	const uint8_t linked_now = net_link_active;
	cycles((linked_now != 0u) ? 22 : 20);
	if (linked_now == 0u)
	{
		cycles(20);
		high_score_row();
		set_low_word(draw_attr, 0xDu);
		cycles(62);
		ignored = score_draw_at(0xA4u, 0xF0u, 0x709048u, 0xFFFFD71Au, work, draw_attr);
	}
	const uint8_t p1_held = players[0]->session_hold;
	cycles((p1_held == 0u) ? 22 : 20);
	if (p1_held != 0u)
	{
		cycles(22);
		work = object_text_put(0u, work);
		const uint8_t demo = demo_input_mode;
		cycles((demo != 0u) ? 22 : 20);
		if (demo == 0u)
		{
			set_low_word(draw_attr, 0xDu);
			cycles(62);
			ignored = score_draw_at(0x20u, 0xEAu, 0x708FB0u, 0xFFFF87E8u, work, draw_attr);
		}
	}
	const uint8_t p2_held = players[1]->session_hold;
	cycles((p2_held == 0u) ? 22 : 20);
	if (p2_held != 0u)
	{
		cycles(22);
		work = object_text_put(2u, work);
		const uint8_t demo = demo_input_mode;
		cycles((demo != 0u) ? 22 : 20);
		if (demo == 0u)
		{
			set_low_word(draw_attr, 0xDu);
			cycles(62);
			ignored = score_draw_at(0x128u, 0xEAu, 0x708FE8u, 0xFFFF8BE8u, work, draw_attr);
		}
	}
	set_low_word(draw_attr, 0x4E71u);
	cycles(24);
	kept_word = work;
	attr_word = draw_attr;
	return kept_word;
}

/* Without the link, draws the high score row's three letters at 0x709030 (and in its copy): those at
   0x00FF7A of the program (cels from 0xE078), or, when both players' scores are under the high score,
   those of the work RAM at 0xFFD6A6 (cels from 0xE07C). */
void high_score_row(void)
{
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked != 0u)
	{
		cycles(16);
		return;
	}
	uint32_t at = 0, letters = 0, header = 0;
	const uint32_t high_score = high_score_top;
	const uint32_t p1_score = players[0]->score;
	cycles((high_score <= p1_score) ? 44 : 42);
	if (high_score <= p1_score)
	{
		at = 0x709030u;
		header = 0xE078u;
		const uint16_t cel = 0xF0u;
		cycles(46);
		header = sprite::header_e040(header, cel);
		letters = 0xFF7Au;
		cycles(18);
	}
	else
	{
		const uint32_t p2_score = players[1]->score;
		cycles((p2_score < high_score) ? 28 : 26);
		if (p2_score < high_score)
		{
			at = 0x709030u;
			header = 0xE07Cu;
			const uint16_t cel = 0xF0u;
			cycles(46);
			header = sprite::header_e040(header, cel);
			letters = 0xFFFFD6A6u;
			cycles(8);
		}
		else
		{
			at = 0x709030u;
			header = 0xE078u;
			const uint16_t cel = 0xF0u;
			cycles(46);
			header = sprite::header_e040(header, cel);
			letters = 0xFF7Au;
			cycles(18);
		}
	}
	uint16_t count = 2u;
	uint16_t left = 0;
	cycles(4);
	do
	{
		io_write32(at, header);
		const uint16_t tile = (uint16_t)(mem_read8(letters) - 0x7F80u);
		io_write16(at + 4u, tile);
		io_write16(at + 6u, 0xDu);
		at += 0x207050u;
		io_write32(at, header);
		at += 4u;
		io_write16(at, tile);
		at += 2u;
		io_write16(at, 0xDu);
		header += 0xC0000u;
		left = count - 1u;
		count = left;
		letters++;
		at = at + 2u - 0x207050u;
		cycles((left != 0xFFFFu) ? 154 : 158);
	} while (left != 0xFFFFu);
	cycles(10);
	objram_copy_req_post();
}

/* Draws each player's round win marks in the page at 0x708FB0: player 1's (cels 0xE000, 0xE010) at
   +0x280 and +0x288, player 2's (0xE170, 0xE160) at +0x290 and +0x298. */
void round_win_marks_draw(void)
{
	const uint32_t page = 0x708FB0u;
	const uint8_t p1_rounds = players[0]->rounds_won;
	cycles((p1_rounds == 0u) ? 34 : 32);
	if (p1_rounds != 0u)
	{
		cycles(42);
		round_win_mark_put(0xE000u, 0xE0u, page + 0x280u);
		cycles((p1_rounds == 1u) ? 14 : 12);
		if (p1_rounds != 1u)
		{
			cycles(42);
			round_win_mark_put(0xE010u, 0xE0u, page + 0x288u);
		}
	}
	const uint8_t p2_rounds = players[1]->rounds_won;
	cycles((p2_rounds == 0u) ? 22 : 20);
	if (p2_rounds != 0u)
	{
		cycles(42);
		round_win_mark_put(0xE170u, 0xE0u, page + 0x290u);
		cycles((p2_rounds == 1u) ? 14 : 12);
		if (p2_rounds != 1u)
		{
			cycles(34);
			round_win_mark_put(0xE160u, 0xE0u, page + 0x298u);
			return;
		}
	}
	cycles(16);
}

/* Puts a round win mark object at `at` and in its copy 0x207050 on. 'x' the mark's x (bank 0xE000) (the original's
   D5). 'y' the mark's y (the original's D6). */
void round_win_mark_put(uint32_t x, uint16_t y, uint32_t at)
{
	uint32_t mark_x = 0, mark_at = 0;
	mark_x = x;
	mark_at = at;
	cycles(18);
	const uint32_t header = sprite::header_e040(mark_x, y);
	io_write32(mark_at, header);
	io_write16(mark_at + 4u, 0x815Fu);
	io_write16(mark_at + 6u, 0xDu);
	const uint32_t copy = mark_at + 0x207050u;
	io_write32(copy, header);
	io_write16(copy + 4u, 0x815Fu);
	io_write16(copy + 6u, 0xDu);
	cycles(122);
	objram_copy_req_post();
}
