/**
 *    Name:        scenes/select.cpp
 *    Description: the character select screen: its steps (the join, the choice, after the choice, the end), each
 *                 player's cursor, colour buttons and confirm timer, the Akuma code and the old characters' codes,
 *                 the portraits, and the linked games' select
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-12-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    Most of the per-player functions are methods of a select made on one player while the other player is
 *    handed in: frame, akuma_code, colour_hold, old_code and colour_clash_bump run on select(opponent) with the
 *    chooser as a parameter (so `player` there is the opponent), the others on select(chooser).
 */
#include "game.h"
#include "game/select_place.h"
#include "game/select_time.h"

namespace
{
/* The clock the select screen starts with (two BCD digits): the game's 25, or a port's longer 60
   (game/select_time.h); the steps off it are the game's own either way */
uint8_t select_clock(void)
{
	return game_select_time_long ? 0x60u : 0x25u;
}

/* The joystick's bits in prev_input/curr_input */
constexpr uint8_t RIGHT = 1u, LEFT = 2u, DOWN = 4u, UP = 8u;

/* After the select in a demo or the debug's computer-play switch: a human player becomes a computer one, marked
   formerly_human (a player already marked is handed over again). */
void hand_to_cpu(const ram_ptr<struct player> player)
{
	const uint8_t formerly_human = player->formerly_human;
	cycles((formerly_human != 0u) ? 22 : 20);
	if (formerly_human == 0u)
	{
		const uint8_t human = player->human_controlled;
		player->formerly_human = human;
		cycles((human == 0u) ? 30 : 28);
		if (human == 0u)
			return;
	}
	player->human_controlled = 0u;
	cycles(16);
}

/* The picked character's object (player_pick_by_side) steps on and shows its picked animation: by the side,
   and on a linked board by the board too. */
void pick_settle(const ram_ptr<struct object> object)
{
	object->substate += 2u;
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 38 : 36);
	if (linked != 0u)
	{
		const uint32_t anim_index = (uint8_t)(link_board_id * 2u + object->variant);
		cycles(46);
		anim::install(anim_index, rom_pointer(select_player_pick_by_side_state_2_start_anim_table_ADDRESS), object);
		return;
	}
	const uint32_t anim_index = object->variant;
	cycles(30);
	anim::install(anim_index, rom_pointer(select_player_pick_by_side_state_2_start_anim_table_ADDRESS), object);
}
}

/* The tail of the arcade-ladder builder 0x003EDC: in the debug mode with its switch (debug_switches_b bit 2)
   the stage in bits 3-6 of debug_switches_b is the first fight: the ladder (background(), ended by 0x20) is
   started at that stage where the ladder has it (ladder_index), else the stage is written over the ladder's
   first entry. 'ladder_pos' word handed back, or the ladder position of the debug stage (the original's D2). */
uint32_t select::starting_stage(uint32_t ladder_pos)
{
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug == 0u)
	{
		cycles(16);
		return ladder_pos;
	}
	const uint8_t switches = debug_switches_b;
	cycles((switches & 4u) == 0u ? 26 : 24);
	if ((switches & 4u) == 0u)
	{
		cycles(16);
		return ladder_pos;
	}
	const uint16_t stage = (uint16_t)((debug_switches_b & 0x78u) >> 3);
	uint32_t entry = 0xFFFFE18Au;
	ladder_pos = 0u;
	cycles(48);
	for (;;)
	{
		const uint16_t ladder_stage = mem_read16(entry);
		cycles((ladder_stage == 0x20u) ? 26 : 24);
		if (ladder_stage == 0x20u)
			break;
		cycles((stage == ladder_stage) ? 22 : 20);
		if (stage == ladder_stage)
		{
			ladder_index = ladder_pos;
			cycles(12);
			cycles(16);
			return ladder_pos;
		}
		ladder_pos = (uint16_t)(ladder_pos + 1u);
		entry += 2u;
		cycles(22);
	}
	ladder_pos = 0u;
	background(0) = stage;
	cycles(16);
	ladder_index = ladder_pos;
	cycles(12);
	cycles(16);
	return ladder_pos;
}

/* The character select's steps (linked_select_state): the join, the choice, after the choice, the end. 'step_base'
   word whose high bits join the select state to make the step (the original's D0). 'jump_offset' left holding the
   state's jump offset (the original's D1). 'scratch' scratch word handed through to the select steps (the original's
   D4). */
void select::dispatch(uint32_t step_base, uint32_t &jump_offset, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &ring)
{
	const uint32_t step = (step_base & ~0xFFu) | linked_select_state;

	set_low_word(jump_offset, select_dispatch_table[(int16_t)step / 2]);
	cycles(40);
	switch ((int16_t)step)
	{
	case JOIN:
		join_dispatch(step, jump_offset, spawn_offset, spawn_entry, scratch, ring);
		return;
	case CHOOSE:
		choose_step(jump_offset, spawn_offset, spawn_entry, scratch, ring);
		return;
	case CHOSEN:
		post_dispatch(jump_offset, spawn_offset, spawn_entry, scratch, ring);
		return;
	case FINISH:
		finish(jump_offset, spawn_offset, spawn_entry, ring);
		return;
	default:
		invalid_jump(select_dispatch_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The join's steps (select_post_step): the screen set up, the players' characters, the select's task. 'step_base'
   word whose high bits join the post step to make the step (the original's D0). 'jump_offset' left holding the
   step's jump offset (the original's D1). 'scratch' scratch word handed through to the join start (the original's
   D4). 'ring' pointer handed through to the join steps (the original's A4). */
void select::join_dispatch(uint32_t step_base, uint32_t &jump_offset, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &ring)
{
	const uint32_t step = (step_base & ~0xFFu) | select_post_step;

	set_low_word(jump_offset, select_join_dispatch_table[(int16_t)step / 2]);
	cycles(40);
	switch ((int16_t)step)
	{
	case JOIN_START:
		join_start(step, jump_offset, spawn_offset, spawn_entry, scratch, ring);
		return;
	case JOIN_PLAYERS:
		join_players(jump_offset, spawn_offset, spawn_entry, ring);
		return;
	case JOIN_END:
		spawn_offset = join_end(jump_offset, spawn_entry);
		return;
	default:
		invalid_jump(select_join_dispatch_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The select's set-up: resets the players, stops the sound, clears the choices, loads the select's stage,
   tiles and palettes, starts the timer at 25 seconds (or a port's longer clock: game/select_time.h), plays the
   select's music and spawns its objects. 'plane_page'
   left by plane B's redraw, handed to the palettes and sound, cleared for the spawns (the original's D1). 'kept_pan'
   second word handed through to the sound, palettes and spawn (the original's D2). 'rows_put' left as plane B's
   redraw leaves it, handed to the sound request (the original's D3). 'redraw_count' cleared, left holding plane B's
   redraw count (the original's D4). 'kept_pointer' pointer handed through to the reset, requests and spawns (the
   original's A4). */
void select::join_start(uint32_t step, uint32_t &plane_page, uint32_t &kept_pan, uint32_t &rows_put, uint32_t &redraw_count, uint32_t &kept_pointer)
{
	uint32_t ignored = 0, redraw_result = 0;
	redraw_count = 0;

	select_post_step += 2u;
	select_joined = 1u;
	cycles(50);
	reset_call_players(ignored, kept_pointer);
	cycles(18);
	sound_req_command(ignored, kept_pan, rows_put, kept_pointer);
	versus_joined = 0u;
	joined_player_index = 0u;
	players[0]->select_confirm_timer = 0u;
	players[1]->select_confirm_timer = 0u;
	players[0]->select_chosen = 0u;
	players[1]->select_chosen = 0u;
	players[0]->select.shown_character = 0xFFu;
	players[0]->select.shown_portrait = 0xFFu;
	players[1]->select.shown_character = 0xFFu;
	players[1]->select.shown_portrait = 0xFFu;
	round_decided = 1u;
	linked_select_countdown = 0x1Eu;
	select_finished = 0u;
	linked_join_frames = 0u;
	scene_cue = 0u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_tile_bank = 0xA000u;
	scroll_tiles_scene = 0x10u;
	cycles(338);
	stage_tiles_load(step);
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	screen_x = 0u;
	screen_y = 0u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	const uint32_t camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x10u;
	cycles(124);
	redraw_result = plane_b_redraw(pointer_to(camera), plane_page, rows_put, redraw_count);
	cycles(18);
	join_palettes_load(plane_page, kept_pan);
	char_select_timer = select_clock();
	char_select_divider = 0x3Cu;
	stage_object_set = 1u;
	cycles(58);
	sound_req_id(0xD3u, plane_page, kept_pan, rows_put, kept_pointer);
	const uint16_t task_entry = 0x1C16u;
	plane_page &= ~0xFFFFu;
	cycles(34);
	spawn_request_post(task_entry, (uint16_t)plane_page, kept_pan, kept_pointer);
	cycles(12);
	stage_objects_spawn(redraw_result, plane_page, kept_pointer);
}

/* The players' characters and colours (colour) as the choice starts. Players who joined a game in
   progress (players_joining: bit 0 the first player, bit 1 the second) start on the character kept for them
   (restore_saved_char), or Ryu for the first player and Ken for the second, a colour on when both have the
   same; their meeting on stage 8 is a versus (versus_joined). Without one, the humans start on Ryu and Ken.
   'char_word' left holding the character joined, or the score added (the original's D1). 'colour_word' left holding
   the joining player's colour, or the other's index (the original's D2). 'second_colour' left holding the second
   player's colour or human flags (the original's D3). 'p_player' left as the record of the player who joins alone,
   or of the one with a kept character when two join and not both have one, else as handed in (the original's
   A4). */
void select::join_players(uint32_t &char_word, uint32_t &colour_word, uint32_t &second_colour, ram_ref<struct player> p_player)
{
	uint32_t character = char_word;
	uint32_t colour = colour_word;
	uint32_t colour_2 = second_colour;
	ram_ptr<struct player> player = p_player;

	select_post_step += 2u;
	const uint8_t joining = players_joining;
	cycles((joining != 0u) ? 38 : 36);
	if (joining != 0u)
	{
		const uint8_t joining_2 = players_joining;
		cycles((joining_2 == 3u) ? 26 : 28);
		if (joining_2 == 3u)
		{
			/* Both at once. (The original clears the first player's akuma_eligible twice and not the
			   second's, and writes the first player's challenged twice.) */
			players[0]->versus_win_streak = 0u;
			players[0]->akuma_eligible = 0u;
			players[1]->versus_win_streak = 0u;
			players[0]->akuma_eligible = 0u;
			players[0]->challenged = 0u;
			players[0]->challenged = 1u;
			const uint8_t both_kept = players[0]->restore_saved_char & players[1]->restore_saved_char;
			cycles((both_kept != 0u) ? 146 : 148);
			if (both_kept != 0u)
			{
				set_low_byte(character, players[1]->human_controlled);
				character = character | players[1]->formerly_human;
				const uint8_t both_human = (players[0]->human_controlled | players[0]->formerly_human) & character;
				cycles((both_human == 0u) ? 62 : 60);
				if (both_human != 0u)
				{
					const uint16_t stage = stage_number;
					cycles((stage != 8u) ? 26 : 24);
					if (stage == 8u)
					{
						versus_joined = 1u;
						joined_player_index = 0u;
						cycles(32);
					}
				}
				mode_reset_saved = 1u;
				players_joining = 0u;
				const uint8_t first_character = players[0]->char_saved;
				players[0]->character = first_character;
				set_low_byte(colour, players[0]->colour_saved);
				cycles((uint8_t)colour < 8u ? 86 : 84);
				if ((uint8_t)colour >= 8u)
				{
					colour = 0u;
					cycles(4);
				}
				players[0]->colour = colour;
				players[0]->char_old = 0u;
				players[0]->char_akuma = 0u;
				set_low_byte(character, players[1]->char_saved);
				players[1]->character = character;
				set_low_byte(colour_2, players[1]->colour_saved);
				cycles((uint8_t)colour_2 < 8u ? 98 : 96);
				if ((uint8_t)colour_2 >= 8u)
				{
					colour_2 = 0u;
					cycles(4);
				}
				players[1]->colour = colour_2;
				players[1]->char_old = 0u;
				players[1]->char_akuma = 0u;
				cycles((uint8_t)character != first_character ? 58 : 56);
				if ((uint8_t)character == first_character)
				{
					cycles((uint8_t)colour_2 != (uint8_t)colour ? 14 : 12);
					if ((uint8_t)colour_2 == (uint8_t)colour)
					{
						players[1]->colour++;
						players[1]->colour &= 7u;
						cycles(36);
					}
				}
				players[0]->human_controlled = 1u;
				players[1]->human_controlled = 1u;
				cycles(48);
			}
			else
			{
				/* player: the one with a kept character (the second when neither); other: Ryu or Ken */
				player = pointer_to(0xFFFF844Eu);
				ram_ptr<struct player> other = pointer_to(0xFFFF884Eu);
				uint32_t other_colour = 0u;
				character = CHAR_KEN;
				const uint8_t first_kept = players[0]->restore_saved_char;
				cycles((first_kept != 0u) ? 46 : 44);
				if (first_kept == 0u)
				{
					const ram_ptr<struct player> was = other;
					other = player;
					player = was;
					character = CHAR_RYU;
					cycles(10);
				}
				set_low_byte(colour_2, other->human_controlled);
				colour_2 = colour_2 | other->formerly_human;
				const uint8_t both_human = (player->human_controlled | player->formerly_human) & colour_2;
				cycles((both_human == 0u) ? 62 : 60);
				if (both_human != 0u)
				{
					const uint16_t stage = stage_number;
					cycles((stage != 8u) ? 26 : 24);
					if (stage == 8u)
					{
						versus_joined = 1u;
						joined_player_index = other->index;
						cycles(36);
					}
				}
				player->character = player->char_saved;
				player->colour = player->colour_saved;
				const uint8_t kept_colour = player->colour;
				cycles((kept_colour < 8u) ? 66 : 64);
				if (kept_colour >= 8u)
				{
					player->colour = 0u;
					cycles(16);
				}
				const uint8_t kept_character = player->character;
				cycles((character != kept_character) ? 22 : 20);
				if (character == kept_character)
				{
					const uint8_t player_colour = player->colour;
					cycles((player_colour != 0u) ? 22 : 20);
					if (player_colour == 0u)
					{
						other_colour = (uint8_t)(other_colour + 1u);
						cycles(12);
					}
				}
				other->character = character;
				other->colour = other_colour;
				other->char_old = 0u;
				other->char_akuma = 0u;
				colour = other->index;
				players_joining &= ~shl32(1u, (int)(colour & 7u));
				mode_reset_saved = players_joining;
				players_joining = 0u;
				player->human_controlled = 1u;
				other->human_controlled = 1u;
				cycles(168);
			}
		}
		else
		{
			/* One player: player joins against other */
			ram_ptr<struct player> other = pointer_to(0xFFFF844Eu);
			player = pointer_to(0xFFFF884Eu);
			character = CHAR_KEN;
			colour = 0u;
			const uint8_t joining_3 = players_joining;
			cycles((joining_3 & 1u) == 0u ? 50 : 48);
			if ((joining_3 & 1u) != 0u)
			{
				const ram_ptr<struct player> was = other;
				other = player;
				player = was;
				character = CHAR_RYU;
				cycles(10);
			}
			other->challenged = 0u;
			player->challenged = 0u;
			const uint8_t other_human = other->human_controlled | other->formerly_human;
			cycles((other_human == 0u) ? 66 : 64);
			if (other_human != 0u)
			{
				player->challenged = 1u;
				const uint8_t opponent_akuma = other->opponent_akuma;
				cycles((opponent_akuma == 0u) ? 38 : 36);
				if (opponent_akuma != 0u)
				{
					other->versus_win_streak = 0u;
					other->akuma_eligible = 0u;
					cycles(40);
				}
				const uint16_t stage = stage_number;
				cycles((stage != 8u) ? 26 : 24);
				if (stage == 8u)
				{
					versus_joined = 1u;
					joined_player_index = player->index;
					cycles(36);
				}
			}
			const uint8_t kept = player->restore_saved_char;
			cycles((kept == 0u) ? 22 : 20);
			if (kept != 0u)
			{
				player->restore_saved_char = 0u;
				character = player->char_saved;
				colour = player->colour_saved;
				cycles((colour < 8u) ? 58 : 56);
				if (colour >= 8u)
				{
					colour = 0u;
					cycles(4);
				}
			}
			const uint8_t session_hold = other->session_hold;
			cycles((session_hold == 0u) ? 22 : 20);
			if (session_hold != 0u)
			{
				const uint8_t other_character = other->character;
				cycles((character != other_character) ? 22 : 20);
				if (character == other_character)
				{
					const uint8_t other_colour = other->colour;
					cycles((colour != other_colour) ? 22 : 20);
					if (colour == other_colour)
					{
						colour = (uint8_t)(colour + 1u);
						colour = colour & 7u;
						cycles(12);
					}
				}
			}
			player->character = character;
			player->colour = colour;
			player->human_controlled = 1u;
			player->char_old = 0u;
			player->char_akuma = 0u;
			mode_reset_saved = players_joining;
			players_joining = 0u;
			cycles(124);
		}
	}
	else
	{
		const uint8_t first_human = players[0]->human_controlled;
		cycles((first_human == 0u) ? 22 : 20);
		if (first_human != 0u)
		{
			players[0]->character = CHAR_RYU;
			players[0]->colour = 0u;
			players[0]->char_old = 0u;
			players[0]->char_akuma = 0u;
			players[0]->versus_win_streak = 0u;
			players[0]->akuma_eligible = 0u;
			cycles(104);
		}
		const uint8_t second_human = players[1]->human_controlled;
		cycles((second_human == 0u) ? 22 : 20);
		if (second_human != 0u)
		{
			players[1]->character = CHAR_KEN;
			players[1]->colour = 0u;
			players[1]->char_old = 0u;
			players[1]->char_akuma = 0u;
			players[1]->versus_win_streak = 0u;
			players[1]->akuma_eligible = 0u;
			const uint8_t first_human_2 = players[0]->human_controlled;
			cycles((first_human_2 == 0u) ? 126 : 124);
			if (first_human_2 != 0u)
			{
				players[1]->challenged = 1u;
				cycles(16);
			}
		}
		const uint8_t in_play = players_in_play;
		cycles((in_play != 3u) ? 26 : 24);
		if (in_play != 3u)
			cycles(16);
		else
		{
			player_joined = 1u;
			cycles(38);
			add_score(0u);
			character = 1u;
			cycles(14);
			add_score((uint8_t)character);
		}
	}
	char_word = character;
	colour_word = colour;
	second_colour = colour_2;
	p_player = player;
}

/* The join's end: the choice is the next step, and the select's task (2, 1) is spawned. 'spawn_arg' the task's
   argument, handed back (the original's D1). Hands back the task table offset task_spawn_when_free leaves (the
   original's D2). 'spawn_entry' the task entry task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t select::join_end(uint32_t &spawn_arg, uint32_t &spawn_entry)
{
	uint32_t spawn_offset = 0;

	linked_select_state += 2u;
	select_post_step = 0u;
	round_decided = 0u;
	const uint16_t task_entry = 2u;
	const uint16_t task_arg = 1u;
	cycles(74);
	task_spawn_when_free(task_entry, task_arg, spawn_offset, spawn_entry);
	set_low_word(spawn_arg, task_arg);
	return spawn_offset;
}

/* The choice's frame: a player joining, the timer, each human's select frame; once both humans have locked
   their choice (and outside the speed option, have been challenged) the choice is over. The announcement's
   objects run every frame. 'work' handed to the join and timer, then the locked and challenged flags (the original's
   D1). 'kept_pan' second word handed through to the join, frames and overlays (the original's D2). 'kept_third'
   third word handed through to the join, frames and overlays (the original's D3). 'scratch' scratch word handed
   through to the frames and overlays (the original's D4). 'player_address' handed to the join, left as the last
   human player's record (the original's A4). */
void select::choose_step(uint32_t &work, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &player_address)
{
	const uint8_t countdown = linked_select_countdown;
	cycles((countdown == 0u) ? 22 : 20);
	if (countdown != 0u)
	{
		linked_select_countdown--;
		cycles(16);
	}
	cycles(18);
	begin_join(work, kept_pan, kept_third, player_address);
	cycles(18);
	work = timer_tick(work);
	const uint8_t first_human = players[0]->human_controlled;
	cycles((first_human == 0u) ? 22 : 20);
	if (first_human != 0u)
	{
		select_char_shown = players[0]->character;
		player_address = 0xFFFF844Eu;
		const uint32_t opponent = 0xFFFF884Eu;
		cycles(54);
		select(pointer_to(opponent)).frame(work, kept_pan, kept_third, scratch, player_address);
	}
	const uint8_t second_human = players[1]->human_controlled;
	cycles((second_human == 0u) ? 22 : 20);
	if (second_human != 0u)
	{
		select_char_shown = players[1]->character;
		player_address = 0xFFFF884Eu;
		const uint32_t opponent = 0xFFFF844Eu;
		cycles(54);
		select(pointer_to(opponent)).frame(work, kept_pan, kept_third, scratch, player_address);
	}
	/* (a computer player counts as locked, and below as challenged) */
	uint8_t first_done = players[0]->select_locked;
	const uint8_t first_human_2 = players[0]->human_controlled;
	cycles((first_human_2 != 0u) ? 34 : 32);
	if (first_human_2 == 0u)
	{
		first_done = 1u;
		cycles(8);
	}
	set_low_byte(work, players[1]->select_locked);
	const uint8_t second_human_2 = players[1]->human_controlled;
	cycles((second_human_2 != 0u) ? 34 : 32);
	if (second_human_2 == 0u)
	{
		set_low_byte(work, 1u);
		cycles(8);
	}
	const uint8_t both_locked = first_done & work;
	cycles((both_locked == 0u) ? 14 : 12);
	if (both_locked != 0u)
	{
		const uint16_t speed_word = turbo_word;
		cycles((speed_word != 4u) ? 26 : 24);
		if (speed_word != 4u)
		{
			linked_select_state += 2u;
			cycles(16);
		}
		else
		{
			const uint8_t demo = demo_input_mode;
			cycles((demo != 0u) ? 22 : 20);
			if (demo != 0u)
			{
				linked_select_state += 2u;
				cycles(16);
			}
			else
			{
				first_done = players[0]->challenged;
				const uint8_t first_human_3 = players[0]->human_controlled;
				cycles((first_human_3 != 0u) ? 34 : 32);
				if (first_human_3 == 0u)
				{
					first_done = 1u;
					cycles(8);
				}
				set_low_byte(work, players[1]->challenged);
				const uint8_t second_human_3 = players[1]->human_controlled;
				cycles((second_human_3 != 0u) ? 34 : 32);
				if (second_human_3 == 0u)
				{
					set_low_byte(work, 1u);
					cycles(8);
				}
				const uint8_t both_challenged = first_done & work;
				cycles((both_challenged == 0u) ? 14 : 12);
				if (both_challenged != 0u)
				{
					linked_select_state += 2u;
					cycles(16);
				}
			}
		}
	}
	cycles(20);
	overlay_announce_obj8(work, kept_pan, kept_third, scratch, player_address);
	cycles(12);
	overlay_announce_sprite_pass(work, kept_pan, kept_third, scratch, player_address);
}

/* Steps the speed option (select_option, 0-2, wrapping) by the new presses: left (bit 1) back, else right
   (bit 0) on; a step plays sound 0x42 on the chooser's side. 'sound_id' the step taken, then sound 0x42 (the
   original's D1). 'kept_scratch' kept across the sound request (the original's D2). 'kept_extra' kept across the
   sound request (the original's D3). */
void select::option_cycle(uint8_t pressed, uint32_t &sound_id, uint32_t &kept_scratch, uint32_t &kept_extra, ram_ref<struct player> chooser)
{
	uint32_t step = sound_id | 0xFFFFu;

	cycles((pressed & LEFT) != 0u ? 28 : 26);
	if ((pressed & LEFT) == 0u)
	{
		set_low_word(step, 1u);
		cycles((pressed & RIGHT) != 0u ? 28 : 26);
		if ((pressed & RIGHT) == 0u)
		{
			step &= ~0xFFFFu;
			cycles(8);
		}
	}
	const uint16_t option = select_option + step;
	select_option = option;
	cycles((int16_t)option >= 0 ? 26 : 24);
	if ((int16_t)option >= 0)
	{
		const uint16_t option_2 = select_option;
		cycles((option_2 < 3u) ? 26 : 24);
		if (option_2 >= 3u)
		{
			select_option = 0u;
			cycles(16);
		}
	}
	else
	{
		select_option = 2u;
		cycles(26);
	}
	cycles((uint8_t)step == 0u ? 14 : 12);
	if ((uint8_t)step == 0u)
	{
		cycles(16);
		sound_id = step;
		return;
	}
	set_low_word(step, 0x42u);
	sound_id = step;
	const uint8_t side = chooser->index;
	cycles((side != 0u) ? 30 : 28);
	cycles(10);
	if (side != 0u)
		sound_req_centred(sound_id, kept_scratch, kept_extra, chooser.address);
	else
		sound_req_pan_fixed(sound_id, kept_scratch, kept_extra, chooser.address);
}

/* One human's select frame (run on select(opponent)). In the speed option (turbo_word 4, not a demo) a player not
   yet challenged first picks the speed: shown for 0x258 frames, a button or the time's end sets it and gives
   0x14 frames before the choice. Then: the cursor, the Akuma code and a colour button chose the character
   (or the timer's end does): the confirm sound, the confirm timer 0x5A and the ladder. While the confirm timer
   runs, the Akuma code's last part, the colour hold and the old character's code, and at its end the choice is
   locked. Every frame the chooser's portrait is redrawn when its character or colour changed. 'work' the code steps'
   and cursor's word, handed to the sound, list put and portrait draw (the original's D1). 'sound_pan' handed to the
   option cycle, sounds, list put and portrait draw (the original's D2). 'char_word' handed to the cursor and sounds,
   left with the chooser's character in its low byte (the original's D3). 'draw_scratch' word whose low half receives
   the portrait draw's scratch (the original's D4). 'chooser' the choosing player's record (the original's A4). */
void select::frame(uint32_t &work, uint32_t &sound_pan, uint32_t &char_word, uint32_t &draw_scratch, ram_ref<struct player> chooser)
{
	const uint16_t speed_word = turbo_word;
	cycles((speed_word != 4u) ? 26 : 24);
	bool choosing = speed_word != 4u;
	if (!choosing)
	{
		const uint8_t demo = demo_input_mode;
		cycles((demo != 0u) ? 22 : 20);
		choosing = demo != 0u;
		if (!choosing)
		{
			const uint8_t challenged = chooser->challenged;
			cycles((challenged == 0u) ? 22 : 24);
			choosing = challenged != 0u;
		}
	}
	if (!choosing)
	{
		/* The speed option */
		const uint8_t option_state = chooser->select.option_state;
		cycles((option_state != 0u) ? 22 : 20);
		if (option_state == 0u)
		{
			chooser->select.option_state = 1u;
			chooser->select.option_shown = 1u;
			chooser->speed_select_timer = 0x258u;
			cycles(64);
			return;
		}
		const uint8_t option_state_2 = chooser->select.option_state;
		cycles((int8_t)option_state_2 < 0 ? 22 : 20);
		if ((int8_t)option_state_2 < 0)
		{
			/* set: the wait before the choice */
			const uint16_t timer = chooser->speed_select_timer;
			chooser->speed_select_timer = timer - 1u;
			cycles((timer != 1u) ? 26 : 24);
			if (timer != 1u)
			{
				cycles(16);
				return;
			}
			chooser->select.option_state = 0u;
			chooser->select.option_shown = 0u;
			chooser->challenged = 1u;
			chooser->select.shown_character = 0xFFu;
			chooser->select.shown_portrait = 0xFFu;
			cycles(90);
		}
		else
		{
			const uint16_t timer = chooser->speed_select_timer;
			chooser->speed_select_timer = timer - 1u;
			cycles((timer == 1u) ? 26 : 24);
			if (timer != 1u)
			{
				const uint16_t pressed = ~chooser->prev_input & chooser->curr_input;
				cycles(46);
				option_cycle((uint8_t)pressed, work, sound_pan, char_word, chooser);
				const uint16_t buttons = pressed & 0x770u;
				cycles((buttons == 0u) ? 18 : 16);
				if (buttons == 0u)
				{
					cycles(16);
					return;
				}
			}
			chooser->speed_select_timer = 0x14u;
			chooser->select.option_state = 0xFFu;
			cycles(42);
			select(chooser).confirm_sound(work, sound_pan, char_word);
			return;
		}
	}
	else
	{
		const uint8_t countdown = linked_select_countdown;
		cycles((countdown != 0u) ? 22 : 24);
		if (countdown == 0u)
		{
			const uint8_t locked = chooser->select_locked;
			cycles((locked != 0u) ? 22 : 24);
			if (locked == 0u)
			{
				const uint8_t confirm_timer = chooser->select_confirm_timer;
				cycles((confirm_timer == 0u) ? 22 : 20);
				if (confirm_timer == 0u)
				{
					cycles(18);
					work = select(chooser).akuma_code_step(work);
					cycles(18);
					move_cursor(work, sound_pan, char_word, chooser);
					const uint8_t time_up = select_time_up;
					cycles((time_up != 0u) ? 34 : 32);
					bool chosen = time_up != 0u;
					if (!chosen)
					{
						/* (the start button chooses only when not scripted: in a demo or as a player joins) */
						chooser->select.scripted_input = 1u;
						const uint8_t demo = demo_input_mode;
						cycles((demo != 0u) ? 38 : 36);
						if (demo == 0u)
						{
							chooser->select.scripted_input = 0u;
							const uint8_t join_frames = linked_join_frames;
							cycles((join_frames == 0u) ? 38 : 36);
							if (join_frames != 0u)
							{
								linked_join_frames--;
								chooser->select.scripted_input = 1u;
								cycles(32);
							}
						}
						cycles(18);
						bool none = false;
						select(chooser).choose_by_button(work, none);
						cycles(none ? 10 : 8);
						chosen = !none;
					}
					if (chosen)
					{
						cycles(18);
						work = colour_clash_bump(work, chooser);
						chooser->select_chosen = 1u;
						cycles(34);
						select(chooser).confirm_sound(work, sound_pan, char_word);
						const uint8_t side = chooser->index;
						const uint8_t joined = mode_reset_saved;
						set_low_byte(work, joined);
						cycles((joined == 0u) ? 34 : 32);
						if (joined != 0u)
						{
							const uint32_t side_bit = shl32(1u, (int)(side & 0x1Fu));
							cycles((work & side_bit) == 0u ? 16 : 14);
							if ((work & side_bit) != 0u)
							{
								select_chosen_char = chooser->character;
								cycles(20);
							}
						}
						chooser->select_confirm_timer = 0x5Au;
						const uint8_t demo = demo_input_mode;
						cycles((demo != 0u) ? 38 : 36);
						if (demo != 0u)
						{
							select_stage_pick = (int8_t)chooser->character;
							cycles(28);
						}
						else
						{
							/* the character's count of picks, a word each from 0xFF831E */
							const uint32_t picks = 0xFFFF831Eu + (uint16_t)(chooser->character * 2u);
							mem_write16(picks, mem_read16(picks) + 1u);
							cycles(62);
						}
						const uint8_t built = ladder_built;
						cycles((built != 0u) ? 22 : 20);
						if (built == 0u)
						{
							uint32_t ignored = 0;
							ladder_built = 1u;
							ladder_group = chooser->character;
							cycles(54);
							build_ladder(work, ignored);
						}
					}
				}
				else
				{
					cycles(18);
					work = akuma_code(work, chooser);
					cycles(18);
					work = colour_hold(work, chooser);
					cycles(18);
					old_code(sound_pan, chooser, work, char_word);
					const uint8_t timer = chooser->select_confirm_timer;
					chooser->select_confirm_timer = timer - 1u;
					cycles((timer != 1u) ? 26 : 28);
					if (timer == 1u)
					{
						chooser->select_locked = 1u;
						select_locked_side = 0u;
						const uint8_t side = chooser->index;
						cycles((side == 0u) ? 54 : 52);
						if (side != 0u)
						{
							select_locked_side = 1u;
							cycles(16);
						}
						cycles(10);
					}
				}
			}
		}
	}
	/* The portrait: put list 0x17 or 0x18 by the side, then redrawn when changed */
	uint32_t list = 0x17u;
	const uint8_t side = chooser->index;
	cycles((side == 0u) ? 30 : 28);
	if (side != 0u)
	{
		list = 0x18u;
		cycles(8);
	}
	cycles(18);
	sound_pan = put_list(list, work);
	set_low_byte(char_word, chooser->character);
	set_low_byte(list, chooser->colour);
	select_portrait_shown = list;
	const uint8_t shown_character = chooser->select.shown_character;
	cycles((uint8_t)char_word != shown_character ? 58 : 56);
	if ((uint8_t)char_word == shown_character)
	{
		const uint8_t shown_portrait = chooser->select.shown_portrait;
		cycles((uint8_t)list != shown_portrait ? 22 : 20);
		if ((uint8_t)list == shown_portrait)
		{
			cycles(16);
			return;
		}
	}
	chooser->select.shown_character = (uint8_t)char_word;
	chooser->select.shown_portrait = (uint8_t)list;
	set_low_byte(list, chooser->index);
	cycles(48);
	uint32_t portrait_scratch = 0;
	portrait_draw_side((uint16_t)list, work, sound_pan, char_word, portrait_scratch);
	set_low_word(draw_scratch, portrait_scratch);
}

/* The Akuma code's steps (akuma_code_step), run while the chooser's cursor moves: the cursor held 0x3C frames
   on Ryu (or Ken), on T.Hawk, Guile, Cammy and Ryu (or Ken) again arms it (akuma_code_state 1). 'jump_offset' word
   whose low half receives the code step's jump offset (the original's D1). */
uint32_t select::akuma_code_step(uint32_t jump_offset)
{
	set_low_word(jump_offset, select_akuma_code_table[my.akuma_code_step / 2u]);
	cycles(44);
	/* (an odd step reads the entry below it, as the table's index does) */
	switch (my.akuma_code_step & 0xFEu)
	{
	case AKUMA_CODE_FIRST:
		akuma_code_hold_ryu_or_ken(false);
		return jump_offset;
	case AKUMA_CODE_HAWK:
		akuma_code_hold(CHAR_HAWK);
		return jump_offset;
	case AKUMA_CODE_GUILE:
		akuma_code_hold(CHAR_GUILE);
		return jump_offset;
	case AKUMA_CODE_CAMMY:
		akuma_code_hold(CHAR_CAMMY);
		return jump_offset;
	case AKUMA_CODE_LAST:
		akuma_code_hold_ryu_or_ken(true);
		return jump_offset;
	case AKUMA_CODE_DONE:
		cycles(16);
		return jump_offset;
	default:
		invalid_jump(select_akuma_code_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The Akuma code's first and last steps (the original has one copy for each): 0x3C frames on Ryu or Ken, or
   the count starts again; the last arms the code. */
void select::akuma_code_hold_ryu_or_ken(bool last)
{
	const uint8_t character = player->character;
	cycles((character == CHAR_RYU) ? 22 : 20);
	if (character != CHAR_RYU)
	{
		cycles((character != CHAR_KEN) ? 18 : 16);
		if (character != CHAR_KEN)
		{
			my.akuma_code_frames = 0u;
			cycles(16);
			cycles(16);
			return;
		}
	}
	my.akuma_code_frames++;
	const uint8_t frames = my.akuma_code_frames;
	cycles((frames != 0x3Cu) ? 42 : 40);
	if (frames == 0x3Cu)
	{
		my.akuma_code_step += 2u;
		if (last)
		{
			my.akuma_code_state = 1u;
			cycles(32);
		}
		else
			cycles(16);
		my.akuma_code_frames = 0u;
		cycles(16);
	}
	cycles(16);
}

/* The Akuma code's middle steps (the original has one copy for each): 0x3C frames on the character, or the
   count starts again. */
void select::akuma_code_hold(uint8_t character)
{
	const uint8_t on = player->character;
	cycles((on != character) ? 30 : 28);
	if (on != character)
	{
		my.akuma_code_frames = 0u;
		cycles(16);
	}
	else
	{
		my.akuma_code_frames++;
		const uint8_t frames = my.akuma_code_frames;
		cycles((frames != 0x3Cu) ? 42 : 40);
		if (frames == 0x3Cu)
		{
			my.akuma_code_step += 2u;
			cycles(16);
			my.akuma_code_frames = 0u;
			cycles(16);
			cycles(16);
			return;
		}
	}
	cycles(16);
}

/* The colour hold, while the confirm timer runs (run on select(opponent)): the buttons the colour was chosen
   with (select_hold_buttons; the start button when select_holding is negative) held until hold_timer runs out
   give the colour 7; letting go ends it. 'hold_buttons' word whose low half takes the chooser's held colour buttons
   (the original's D1). */
uint32_t select::colour_hold(uint32_t hold_buttons, ram_ptr<struct player> chooser)
{
	const uint8_t code_taken = chooser->select_code_taken;
	cycles((code_taken != 0u) ? 22 : 20);
	if (code_taken == 0u)
	{
		const uint8_t akuma = chooser->char_akuma;
		cycles((akuma != 0u) ? 22 : 20);
		if (akuma == 0u)
		{
			const uint8_t done = chooser->select_hold_done;
			cycles((done != 0u) ? 22 : 20);
			if (done != 0u)
			{
				cycles(16);
				return hold_buttons;
			}
			uint16_t held = chooser->curr_input;
			const uint8_t holding = chooser->select_holding;
			cycles((int8_t)holding >= 0 ? 34 : 32);
			if ((int8_t)holding < 0)
			{
				set_low_byte(held, (uint8_t)(panel_state >> 24u));
				cycles(12);
			}
			set_low_word(hold_buttons, chooser->select_hold_buttons);
			const uint16_t still_held = held & hold_buttons;
			cycles((still_held == 0u) ? 26 : 24);
			if (still_held == 0u)
			{
				chooser->select_hold_done = 1u;
				cycles(16);
			}
			else
			{
				const uint8_t timer = chooser->select.hold_timer;
				chooser->select.hold_timer = timer - 1u;
				cycles((timer != 1u) ? 26 : 24);
				if (timer == 1u)
				{
					chooser->colour = 7u;
					cycles(34);
					hold_buttons = colour_clash_bump(hold_buttons, chooser);
					chooser->select_hold_done = 1u;
					cycles(16);
					cycles(16);
					return hold_buttons;
				}
			}
		}
	}
	cycles(16);
	return hold_buttons;
}

/* The Akuma code's last part, while the confirm timer runs (run on select(opponent)): when the start button
   chose with the code armed (akuma_code_state 2), the three punches pressed together within 0x1E frames make
   the chooser Akuma (char_akuma, Ryu's record, colour 0xA; 0xB against a human Akuma). Either way the part
   ends (state 3). (The test of the colour 0xA, just written, is always true.) 'human_flags' word whose low byte
   takes the opponent's human flags (the original's D1). */
uint32_t select::akuma_code(uint32_t human_flags, ram_ptr<struct player> chooser)
{
	const uint8_t state = chooser->select.akuma_code_state;
	cycles((state != 2u) ? 26 : 24);
	if (state != 2u)
	{
		cycles(16);
		return human_flags;
	}
	chooser->select.akuma_code_frames++;
	const uint8_t frames = chooser->select.akuma_code_frames;
	cycles((frames == 0x1Eu) ? 42 : 40);
	if (frames != 0x1Eu)
	{
		const uint16_t punches = ~chooser->prev_input & chooser->curr_input & 0x70u;
		cycles((punches != 0x70u) ? 54 : 52);
		if (punches != 0x70u)
		{
			cycles(16);
			return human_flags;
		}
		chooser->char_akuma = 1u;
		chooser->character = CHAR_RYU;
		chooser->char_old = 0u;
		chooser->colour = 0xAu;
		set_low_byte(human_flags, player->human_controlled);
		const uint8_t opponent_human = human_flags | player->formerly_human;
		set_low_byte(human_flags, opponent_human);
		cycles((opponent_human == 0u) ? 98 : 96);
		if (opponent_human != 0u)
		{
			const uint8_t opponent_akuma = player->char_akuma;
			cycles((opponent_akuma == 0u) ? 22 : 20);
			if (opponent_akuma != 0u)
			{
				const uint8_t colour = chooser->colour;
				cycles((colour != 0xAu) ? 26 : 24);
				if (colour == 0xAu)
				{
					chooser->colour = 0xBu;
					cycles(16);
				}
			}
		}
	}
	chooser->select.akuma_code_state = 3u;
	cycles(16);
	cycles(16);
	return human_flags;
}

/* The old characters' codes, while the confirm timer runs (run on select(opponent)): unless Akuma or a code
   already taken, the code of the chosen character (one per character, select_cursor_gate_table). (The original
   tests select_code_taken twice.) */
void select::old_code(uint32_t sound_pan, ram_ptr<struct player> chooser, uint32_t &sound_id, uint32_t &kept_extra)
{
	const uint8_t akuma = chooser->char_akuma;
	cycles((akuma != 0u) ? 22 : 20);
	if (akuma != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t code_taken = chooser->select_code_taken;
	cycles((code_taken != 0u) ? 22 : 20);
	if (code_taken != 0u)
	{
		cycles(16);
		return;
	}
	cycles(12);
	const uint8_t code_taken_2 = chooser->select_code_taken;
	cycles((code_taken_2 != 0u) ? 22 : 20);
	if (code_taken_2 != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t character = chooser->character;
	const uint16_t offset = select_cursor_gate_table[character];
	cycles(48);
	if (character > CHAR_DEEJAY)
		invalid_jump(select_cursor_gate_table_ADDRESS + (int16_t)offset);
	old_code_step(character, sound_pan, chooser, sound_id, kept_extra);
}

/* One character's old-character code (the original has a copy for each, at 0x014EE6 on, each with its
   table select_cell_moves_NN_table): four joystick taps (cursor_move_step 0-6), then the buttons
   (ending::script_select, which makes the choice the old character). 'sound_id' the character's voice requested (the
   original's D1). 'kept_extra' kept across the sound request (the original's D3). */
void select::old_code_step(uint8_t character, uint32_t sound_pan, ram_ptr<struct player> chooser, uint32_t &sound_id, uint32_t &kept_extra)
{
	static constexpr uint8_t taps[16][4] = {
		{ RIGHT, RIGHT, RIGHT, LEFT }, { UP, UP, UP, DOWN }, { RIGHT, LEFT, LEFT, LEFT }, { UP, DOWN, DOWN, DOWN },
		{ LEFT, LEFT, LEFT, RIGHT }, { DOWN, DOWN, DOWN, UP }, { LEFT, RIGHT, RIGHT, RIGHT }, { DOWN, UP, UP, UP },
		{ DOWN, UP, UP, DOWN }, { UP, DOWN, DOWN, UP }, { RIGHT, LEFT, LEFT, RIGHT }, { LEFT, RIGHT, RIGHT, LEFT },
		{ UP, UP, DOWN, DOWN }, { RIGHT, RIGHT, LEFT, LEFT }, { LEFT, LEFT, RIGHT, RIGHT }, { DOWN, DOWN, UP, UP },
	};
	static constexpr uint32_t table_addresses[16] = {
		select_cell_moves_00_table_ADDRESS, select_cell_moves_01_table_ADDRESS, select_cell_moves_02_table_ADDRESS,
		select_cell_moves_03_table_ADDRESS, select_cell_moves_04_table_ADDRESS, select_cell_moves_05_table_ADDRESS,
		select_cell_moves_06_table_ADDRESS, select_cell_moves_07_table_ADDRESS, select_cell_moves_08_table_ADDRESS,
		select_cell_moves_09_table_ADDRESS, select_cell_moves_0a_table_ADDRESS, select_cell_moves_0b_table_ADDRESS,
		select_cell_moves_0c_table_ADDRESS, select_cell_moves_0d_table_ADDRESS, select_cell_moves_0e_table_ADDRESS,
		select_cell_moves_0f_table_ADDRESS,
	};
	const uint16_t *const tables[16] = {
		select_cell_moves_00_table, select_cell_moves_01_table, select_cell_moves_02_table, select_cell_moves_03_table,
		select_cell_moves_04_table, select_cell_moves_05_table, select_cell_moves_06_table, select_cell_moves_07_table,
		select_cell_moves_08_table, select_cell_moves_09_table, select_cell_moves_0a_table, select_cell_moves_0b_table,
		select_cell_moves_0c_table, select_cell_moves_0d_table, select_cell_moves_0e_table, select_cell_moves_0f_table,
	};
	const uint8_t step = chooser->select.cursor_move_step;
	const uint16_t offset = tables[character][step / 2u];

	cycles(44);
	/* (an odd step reads the entry below it, as the table's index does) */
	switch (step & 0xFEu)
	{
	case OLD_CODE_TAP_1:
	case OLD_CODE_TAP_2:
	case OLD_CODE_TAP_3:
	case OLD_CODE_TAP_4:
		select(chooser).old_code_tap(taps[character][step / 2u]);
		return;
	case OLD_CODE_BUTTONS:
		ending::script_select(sound_pan, player, chooser, sound_id, kept_extra);
		return;
	default:
		invalid_jump(table_addresses[character] + (int16_t)offset);
	}
}

/* An old-character code's tap: with no direction held the frame before, the direction pressed now steps the
   code on (cursor_move_step). */
void select::old_code_tap(uint8_t direction)
{
	const uint16_t held_before = player->prev_input & 0xFu;
	cycles((held_before == 0u) ? 30 : 28);
	if (held_before != 0u)
	{
		cycles(16);
		return;
	}
	const uint16_t pressed = player->curr_input & direction;
	cycles((pressed == 0u) ? 30 : 28);
	if (pressed != 0u)
	{
		my.cursor_move_step += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The choice by a button: the side's start button (unless scripted) chooses the colour 6 and, with the Akuma
   code armed, starts its last part; else a new punch or kick press chooses the colour 0-5 of the first one
   (light punch first). Either starts the colour hold (hold_timer 0x44). p_zero: nothing chose. */
void select::choose_by_button(uint32_t &p_select_hold_buttons, bool &p_zero)
{
	uint16_t hold_buttons = (uint16_t)p_select_hold_buttons;
	bool by_start = false;

	const uint8_t scripted = my.scripted_input;
	cycles((scripted != 0u) ? 22 : 20);
	if (scripted == 0u)
	{
		const uint8_t start_pressed = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u);
		hold_buttons = 0x10u;
		const uint8_t side = player->index;
		cycles((side == 0u) ? 58 : 56);
		if (side != 0u)
		{
			hold_buttons = 0x20u;
			cycles(8);
		}
		const uint8_t start = start_pressed & hold_buttons;
		cycles((start == 0u) ? 14 : 12);
		if (start != 0u)
		{
			const uint8_t akuma_code_state = my.akuma_code_state;
			cycles((akuma_code_state == 0u) ? 22 : 20);
			if (akuma_code_state != 0u)
			{
				my.akuma_code_state = 2u;
				my.akuma_code_frames = 0u;
				cycles(32);
			}
			player->select_holding = 1u;
			player->select_hold_buttons = hold_buttons;
			player->colour = 6u;
			cycles(54);
			by_start = true;
		}
	}
	if (!by_start)
	{
		const uint32_t pressed = ~player->prev_input & player->curr_input & 0x770u;
		cycles((pressed == 0u) ? 54 : 52);
		if (pressed == 0u)
		{
			cycles(20);
			set_low_word(p_select_hold_buttons, hold_buttons);
			p_zero = true;
			return;
		}
		/* bits 0-2 the punches, 4-6 the kicks (the heavy kick is what is left) */
		const uint16_t buttons = (uint16_t)pressed >> 4;
		player->colour = 0u;
		cycles((buttons & 1u) != 0u ? 48 : 50);
		if ((buttons & 1u) == 0u)
		{
			player->colour = 1u;
			cycles((buttons & 2u) != 0u ? 34 : 32);
			if ((buttons & 2u) == 0u)
			{
				player->colour = 2u;
				cycles((buttons & 4u) != 0u ? 34 : 32);
				if ((buttons & 4u) == 0u)
				{
					player->colour = 3u;
					cycles((buttons & 0x10u) != 0u ? 42 : 40);
					if ((buttons & 0x10u) == 0u)
					{
						player->colour = 4u;
						cycles((buttons & 0x20u) != 0u ? 34 : 32);
						if ((buttons & 0x20u) == 0u)
						{
							player->colour = 5u;
							cycles(16);
						}
					}
				}
			}
		}
		player->select_hold_buttons = select_choose_by_button_data[player->colour];
		player->select_holding = 0u;
		cycles(58);
	}
	player->select_hold_done = 0u;
	my.hold_timer = 0x44u;
	player->select_code_taken = 0u;
	player->unread_2a6 = 0u;
	cycles(84);
	set_low_word(p_select_hold_buttons, hold_buttons);
	p_zero = false;
}

/* (Run on select(opponent).) When the opponent, a human who has chosen or locked, has the chooser's character
   and colour, the chooser's colour moves on (0-6, wrapping). */
uint32_t select::colour_clash_bump(uint32_t scratch, ram_ptr<struct player> chooser)
{
	set_low_byte(scratch, player->human_controlled);
	const uint8_t opponent_human = scratch | player->formerly_human;
	set_low_byte(scratch, opponent_human);
	cycles((opponent_human == 0u) ? 34 : 32);
	if (opponent_human != 0u)
	{
		set_low_byte(scratch, player->character);
		const uint8_t character = chooser->character;
		cycles((uint8_t)scratch != character ? 34 : 32);
		if ((uint8_t)scratch == character)
		{
			set_low_byte(scratch, player->select_locked);
			const uint8_t opponent_chosen = scratch | player->select_chosen;
			set_low_byte(scratch, opponent_chosen);
			cycles((opponent_chosen == 0u) ? 34 : 32);
			if (opponent_chosen != 0u)
			{
				const uint8_t colour = chooser->colour;
				const uint8_t opponent_colour = player->colour;
				cycles((colour != opponent_colour) ? 34 : 32);
				if (colour == opponent_colour)
				{
					chooser->colour++;
					const uint8_t next = chooser->colour;
					cycles((next < 7u) ? 42 : 40);
					if (next >= 7u)
					{
						chooser->colour = 0u;
						cycles(16);
					}
				}
			}
		}
	}
	cycles(16);
	return scratch;
}

/* After the choice (select_post_step), with any button held to pay: the stage and its objects, the wait for
   the announcement, the last second. 'jump_offset' player 2's input, then left holding the step's jump offset (the
   original's D1). 'kept_pan' second word handed through to the post steps (the original's D2). 'kept_third' third
   word handed through to the post steps (the original's D3). 'scratch' scratch word handed through to the post steps
   (the original's D4). 'kept_object' object handed to the post steps, left as the stage start leaves it (the
   original's A4). */
void select::post_dispatch(uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_object)
{
	uint32_t ignored = 0;

	cycles(18);
	input_any_button_held_paid(ignored, jump_offset);
	set_low_word(jump_offset, select_post_dispatch_table[select_post_step / 2u]);
	cycles(44);
	switch (select_post_step)
	{
	case CHOSEN_STAGE:
		kept_object = address_of(post_stage_start(pointer_to(kept_object)));
		return;
	case CHOSEN_WAIT_ANNOUNCE:
		post_wait_announce(jump_offset, kept_pan, kept_third, scratch, kept_object);
		return;
	case CHOSEN_WAIT_TIMER:
		post_wait_timer(jump_offset, kept_pan, kept_third, scratch, kept_object);
		return;
	default:
		invalid_jump(select_post_dispatch_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* After the choice: the stage from the ladder (in a demo the demo's pick), and the objects of the versus
   screen: the chosen character's (select_obj_2e, by the side that locked last) and three select_obj_1e. */
ram_ptr<struct object> select::post_stage_start(ram_ptr<struct object> object)
{
	bool none_free = false;
	uint32_t ignored = 0;

	select_post_step += 2u;
	const uint8_t demo = demo_input_mode;
	cycles((demo == 0u) ? 38 : 36);
	if (demo != 0u)
	{
		stage_number = select_stage_pick;
		cycles(20);
	}
	cycles(18);
	ladder_walk_and_stage();
	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 12);
	if (none_free)
	{
		cycles(16);
		return object;
	}
	object->active = 1u;
	object->obj_type = OBJ_SELECT_OBJ_2E;
	object->obj_work_81 = stage_select;
	object->obj_work_80 = players[0]->character;
	object->variant = 0u;
	const uint8_t locked_side = select_locked_side;
	cycles((locked_side == 0u) ? 110 : 108);
	if (locked_side != 0u)
	{
		object->obj_work_80 = players[1]->character;
		object->variant = 1u;
		cycles(36);
	}
	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_SELECT_OBJ_1E;
		object->variant = 8u;
		object->pos_x = 0xC0;
		object->pos_y = 0xD0;
		object->spawn_param = stage_select;
		cycles(100);
	}
	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_SELECT_OBJ_1E;
		object->variant = 0xAu;
		object->pos_x = 0xC0;
		object->pos_y = 0xC0;
		object->spawn_param = stage_select;
		cycles(100);
	}
	cycles(18);
	obj8_alloc(ignored, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_SELECT_OBJ_1E;
		object->variant = 0xCu;
		object->pos_x = 0xC0;
		object->pos_y = 0xE5;
		cycles(80);
	}
	const uint8_t demo_2 = demo_input_mode;
	cycles((demo_2 != 0u) ? 22 : 20);
	if (demo_2 == 0u)
		cycles(16);
	cycles(16);
	return object;
}

/* Waits for the announcement's end (scene_cue negative), then a second (select_second_frames 0x3C). 'kept_word' word
   handed through to the announce overlays (the original's D1). 'kept_pan' second word handed through to the announce
   overlays (the original's D2). 'kept_third' third word handed through to the announce overlays (the original's D3).
   'scratch' scratch word handed through to the announce overlays (the original's D4). 'kept_pointer' pointer handed
   through to the announce overlays (the original's A4). */
void select::post_wait_announce(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint8_t cue = scene_cue;
	cycles((int8_t)cue >= 0 ? 22 : 20);
	if ((int8_t)cue < 0)
	{
		select_post_step += 2u;
		select_second_frames = 0x3Cu;
		cycles(32);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, kept_pan, kept_third, scratch, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* Counts the last second down, then the select ends (turbo_mode cleared). 'kept_word' word handed through to the
   announce overlays (the original's D1). 'kept_pan' second word handed through to the announce overlays (the
   original's D2). 'kept_third' third word handed through to the announce overlays (the original's D3). 'scratch'
   scratch word handed through to the announce overlays (the original's D4). 'kept_pointer' pointer handed through to
   the announce overlays (the original's A4). */
void select::post_wait_timer(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t frames = select_second_frames;
	select_second_frames = frames - 1u;
	cycles((frames != 1u) ? 26 : 24);
	if (frames == 1u)
	{
		turbo_mode = 0u;
		linked_select_state += 2u;
		select_post_step = 0u;
		cycles(48);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, kept_pan, kept_third, scratch, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* The select's end: asks for the match's spawn and waits; in a demo, or in the debug mode with its switch
   (debug_switches_a bit 5), both players are handed to the computer first. 'posted_arg' cleared, left as the spawn
   request leaves it (the original's D1). 'new_cursor' cleared, left as the spawn request leaves it (the original's
   D2). 'third' left as 1 (the original's D3). */
void select::finish(uint32_t &posted_arg, uint32_t &new_cursor, uint32_t &third, uint32_t &ring)
{
	posted_arg = 0;
	new_cursor = 0;
	third = 1u;
	select_finished = 1u;
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 38 : 36);
	bool to_cpu = demo != 0u;
	if (!to_cpu)
	{
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 22 : 20);
		if (debug != 0u)
		{
			const uint8_t switches = debug_switches_a;
			cycles((switches & 0x20u) == 0u ? 26 : 24);
			to_cpu = (switches & 0x20u) != 0u;
		}
	}
	if (to_cpu)
	{
		hand_to_cpu(players[0]);
		hand_to_cpu(players[1]);
	}
	cycles(10);
	spawn_request_and_wait(posted_arg, new_cursor, ring);
}

/* A player joining during the choice (players_joining: bit 0 the first player, bit 1 the second): resets
   both players' versus streaks, starts the joiner on the character kept for them or Ryu/Ken (a colour on
   when the other has the same), restarts the timer and plays the join's sounds. (For the first player's side
   the original asks for both the fixed-pan and the centred sounds.) 'sound_id' left holding the join sound's id (the
   original's D1). 'colour_word' the colour word, left holding the joining player's colour (the original's D2).
   'third' third word handed through to the sound requests (the original's D3). 'p_player' left as the joiner's
   record when a player joins, else as handed in (the original's A4). */
void select::begin_join(uint32_t &sound_id, uint32_t &colour_word, uint32_t &third, ram_ref<struct player> p_player)
{
	uint32_t colour = colour_word;
	ram_ptr<struct player> player = p_player;

	const uint8_t joining = players_joining;
	cycles((joining == 0u) ? 22 : 24);
	if (joining != 0u)
	{
		linked_join_frames = 4u;
		ram_ptr<struct player> other = pointer_to(0xFFFF844Eu);
		player = pointer_to(0xFFFF884Eu);
		colour = 0u;
		uint32_t character = CHAR_KEN;
		const uint8_t joining_2 = players_joining;
		cycles((joining_2 & 1u) == 0u ? 66 : 64);
		if ((joining_2 & 1u) != 0u)
		{
			const ram_ptr<struct player> was = other;
			other = player;
			player = was;
			character = CHAR_RYU;
			cycles(10);
		}
		player->versus_win_streak = 0u;
		player->akuma_eligible = 0u;
		other->versus_win_streak = 0u;
		other->akuma_eligible = 0u;
		const uint8_t kept = player->restore_saved_char;
		cycles((kept == 0u) ? 102 : 100);
		if (kept != 0u)
		{
			player->restore_saved_char = 0u;
			character = player->char_saved;
			colour = player->colour_saved;
			cycles(40);
		}
		const uint8_t other_character = other->character;
		cycles((character != other_character) ? 22 : 20);
		if (character == other_character)
		{
			const uint8_t other_colour = other->colour;
			cycles((colour != other_colour) ? 22 : 20);
			if (colour == other_colour)
			{
				colour = (uint16_t)(colour + 1u);
				colour = colour & 7u;
				cycles(12);
			}
		}
		player->character = character;
		player->colour = colour;
		player->human_controlled = 1u;
		player->char_old = 0u;
		player->char_akuma = 0u;
		player->challenged = 1u;
		players_joining = 0u;
		select_time_up = 0u;
		char_select_timer = select_clock();
		char_select_divider = 0x3Cu;
		sound_id = 0x38u;
		const uint8_t side = player->index;
		cycles((side != 0u) ? 166 : 164);
		if (side == 0u)
		{
			cycles(18);
			sound_req_pan_fixed(sound_id, colour, third, player.address);
			cycles(26);
			sound_req_id(0xD3u, sound_id, colour, third, player.address);
		}
		cycles(18);
		sound_req_centred(sound_id, colour, third, player.address);
		cycles(26);
		sound_req_id(0xD3u, sound_id, colour, third, player.address);
	}
	cycles(16);
	colour_word = colour;
	p_player = player;
}

/* The select's countdown: a second each 0x3C frames off char_select_timer (two BCD digits); at its end
   select_time_up. (The original clears the extend flag first.) 'ticked' word handed back, or 1 when a second ticks
   (the original's D1). */
uint32_t select::timer_tick(uint32_t ticked)
{
	const uint8_t time_up = select_time_up;
	cycles((time_up != 0u) ? 22 : 20);
	if (time_up != 0u)
	{
		cycles(16);
		return ticked;
	}
	const uint8_t divider = char_select_divider;
	char_select_divider = divider - 1u;
	cycles((divider != 1u) ? 26 : 24);
	if (divider != 1u)
	{
		cycles(16);
		return ticked;
	}
	char_select_divider = 0x3Cu;
	ticked = 1u;
	const uint8_t timer = char_select_timer;
	const bool borrow = m68k_sbcd_cy(timer, 1u, 0u);
	const uint8_t next = m68k_sbcd(timer, 1u, 0u);
	cycles(borrow ? 68 : 66);
	if (borrow)
	{
		select_time_up = 1u;
		cycles(32);
		return ticked;
	}
	char_select_timer = next;
	cycles(12);
	cycles(16);
	return ticked;
}

/* The chooser's cursor for the frame (unless cursor_move_delay): moved by the new joystick presses on the
   grid (select_cursor_from_character_data, two rows of 8), its character set; a new character resets the
   colour and plays sound 0x42 on the chooser's side. 'sound_id' cleared, then sound 0x42 (the original's D1).
   'kept_scratch' kept across the sound request (the original's D2). 'cursor' the cursor's place, then its character
   (the original's D3). */
void select::move_cursor(uint32_t &sound_id, uint32_t &kept_scratch, uint32_t &cursor, ram_ref<struct player> chooser)
{
	const uint8_t delay = chooser->select.cursor_move_delay;
	cycles((delay != 0u) ? 22 : 20);
	if (delay == 0u)
	{
		const uint8_t pressed = (uint8_t)(~chooser->prev_input & chooser->curr_input);
		cycles(46);
		cursor = select(chooser).cursor_from_character(cursor);
		cycles(18);
		sound_id = cursor_move_horizontal(pressed, cursor);
		cycles(18);
		cursor = cursor_move_vertical(cursor, pressed);
		cycles(18);
		cursor = select(chooser).character_from_cursor(cursor);
		const uint8_t shown = select_char_shown;
		const uint8_t character = chooser->character;
		cycles((shown == character) ? 34 : 32);
		if (shown != character)
		{
			chooser->colour = 0u;
			sound_id = 0x42u;
			const uint8_t side = chooser->index;
			cycles((side != 0u) ? 46 : 44);
			cycles(10);
			if (side != 0u)
				sound_req_centred(sound_id, kept_scratch, cursor, chooser.address);
			else
				sound_req_pan_fixed(sound_id, kept_scratch, cursor, chooser.address);
			return;
		}
	}
	cycles(16);
}

/* The cursor's place for the player's character (0x00ED5C). */
uint32_t select::cursor_from_character(uint32_t cursor)
{
	set_low_byte(cursor, select_cursor_from_character_data[(int16_t)(int8_t)player->character]);
	cycles(46);
	return cursor;
}

/* The player's character from the cursor's place (0x00ED6C). */
uint32_t select::character_from_cursor(uint32_t cursor)
{
	cursor = cursor & ~0xFF00u;
	player->character = select_character_from_cursor_data[(uint16_t)cursor];
	cycles(46);
	return cursor;
}

/* The cursor right or left by the presses, wrapping within its row of 8; hands back 0 (the original's D1).
   'cursor_cell' the cursor's place, moved (the original's D3). */
uint32_t select::cursor_move_horizontal(uint8_t pressed, uint32_t &cursor_cell)
{
	const uint32_t cleared_word = 0u;
	uint8_t cursor = (uint8_t)cursor_cell;

	cycles((pressed & RIGHT) != 0u ? 24 : 22);
	if ((pressed & RIGHT) != 0u)
	{
		cursor = ((cursor + 1u) & 7u) | (cursor & 8u);
		cycles(44);
		set_low_byte(cursor_cell, cursor);
		return cleared_word;
	}
	cycles((pressed & LEFT) != 0u ? 20 : 18);
	if ((pressed & LEFT) != 0u)
	{
		cursor = ((cursor - 1u) & 7u) | (cursor & 8u);
		cycles(44);
		set_low_byte(cursor_cell, cursor);
		return cleared_word;
	}
	cycles(16);
	return cleared_word;
}

/* The cursor up or down a row by the presses (two rows: up and down both swap them). */
uint32_t select::cursor_move_vertical(uint32_t cursor, uint8_t pressed)
{
	uint32_t row_step = 0;

	cycles((pressed & UP) != 0u ? 20 : 18);
	if ((pressed & UP) != 0u)
		row_step = 0u - 8u;
	else
	{
		cycles((pressed & DOWN) != 0u ? 20 : 18);
		if ((pressed & DOWN) == 0u)
		{
			cycles(16);
			return cursor;
		}
		row_step = 8u;
	}
	const uint8_t column = cursor & 7u;
	set_low_byte(cursor, cursor + row_step);
	cursor = (cursor & ~0xF7u) | column;
	cycles(44);
	return cursor;
}

/* The select's confirm sound 0x43 on the player's side. 'sound_id' sound 0x43 (the original's D1). 'kept_scratch'
   kept across the sound request (the original's D2). 'kept_extra' kept across the sound request (the original's D3). */
void select::confirm_sound(uint32_t &sound_id, uint32_t &kept_scratch, uint32_t &kept_extra)
{
	set_low_word(sound_id, 0x43u);
	const uint8_t side = player->index;
	cycles((side == 0u) ? 46 : 44);
	cycles(18);
	if (side == 0u)
		sound_req_pan_fixed(sound_id, kept_scratch, kept_extra, player.address);
	else
		sound_req_centred(sound_id, kept_scratch, kept_extra, player.address);
	cycles(36);
}

/* The select's palettes: 16 rows of 0x20 bytes from 0x00F1DC into the palette RAM from 0x900D00, and for each
   a tile slice of plane B (a word pair from the list at 0x00F15C) given its two words (the first + 0x5600).
   'slice_y' the slice's y, left as its column offset (the original's D1). 'slice_tile' the slice's tile offset left
   (the original's D2). */
void select::join_palettes_load(uint32_t &slice_y, uint32_t &slice_tile)
{
	slice_y = 0;
	slice_tile = 0;
	uint32_t palette = 0x900D00u;
	uint32_t source = 0xF1DCu;
	uint32_t list = 0xF15Cu;
	uint16_t rows_left = 0xFu;
	uint16_t left = 0;

	cycles(36);
	do
	{
		for (int i = 0; i < 8; i++)
		{
			io_write32(palette, DATA32(source));
			palette += 4u;
			source += 4u;
		}
		const uint16_t x = DATA16(list);
		list += 2u;
		slice_y = DATA16(list);
		list += 2u;
		cycles(194);
		const uint32_t tile = tile_slice_layer_b(x, slice_y, slice_tile);
		io_write16(tile, DATA16(list) + 0x5600u);
		list += 2u;
		io_write16(tile + 2u, DATA16(list));
		list += 2u;
		left = rows_left - 1u;
		rows_left = left;
		cycles((left != 0xFFFFu) ? 46 : 50);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* A player's choice on a linked board (linked_game: false; the other linked game: true): once locked or before
   the countdown's end only the portrait; else the cursor, and the time's end or a confirm locks the choice
   with the linked game's sound; hands back the scratch the portrait draw leaves (the original's D4). 'char_word'
   handed to the cursor and confirm, then the player's side in its low byte for the portrait draw (the original's
   D0). 'cursor_word' the cursor, left with the player's character in its low byte (the original's D3). */
uint32_t select::linked_select_step(bool other_game, uint32_t char_word, uint32_t &cleared_word, uint32_t &sound_pan, uint32_t &cursor_word)
{
	const uint8_t countdown = linked_select_countdown;
	cycles((countdown != 0u) ? 22 : 24);
	if (countdown == 0u)
	{
		const uint8_t locked = player->select_locked;
		cycles((locked != 0u) ? 22 : 24);
		if (locked == 0u)
		{
			cycles(18);
			linked_cursor_move_step(other_game, char_word, cleared_word, cursor_word);
			const uint8_t time_up = select_time_up;
			cycles((time_up != 0u) ? 34 : 32);
			bool lock = time_up != 0u;
			if (!lock)
			{
				my.scripted_input = 1u;
				const uint8_t demo = demo_input_mode;
				cycles((demo != 0u) ? 38 : 36);
				if (demo == 0u)
				{
					my.scripted_input = 0u;
					const uint8_t join_frames = linked_join_frames;
					cycles((join_frames == 0u) ? 38 : 36);
					if (join_frames != 0u)
					{
						linked_join_frames--;
						my.scripted_input = 1u;
						cycles(32);
					}
				}
				cycles(18);
				bool none = false;
				char_word = linked_confirm_check(none);
				cycles(none ? 10 : 8);
				lock = !none;
			}
			if (lock)
			{
				player->select_locked = 1u;
				cycles(34);
				if (other_game)
					linked_b_select_sound(cleared_word, player, sound_pan, cursor_word);
				else
					linked_select_sound(cleared_word, player, sound_pan, cursor_word);
			}
		}
	}
	set_low_byte(char_word, player->index);
	set_low_byte(cursor_word, player->character);
	cycles(36);
	uint32_t draw_scratch = 0;
	portrait_draw_by_side(char_word, cleared_word, sound_pan, cursor_word, draw_scratch);
	return draw_scratch;
}

/* A player's choice on a linked board; hands back the scratch the portrait draw leaves (the original's D4).
   'char_word' handed to the select step (the original's D0). 'cursor_word' handed to the select step, left with the
   player's character in its low byte (the original's D3). */
uint32_t select::linked_player_select_step(uint32_t char_word, uint32_t &cleared_word, uint32_t &sound_pan, uint32_t &cursor_word)
{
	return linked_select_step(false, char_word, cleared_word, sound_pan, cursor_word);
}

/* A player's choice on a linked board of the other linked game (the original's copy of the above); hands back the
   scratch the portrait draw leaves (the original's D4). 'char_word' handed to the select step (the original's D0).
   'cursor_word' handed to the select step, left with the player's character in its low byte (the original's D3). */
uint32_t select::linked_b_player_select_step(uint32_t char_word, uint32_t &cleared_word, uint32_t &sound_pan, uint32_t &cursor_word)
{
	return linked_select_step(true, char_word, cleared_word, sound_pan, cursor_word);
}

/* Whether the player confirms on a linked board (1, and p_zero clear): the side's start button unless
   scripted, or a new punch or kick press. (The original has a copy for each linked game.) 'confirmed' 1 when the
   player confirms, else 0 (the original's D0). */
uint32_t select::linked_confirm_check(bool &p_zero)
{
	uint32_t confirmed = 0;
	const uint8_t scripted = my.scripted_input;
	cycles((scripted != 0u) ? 22 : 20);
	if (scripted == 0u)
	{
		const uint8_t start_pressed = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u);
		uint8_t start_button = 0x10u;
		const uint8_t side = player->index;
		cycles((side == 0u) ? 58 : 56);
		if (side != 0u)
		{
			start_button = 0x20u;
			cycles(8);
		}
		const uint8_t start = start_pressed & start_button;
		cycles((start != 0u) ? 14 : 12);
		if (start != 0u)
		{
			confirmed = 1u;
			cycles(20);
			p_zero = false;
			return confirmed;
		}
	}
	const uint32_t buttons = ~player->prev_input & player->curr_input & 0x770u;
	cycles((buttons == 0u) ? 54 : 52);
	confirmed = (buttons != 0u) ? 1u : 0u;
	cycles(20);
	p_zero = buttons == 0u;
	return confirmed;
}

/* The player's cursor on a linked board (unless cursor_move_delay): moved by the new joystick presses, the
   character under it set (linked_cursor_move_step_data, or linked_b_... for the other linked game). (The
   original has a copy for each linked game, each with its own helpers.) 'cursor_word' word whose low half holds the
   cursor, moved by the input (the original's D3). */
void select::linked_cursor_move_step(bool other_game, uint32_t &char_word, uint32_t &cleared_word, uint32_t &cursor_word)
{
	uint32_t cursor = cursor_word;

	const uint8_t delay = my.cursor_move_delay;
	cycles((delay != 0u) ? 22 : 20);
	if (delay != 0u)
		cycles(16);
	else
	{
		const uint8_t pressed = (uint8_t)(~player->prev_input & player->curr_input);
		cycles(46);
		if (other_game)
			linked_b_cursor_move_step_character_to_cursor_map(player, char_word, cursor);
		else
			character_to_cursor_map(player, char_word, cursor);
		cycles(18);
		if (other_game)
			cleared_word = linked_b_cursor_step_across(pressed, cursor);
		else
			cleared_word = linked_cursor_step_across(pressed, cursor);
		cycles(18);
		cursor = other_game ? linked_b_cursor_step_vertical(cursor, pressed) : linked_cursor_step_vertical(cursor, pressed);
		cycles(10);
		cursor = cursor & 0xFFu;
		player->character = other_game ? linked_b_cursor_move_step_data[cursor] : linked_cursor_move_step_data[cursor];
		cycles(46);
	}
	set_low_word(cursor_word, cursor);
}

/* The picked character's object (player_pick_by_side's state 2) by its substate: waiting, then idle; it
   stands at the character's place on the grid and is shown (obj_class_dispatch) unless in the speed option
   before its choice. 'jump_offset' word whose low half receives the substate's jump
   offset, handed back as the steps leave it (the original's D1). */
uint32_t select::player_pick_by_side_run(uint32_t jump_offset, ram_ptr<struct object> object)
{
	set_low_word(jump_offset, player_pick_by_side_state_2_table[object->substate / 2u]);
	cycles(48);
	/* (an odd substate reads the entry below it, as the table's index does) */
	switch (object->substate & 0xFEu)
	{
	case PICK_WAIT:
		jump_offset = player_pick_start(jump_offset, object);
		break;
	case PICK_IDLE:
		player_pick_by_side_idle();
		break;
	default:
		invalid_jump(player_pick_by_side_state_2_table_ADDRESS + (int16_t)jump_offset);
	}
	const uint16_t place = (uint16_t)((uint32_t)player->character << 2);
	object->pos_x = player_pick_by_side_state_2_data[place / 2u];
	object->pos_y = select_player_pick_by_side_run_pos_y[place / 2u];
	/* (a port's place past the grid, right of M. Bison's: game/select_place.h, no time of the 68000's) */
	if (game_select_place_hook && game_select_place_hook(player->index))
	{
		const uint16_t bison = (uint16_t)(CHAR_DICTATOR << 2);
		object->pos_x = (uint16_t)(player_pick_by_side_state_2_data[bison / 2u] + 0x20u);
		object->pos_y = select_player_pick_by_side_run_pos_y[bison / 2u];
	}
	const uint8_t demo = demo_input_mode;
	cycles((demo != 0u) ? 92 : 90);
	if (demo != 0u)
	{
		cycles(10);
		return object_methods(object).obj_class_dispatch(jump_offset);
	}
	const uint16_t speed_word = turbo_word;
	cycles((speed_word != 4u) ? 26 : 24);
	if (speed_word != 4u)
	{
		cycles(10);
		return object_methods(object).obj_class_dispatch(jump_offset);
	}
	const uint8_t option_shown = my.option_shown;
	cycles((option_shown != 0u) ? 22 : 20);
	if (option_shown == 0u)
	{
		const uint8_t challenged = player->challenged;
		cycles((challenged == 0u) ? 22 : 20);
		if (challenged != 0u)
		{
			cycles(10);
			return object_methods(object).obj_class_dispatch(jump_offset);
		}
	}
	cycles(16);
	return jump_offset;
}

/* The picked character's object waits: once the player has locked, chosen (the confirm timer) or the cursor
   waits (cursor_move_delay), it settles with its picked animation; until then its animation runs. 'frame_slot' word
   handed to the animation advance and back (the original's D1). */
uint32_t select::player_pick_start(uint32_t frame_slot, ram_ptr<struct object> object)
{
	uint32_t ignored = 0;

	const uint8_t locked = player->select_locked;
	cycles((locked != 0u) ? 22 : 20);
	if (locked != 0u)
	{
		pick_settle(object);
		return frame_slot;
	}
	const uint8_t confirm_timer = player->select_confirm_timer;
	cycles((confirm_timer != 0u) ? 22 : 20);
	if (confirm_timer != 0u)
	{
		pick_settle(object);
		return frame_slot;
	}
	const uint8_t delay = my.cursor_move_delay;
	cycles((delay != 0u) ? 22 : 20);
	if (delay == 0u)
	{
		cycles(10);
		anim::advance(object, frame_slot, ignored);
		return frame_slot;
	}
	pick_settle(object);
	return frame_slot;
}

/* Puts the portrait's sprite strip for the character (0x10 bytes each, from 0x03BDA2, or 0x03BEA2 by region). 'slot'
   the object slot the strip is put at (the original's A0). */
uint32_t select::portrait_strip_by_char(uint32_t character, uint16_t x, uint16_t y, uint32_t slot)
{
	uint32_t strip = select_portrait_strip_by_char_data_2_ADDRESS;
	const uint16_t region_ = region;
	cycles((region_ == 0u) ? 30 : 28);
	if (region_ != 0u)
	{
		strip = select_portrait_strip_by_char_data_3_ADDRESS;
		cycles(8);
	}
	set_low_word(character, (uint16_t)(int8_t)character);
	strip += (int16_t)(character << 4);
	cycles(44);
	sprite::strip_put(x, y, slot, strip);
	return character;
}

/* Puts the portrait's sprite strip of Akuma's colours (from 0x03BFA2). 'slot' the object slot the strip is put at
   (the original's A0). */
void select::portrait_strip_fixed(uint16_t x, uint16_t y, uint32_t slot)
{
	const uint32_t strip = select_portrait_strip_fixed_data_2_ADDRESS;
	cycles(18);
	sprite::strip_put(x, y, slot, strip);
}

/* Draws the portrait of the side in side_word's low half (0 the first player's, else the second's). 'side_word'
   the side to draw (the original's D0). 'y_offset' left as the portrait draw leaves it (the original's D1). 'tile_attr' left as the portrait draw leaves
   it (the original's D2). 'char_word' the character drawn, its low half left holding the blit count (the original's
   D3). 'draw_scratch' cleared, left as the portrait draw leaves it (the original's D4). */
void select::portrait_draw_by_side(uint32_t side_word, uint32_t &y_offset, uint32_t &tile_attr, uint32_t &char_word, uint32_t &draw_scratch)
{
	const uint16_t side = (uint16_t)side_word;
	uint32_t character = char_word;
	draw_scratch = 0;

	cycles((side == 0u) ? 14 : 16);
	if (side != 0u)
		cycles(10);
	portrait_draw(side != 0u, y_offset, tile_attr, character, draw_scratch);
	set_low_word(char_word, character);
}

/* Draws the portrait of the side (0 the first player's, else the second's). 'y_offset' left as the portrait draw
   leaves it (the original's D1). 'tile_attr' left as the portrait draw leaves it (the original's D2). 'char_word'
   the character drawn, its low half left holding the blit count (the original's D3). 'draw_scratch' left as the
   portrait draw leaves it (the original's D4). */
void select::portrait_draw_side(uint16_t side, uint32_t &y_offset, uint32_t &tile_attr, uint32_t &char_word, uint32_t &draw_scratch)
{
	portrait_draw_by_side(side, y_offset, tile_attr, char_word, draw_scratch);
}

/* Draws a side's portrait (second: the second player's, at the right, else the first player's, mirrored, at
   the left) for the character in char_word in the side player's colour: its sprite strip (Akuma's from colour 0xA
   on), its tiles and palette, and its tile blit (the original has a copy for each side). 'slice_word' the slice's y, then 1 for the left side's mirrored blit (the
   original's D1). 'tile_attr' the tile attributes and palette word, handed to the blit (the original's D2).
   'char_word' the character drawn, its low half left holding the blit count (the original's D3). 'blit_rows'
   cleared, then the record's row word handed to the blit (the original's D4). */
void select::portrait_draw(bool second, uint32_t &slice_word, uint32_t &tile_attr, uint32_t &char_word, uint32_t &blit_rows)
{
	const ram_ptr<struct player> shown = players[second ? 1u : 0u];
	uint32_t character = char_word;
	uint32_t record_at = 0;
	blit_rows = 0;

	const uint16_t index = (uint16_t)((int8_t)character * 2u);
	uint16_t strip_x = second ? select_portrait_draw_a_data[(int16_t)index / 2] : select_portrait_draw_b_data[(int16_t)index / 2];
	const uint16_t region_ = region;
	cycles((region_ == 0u) ? 48 : 46);
	if (region_ != 0u)
	{
		strip_x = second ? select_portrait_draw_a_data_2[(int16_t)index / 2] : select_portrait_draw_b_data_2[(int16_t)index / 2];
		cycles(14);
	}
	const uint16_t strip_y = 0x6Fu;
	uint32_t map_at = second ? 0x709210u : 0x709170u;
	const uint8_t colour = shown->colour;
	cycles((colour >= 0xAu) ? 46 : 44);
	if (colour >= 0xAu)
	{
		cycles(18);
		portrait_strip_fixed(strip_x, strip_y, map_at);
	}
	else
	{
		cycles(18);
		character = portrait_strip_by_char(character, strip_x, strip_y, map_at);
		cycles(10);
	}
	const uint16_t x = second ? (uint16_t)(0x128u + screen_x) : screen_x;
	slice_word = (uint16_t)(0xD8u + screen_y);
	cycles(58);
	map_at = tile_slice_main(x, slice_word, tile_attr);
	slice_word = second ? 0u : 1u;
	set_low_byte(tile_attr, shown->colour);
	character = (uint16_t)(int8_t)character;
	if (second)
		cycles(40);
	else
	{
		map_at -= 0x40u;
		cycles(56);
	}
	tile_attr = palette_bank_pick((uint8_t)slice_word, tile_attr, (uint16_t)character);
	const uint8_t colour_2 = shown->colour;
	cycles((colour_2 < 0xAu) ? 26 : 24);
	if (colour_2 < 0xAu)
	{
		character = (uint16_t)(character * 2u);
		record_at = select_portrait_draw_data_ADDRESS;
		cycles((slice_word != 0u) ? 30 : 28);
		if (slice_word == 0u)
		{
			record_at = select_portrait_draw_data_2_ADDRESS;
			cycles(12);
		}
		set_low_word(tile_attr, DATA16(record_at + (int16_t)character));
		record_at += (int16_t)tile_attr;
		cycles(26);
	}
	else
	{
		record_at = select_portrait_draw_data_3_ADDRESS;
		cycles((slice_word != 0u) ? 26 : 24);
		if (slice_word == 0u)
		{
			record_at = select_portrait_draw_data_4_ADDRESS;
			cycles(22);
		}
	}
	uint32_t count = DATA16(record_at);
	record_at += 2u;
	blit_rows = DATA16(record_at);
	record_at += 2u;
	set_low_word(tile_attr, DATA16(record_at));
	const uint8_t colour_3 = shown->colour;
	record_at += 2u;
	cycles((colour_3 >= 0xAu) ? 50 : 48);
	cycles(10);
	if (colour_3 >= 0xAu)
		tile_blit_words_offset_mirrored((uint16_t)slice_word, map_at, record_at, blit_rows, tile_attr, count);
	else
		tile_blit_pairs_mirrored((uint16_t)slice_word, map_at, record_at, tile_attr, blit_rows, count);
	set_low_word(char_word, count);
}
