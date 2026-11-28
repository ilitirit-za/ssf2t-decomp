/**
 *    Name:        scenes/ending.cpp
 *    Description: the ending (namespace ending::), by game state: the scene after the last fight, the
 *                 winner's ending by character (or the short ending), the closing scroll, the credits (the
 *                 fights between characters or the cast pictures, with the credits' text), the closing
 *                 scene and the return to the match; and the select screen's confirm (script_select)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A character's ending is a tree of steps: X_steps by 0xFF800C (its first scene, then the others),
 *    X_steps_b2 by 0xFF8010 (the scenes), X_steps_b2_cN by 0xFF8014 (a scene's steps) and, for Chun-Li,
 *    by 0xFF8018. The original has the plain steps (step_spawn_36, step_tiles_and_advance, step_spawn_c1c,
 *    step_idle_advance, step_spawn_36_b, step_worker_advance, step_spawn_task, step_timeout_next and
 *    scene_stage_objects) and the scene builders (first_scene_steps, scene_objects_bands,
 *    scene_bands_objects, scene_bands) again in every character's tree, the same code but for its numbers;
 *    here each is one function, those numbers its parameters.
 */
#include "game.h"

namespace
{
/* The closing scroll's frame (game state 4): moves the row scroll camera up by a quarter row (the camera's
   rows wrap at 0x400) and announces the overlays. 'kept_word' word the overlay passes leave (the original's D1).
   'fill_count' word the overlay passes leave, low word a fill count (the original's D2). 'tile_columns' tile column
   count the overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the
   original's D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
void rows_scroll_announce(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	row_scroll_camera_y_accum -= 0x4000u;
	rowscroll_cam_y = (uint16_t)(row_scroll_camera_y_accum >> 16u);
	rowscroll_cam_y &= 0x3FFu;
	cycles(92);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(20);
	overlay_announce_obj10(kept_word, fill_count, tile_columns);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* On to the next game state, with steps 0xFF800C and 0xFF8010 cleared and the world reset. 'task_arg' the spawned
   task's argument (the original's D1). */
void next_state_world_reset(uint32_t &task_arg, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	curr_gamestate += 2u;
	game_step_b = 0u;
	game_step_c = 0u;
	cycles(66);
	fill_setup76_bc(ignored, fill_attr);
	cycles(10);
	world_reset(task_arg, cleared_end);
}

/* The credits' text step of game state 6, by ending_state's high byte (credits_text_start and _run with the first
   stage camera, 0xFF8E4E). 'jump_offset' low word: the text state's jump table entry (the original's D1).
   'text_result' the text step's result (the original's D2). */
void credits_text_step(uint32_t &jump_offset, uint32_t &text_result)
{
	cycles(12);
	const uint32_t stage_camera = 0xFFFF8E4Eu;
	const uint16_t text_state = (uint8_t)(ending_state >> 8u);
	set_low_word(jump_offset, ending_c_table[text_state / 2u]);
	cycles(52);
	switch (text_state)
	{
	case 0:
		text_result = ending::credits_text_start(stage_camera);
		return;
	case 2:
		text_result = ending::credits_text_run(text_state, text_result, stage_camera);
		return;
	default:
		invalid_jump(ending_c_table_ADDRESS + (int16_t)jump_offset);
	}
}
}

/* Sets the scene's tile set 0x14 and loads the graphics block at 0x0400. 'load_word' high word carried into the tile
   load (the original's D0). */
void ending::c_other_tiles_load(uint32_t load_word)
{
	scroll_tiles_scene = 0x14u;
	cycles(16);
	gfxram::block_load_at_0400_b(load_word);
}

/* Clears the ending's 0x40 plane column longs at 0xFF8ECE. */
void ending::plane_columns_clear(void)
{
	uint32_t address = 0xFFFF8ECEu;
	uint16_t count = 0x3Fu;
	cycles(20);
	do
	{
		mem_write32(address, 0u);
		count--;
		address += 4u;
		cycles((count != 0xFFFFu) ? 22 : 26);
	} while (count != 0xFFFFu);
	cycles(16);
}

/* The select cursor's confirm on its cell (select::cell_moves_*), for player_2 (player the other one): on a
   newly pressed button of 0x50, clears the cursor's move, marks the choice (char_old, select_code_taken),
   picks colour 9 with 0x100 held or 8 without (the other one when the other player has chosen the same
   character with it) and requests the character's voice (0x015814), panned to the player's side for player
   1, centred for player 2. 'sound_pair' the character's voice (the original's D1). 'sound_third' the sound request's
   third word (the original's D3). */
void ending::script_select(uint32_t sound_pan, ram_ptr<struct player> player, ram_ptr<struct player> player_2, uint32_t &sound_pair, uint32_t &sound_third)
{
	const uint16_t held_before = player_2->prev_input & 0x50u;
	cycles((held_before == 0u) ? 30 : 28);
	if (held_before != 0u)
	{
		cycles(16);
		return;
	}
	const uint16_t pressed = player_2->curr_input & 0x50u;
	cycles((pressed == 0u) ? 30 : 28);
	if (pressed == 0u)
	{
		cycles(16);
		return;
	}
	player_2->move_state_90 = 0u;
	cycles(26);
	player_2->char_old = 1u;
	player_2->select_code_taken = 1u;

	/* Picks `colour`, or `other` when the other player has chosen the same character with it; the
	   original's two copies of this differ in the charge of that last write (16 and 26). */
	const auto pick_colour = [&](uint8_t colour, uint8_t other, int taken_cycles) {
		player_2->colour = colour;
		const uint8_t other_chosen = player->char_old;
		cycles((other_chosen == 0u) ? 38 : 36);
		if (other_chosen == 0u)
			return;
		const uint8_t other_character = player->character;
		const uint8_t character = player_2->character;
		cycles((other_character != character) ? 34 : 32);
		if (other_character != character)
			return;
		const uint8_t other_colour = player->colour;
		cycles((other_colour != colour) ? 26 : 24);
		if (other_colour == colour)
		{
			player_2->colour = other;
			cycles(taken_cycles);
		}
	};
	const uint16_t alternate = player_2->curr_input & 0x100u;
	cycles((alternate != 0u) ? 62 : 60);
	if (alternate != 0u)
		pick_colour(9u, 8u, 16);
	else
		pick_colour(8u, 9u, 26);

	sound_pair = ending_script_select_data[player_2->character];
	const uint8_t index = player_2->index;
	cycles((index == PLAYER_1) ? 72 : 70);
	if (index == PLAYER_1)
	{
		cycles(18);
		sound_req_pan_fixed(sound_pair, sound_pan, sound_third, player_2.address);
		cycles(36);
		return;
	}
	cycles(18);
	sound_req_centred(sound_pair, sound_pan, sound_third, player_2.address);
	cycles(36);
}

/* The ending's game states (0xFF8008): 0 the scene after the last fight (or the credits scene when rom_option_4 is
   set), 2 the winner's ending by character (or the short ending), 4 the closing scroll, 6 the credits, 8 the exit,
   0xA the closing scene and 0xC the return to the match task. The state word goes on to the step. 'dispatch_word'
   low word: the step's jump offset (the original's D1). 'step_result' the step's result (the original's D2). */
void ending::driver(uint32_t jump, uint32_t &dispatch_word, uint32_t &step_result, uint32_t &slept_entry, uint32_t &sprite_leftover, uint32_t &task_cursor)
{
	uint32_t state_word = jump;
	set_low_word(state_word, curr_gamestate);
	set_low_word(dispatch_word, ending_driver_table[(int16_t)state_word / 2]);
	cycles(40);
	switch ((uint16_t)state_word)
	{
	case 0:
		ending::scene_or_credits_step(state_word, dispatch_word, step_result, slept_entry, sprite_leftover, task_cursor);
		return;
	case 2:
		ending::char_script_dispatch(state_word, dispatch_word, step_result, slept_entry, sprite_leftover, task_cursor);
		return;
	case 4:
		ending::driver_steps_b(dispatch_word, step_result, slept_entry, sprite_leftover, task_cursor);
		return;
	case 6:
		ending::driver_steps_c(state_word, dispatch_word, step_result, slept_entry, sprite_leftover, task_cursor);
		return;
	case 8:
		ending::exit_or_restart(dispatch_word, step_result, task_cursor);
		return;
	case 10:
		ending::driver_steps_d(dispatch_word, step_result, slept_entry, sprite_leftover, task_cursor);
		return;
	case 12:
		ending::return_to_match((uint16_t)step_result, dispatch_word, task_cursor);
		return;
	default:
		invalid_jump(ending_driver_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Game state 0: the credits (credits_scene_dispatch) when rom_option_4 is set; otherwise the scene after
   the last fight by 0xFF800C (scene_char_*, or scene_b_* with ending_aux set) with the players' steps and
   the announcements. 'game_state' the game state word, high word kept (the original's D0). 'kept_word' word the
   overlay passes leave (the original's D1). 'fill_count' word the overlay passes leave, low word a fill count (the
   original's D2). 'tile_columns' tile column count the overlay passes leave (the original's D3). 'tile_rows' tile
   row count the overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes leave (the
   original's A4). */
void ending::scene_or_credits_step(uint32_t game_state, uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t credits_on = rom_option_4;
	cycles((credits_on == 0u) ? 22 : 20);
	if (credits_on != 0u)
	{
		cycles(12);
		credits_scene_dispatch(game_state, kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	video_layer_mode = 0u;
	uint32_t jump_offset = kept_word;
	const uint8_t aux = ending_aux;
	cycles((aux != 0u) ? 38 : 40);
	if (aux == 0u)
	{
		cycles(10);
		const uint16_t step = game_step_b;
		set_low_word(jump_offset, ending_scene_or_credits_step_table[(int16_t)step / 2]);
		cycles(48);
		switch (step)
		{
		case 0:
			ending::scene_char_start(jump_offset, fill_count, tile_columns, kept_pointer);
			break;
		case 2:
			ending::scene_char_wait_announce();
			break;
		case 4:
			fill_count = ending::scene_char_steps(fill_count);
			break;
		case 6:
			ending::scene_finish();
			break;
		default:
			invalid_jump(ending_scene_or_credits_step_table_ADDRESS + (int16_t)jump_offset);
		}
	}
	else
	{
		const uint16_t step = game_step_b;
		set_low_word(jump_offset, ending_scene_or_credits_step_table_2[(int16_t)step / 2]);
		cycles(48);
		switch (step)
		{
		case 0:
			ending::scene_b_start(jump_offset, fill_count, tile_columns, kept_pointer);
			break;
		case 2:
			ending::scene_char_wait_announce();
			break;
		case 4:
			fill_count = ending::scene_b_steps(fill_count);
			break;
		default:
			invalid_jump(ending_scene_or_credits_step_table_2_ADDRESS + (int16_t)jump_offset);
		}
	}
	cycles(20);
	uint32_t step_word = player_step_driver(fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(20);
	overlay_announce_obj8(step_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	kept_word = step_word;
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Game state 2: the winner's ending by character (ending_character, through the table of their steps at
   char_dispatch_a_script; the character * 4 goes on to them), or the short ending by 0xFF800C with ending_aux set.
   'game_state' the game state word, high word kept (the original's D0). 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's
   A4). */
void ending::char_script_dispatch(uint32_t game_state, uint32_t &dispatch_word, uint32_t &step_result, uint32_t &slept_entry, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint8_t aux = ending_aux;
	cycles((aux != 0u) ? 22 : 24);
	if (aux != 0u)
	{
		const uint16_t step = game_step_b;
		set_low_word(dispatch_word, ending_char_script_dispatch_table[(int16_t)step / 2]);
		cycles(40);
		switch (step)
		{
		case 0:
			ending::short_steps_a(dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
			return;
		case 2:
			ending::short_steps_b(dispatch_word, step_result, slept_entry);
			return;
		default:
			invalid_jump(ending_char_script_dispatch_table_ADDRESS + (int16_t)dispatch_word);
		}
	}
	uint32_t char_offset = game_state;
	set_low_byte(char_offset, ending_character);
	set_low_word(char_offset, (uint16_t)(int8_t)char_offset);
	set_low_word(char_offset, char_offset << 2);
	const uint32_t steps = PROGRAM32(char_dispatch_a_script_ADDRESS + (int16_t)char_offset);
	cycles(52);
	switch ((int16_t)char_offset / 4)
	{
	case CHAR_RYU:
		ending::ryu_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_HONDA:
		ending::honda_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_BLANKA:
		ending::blanka_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_GUILE:
		ending::guile_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_KEN:
		ending::ken_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_CHUN:
		ending::chun_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_ZANGIEF:
		ending::zangief_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_DHALSIM:
		ending::dhalsim_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_DICTATOR:
		ending::dictator_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_SAGAT:
		ending::sagat_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_BOXER:
		ending::boxer_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_CLAW:
		ending::claw_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_CAMMY:
		ending::cammy_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_HAWK:
		ending::hawk_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_FEI:
		ending::fei_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	case CHAR_DEEJAY:
		ending::deejay_steps(char_offset, dispatch_word, step_result, slept_entry, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(steps);
	}
}

/* Game state 4, the closing scroll, by 0xFF800C: its start, two timed waits (the second posting task 0
   and sound 0xDA) and the scroll until the worker task is done. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'fill_attr' fill attribute word (the original's D2). 'tile_columns' tile column count the
   overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4).
   'task_cursor' task cursor the steps leave (the original's A4). */
void ending::driver_steps_b(uint32_t &dispatch_word, uint32_t &fill_attr, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &task_cursor)
{
	const uint16_t step = game_step_b;
	set_low_word(dispatch_word, ending_driver_steps_b_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::b_step_start(dispatch_word, fill_attr, tile_columns, tile_rows, task_cursor);
		return;
	case 2:
		ending::b_step_timer(dispatch_word, fill_attr, tile_columns, tile_rows, task_cursor);
		return;
	case 4:
		ending::b_step_sound(dispatch_word, fill_attr, tile_columns, tile_rows, task_cursor);
		return;
	case 6:
		ending::b_step_scroll_up(dispatch_word, fill_attr, tile_columns, tile_rows, task_cursor);
		return;
	default:
		invalid_jump(ending_driver_steps_b_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The closing scroll's start: with ending_aux set, on to the next game state at once (world reset);
   otherwise scrolls and announces, and once no player is in play steps on with a 0x12C timer. 'kept_word' word the
   overlay passes leave (the original's D1). 'tile_columns' tile column count the overlay passes leave (the
   original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). */
void ending::b_step_start(uint32_t &kept_word, uint32_t &fill_attr, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &cleared_end)
{
	const uint8_t aux = ending_aux;
	cycles((aux != 0u) ? 22 : 24);
	if (aux != 0u)
	{
		next_state_world_reset(kept_word, fill_attr, cleared_end);
		return;
	}
	const uint8_t in_play = players_in_play;
	cycles((in_play != 0u) ? 22 : 20);
	if (in_play == 0u)
	{
		game_step_b += 2u;
		game_timer_b = 0x12Cu;
		cycles(32);
	}
	rows_scroll_announce(kept_word, fill_attr, tile_columns, tile_rows, cleared_end);
}

/* Counts 0xFF800E down, then steps on with 0xB4 frames, putting text list 0x15 (and hiding the side labels)
   when ending_select_1 is set and stage_aux clear; scrolls and announces either way. 'tile_columns' tile column
   count the overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the
   original's D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::b_step_timer(uint32_t &line_attr, uint32_t &last_position, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		game_timer_b = 0xB4u;
		const uint8_t select_1 = ending_select_1;
		cycles((select_1 == 0u) ? 54 : 52);
		if (select_1 != 0u)
		{
			const uint8_t aux = stage_aux;
			cycles((aux != 0u) ? 22 : 20);
			if (aux == 0u)
			{
				side_labels_off = 1u;
				uint32_t list = 0x15u;
				cycles(42);
				last_position = put_list(list, line_attr);
			}
		}
		cycles(10);
	}
	rows_scroll_announce(line_attr, last_position, tile_columns, tile_rows, kept_pointer);
}

/* Counts 0xFF800E down, then steps on, clears worker_done, spawns task 0 (argument 4) and requests sound
   0xDA; scrolls and announces either way. 'sound_id' the task argument (4), then the sound request's id (the
   original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third' the sound request's third word
   (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). */
void ending::b_step_sound(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0u;
		set_low_word(sound_id, 4u);
		cycles(66);
		task_spawn_when_free(task_entry, (uint16_t)sound_id, sound_pan, third);
		const uint16_t sound = 0xDAu;
		cycles(26);
		sound_req_id_and_ff07(sound, sound_id, sound_pan, third, kept_pointer);
		cycles(10);
	}
	rows_scroll_announce(sound_id, sound_pan, third, tile_rows, kept_pointer);
}

/* Scrolls and announces until the worker task is done, then exits (exit_or_restart) with ending_select_1 set, or
   goes on to the next game state with the world reset. 'tile_columns' tile column count the overlay passes leave
   (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). */
void ending::b_step_scroll_up(uint32_t &task_arg, uint32_t &fill_attr, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &task_cursor)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		rows_scroll_announce(task_arg, fill_attr, tile_columns, tile_rows, task_cursor);
		return;
	}
	const uint8_t select_1 = ending_select_1;
	cycles((select_1 != 0u) ? 22 : 24);
	if (select_1 != 0u)
	{
		ending::exit_or_restart(task_arg, fill_attr, task_cursor);
		return;
	}
	next_state_world_reset(task_arg, fill_attr, task_cursor);
}

/* Game state 6, the credits, by 0xFF800C: the fights between characters (c_step_*) with ending_select_2
   set and ending_aux clear, the cast pictures (c_other_*) otherwise. 'game_state' the game state word, high word
   kept (the original's D0). 'dispatch_word' low word: the step's jump offset (the original's D1). 'step_result' the
   step's result (the original's D2). 'slept_entry' the task entry, if the task slept (the original's D3).
   'task_cursor' task cursor the steps leave (the original's A4). */
void ending::driver_steps_c(uint32_t game_state, uint32_t &dispatch_word, uint32_t &step_result, uint32_t &slept_entry, uint32_t &count, uint32_t &task_cursor)
{
	bool own_pages = false;
	const uint8_t select_2 = ending_select_2;
	cycles((select_2 != 0u) ? 22 : 20);
	if (select_2 != 0u)
	{
		const uint8_t aux = ending_aux;
		cycles((aux != 0u) ? 22 : 20);
		own_pages = (aux == 0u);
	}
	cycles(12);
	uint32_t step_word = game_state;
	set_low_word(step_word, game_step_b);
	if (own_pages)
	{
		set_low_word(dispatch_word, ending_driver_steps_c_table[(int16_t)step_word / 2]);
		cycles(40);
		switch ((uint16_t)step_word)
		{
		case 0:
			ending::c_step_start(step_word, dispatch_word, step_result, slept_entry, task_cursor);
			return;
		case 2:
			ending::c_step_dispatch(step_word, dispatch_word, step_result, slept_entry, count, task_cursor);
			return;
		case 4:
			ending::c_step_timer(dispatch_word, step_result, task_cursor);
			return;
		case 6:
			ending::c_step_wait_spawn();
			return;
		default:
			invalid_jump(ending_driver_steps_c_table_ADDRESS + (int16_t)dispatch_word);
		}
	}
	set_low_word(dispatch_word, ending_driver_steps_c_table_2[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::c_other_start(step_word, dispatch_word, step_result, slept_entry, task_cursor);
		return;
	case 2:
		ending::c_other_wait_button(dispatch_word, step_result, slept_entry, count, task_cursor);
		return;
	case 4:
		ending::c_other_sound(dispatch_word, step_result, slept_entry, task_cursor);
		return;
	case 6:
		ending::c_other_timer(dispatch_word, step_result, slept_entry, count, task_cursor);
		return;
	case 8:
		ending::c_other_finish(dispatch_word, step_result);
		return;
	default:
		invalid_jump(ending_driver_steps_c_table_2_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Ends the ending: with ending_aux or stage_aux set, on to game state 0xA (the closing scene) with the world
   reset; otherwise back to the match (return_to_match). 'fill_attr' fill attribute word (the original's D2). */
void ending::exit_or_restart(uint32_t &task_arg, uint32_t &fill_attr, uint32_t &task_cursor)
{
	uint32_t ignored = 0;

	const uint8_t aux = ending_aux;
	cycles((aux != 0u) ? 22 : 20);
	if (aux == 0u)
	{
		const uint8_t stage = stage_aux;
		cycles((stage == 0u) ? 22 : 20);
		if (stage == 0u)
		{
			ending::return_to_match((uint16_t)fill_attr, task_arg, task_cursor);
			return;
		}
	}
	curr_gamestate = 0xAu;
	game_step_b = 0u;
	game_step_c = 0u;
	cycles(66);
	fill_setup76_bc(ignored, fill_attr);
	cycles(10);
	world_reset(task_arg, task_cursor);
}

/* Runs the ending's step from the table 0x017956. 'dispatch_word' low word: the step's jump offset (the original's
   D1). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the
   sprite pass leaves (the original's D4). 'task_cursor' task cursor the steps leave (the original's A4). */
void ending::driver_steps_d(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &task_cursor)
{
	cycles(12);
	const uint16_t step = game_step_b;
	set_low_word(dispatch_word, ending_driver_steps_d_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::d_step_start(dispatch_word, spawn_cursor, task_cursor);
		return;
	case 2:
		ending::d_step_timer();
		return;
	case 4:
		ending::d_step_flicker(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, task_cursor);
		return;
	case 6:
		ending::d_step_timed_events(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, task_cursor);
		return;
	case 8:
		ending::d_step_finish(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, task_cursor);
		return;
	default:
		invalid_jump(ending_driver_steps_d_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Game state 0xC: clears the scene state, frees the dynamic tasks and tasks 0x60 and 0xA0, creates the match
   task (task 0x20, match_scene::task_b) and exits this one. 'task_arg' the spawn queue's reset result, the match
   task's argument (the original's D1). 'task_cursor' as the task kills leave it (the original's A4). */
void ending::return_to_match(uint16_t arg1, uint32_t &task_arg, uint32_t &task_cursor)
{
	uint32_t ignored = 0, ignored_3 = 0;

	turbo_mode = 0u;
	scene_step = 0u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	game_step_d = 0u;
	ending_fight = 0u;
	cycles(122);
	task_arg = spawn_queue_reset();
	cycles(18);
	task_cursor = task_kill_dynamic(task_cursor);
	cycles(26);
	task_cursor = task_kill(0x60u, task_arg);
	cycles(26);
	task_cursor = task_kill(0xA0u, task_arg);
	const uint16_t task = 0x20u;
	cycles(38);
	task_create(task, (uint16_t)task_arg, arg1, match_scene_task_b_ADDRESS, 0u);
	cycles(10);
	task_exit(ignored, ignored_3);
}

/* Ryu's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x16's tiles), then the
   others (ryu_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::ryu_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_ryu_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_first_scene_steps_table, ending_first_scene_steps_table_ADDRESS, 0x16u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::ryu_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_ryu_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* An ending's first scene by 0xFF8010: posts the worker task's spawn (0x36), then once it is done loads the
   tiles of stage `stage` (step_tiles_and_advance). The original has it for Ryu's ending (table 0x015A2C)
   and a copy in each other ending, with a table of its own (of the same words): table and table_address say
   whose. 'dispatch_word' the step's jump offset, then the spawn request's mode (the original's D1). 'spawn_cursor'
   low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch' scratch the sprite pass leaves (the
   original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn
   request ring, then the sprite pass's cursor (the original's A4). 'outer_step' the enclosing step word, high word
   kept (the original's D0). */
void ending::first_scene_steps(const uint16_t *table, uint32_t table_address, uint8_t stage, uint32_t outer_step, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = outer_step;
	set_low_word(step_word, game_step_c);
	set_low_word(dispatch_word, table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::step_spawn_36(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_tiles_and_advance(stage, step_word, dispatch_word, spawn_ring);
		return;
	default:
		invalid_jump(table_address + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8010, clears worker_done and posts spawn request 0x36 of mode 3 before the latchable sprite
   pass. 'spawn_mode' the spawn request's mode (3), then the overlay passes' word (the original's D1). 'spawn_cursor'
   low word: the spawn ring's write cursor (the original's D2). */
void ending::step_spawn_36(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_count, uint32_t &scratch, uint32_t &ring_base)
{
	spawn_cursor = 0;

	game_step_c += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	spawn_mode = 3u;
	cycles(62);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, ring_base);
	cycles(12);
	sprite::pass_arm_latchable(spawn_mode, spawn_cursor, tile_count, scratch, ring_base);
}

/* Once the worker task is done, steps 0xFF800C, clears 0xFF8010, loads the tiles of stage `stage` (0x16 for
   Ryu's, E. Honda's, Guile's and Blanka's endings, 0x17 to 0x19 for the others') and scrolls the scene's
   layer A. The original has a copy for each ending but for the stage number. 'load_word' high word carried into the
   tile load (the original's D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::step_tiles_and_advance(uint8_t stage, uint32_t load_word, uint32_t &dispatch_word, uint32_t &cleared_end)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	game_step_c = 0u;
	cycles(50);
	reset_call_tick(dispatch_word, cleared_end);
	scroll_tiles_scene = stage;
	stage_number_shown = stage;
	cycles(52);
	dispatch_word = scroll_tiles_scene_layer_a(dispatch_word);
	cycles(10);
	stage_tiles_load(load_word);
}

/* Ryu's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn
   request ring, then the overlay passes' pointer (the original's A4). */
void ending::ryu_steps_b2(uint32_t &dispatch_word, uint32_t &new_cursor, uint32_t &rows_put, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_ryu_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::ryu_steps_b2_c0(dispatch_word, new_cursor, rows_put, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::ryu_steps_b2_c2(dispatch_word, new_cursor, rows_put, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::ryu_steps_b2_c4(dispatch_word, new_cursor, rows_put, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::ryu_steps_b2_c6(dispatch_word, new_cursor, rows_put, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_ryu_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Ryu's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). */
void ending::ryu_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_ryu_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_set_10(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::scene_scroll_down(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::scene_arm_timeout(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 6:
		ending::scene_timeout_spawn_c1c(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 8:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_ryu_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8014 and builds the scene: the layer control and priorities, stage set 0x10's objects,
   scroll A published, both planes redrawn and object type 0x89 then task 3 spawned. 'task_arg' the spawned task's
   argument (the original's D1). 'script_number' the script started, then the task's table offset (the original's
   D2). 'kept_entry' the task entry the spawn leaves (the original's D3). 'plane_count' count the back plane redraw
   leaves (the original's D4). 'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::scene_set_10(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0x10u;
	cycles(100);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(68);
	scroll1_map_band_paint_2f();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0x618u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x600u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	script_number = 0u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Scrolls the screen and the stage camera down a pixel a frame until the camera reaches 0x700. 'kept_word' word the
   overlay passes leave (the original's D1). 'fill_count' word the overlay passes leave, low word a fill count (the
   original's D2). 'tile_columns' tile column count the overlay passes leave (the original's D3). 'tile_rows' tile
   row count the overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes leave (the
   original's A4). */
void ending::scene_scroll_down(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	screen_y++;
	stage_cam_y1++;
	const uint16_t cam_y = stage_cam_y1;
	cycles((cam_y < 0x700u) ? 58 : 56);
	if (cam_y >= 0x700u)
	{
		game_step_d += 2u;
		screen_y = 0x718u;
		stage_cam_y1 = 0x700u;
		cycles(48);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(20);
	ending::planes_step(kept_word, fill_count, tile_columns);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Once 0xFF8316 is clear, steps 0xFF8014 and arms the 0xFF8016 timeout from the table at 0x015B66 by the
   region. 'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word the overlay passes leave,
   low word a fill count (the original's D2). 'tile_columns' tile column count the overlay passes leave (the
   original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer' pointer
   the overlay passes leave (the original's A4). */
void ending::scene_arm_timeout(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		game_timer_d = ending_scene_arm_timeout_game_timer_d[(int16_t)region / 2];
		cycles(50);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Counts the 0xFF8016 timeout down and, at its end, steps 0xFF8014 and posts spawn request 0xC1C. 'spawn_mode' the
   spawn request's mode (3), then the overlay passes' word (the original's D1). 'spawn_cursor' low word: the spawn
   ring's write cursor (the original's D2). 'tile_columns' tile column count the overlay passes leave (the original's
   D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'spawn_ring' the spawn request ring,
   then the overlay passes' pointer (the original's A4). */
void ending::scene_timeout_spawn_c1c(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_d;
	game_timer_d = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
		return;
	}
	game_step_d += 2u;
	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	spawn_mode = 3u;
	cycles(54);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
}

/* Steps 0xFF8010, clearing 0xFF8014 and 0xFF82F8, once no spawn is busy. 'reset_word' word the world reset leaves
   (0) (the original's D1). */
void ending::step_idle_advance(uint32_t &reset_word, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		cycles(16);
		return;
	}
	game_step_c += 2u;
	game_step_d = 0u;
	ending_pending = 0u;
	cycles(58);
	reset_call_tick(reset_word, cleared_end);
}

/* Ryu's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). */
void ending::ryu_steps_b2_c2(uint32_t &dispatch_word, uint32_t &new_cursor, uint32_t &rows_put, uint32_t &sprite_leftover, uint32_t &ring_base)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_ryu_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands_and_planes(dispatch_word, new_cursor, rows_put, sprite_leftover);
		return;
	case 2:
		ending::scene_slide_spawn_c1c(dispatch_word, new_cursor, rows_put, ring_base);
		return;
	case 4:
		ending::scene_slide_advance(dispatch_word, new_cursor, rows_put, ring_base);
		return;
	default:
		invalid_jump(ending_ryu_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8014 and builds the scene from the test screen's bands: both planes at 0x200/0x700, then
   task 3 spawned. 'task_arg' the spawned task's argument (the original's D1). 'script_number' the script started,
   then the task's table offset (the original's D2). 'kept_entry' the task entry the spawn leaves (the original's
   D3). 'plane_count' count the back plane redraw leaves (the original's D4). */
void ending::scene_bands_and_planes(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count)
{
	script_number = 0; kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(116);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0x200u;
	screen_y = 0x700u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_2, ignored_3);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x200u;
	stage_cam_y1 = 0x700u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored, kept_entry, plane_count);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Slides the screen's x by 0x14000 and, once it passes 0x2C0, steps 0xFF8014 and posts spawn request
   0xC1C. 'spawn_mode' the spawn request's mode (3), then the overlay passes' word (the original's D1). */
void ending::scene_slide_spawn_c1c(uint32_t &spawn_mode, uint32_t &new_cursor, uint32_t &rows_put, uint32_t &ring_base)
{
	AT32(screen_x, -2) += 0x14000u;
	cycles(52);
	ending::planes_step(spawn_mode, new_cursor, rows_put);
	const uint16_t x = screen_x;
	cycles((x < 0x2C0u) ? 26 : 24);
	if (x < 0x2C0u)
		cycles(16);
	else
	{
		const uint8_t running = script_task_running;
		cycles((running != 0u) ? 22 : 20);
		if (running != 0u)
			cycles(16);
		else
		{
			game_step_d += 2u;
			spawn_busy = 1u;
			const uint16_t task_entry = 0xC1Cu;
			spawn_mode = 3u;
			cycles(54);
			spawn_request_post(task_entry, (uint16_t)spawn_mode, new_cursor, ring_base);
		}
	}
}

/* Slides the screen while a spawn is busy, else steps 0xFF8010 and clears 0xFF8014. 'plane_word' word the plane step
   leaves (the original's D1). 'plane_cursor' cursor the plane step leaves (the original's D2). */
void ending::scene_slide_advance(uint32_t &plane_word, uint32_t &plane_cursor, uint32_t &rows_put, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		AT32(screen_x, -2) += 0x14000u;
		cycles(44);
		ending::planes_step(plane_word, plane_cursor, rows_put);
	}
	else
	{
		game_step_c += 2u;
		game_step_d = 0u;
		cycles(42);
		reset_call_tick(plane_word, cleared_end);
	}
}

/* Ryu's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::ryu_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_ryu_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_set_09(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::scene_row_scroll_arm(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::scene_row_scroll_spawn_36(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::scene_row_scroll_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_ryu_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8014 and builds the scene: stage set 9's objects, the test screen's bands, the main plane at
   0x200/0x600 and the back plane 0x400/0x500. 'task_arg' the spawned task's argument (the original's D1).
   'script_number' the script started, then the task's table offset (the original's D2). 'kept_entry' the task entry
   the spawn leaves (the original's D3). 'plane_count' count the back plane redraw leaves (the original's D4).
   'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::scene_set_09(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 9u;
	cycles(100);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(68);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0x200u;
	screen_y = 0x600u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x500u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x700u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x700u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	cps_other_base = 0x9200u;
	row_scroll_camera_y_accum = 0u;
	cycles(60);
	gfxram_920000_pattern_fill();
	script_number = 2u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Scrolls the row window up 0x4000 a frame while 0xFF8316 is set, else steps 0xFF8014 and arms the
   timeout. 'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word the overlay passes
   leave, low word a fill count (the original's D2). 'tile_columns' tile column count the overlay passes leave (the
   original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer' pointer
   the overlay passes leave (the original's A4). */
void ending::scene_row_scroll_arm(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		game_timer_d = ending_scene_row_scroll_arm_game_timer_d[(int16_t)region / 2];
		cycles(66);
		return;
	}
	row_scroll_camera_y_accum -= 0x4000u;
	rowscroll_cam_y = (uint16_t)(row_scroll_camera_y_accum >> 16u);
	rowscroll_cam_y &= 0x3FFu;
	cycles(92);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Counts the timeout down, posting spawn 0x36 at its end, and scrolls the row window meanwhile. 'spawn_mode' the
   spawn request's mode (3), then the overlay passes' word (the original's D1). 'spawn_cursor' low word: the spawn
   ring's write cursor (the original's D2). 'tile_columns' tile column count the overlay passes leave (the original's
   D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'spawn_ring' the spawn request ring,
   then the overlay passes' pointer (the original's A4). */
void ending::scene_row_scroll_spawn_36(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_d;
	game_timer_d = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_d += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
		cycles(10);
	}
	row_scroll_camera_y_accum -= 0x4000u;
	rowscroll_cam_y = (uint16_t)(row_scroll_camera_y_accum >> 16u);
	rowscroll_cam_y &= 0x3FFu;
	cycles(92);
	overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
}

/* Scrolls the row window until the worker task is done, then steps 0xFF8010 and clears 0xFF8014. 'kept_word' word
   the overlay passes leave (the original's D1). 'fill_count' word the overlay passes leave, low word a fill count
   (the original's D2). 'tile_columns' tile column count the overlay passes leave (the original's D3). 'tile_rows'
   tile row count the overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes leave (the
   original's A4). */
void ending::scene_row_scroll_advance(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done != 0u)
	{
		game_step_c += 2u;
		game_step_d = 0u;
		cycles(42);
		reset_call_tick(kept_word, kept_pointer);
		return;
	}
	cycles(10);
	row_scroll_camera_y_accum -= 0x4000u;
	rowscroll_cam_y = (uint16_t)(row_scroll_camera_y_accum >> 16u);
	rowscroll_cam_y &= 0x3FFu;
	cycles(92);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Ryu's ending, the scene at 0xFF8010 = 6: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::ryu_steps_b2_c6(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_ryu_steps_b2_c6_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_RYU, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_ryu_steps_b2_c6_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* An ending's last scene: steps 0xFF8014, sets the layer words and a 0xB4 timeout, spawns the objects of
   stage set `object_set` (the character's number) and announces both overlays. The original has a copy in
   each ending but for the set. 'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word the
   overlay passes leave, low word a fill count (the original's D2). 'tile_columns' tile column count the overlay
   passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4).
   'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::scene_stage_objects(uint8_t object_set, uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	game_timer_d = 0xB4u;
	stage_object_set = object_set;
	cycles(116);
	stage_objects_spawn_b(kept_word, kept_pointer);
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Steps 0xFF8014 and spawns task `task` (3; 1 in Cammy's ending, a copy but for it) of class 2 before the
   two overlay passes. 'task_arg' the spawned task's argument (the original's D1). 'entry_offset' the task table
   offset the spawn leaves (the original's D2). 'kept_entry' the task entry the spawn leaves (the original's D3).
   'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes
   leave (the original's A4). */
uint32_t ending::step_spawn_task(uint16_t task, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	game_step_d += 2u;
	const uint16_t task_entry = 2u;
	uint32_t task_arg = task;
	cycles(48);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, kept_entry);
	cycles(20);
	overlay_announce_obj8(task_arg, entry_offset, kept_entry, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(task_arg, entry_offset, kept_entry, tile_rows, kept_pointer);
	return task_arg;
}

/* Counts the 0xFF8016 timeout down and, at its end, advances the gamestate and clears the three step
   words; the overlays are announced either way. 'kept_word' word the overlay passes leave (the original's D1).
   'fill_count' word the overlay passes leave, low word a fill count (the original's D2). 'tile_columns' tile column
   count the overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the
   original's D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::step_timeout_next(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_d;
	game_timer_d = timer - 1u;
	cycles((int16_t)timer >= 1 ? 26 : 28);
	if ((int16_t)timer < 1)
	{
		curr_gamestate += 2u;
		game_step_b = 0u;
		game_step_c = 0u;
		game_step_d = 0u;
		cycles(64);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* E. Honda's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x16's tiles), then the
   others (honda_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::honda_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_honda_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_honda_steps_b0_table, ending_honda_steps_b0_table_ADDRESS, 0x16u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::honda_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_honda_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* E. Honda's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). */
void ending::honda_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_honda_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::honda_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::honda_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::honda_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_honda_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* E. Honda's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). */
void ending::honda_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_honda_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_set_05(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::step_spawn_c1c(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::step_spawn_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_honda_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8014 and builds the scene: stage set 5's objects, the test screen's bands, the back plane at
   0/0x500, the 0x12C timeout and object type 0x89 then task 3. 'task_arg' the spawned task's argument (the
   original's D1). 'script_number' the script started, then the task's table offset (the original's D2). 'kept_entry'
   the task entry the spawn leaves (the original's D3). 'plane_count' count the back plane redraw leaves (the
   original's D4). 'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::scene_set_05(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x780u;
	obj_pri = 0x5460u;
	put_bank = 0xE000u;
	stage_object_set = 5u;
	cycles(100);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	stage_object_set = 0u;
	game_timer_d = 0x12Cu;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(84);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x500u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	script_number = 0u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Announces the overlays while 0xFF8316 is set, else steps 0xFF8014, marks the spawn busy and posts
   spawn request 0xC1C. 'spawn_mode' the spawn request's mode (3), then the overlay passes' word (the original's D1).
   'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'tile_columns' tile column count the
   overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4).
   'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::step_spawn_c1c(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
		return;
	}
	game_step_d += 2u;
	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	spawn_mode = 3u;
	cycles(54);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
}

/* Steps 0xFF8010, clearing 0xFF8014 and 0xFF82F8, once no spawn is busy and 0xFF8316 is clear. 'reset_word' word the
   world reset leaves (0) (the original's D1). */
void ending::step_spawn_idle_advance(uint32_t &reset_word, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		const uint8_t running = script_task_running;
		cycles((running != 0u) ? 22 : 20);
		if (running == 0u)
		{
			game_step_c += 2u;
			game_step_d = 0u;
			ending_pending = 0u;
			cycles(58);
			reset_call_tick(reset_word, cleared_end);
			return;
		}
	}
	cycles(16);
}

/* E. Honda's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::honda_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_honda_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_set_04(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_spawn_36_b(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_honda_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8014 and builds the scene: stage set 4's objects, the bands, the main plane at 0/0x500 and
   the back plane 0x200/0x500, then object type 0x89 and task 3. 'task_arg' the spawned task's argument (the
   original's D1). 'script_number' the script started, then the task's table offset (the original's D2). 'kept_entry'
   the task entry the spawn leaves (the original's D3). 'plane_count' count the back plane redraw leaves (the
   original's D4). 'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::scene_set_04(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 4u;
	cycles(100);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(68);
	test_screen_bands_paint_alt();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0x500u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x200u;
	stage_cam_y1 = 0x500u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	script_number = 1u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* While 0xFF8316 is clear, steps 0xFF8014 and posts spawn request 0x36; the overlays are announced
   either way. 'spawn_mode' the spawn request's mode (3), then the overlay passes' word (the original's D1).
   'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'tile_columns' tile column count the
   overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4).
   'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::step_spawn_36_b(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
}

/* Steps 0xFF8010 and clears 0xFF8014 once the worker task is done, announcing the overlays until then. 'kept_word'
   word the overlay passes leave (the original's D1). 'fill_count' word the overlay passes leave, low word a fill
   count (the original's D2). 'tile_columns' tile column count the overlay passes leave (the original's D3).
   'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes
   leave (the original's A4). */
void ending::step_worker_advance(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_c += 2u;
	game_step_d = 0u;
	cycles(42);
	reset_call_tick(kept_word, kept_pointer);
}

/* Runs the stage 01 ending's step (0x01602A). 'dispatch_word' low word: the step's jump offset (the original's D1).
   'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch' scratch the sprite
   pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4).
   'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::honda_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_honda_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_HONDA, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_honda_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Guile's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x16's tiles), then the
   others (guile_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::guile_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_guile_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_guile_steps_b0_table, ending_guile_steps_b0_table_ADDRESS, 0x16u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::guile_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_guile_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Guile's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). */
void ending::guile_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_guile_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::guile_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::guile_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::guile_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_guile_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Guile's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). */
void ending::guile_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_guile_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_objects_bands(0x780u, 0x5460u, 6u, 0x200u, 0x100u, 0x200u, 0x100u, 1u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::step_spawn_c1c(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_guile_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* A scene of Guile's, Dhalsim's or Blanka's ending: steps 0xFF8014, sets the layer control and priorities,
   spawns stage set `object_set`'s objects, paints the test screen's bands, redraws the main plane at
   (view_x, view_y) and the back plane at (back_x, back_y), starts script `script` and spawns task 3. The
   original has a copy for each scene but for these numbers. 'task_arg' the spawned task's argument (the original's
   D1). 'script_number' the script started, then the task's table offset (the original's D2). 'kept_entry' the task
   entry the spawn leaves (the original's D3). 'plane_count' count the back plane redraw leaves (the original's D4).
   'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::scene_objects_bands(uint16_t layer_ctrl, uint16_t priorities, uint8_t object_set, uint16_t view_x, uint16_t view_y, uint16_t back_x, uint16_t back_y, uint16_t script, uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = layer_ctrl;
	obj_pri = priorities;
	put_bank = 0xE000u;
	stage_object_set = object_set;
	cycles(100);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(68);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = view_x;
	screen_y = view_y;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = back_x;
	stage_cam_y1 = back_y;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	script_number = script;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Guile's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::guile_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_guile_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_objects_bands(0x6C0u, 0x4560u, 0xAu, 0u, 0x100u, 0u, 0x100u, 2u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_spawn_36_b(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_guile_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Guile's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::guile_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_guile_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_GUILE, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_guile_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Ken's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x17's tiles), then the
   others (ken_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::ken_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_ken_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_ken_steps_b0_table, ending_ken_steps_b0_table_ADDRESS, 0x17u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::ken_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_ken_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Ken's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::ken_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_ken_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::ken_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::ken_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::ken_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::ken_steps_b2_c6(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 8:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 10:
		ending::ken_steps_b2_ca(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_ken_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Ken's second scene: steps 0xFF8010, clears the scene cue, spawns stage set 3's objects, sets the layers,
   paints the test screen's bands, redraws the main plane at (0x600, 0x500) and (0x400, 0x700) and the back
   plane at (0x620, 0x300) and (0x420, 0x700), starts script 1 and spawns task 3. The original writes stage
   set 3 a second time just before clearing it. 'task_arg' the spawned task's argument (the original's D1).
   'script_number' the script started, then the task's table offset (the original's D2). 'kept_entry' the task entry
   the spawn leaves (the original's D3). 'plane_count' count the back plane redraw leaves (the original's D4).
   'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::ken_steps_b2_c0(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_c += 2u;
	scene_cue = 0u;
	stage_object_set = 3u;
	cycles(68);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	cps_layer_ctrl = 0x780u;
	obj_pri = 0x5460u;
	put_bank = 0xE000u;
	stage_object_set = 3u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0x600u;
	screen_y = 0x500u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8ECEu;
	screen_x = 0x400u;
	screen_y = 0x700u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x620u;
	stage_cam_y1 = 0x300u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x420u;
	stage_cam_y1 = 0x700u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	script_number = 1u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Announces the overlays while the script task runs; then steps 0xFF8010, clears ending_pending, sets
   scene cue 1, the layer 2 and 3 cameras at (0x600, 0x500) and (0x620, 0x300) and a 0xF0 timer, and
   requests sound 0x21. 'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word the overlay
   passes leave, low word a fill count (the original's D2). 'tile_columns' tile column count the overlay passes leave
   (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer'
   pointer the overlay passes leave (the original's A4). */
void ending::ken_steps_b2_c2(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_c += 2u;
	ending_pending = 0u;
	scene_cue = 1u;
	layer2_cam_x = 0x600u;
	layer2_cam_y = 0x500u;
	layer3_cam_x = 0x620u;
	layer3_cam_y = 0x300u;
	game_timer_c = 0xF0u;
	const uint16_t sound = 0x21u;
	cycles(146);
	sound_req_id(sound, kept_word, fill_count, tile_columns, kept_pointer);
}

/* Counts the timer (0xFF8012) down, then steps 0xFF8010 with scene cue 2 and a 0x78 timer; announces the
   overlays either way. 'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word the overlay
   passes leave, low word a fill count (the original's D2). 'tile_columns' tile column count the overlay passes leave
   (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer'
   pointer the overlay passes leave (the original's A4). */
void ending::ken_steps_b2_c4(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_c += 2u;
		scene_cue = 2u;
		game_timer_c = 0x78u;
		cycles(48);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Counts the timer (0xFF8012) down, then steps 0xFF8010, clears worker_done and posts spawn request 0x36;
   announces the overlays either way. 'spawn_mode' the spawn request's mode (3), then the overlay passes' word (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'tile_columns' tile
   column count the overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave
   (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::ken_steps_b2_c6(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_c += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
}

/* Ken's ending, the scene at 0xFF8010 = 0xA: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::ken_steps_b2_ca(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_ken_steps_b2_ca_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_KEN, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_ken_steps_b2_ca_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dhalsim's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x17's tiles), then the
   others (dhalsim_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::dhalsim_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_dhalsim_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_dhalsim_steps_b0_table, ending_dhalsim_steps_b0_table_ADDRESS, 0x17u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::dhalsim_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dhalsim_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dhalsim's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_leftover'
   leftover word the sprite pass leaves (the original's D4). */
void ending::dhalsim_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &slept_entry, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_dhalsim_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::dhalsim_steps_b2_c0(dispatch_word, spawn_cursor, slept_entry, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::dhalsim_steps_b2_c2(dispatch_word, spawn_cursor, slept_entry, spawn_ring);
		return;
	case 4:
		ending::dhalsim_steps_b2_c4(dispatch_word, spawn_cursor, slept_entry, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::dhalsim_steps_b2_c6(dispatch_word, spawn_cursor, slept_entry, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dhalsim_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dhalsim's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::dhalsim_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_dhalsim_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_objects_bands(0x780u, 0x5460u, 2u, 0u, 0x700u, 0u, 0x710u, 0u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_wait_script_spawn(0xC1Cu, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::dhalsim_steps_b2_c0_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dhalsim_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Announces the overlays while the script task runs, then steps 0xFF8014, clears worker_done and posts
   spawn request `request` (0xC1C in Dhalsim's ending, 0x36 in Dee Jay's, a copy but for it). 'spawn_mode' the spawn
   request's mode (3), then the overlay passes' word (the original's D1). 'spawn_cursor' low word: the spawn ring's
   write cursor (the original's D2). 'tile_columns' tile column count the overlay passes leave (the original's D3).
   'tile_rows' tile row count the overlay passes leave (the original's D4). 'spawn_ring' the spawn request ring, then
   the overlay passes' pointer (the original's A4). */
void ending::step_wait_script_spawn(uint16_t request, uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
		return;
	}
	game_step_d += 2u;
	worker_done = 0u;
	const uint16_t task_entry = request;
	spawn_mode = 3u;
	cycles(54);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
}

/* Announces the overlays until the worker task is done, then steps 0xFF8010, clearing 0xFF8014 and
   ending_pending. 'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word the overlay
   passes leave, low word a fill count (the original's D2). 'tile_columns' tile column count the overlay passes leave
   (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer'
   pointer the overlay passes leave (the original's A4). */
void ending::dhalsim_steps_b2_c0_d4(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_c += 2u;
	game_step_d = 0u;
	ending_pending = 0u;
	cycles(58);
	reset_call_tick(kept_word, kept_pointer);
}

/* Dhalsim's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). */
void ending::dhalsim_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &slept_entry, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_dhalsim_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::dhalsim_steps_b2_c2_d0(dispatch_word, spawn_cursor, slept_entry);
		return;
	case 2:
		ending::dhalsim_steps_b2_c2_d2(dispatch_word, spawn_cursor, spawn_ring);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, spawn_ring);
		return;
	default:
		invalid_jump(ending_dhalsim_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8014, starts script 1 and spawns task 3. 'task_arg' the spawned task's argument (3) (the original's D1).
   'script_number' the script started (1), then the task's table offset (the original's D2). 'slept_entry' the task
   entry, if the task slept (the original's D3). */
void ending::dhalsim_steps_b2_c2_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &slept_entry)
{
	game_step_d += 2u;
	script_number = 1u;
	cycles(40);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, slept_entry);
}

/* Once the script task is done, steps 0xFF8014, marks the spawn busy and posts spawn request 0xC1C (mode
   1). 'spawn_mode' the spawn request's mode (the original's D1). 'spawn_cursor' low word: the spawn ring's write
   cursor (the original's D2). 'spawn_ring' the spawn request ring (the original's A4). */
void ending::dhalsim_steps_b2_c2_d2(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
		cycles(16);
	else
	{
		game_step_d += 2u;
		spawn_busy = 1u;
		const uint16_t task_entry = 0xC1Cu;
		spawn_mode = 1u;
		cycles(54);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
}

/* Dhalsim's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::dhalsim_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_dhalsim_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::dhalsim_steps_b2_c4_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_spawn_36_b(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dhalsim_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8014, sets the layers, spawns stage set 0x10's objects (stage_objects_spawn_b), starts script 2,
   spawns task 3 and announces the overlays. The original clears the stage set before writing it. 'task_arg' the
   spawned task's argument (the original's D1). 'script_number' the script started, then the task's table offset (the
   original's D2). 'kept_entry' the task entry the spawn leaves (the original's D3). 'tile_rows' tile row count the
   overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::dhalsim_steps_b2_c4_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	game_step_d += 2u;
	cps_layer_ctrl = 0x780u;
	obj_pri = 0x5460u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	stage_object_set = 0x10u;
	cycles(116);
	stage_objects_spawn_b(task_arg, kept_pointer);
	script_number = 2u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(30);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
	cycles(20);
	overlay_announce_obj8(task_arg, script_number, kept_entry, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(task_arg, script_number, kept_entry, tile_rows, kept_pointer);
}

/* Dhalsim's ending, the scene at 0xFF8010 = 6: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::dhalsim_steps_b2_c6(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_dhalsim_steps_b2_c6_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_DHALSIM, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dhalsim_steps_b2_c6_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x18's tiles), then the
   others (chun_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::chun_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_chun_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_chun_steps_b0_table, ending_chun_steps_b0_table_ADDRESS, 0x18u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::chun_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_chun_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's A4). */
void ending::chun_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_chun_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::chun_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::chun_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_chun_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::chun_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_chun_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::chun_steps_b2_c0_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::chun_steps_b2_c0_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::chun_steps_b2_c0_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::chun_steps_b2_c0_d6(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 8:
		ending::chun_steps_b2_c0_d8(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_chun_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's second scene: steps 0xFF8014, sets the layers, spawns stage set 0x28's objects, paints the test
   screen's bands, redraws both planes at (0, 0x700), starts script 0 and spawns task 3. 'task_arg' the spawned
   task's argument (the original's D1). 'script_number' the script started, then the task's table offset (the
   original's D2). 'kept_entry' the task entry the spawn leaves (the original's D3). 'plane_count' count the back
   plane redraw leaves (the original's D4). 'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::chun_steps_b2_c0_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0x28u;
	cycles(100);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(52);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0x700u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x700u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	script_number = 0u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Once the script task is done, steps 0xFF8014, clears the choice (0xFF8016), sets a 0x1E0 timer
   (0xFF801A), clears the scene cue and spawns stage set 0x23's objects; announces the overlays either way.
   'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word the overlay passes leave, low
   word a fill count (the original's D2). 'tile_columns' tile column count the overlay passes leave (the original's
   D3). 'tile_rows' tile row count the overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay
   passes leave (the original's A4). */
void ending::chun_steps_b2_c0_d2(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		game_timer_d = 0u;
		game_timer_e = 0x1E0u;
		scene_cue = 0u;
		stage_object_set = 0x23u;
		cycles(100);
		stage_objects_spawn(ignored, kept_word, kept_pointer);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Chun-Li's choice: the ending's player toggles 0xFF8016 between 0 and 2 with each newly pressed bit 3 or 2
   and confirms with a button (0x770); at the confirm or at the 0x1E0 timer's end (0xFF801A), steps
   0xFF8014 with scene cue 2 and a 0x30 timer (the two paths write the two in either order). Announces the
   overlays either way. chun_steps_b2_c0_d8 takes the choice as the next scene's part. 'kept_word' word the overlay
   passes leave (the original's D1). 'fill_count' word the overlay passes leave, low word a fill count (the
   original's D2). 'tile_columns' tile column count the overlay passes leave (the original's D3). 'tile_rows' tile
   row count the overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes leave (the
   original's A4). */
void ending::chun_steps_b2_c0_d4(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_e;
	game_timer_e = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_d += 2u;
		game_timer_e = 0x30u;
		scene_cue = 2u;
		cycles(58);
		cycles(20);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	const ram_ptr<struct player> player = pointer_to((int16_t)ending_player);
	const uint16_t pressed = ~player->prev_input & player->curr_input;
	cycles((pressed & 8u) == 0u ? 60 : 58);
	if ((pressed & 8u) != 0u)
	{
		game_timer_d ^= 2u;
		cycles(20);
	}
	cycles((pressed & 4u) == 0u ? 20 : 18);
	if ((pressed & 4u) != 0u)
	{
		game_timer_d ^= 2u;
		cycles(20);
	}
	const uint32_t confirm = pressed & 0x770u;
	cycles((confirm == 0u) ? 26 : 24);
	if (confirm == 0u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_d += 2u;
	scene_cue = 2u;
	game_timer_e = 0x30u;
	cycles(48);
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Counts the timer (0xFF801A) down, then steps 0xFF8014, marks the spawn busy and posts spawn request
   0xC1C; announces the overlays either way. 'spawn_mode' the spawn request's mode (3), then the overlay passes' word
   (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'tile_columns'
   tile column count the overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes
   leave (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the original's
   A4). */
void ending::chun_steps_b2_c0_d6(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_e;
	game_timer_e = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_d += 2u;
		spawn_busy = 1u;
		const uint16_t task_entry = 0xC1Cu;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
}

/* Announces the overlays while a spawn is busy; then steps 0xFF8010, takes the choice (0xFF8016) as the
   next scene's part (0xFF8014), clears ending_pending and resets the call tick. 'kept_word' word the overlay passes
   leave (the original's D1). 'fill_count' word the overlay passes leave, low word a fill count (the original's D2).
   'tile_columns' tile column count the overlay passes leave (the original's D3). 'tile_rows' tile row count the
   overlay passes leave (the original's D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::chun_steps_b2_c0_d8(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_c += 2u;
	game_step_d = game_timer_d;
	ending_pending = 0u;
	cycles(62);
	reset_call_tick(kept_word, kept_pointer);
}

/* Chun-Li's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::chun_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_chun_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::chun_steps_b2_c2_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::chun_steps_b2_c2_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::chun_steps_b2_c2_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_chun_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's ending, the scene at 0xFF8010 = 2, its part at 0xFF8014 = 0: its steps by 0xFF8018. 'dispatch_word' low
   word: the step's jump offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes'
   pointer (the original's A4). */
void ending::chun_steps_b2_c2_d0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_e;
	set_low_word(dispatch_word, ending_chun_steps_b2_c2_d0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::chun_scene_start(0x200u, 0x24u, 1u, 0x26u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::chun_steps_b2_c2_d0_e2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::chun_scene_worker_next(4u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_chun_steps_b2_c2_d0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's ending, the first step of a scene by 0xFF8018: steps it, sets the layers, paints the test
   screen's bands, redraws the main plane at (view_x, 0x700) and the back plane at (0x200, 0x700), spawns
   stage set `object_set`'s objects, starts script `script`, spawns task 3 and requests sound `sound`. The
   original has a copy for each of the two scenes but for these numbers. 'task_arg' the spawned task's argument (the
   original's D1). 'script_number' the script started, then the task's table offset (the original's D2). 'kept_entry'
   the task entry the spawn leaves (the original's D3). 'plane_count' count the back plane redraw leaves (the
   original's D4). 'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::chun_scene_start(uint16_t view_x, uint8_t object_set, uint16_t script, uint16_t sound, uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_e += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = view_x;
	screen_y = 0x700u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, kept_entry, ignored_2);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x200u;
	stage_cam_y1 = 0x700u;
	cycles(60);
	ignored_3 = plane_b_redraw(pointer_to(camera), ignored, kept_entry, plane_count);
	stage_object_set = object_set;
	cycles(36);
	stage_objects_spawn(ignored_3, ignored, object_slot);
	script_number = script;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(30);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
	cycles(18);
	sound_req_id(sound, task_arg, script_number, kept_entry, object_slot);
}

/* Once the script task is done, steps 0xFF8018, clears worker_done and posts spawn request 0x36; announces
   the overlays either way (step_spawn_36_b on 0xFF8018). 'spawn_mode' the spawn request's mode (3), then the overlay
   passes' word (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'tile_columns' tile column count the overlay passes leave (the original's D3). 'tile_rows' tile row count the
   overlay passes leave (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer
   (the original's A4). */
void ending::chun_steps_b2_c2_d0_e2(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_e += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
}

/* Chun-Li's ending, the third step of a part by 0xFF8018: announces the overlays until the worker task is
   done, then moves 0xFF8014 on by `advance` (4 from part 0, 2 from part 2: either way on to part 4; a copy
   but for it) and clears 0xFF8018. 'kept_word' word the overlay passes leave (the original's D1). 'fill_count' word
   the overlay passes leave, low word a fill count (the original's D2). 'tile_columns' tile column count the overlay
   passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's D4).
   'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::chun_scene_worker_next(uint16_t advance, uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
		return;
	}
	game_step_d += advance;
	game_step_e = 0u;
	cycles(42);
	reset_call_tick(kept_word, kept_pointer);
}

/* Chun-Li's ending, the scene at 0xFF8010 = 2, its part at 0xFF8014 = 2: its steps by 0xFF8018. 'dispatch_word' low
   word: the step's jump offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes'
   pointer (the original's A4). */
void ending::chun_steps_b2_c2_d2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_e;
	set_low_word(dispatch_word, ending_chun_steps_b2_c2_d2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::chun_scene_start(0x400u, 0x25u, 2u, 0x3Eu, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::chun_steps_b2_c2_d0_e2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::chun_scene_worker_next(2u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_chun_steps_b2_c2_d2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's ending, the scene at 0xFF8010 = 2, its part at 0xFF8014 = 4: its steps by 0xFF8018. 'dispatch_word' low
   word: the step's jump offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes'
   pointer (the original's A4). */
void ending::chun_steps_b2_c2_d4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_e;
	set_low_word(dispatch_word, ending_chun_steps_b2_c2_d4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::chun_steps_b2_c2_d4_e0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::chun_steps_b2_c2_d4_e2(spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::chun_steps_b2_c2_d4_e4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_chun_steps_b2_c2_d4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Chun-Li's last part: steps 0xFF8018, sets the layers and a 0xB4 timer, spawns stage set 5's objects
   (stage_objects_spawn_b) and announces the overlays. 'kept_word' word the overlay passes leave (the original's D1).
   'fill_count' word the overlay passes leave, low word a fill count (the original's D2). 'tile_columns' tile column
   count the overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the
   original's D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::chun_steps_b2_c2_d4_e0(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	game_step_e += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	game_timer_e = 0xB4u;
	stage_object_set = 5u;
	cycles(116);
	stage_objects_spawn_b(kept_word, kept_pointer);
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Steps 0xFF8018 and spawns task 3, then announces the overlays. 'task_arg' the spawned task's argument (the
   original's D1). 'entry_offset' the task table offset the spawn leaves (the original's D2). 'kept_entry' the task
   entry the spawn leaves (the original's D3). 'tile_rows' tile row count the overlay passes leave (the original's
   D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
uint32_t ending::chun_steps_b2_c2_d4_e2(uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	game_step_e += 2u;
	const uint16_t task_entry = 2u;
	uint32_t task_arg = 3u;
	cycles(48);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, kept_entry);
	cycles(20);
	overlay_announce_obj8(task_arg, entry_offset, kept_entry, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(task_arg, entry_offset, kept_entry, tile_rows, kept_pointer);
	return task_arg;
}

/* Counts the timer (0xFF801A) down below 1, then goes on to the next game state with the four step words
   cleared; announces the overlays either way. 'kept_word' word the overlay passes leave (the original's D1).
   'fill_count' word the overlay passes leave, low word a fill count (the original's D2). 'tile_columns' tile column
   count the overlay passes leave (the original's D3). 'tile_rows' tile row count the overlay passes leave (the
   original's D4). 'kept_pointer' pointer the overlay passes leave (the original's A4). */
void ending::chun_steps_b2_c2_d4_e4(uint32_t &kept_word, uint32_t &fill_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &kept_pointer)
{
	const uint16_t timer = game_timer_e;
	game_timer_e = timer - 1u;
	cycles((int16_t)timer >= 1 ? 26 : 28);
	if ((int16_t)timer < 1)
	{
		curr_gamestate += 2u;
		game_step_b = 0u;
		game_step_c = 0u;
		game_step_d = 0u;
		game_step_e = 0u;
		cycles(80);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, fill_count, tile_columns, tile_rows, kept_pointer);
}

/* Blanka's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x16's tiles), then the
   others (blanka_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::blanka_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_blanka_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_blanka_steps_b0_table, ending_blanka_steps_b0_table_ADDRESS, 0x16u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::blanka_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_blanka_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Blanka's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). */
void ending::blanka_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_blanka_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::blanka_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::blanka_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::blanka_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_blanka_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Blanka's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). */
void ending::blanka_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_blanka_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_objects_bands(0x780u, 0x5460u, 7u, 0u, 0x300u, 0xFFE0u, 0x300u, 1u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::step_spawn_c1c(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_blanka_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Blanka's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::blanka_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_blanka_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_objects_bands(0x780u, 0x5460u, 8u, 0x200u, 0x300u, 0x200u, 0x300u, 2u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::blanka_steps_b2_c2_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_blanka_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Once the script task is done, steps 0xFF8014, clears worker_done, posts spawn request 0x36 and kills
   task 0xA0; announces the overlays either way. 'spawn_mode' the spawn request's mode (3), then the overlay passes'
   word (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'tile_columns' tile column count the overlay passes leave (the original's D3). 'tile_rows' tile row count the
   overlay passes leave (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer
   (the original's A4). */
void ending::blanka_steps_b2_c2_d2(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
		cycles(26);
		spawn_ring = task_kill(0xA0u, spawn_mode);
	}
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, tile_columns, tile_rows, spawn_ring);
}

/* Blanka's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::blanka_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_blanka_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_BLANKA, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_blanka_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Zangief's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x17's tiles), then the
   others (zangief_steps_b2). 'char_offset' high word kept; the character * 4 goes on in the low word (the original's
   D0). 'dispatch_word' low word: the step's jump offset (the original's D1). */
void ending::zangief_steps(uint32_t char_offset, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = char_offset;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_zangief_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_zangief_steps_b0_table, ending_zangief_steps_b0_table_ADDRESS, 0x17u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::zangief_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_zangief_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Zangief's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). */
void ending::zangief_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_zangief_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::zangief_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, kept_pointer);
		return;
	case 2:
		ending::zangief_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, kept_pointer);
		return;
	case 4:
		ending::zangief_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, kept_pointer);
		return;
	default:
		invalid_jump(ending_zangief_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Zangief's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). */
void ending::zangief_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_zangief_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::zangief_steps_b2_c0_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover);
		return;
	case 2:
		ending::zangief_steps_b2_c0_d2(dispatch_word, spawn_cursor, sprite_scratch, kept_pointer);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, kept_pointer);
		return;
	default:
		invalid_jump(ending_zangief_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Zangief's second scene: steps 0xFF8014, sets the layers and a 0x12C timer, paints the test screen's
   bands, redraws the main plane at (0, 0x300) and the back plane at (0x20, 0x300), starts script 1 and
   spawns task 3. 'task_arg' the spawned task's argument (the original's D1). 'script_number' the script started,
   then the task's table offset (the original's D2). 'kept_entry' the task entry the spawn leaves (the original's
   D3). 'plane_count' count the back plane redraw leaves (the original's D4). */
void ending::zangief_steps_b2_c0_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	game_timer_d = 0x12Cu;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(148);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0x300u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_2, ignored_3);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x20u;
	stage_cam_y1 = 0x300u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored, kept_entry, plane_count);
	script_number = 1u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Once the script task is done, steps 0xFF8014, marks the spawn busy, spawns task 0xC1C (argument 6) and
   requests sound 0x28. 'task_arg' the spawned task's argument (the original's D1). 'entry_offset' the task table
   offset the spawn leaves (the original's D2). 'kept_entry' the task entry the spawn leaves (the original's D3). */
void ending::zangief_steps_b2_c0_d2(uint32_t &task_arg, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &kept_pointer)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(16);
		return;
	}
	game_step_d += 2u;
	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	task_arg = 6u;
	cycles(62);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, kept_entry);
	const uint16_t sound = 0x28u;
	cycles(18);
	sound_req_id(sound, task_arg, entry_offset, kept_entry, kept_pointer);
}

/* Zangief's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the overlay passes' pointer (the
   original's A4). */
void ending::zangief_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_zangief_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::zangief_steps_b2_c2_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::zangief_steps_b2_c2_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_zangief_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Zangief's third scene: steps 0xFF8014, sets the layers, spawns stage set 0xB's objects, paints the test
   screen's bands, redraws the main plane at (0x200, 0x300), starts script 2 and spawns task 3. 'task_arg' the
   spawned task's argument (the original's D1). 'script_number' the script started, then the task's table offset (the
   original's D2). 'kept_entry' the task entry the spawn leaves (the original's D3). 'plane_count' count the back
   plane redraw leaves (the original's D4). 'object_slot' the stage object slot the spawn leaves (the original's A4). */
void ending::zangief_steps_b2_c2_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &kept_entry, uint32_t &plane_count, uint32_t &object_slot)
{
	kept_entry = 0; plane_count = 0; uint32_t ignored = 0, ignored_2 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0xBu;
	cycles(100);
	stage_objects_spawn(ignored, ignored_2, object_slot);
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(68);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0x200u;
	screen_y = 0x300u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, kept_entry, plane_count);
	script_number = 2u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
}

/* Once the script task is done, steps 0xFF8014, clears worker_done and spawns task 0x36 (argument 3); announces the
   overlays either way. 'task_arg' the spawned task's argument (the original's D1). 'entry_offset' the task table
   offset the spawn leaves (the original's D2). 'kept_entry' the task entry the spawn leaves (the original's D3).
   'tile_rows' tile row count the overlay passes leave (the original's D4). 'spawn_ring' the spawn request ring, then
   the sprite pass's cursor (the original's A4). */
void ending::zangief_steps_b2_c2_d2(uint32_t &task_arg, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &tile_rows, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		task_arg = 3u;
		cycles(64);
		task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, kept_entry);
	}
	cycles(20);
	overlay_announce_obj8(task_arg, entry_offset, kept_entry, tile_rows, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(task_arg, entry_offset, kept_entry, tile_rows, spawn_ring);
}

/* Zangief's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::zangief_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_zangief_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_ZANGIEF, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_zangief_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The scene after the last fight, its start: requests the sound command; for a character whose bit is clear in
   0x705C (all but Blanka, Guile, Ken, Zangief, Cammy, T. Hawk and Fei Long, who have a scene of their own) goes
   straight to step 6; for Zangief to step 4 with scene cue 2; for the others steps on, clears the scene cue, sets
   the palette words at 0x9002C0 to 0xF000 and allocates the ending object 0x2A (variant 0 for Ken, 1 for the
   others). Then requests the character's voice (scene_char_sound). 'mask_word' sound id the command request keeps,
   then the scene mask 0x705C (the original's D1). 'sound_pan' the sound request's pan (the original's D2). 'third'
   third word of the sound request (the original's D3). 'p_object' pointer the sound requests keep, handed back on
   the way to step 6 (the original's A4). */
void ending::scene_char_start(uint32_t mask_word, uint32_t &sound_pan, uint32_t &third, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	const uint8_t character = ending_character;
	cycles(30);
	sound_req_command(mask_word, sound_pan, third, object.address);
	set_low_word(mask_word, 0x705Cu);
	const uint32_t bit = shl32(1u, (int)(character & 0x1Fu));
	cycles((mask_word & bit) == 0u ? 24 : 22);
	if ((mask_word & bit) == 0u)
	{
		cycles(18);
		ending::scene_char_sound(mask_word, sound_pan, third, object.address);
		game_step_b = 6u;
		cycles(32);
		p_object = object;
		return;
	}
	const uint8_t character_2 = ending_character;
	cycles((character_2 != CHAR_ZANGIEF) ? 26 : 24);
	if (character_2 != CHAR_ZANGIEF)
	{
		game_step_b += 2u;
		scene_cue = 0u;
		cycles(50);
		gfxram_9002c0_words_set_f000();
		cycles(18);
		uint32_t ignored = 0;
		bool none_free = false;
		obj8_alloc(ignored, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_ENDING_OBJ_2A;
			object->step_index = 0u;
			object->variant = 0u;
			const uint8_t character_3 = ending_character;
			cycles((character_3 == CHAR_KEN) ? 90 : 88);
			if (character_3 != CHAR_KEN)
			{
				object->variant = 1u;
				cycles(16);
			}
		}
	}
	else
	{
		game_step_b = 4u;
		scene_cue = 2u;
		cycles(42);
	}
	cycles(10);
	p_object = object;
	ending::scene_char_sound(mask_word, sound_pan, third, p_object.address);
}

/* Waits for the announcement (0xFF8C65), then steps on. */
void ending::scene_char_wait_announce(void)
{
	const uint8_t cue = scene_cue;
	cycles((cue == 0u) ? 22 : 20);
	if (cue != 0u)
	{
		game_step_b += 2u;
		scene_cue = 2u;
		cycles(32);
	}
	cycles(16);
}

/* Runs the ending scene's step for the character (ending_character): Blanka, Guile, Ken, Zangief, Cammy, T. Hawk and
   Fei Long have their own, the others' does nothing. The original indexes its table by ((step word & 0xFF00) |
   character) * 2, its step word the 4 that leads here, so by the character alone. 'script_number' the script number
   handed back when no script starts (the original's D2). */
uint32_t ending::scene_char_steps(uint32_t script_number)
{
	const uint8_t character = ending_character;
	const uint16_t offset = ending_scene_char_steps_table[character];
	cycles(44);
	switch (character)
	{
	case CHAR_RYU:
	case CHAR_HONDA:
	case CHAR_CHUN:
	case CHAR_DHALSIM:
	case CHAR_DICTATOR:
	case CHAR_SAGAT:
	case CHAR_BOXER:
	case CHAR_CLAW:
	case CHAR_DEEJAY:
		ending::scene_char_steps_none();
		return script_number;
	case CHAR_BLANKA:
		return ending::scene_char_steps_blanka(script_number);
	case CHAR_GUILE:
		return ending::scene_char_steps_guile(script_number);
	case CHAR_KEN:
		return ending::scene_char_steps_ken(script_number);
	case CHAR_ZANGIEF:
		ending::scene_char_steps_zangief();
		return script_number;
	case CHAR_CAMMY:
		return ending::scene_char_steps_cammy(script_number);
	case CHAR_HAWK:
		return ending::scene_char_steps_hawk(script_number);
	case CHAR_FEI:
		return ending::scene_char_steps_fei(script_number);
	default:
		invalid_jump(ending_scene_char_steps_table_ADDRESS + (int16_t)offset);
	}
}

/* The scene step of the characters without a scene of their own after the last fight: nothing. */
void ending::scene_char_steps_none(void)
{
	cycles(16);
}

/* Blanka's scene after the last fight, by 0xFF8010: starts script 0, then waits for it. 'script_number' the script
   number (D2) handed back when no script starts (the original's D2). */
uint32_t ending::scene_char_steps_blanka(uint32_t script_number)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_char_steps_blanka_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		return ending::scene_char_script_0();
	case 2:
		ending::scene_char_wait_script();
		return script_number;
	default:
		invalid_jump(ending_scene_char_steps_blanka_table_ADDRESS + (int16_t)offset);
	}
}

/* Steps 0xFF8010 and starts script 0 (Blanka's, Ken's and Fei Long's scene); returns its number. */
uint32_t ending::scene_char_script_0(void)
{
	game_step_c += 2u;
	const uint32_t script = 0u;
	cycles(32);
	ending::script_start((uint16_t)script);
	return script;
}

/* Once the script task is done, steps 0xFF800C and clears 0xFF8010. */
void ending::scene_char_wait_script(void)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_b += 2u;
		game_step_c = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Guile's scene after the last fight, by 0xFF8010: starts script 0 (3 in region 0 with stage_aux set), then
   waits for it. 'script_number' the script number (D2) handed back when no script starts (the original's D2). */
uint32_t ending::scene_char_steps_guile(uint32_t script_number)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_char_steps_guile_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		return ending::scene_char_script_start(3u);
	case 2:
		ending::scene_char_wait_script();
		return script_number;
	default:
		invalid_jump(ending_scene_char_steps_guile_table_ADDRESS + (int16_t)offset);
	}
}

/* Steps 0xFF8010 and starts the scene's script: 0, or `alt_script` (3 for Guile, 4 for Cammy and T. Hawk, the
   original's copies but for it) in region 0 with 0xFF8CCD set. Returns the script number. */
uint32_t ending::scene_char_script_start(uint16_t alt_script)
{
	game_step_c += 2u;
	uint32_t script = 0u;
	const uint16_t region_now = region;
	cycles((region_now != 0u) ? 42 : 40);
	if (region_now == 0u)
	{
		const uint8_t aux = stage_aux;
		cycles((aux == 0u) ? 22 : 20);
		if (aux != 0u)
		{
			script = alt_script;
			cycles(4);
		}
	}
	cycles(12);
	ending::script_start((uint16_t)script);
	return script;
}

/* Ken's scene after the last fight, by 0xFF8010: starts script 0, then waits for it. 'script_number' the script
   number (D2) handed back when no script starts (the original's D2). */
uint32_t ending::scene_char_steps_ken(uint32_t script_number)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_char_steps_ken_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		return ending::scene_char_script_0();
	case 2:
		ending::scene_char_steps_ken_c2();
		return script_number;
	default:
		invalid_jump(ending_scene_char_steps_ken_table_ADDRESS + (int16_t)offset);
	}
}

/* Once the script task is done, steps 0xFF800C and clears 0xFF8010 (scene_char_wait_script with the end's
   charges in another order). */
void ending::scene_char_steps_ken_c2(void)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	game_step_c = 0u;
	cycles(48);
}

/* Zangief's scene after the last fight, by 0xFF8010: a 0x12C timer, then its end (short_steps_a_c4). */
void ending::scene_char_steps_zangief(void)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_char_steps_zangief_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_char_steps_zangief_c0();
		return;
	case 2:
		ending::short_steps_a_c4();
		return;
	default:
		invalid_jump(ending_scene_char_steps_zangief_table_ADDRESS + (int16_t)offset);
	}
}

/* Steps 0xFF8010 with a 0x12C timer (0xFF8012). */
void ending::scene_char_steps_zangief_c0(void)
{
	game_step_c += 2u;
	game_timer_c = 0x12Cu;
	cycles(48);
}

/* Cammy's scene after the last fight, by 0xFF8010: starts script 0 (4 in region 0 with stage_aux set), then
   waits for it. 'script_number' the script number (D2) handed back when no script starts (the original's D2). */
uint32_t ending::scene_char_steps_cammy(uint32_t script_number)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_char_steps_cammy_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		return ending::scene_char_script_start(4u);
	case 2:
		ending::scene_char_wait_script();
		return script_number;
	default:
		invalid_jump(ending_scene_char_steps_cammy_table_ADDRESS + (int16_t)offset);
	}
}

/* T. Hawk's scene after the last fight, by 0xFF8010: starts script 0 (4 in region 0 with stage_aux set),
   then waits for it. 'script_number' the script number (D2) handed back when no script starts (the original's D2). */
uint32_t ending::scene_char_steps_hawk(uint32_t script_number)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_char_steps_hawk_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		return ending::scene_char_script_start(4u);
	case 2:
		ending::scene_char_wait_script();
		return script_number;
	default:
		invalid_jump(ending_scene_char_steps_hawk_table_ADDRESS + (int16_t)offset);
	}
}

/* Fei Long's scene after the last fight, by 0xFF8010: starts script 0, waits for it, then starts script 1 (region 0)
   or a 0x78 timer, and waits for that. 'script_number' the script number handed back when no script starts (the
   original's D2). */
uint32_t ending::scene_char_steps_fei(uint32_t script_number)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_char_steps_fei_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		return ending::scene_char_script_0();
	case 2:
		return ending::scene_char_steps_fei_c2(script_number);
	case 4:
		ending::scene_char_steps_fei_c4();
		return script_number;
	default:
		invalid_jump(ending_scene_char_steps_fei_table_ADDRESS + (int16_t)offset);
	}
}

/* Once the script task is done, steps 0xFF8010 with scene cue 1, then starts script 1 in region 0 (returning its
   number) or sets a 0x78 timer (0xFF8012) elsewhere. 'script_number' the script number handed back when no script
   starts (the original's D2). */
uint32_t ending::scene_char_steps_fei_c2(uint32_t script_number)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(16);
		return script_number;
	}
	game_step_c += 2u;
	scene_cue = 1u;
	const uint16_t region_now = region;
	cycles((region_now != 0u) ? 54 : 52);
	if (region_now == 0u)
	{
		const uint32_t script = 1u;
		cycles(16);
		ending::script_start((uint16_t)script);
		return script;
	}
	game_timer_c = 0x78u;
	cycles(16);
	cycles(16);
	return script_number;
}

/* In region 0, once the script task is done, steps 0xFF800C and clears 0xFF8010; elsewhere the same at the
   timer's end. */
void ending::scene_char_steps_fei_c4(void)
{
	const uint16_t region_now = region;
	cycles((region_now == 0u) ? 22 : 20);
	if (region_now == 0u)
	{
		const uint8_t running = script_task_running;
		cycles((running != 0u) ? 22 : 20);
		if (running == 0u)
		{
			game_step_b += 2u;
			game_step_c = 0u;
			cycles(32);
		}
		cycles(16);
		return;
	}
	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer == 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	game_step_c = 0u;
	cycles(32);
	cycles(16);
}

/* The end of the scene after the last fight: on to the next game state with the step words cleared. */
void ending::scene_finish(void)
{
	curr_gamestate += 2u;
	game_step_b = 0u;
	game_step_c = 0u;
	game_step_d = 0u;
	cycles(80);
}

/* Requests the voice of the character ending_character (table 0x017528). 'sound_pan' the sound request's pan (the
   original's D2). 'third' third word of the sound request (the original's D3). 'kept_pointer' pointer the sound request
   keeps (the original's A4). */
void ending::scene_char_sound(uint32_t kept_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	const uint16_t voice = ending_scene_char_sound_data[ending_character];
	cycles(44);
	sound_req_id(voice, kept_id, sound_pan, third, kept_pointer);
}

/* The credits' fights' start: steps 0xFF800C, clears 0xFF8010, the scene number and ending_state, requests the sound
   command, loads the graphics block at 0x0400, marks ending_fight, adjusts the difficulty and requests sound 0x3C.
   'load_word' word handed to the graphics block load (the original's D0). 'sound_id' the sound request's id, then
   the difficulty adjust's result (the original's D1). */
void ending::c_step_start(uint32_t load_word, uint32_t &sound_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	game_step_b += 2u;
	game_step_c = 0u;
	ending_c_scene = 0u;
	AT32(ending_state, -2) = 0u;
	cycles(98);
	sound_req_command(sound_id, kept_pan, kept_third, kept_pointer);
	cycles(18);
	gfxram::block_load_at_0400_b(load_word);
	ending_fight = 1u;
	cycles(34);
	sound_id = difficulty_auto_adjust(sound_id);
	const uint16_t sound = 0x3Cu;
	cycles(18);
	sound_req_id(sound, sound_id, kept_pan, kept_third, kept_pointer);
}

/* The credits' fights, by 0xFF8010: a scene's setup (c_setup), then its run (c_run); then the credits' text by
   ending_state's high byte (credits_text_start and _run). 'index_word' high word of the step index (the original's
   D0). 'jump_offset' low word: the text state's jump table entry (the original's D1). 'spawn_ring' the spawn request
   ring, then the sprite pass's cursor (the original's A4). */
void ending::c_step_dispatch(uint32_t index_word, uint32_t &jump_offset, uint32_t &text_result, uint32_t &rows_put, uint32_t &count, uint32_t &spawn_ring)
{
	uint32_t dispatch_word = jump_offset;
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_c);
	set_low_word(dispatch_word, ending_c_step_dispatch_table[(int16_t)step_word / 2]);
	cycles(48);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::c_setup(step_word, dispatch_word, text_result, rows_put, count, spawn_ring);
		break;
	case 2:
		ending::c_run(dispatch_word, text_result, rows_put, count, spawn_ring);
		break;
	default:
		invalid_jump(ending_c_step_dispatch_table_ADDRESS + (int16_t)dispatch_word);
	}
	credits_text_step(dispatch_word, text_result);
	jump_offset = dispatch_word;
}

/* Once no spawn is busy: requests sound 0xFF01, steps 0xFF8010, resets part of the world, loads the tiles and
   palette of scene ending_c_scene, redraws both planes at the scene's positions (8 bytes a scene from 0x0176EA),
   sets the two players up with the scene's pair of characters (c_players_setup), sets the layers and a 0x23A timer,
   and posts spawn requests 0x14 (only with the scene word's high byte clear), 0x24, 0x26 and 0x28. 'index_word' high
   word of the scene index (the original's D0). 'spawn_mode' the spawn request's mode (the original's D1).
   'spawn_cursor' the scene index, then the spawn ring's write cursor (the original's D2). 'spawn_ring' the spawn
   request ring (the original's A4). */
void ending::c_setup(uint32_t index_word, uint32_t spawn_mode, uint32_t &spawn_cursor, uint32_t &rows_put, uint32_t &count, uint32_t &spawn_ring)
{
	uint32_t character_p2 = 0, ignored = 0, ignored_2 = 0, ignored_3 = 0;

	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 24);
	if (busy != 0u)
		cycles(16);
	else
	{
		cycles(18);
		sound_req_ff01(spawn_mode, spawn_cursor, rows_put, spawn_ring);
		game_step_c += 2u;
		cycles(34);
		world_reset_partial(ignored, ignored_2);
		uint32_t scene_offset = index_word;
		set_low_word(scene_offset, ending_c_scene);
		set_low_word(scene_offset, scene_offset * 2u);
		scroll_tiles_scene = TABLE16(ending_c_step_c0_data, (uint32_t)(int16_t)scene_offset);
		cycles(64);
		stage_tiles_palette_load(scene_offset);
		cycles(20);
		scroll_tiles_scene_main(ignored);
		uint32_t scene_cursor = 0x176EAu + (int16_t)((uint32_t)ending_c_scene << 3);
		uint32_t camera = 0xFFFF8ECEu;
		screen_x = DATA16(scene_cursor);
		scene_cursor += 2u;
		screen_y = DATA16(scene_cursor);
		scene_cursor += 2u;
		cycles(104);
		plane_main_redraw(pointer_to(camera), ignored, rows_put, ignored_3);
		camera = 0xFFFF8F4Eu;
		stage_cam_x1 = DATA16(scene_cursor);
		scene_cursor += 2u;
		stage_cam_y1 = DATA16(scene_cursor);
		cycles(64);
		plane_b_redraw(pointer_to(camera), character_p2, rows_put, count);
		uint32_t scene_index = spawn_cursor;
		set_low_word(scene_index, ending_c_scene);
		set_low_word(scene_index, scene_index * 2u);
		const uint8_t character_1 = ending_c_setup_data[(int16_t)scene_index];
		character_p2 |= ending_c_setup_data_2[(int16_t)scene_index];
		cycles(62);
		ending::c_players_setup(character_1, (uint8_t)character_p2, pointer_to(scene_cursor));
		spawn_cursor = scene_index;
		set_low_word(spawn_cursor, ending_c_scene);
		set_low_word(spawn_cursor, spawn_cursor << 3);
		cps_layer_ctrl = ending_c_setup_cps_layer_ctrl[(int16_t)spawn_cursor / 2] | 0xEu;
		obj_pri = ending_c_setup_obj_pri[(int16_t)spawn_cursor / 2];
		put_bank = ending_c_setup_put_bank[(int16_t)spawn_cursor / 2];
		unread_8315 = 0u;
		const uint8_t scene_high = (uint8_t)(ending_c_scene >> 8u);
		cycles((scene_high != 0u) ? 140 : 138);
		if (scene_high == 0u)
		{
			cycles(34);
			spawn_request_post(0x14u, 4u, spawn_cursor, ignored_2);
		}
		game_timer_b = 0x23Au;
		cycles(50);
		spawn_request_post(0x24u, 0xC04u, spawn_cursor, ignored_2);
		cycles(34);
		spawn_request_post(0x26u, 0xC04u, spawn_cursor, ignored_2);
		const uint16_t task_entry = 0x28u;
		spawn_mode = 0xC04u;
		cycles(26);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
}

/* Runs the scene's fight for its timer (the players' steps, the shadows and the overlays); at its end, the next
   scene (after the eighth, steps 0xFF800C with sound 0xDA and a 0x78 timer): clears 0xFF8010, marks the spawn busy,
   posts spawn request 0xC20 and arms the latchable sprite pass. 'spawn_mode' the spawn request's mode, then what the
   overlays leave (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the
   original's A4). */
void ending::c_run(uint32_t spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		ending_c_scene++;
		const uint16_t scene = ending_c_scene;
		cycles((scene != 8u) ? 42 : 40);
		if (scene == 8u)
		{
			game_step_b += 2u;
			const uint16_t sound = 0xDAu;
			cycles(42);
			sound_req_id_and_ff07(sound, spawn_mode, spawn_cursor, sprite_scratch, spawn_ring);
			game_timer_b = 0x78u;
			cycles(16);
		}
		game_step_c = 0u;
		spawn_busy = 1u;
		const uint16_t task_entry = 0xC20u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
		cycles(12);
		sprite::pass_arm_latchable(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	cycles(20);
	spawn_mode = player_step_driver(spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(20);
	spawn_ring = shadows_first();
	cycles(20);
	overlay_announce_obj4(spawn_mode, spawn_cursor, sprite_scratch, spawn_ring);
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(20);
	strike_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Counts 0xFF800E down, then steps 0xFF800C, marks the spawn busy and posts spawn request 0xC14 (mode 4).
   'spawn_mode' the spawn request's mode (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor
   (the original's D2). 'spawn_ring' the spawn request ring (the original's A4). */
void ending::c_step_timer(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 30 : 28);
	if (timer == 1u)
	{
		game_step_b += 2u;
		spawn_busy = 1u;
		const uint16_t task_entry = 0xC14u;
		spawn_mode = 4u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
	cycles(16);
}

/* Once no spawn is busy, on to the next game state with 0xFF800C cleared. */
void ending::c_step_wait_spawn(void)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		curr_gamestate += 2u;
		game_step_b = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Sets the two players up for a credits fight between characters 'character_p1' and 'character_p2': marks ending_fight, clears their
   old, Akuma and win streak flags, sets their characters and opponents; with Dee Jay as player 1, allocates
   his two helper objects (0x69) for each Dee Jay; picks each player's colour at random (0 to 6), loads the
   colours and places the players, computer controlled. The original checks player 2 for Dee Jay only when
   player 1 is Dee Jay, and ends with a test of the players for M. Bison that only charges cycles. 'character_p1'
   player 1's character (the original's D0). 'character_p2' player 2's character (the original's D1). */
void ending::c_players_setup(uint8_t character_p1, uint8_t character_p2, ram_ptr<struct object> object)
{
	uint32_t ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	ending_fight = 1u;
	players[0]->char_old = 0u;
	players[1]->char_old = 0u;
	players[0]->char_akuma = 0u;
	players[1]->char_akuma = 0u;
	players[0]->versus_win_streak = 0u;
	players[0]->akuma_eligible = 0u;
	players[1]->versus_win_streak = 0u;
	players[1]->akuma_eligible = 0u;
	players[0]->character = character_p1;
	players[1]->character = character_p2;
	players[0]->opponent_character = character_p2;
	players[1]->opponent_character = character_p1;
	throw_hold_mask = 0u;

	/* Allocates a Dee Jay helper (object 0x69) of variant `variant` for the player at `owner_low`. */
	bool none_free = false;
	const auto helper = [&](uint8_t variant, uint16_t owner_low) {
		cycles(none_free ? 10 : 12);
		if (none_free)
			return false;
		object->active = 1u;
		object->obj_type = OBJ_HELPER_OBJ_69;
		object->variant = variant;
		object->owner = 0xFFu;
		object->owner_low = owner_low;
		return true;
	};
	const uint8_t character = players[0]->character;
	cycles((character != CHAR_DEEJAY) ? 250 : 252);
	if (character == CHAR_DEEJAY)
	{
		cycles(18);
		obj8_alloc(ignored_2, object.address, none_free);
		if (helper(0u, 0x844Eu))
		{
			cycles(90);
			obj8_alloc(ignored_2, object.address, none_free);
			if (helper(1u, 0x844Eu))
			{
				const uint8_t character_2 = players[1]->character;
				cycles((character_2 != CHAR_DEEJAY) ? 98 : 100);
				if (character_2 == CHAR_DEEJAY)
				{
					cycles(18);
					obj8_alloc(ignored_2, object.address, none_free);
					if (helper(0u, 0x884Eu))
					{
						cycles(90);
						obj8_alloc(ignored_2, object.address, none_free);
						if (helper(1u, 0x884Eu))
							cycles(72);
					}
				}
			}
		}
	}

	bool zero = false;
	uint8_t pick = 0;
	do
	{
		cycles(18);
		const uint32_t random = rng(ignored_3, zero);
		pick = random & 7u;
		cycles((pick == 0u) ? 18 : 16);
	} while (pick == 0u);
	players[0]->colour = pick - 1u;
	cycles(20);
	do
	{
		cycles(18);
		const uint32_t random = rng(ignored_3, zero);
		pick = random & 7u;
		cycles((pick == 0u) ? 18 : 16);
	} while (pick == 0u);
	players[1]->colour = pick - 1u;
	cycles(40);
	player_colours_load(ignored_3, ignored_4);
	round_winner = 0u;
	win_pose_begun = 0u;
	players[0]->index = PLAYER_1;
	players[1]->index = PLAYER_2;
	players[0]->opponent = 0x884Eu;
	players[1]->opponent = 0x844Eu;
	players[0]->human_controlled = 0u;
	players[1]->human_controlled = 0u;
	cycles(148);
	players_place_on_screen();
	const uint8_t character_3 = players[0]->character;
	cycles((character_3 == CHAR_DICTATOR) ? 26 : 24);
	if (character_3 != CHAR_DICTATOR)
	{
		const uint8_t character_4 = players[1]->character;
		cycles((character_4 == CHAR_DICTATOR) ? 26 : 24);
		if (character_4 != CHAR_DICTATOR)
		{
			cycles(16);
			return;
		}
	}
	cycles(16);
}

/* The cast pictures' start: steps 0xFF800C, sets the layers, clears the text and picture states, requests the sound
   command, loads the scene's tiles (set 0x14) and the palette; with ending_aux set allocates the ending object 0x96;
   posts spawn request 0x14 (mode 4), sets the first picture set to the winner's character + 1 (ending_first_set:
   cleared, given the character and incremented, three writes) and requests sound 0x3C. The original hands
   spawn_request_post a null ring pointer and keeps what it leaves. 'load_word' word handed to the tiles load (the
   original's D0). 'kept_id' the sound request's kept id, then the spawn mode (the original's D1). 'spawn_cursor' the
   sound request's pan, then the spawn ring's write cursor (the original's D2). 'p_object' the ring pointer the spawn
   request leaves, handed to the sound request (the original's A4). */
void ending::c_other_start(uint32_t load_word, uint32_t &kept_id, uint32_t &spawn_cursor, uint32_t &kept_third, ram_ref<struct object> p_object)
{
	uint32_t spawn_mode = kept_id;
	ram_ptr<struct object> object = p_object;
	ram_ptr<struct object> spawned;

	game_step_b += 2u;
	cps_layer_ctrl = 0x12CEu;
	obj_pri = 0x4570u;
	put_bank = 0xC000u;
	ending_text_done = 0u;
	ending_state = 0u;
	cycles(122);
	sound_req_command(spawn_mode, spawn_cursor, kept_third, object.address);
	cycles(18);
	ending::c_other_tiles_load(load_word);
	cycles(18);
	ending::c_palette_load();
	ending_pictures_done = 0u;
	const uint8_t aux = ending_aux;
	cycles((aux == 0u) ? 38 : 36);
	if (aux != 0u)
	{
		cycles(18);
		uint32_t ignored = 0;
		bool none_free = false;
		obj8_alloc(ignored, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_ENDING_OBJ_96;
			object->step_index = 1u;
			object->variant = 0xFFu;
			cycles(64);
		}
	}
	const uint16_t task_entry = 0x14u;
	set_low_word(spawn_mode, 4u);
	cycles(34);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawned.address);
	ending_set_timer = 0u;
	ending_sets_shown = 0u;
	ending_pictures_step = 0u;
	ending_first_set = 0u;
	set_low_byte(ending_first_set, ending_character);
	ending_first_set++;
	ending_darkening = 0u;
	const uint16_t sound = 0x3Cu;
	cycles(134);
	kept_id = spawn_mode;
	p_object = spawned;
	sound_req_id(sound, kept_id, spawn_cursor, kept_third, p_object.address);
}

/* The cast pictures' run: steps 0xFF800C once both the pictures and the text are done; runs the pictures' step
   (c_stage_steps, but with ending_aux set), announces the overlays, then runs the credits' text by ending_state's
   high byte (credits_text_start and _run). 'kept_word' word the overlay passes keep (the original's D1).
   'text_result' the credits text step's result (the original's D2). 'sprite_scratch' scratch the sprite pass leaves
   (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the
   spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::c_other_wait_button(uint32_t &kept_word, uint32_t &text_result, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint8_t both_done = ending_pictures_done & ending_text_done;
	cycles((both_done == 0u) ? 34 : 32);
	if (both_done != 0u)
	{
		game_step_b += 2u;
		cycles(16);
	}
	const uint8_t aux = ending_aux;
	cycles((aux != 0u) ? 22 : 20);
	if (aux == 0u)
	{
		cycles(18);
		ending::c_stage_steps(kept_word, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj8(kept_word, text_result, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(20);
	overlay_announce_sprite_pass(kept_word, text_result, sprite_scratch, sprite_leftover, spawn_ring);
	credits_text_step(kept_word, text_result);
}

/* The cast pictures' step by ending_pictures_step: a set's objects (stage_set_pick_spawn_objects), the brightening
   for the set's time, the darkening, and nothing. 'dispatch_word' low word: the step's jump offset, then what the
   step leaves (the original's D1). */
void ending::c_stage_steps(uint32_t &dispatch_word, uint32_t &cleared_end)
{
	const uint16_t step = ending_pictures_step;
	set_low_word(dispatch_word, ending_c_stage_steps_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		stage_set_pick_spawn_objects(dispatch_word, cleared_end);
		return;
	case 2:
		dispatch_word = ending::c_brighten_step(dispatch_word);
		return;
	case 4:
		ending::c_darken_step(dispatch_word, cleared_end);
		return;
	case 6:
		ending::c_stage_nop();
		return;
	default:
		invalid_jump(ending_c_stage_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Brightens the palette a step; when the set's timer (ending_set_timer) runs out, the pictures' step moves
   on. */
uint32_t ending::c_brighten_step(uint32_t count)
{
	cycles(18);
	count = ending::c_palette_brighten(count);
	const uint16_t timer = ending_set_timer;
	ending_set_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		ending_pictures_step += 2u;
		cycles(16);
	}
	cycles(16);
	return count;
}

/* Darkens the palette while ending_darkening is set; then moves on, resets part of the world and counts the sets
   shown (of 16, ending_sets_shown): spawns the next set's objects, or after the sixteenth marks the pictures done
   and loads the palette again. 'loop_count' low word: the palette loop's count (the original's D1). */
void ending::c_darken_step(uint32_t &loop_count, uint32_t &cleared_end)
{
	cycles(18);
	loop_count = ending::c_palette_darken(loop_count);
	const uint16_t darkening = ending_darkening;
	cycles((darkening != 0u) ? 22 : 20);
	if (darkening != 0u)
		ending::c_stage_nop();
	else
	{
		ending_pictures_step += 2u;
		cycles(34);
		world_reset_partial(loop_count, cleared_end);
		ending_sets_shown++;
		const uint16_t shown = ending_sets_shown & 0xFu;
		ending_sets_shown = shown;
		cycles((shown != 0u) ? 46 : 44);
		if (shown != 0u)
		{
			ending_pictures_step = 0u;
			cycles(26);
			stage_set_pick_spawn_objects(loop_count, cleared_end);
		}
		else
		{
			ending_pictures_done = 1u;
			cycles(26);
			ending::c_palette_load();
		}
	}
}

/* Does nothing (a stage step's empty entry). */
void ending::c_stage_nop(void)
{
	cycles(16);
}

/* Unless the pictures are darkening (ending_darkening), adds a step of brightness (0x1000 to each word) to the 0x1F
   palettes of 8 longs at 0x900020, the low word of each long written first; once the last word's brightness reaches
   0xC, the darkening starts. Returns 'count' with its low word the loop's count (0xFFFF). */
uint32_t ending::c_palette_brighten(uint32_t count)
{
	const uint16_t darkening = ending_darkening;
	cycles((darkening != 0u) ? 22 : 20);
	if (darkening != 0u)
	{
		cycles(16);
		return count;
	}
	uint32_t palette = GFX_RAM_900020;
	set_low_word(count, 0x1Eu);
	cycles(20);
	uint16_t left = 0;
	do
	{
		for (int i = 0; i < 8; i++)
		{
			const uint32_t colours = io_read32(palette) + 0x10001000u;
			io_write16(palette + 2u, colours);
			io_write16(palette, colours >> 16);
			palette += 4u;
		}
		left = count - 1u;
		set_low_word(count, left);
		cycles((left != 0xFFFFu) ? 234 : 238);
	} while (left != 0xFFFFu);
	const uint16_t brightness = io_read16(palette - 2u) & ~0xFFFu;
	cycles((brightness != 0xC000u) ? 38 : 36);
	if (brightness == 0xC000u)
	{
		ending_darkening = 1u;
		cycles(16);
	}
	cycles(16);
	return count;
}

/* While the pictures are darkening, takes a step of brightness (0x1000 from each word) off the same
   palettes; once the last word's brightness is 0, the darkening ends. */
uint32_t ending::c_palette_darken(uint32_t count)
{
	const uint16_t darkening = ending_darkening;
	cycles((darkening == 0u) ? 22 : 20);
	if (darkening == 0u)
	{
		cycles(16);
		return count;
	}
	uint32_t palette = GFX_RAM_900020;
	set_low_word(count, 0x1Eu);
	cycles(20);
	uint16_t left = 0;
	do
	{
		for (int i = 0; i < 8; i++)
		{
			const uint32_t colours = io_read32(palette) - 0x10001000u;
			io_write16(palette + 2u, colours);
			io_write16(palette, colours >> 16);
			palette += 4u;
		}
		left = count - 1u;
		set_low_word(count, left);
		cycles((left != 0xFFFFu) ? 234 : 238);
	} while (left != 0xFFFFu);
	const uint16_t brightness = io_read16(palette - 2u) & ~0xFFFu;
	cycles((brightness != 0u) ? 30 : 28);
	if (brightness == 0u)
	{
		ending_darkening = 0u;
		cycles(16);
	}
	cycles(16);
	return count;
}

/* Steps 0xFF800C and requests sound 0xDA; with ending_aux set, a 0x3C timer; otherwise a 0xF0 timer, stage set
   0x47's objects and spawn request 0x24 (mode 0xE004). 'spawn_mode' the spawn request's mode, then what the overlays
   leave (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::c_other_sound(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &third, uint32_t &spawn_ring)
{
	uint32_t ignored = 0;

	game_step_b += 2u;
	const uint16_t sound = 0xDAu;
	cycles(42);
	sound_req_id_and_ff07(sound, spawn_mode, spawn_cursor, third, spawn_ring);
	const uint8_t aux = ending_aux;
	cycles((aux == 0u) ? 22 : 20);
	if (aux != 0u)
	{
		game_timer_b = 0x3Cu;
		cycles(32);
		return;
	}
	game_timer_b = 0xF0u;
	stage_object_set = 0x47u;
	cycles(52);
	stage_objects_spawn(ignored, spawn_mode, spawn_ring);
	const uint16_t task_entry = 0x24u;
	set_low_word(spawn_mode, 0xE004u);
	cycles(26);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
}

/* Counts 0xFF800E down with the overlays announced, then steps 0xFF800C, clears worker_done and posts spawn request
   0 (mode 4). 'spawn_mode' the spawn request's mode, then what the overlays leave (the original's D1).
   'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch' scratch the sprite
   pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4).
   'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::c_other_timer(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 30 : 28);
	if (timer != 1u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_b += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0u;
	spawn_mode = 4u;
	cycles(54);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
}

/* Once the worker task is done, on to the next game state with 0xFF800C cleared, and fill_setup76_bc. 'fill_tile'
   the last fill's tile word (the original's D1). 'fill_attr' the last fill's attribute word (the original's D2). */
void ending::c_other_finish(uint32_t &fill_tile, uint32_t &fill_attr)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	game_step_b = 0u;
	cycles(42);
	fill_setup76_bc(fill_tile, fill_attr);
}

/* Game state 0xA, the closing scene's start: puts layer 3 at (0, 0) and fills 12 rows of 8 tiles of its map
   at 0x90A000 with tile 0x5601 (attribute 0xA), sets the colours of the 0x20 palette words at 0x900120 from
   ending_d_step_start_data_2 keeping their brightness (cleared, then or'ed: two writes a word), whitens the
   0x10 words at 0x900D40 the same way, steps 0xFF800C with a 0x20 timer and posts spawn request 2 (mode 2).
   A4 is left past the last palette word. 'spawn_mode' the spawn request's mode (the original's D1). 'spawn_cursor'
   low word: the spawn ring's write cursor (the original's D2). 'spawn_ring' the spawn request ring (the original's
   A4). */
void ending::d_step_start(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &spawn_ring)
{
	layer3_cam_x = 0u;
	layer3_cam_y = 0u;
	uint32_t row = 0x90A000u;
	uint16_t rows = 0xBu;
	cycles(48);
	do
	{
		uint16_t tiles = 7u;
		uint32_t tile = row;
		cycles(8);
		do
		{
			io_write16(tile, 0x5601u);
			tile += 2u;
			io_write16(tile, 0xAu);
			tiles--;
			tile += 2u;
			cycles((tiles != 0xFFFFu) ? 34 : 38);
		} while (tiles != 0xFFFFu);
		row += 0x20u;
		rows--;
		cycles((rows != 0xFFFFu) ? 18 : 22);
	} while (rows != 0xFFFFu);

	uint32_t palette_word = 0x900120u;
	uint32_t source = ending_d_step_start_data_2_ADDRESS;
	uint16_t count = 0x1Fu;
	cycles(24);
	do
	{
		io_write16(palette_word, io_read16(palette_word) & ~0xFFFu);
		io_write16(palette_word, io_read16(palette_word) | DATA16(source));
		palette_word += 2u;
		count--;
		source += 2u;
		cycles((count != 0xFFFFu) ? 46 : 50);
	} while (count != 0xFFFFu);
	palette_word = 0x900D40u;
	count = 0xFu;
	cycles(16);
	do
	{
		io_write16(palette_word, io_read16(palette_word) & ~0xFFFu);
		io_write16(palette_word, io_read16(palette_word) | 0xFFFu);
		count--;
		palette_word += 2u;
		cycles((count != 0xFFFFu) ? 42 : 46);
	} while (count != 0xFFFFu);
	game_step_b += 2u;
	game_timer_b = 0x20u;
	const uint16_t task_entry = 2u;
	spawn_mode = 2u;
	cycles(54);
	spawn_cursor = 0;
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, palette_word);
	spawn_ring = palette_word;
}

/* Counts 0xFF800E down, then steps 0xFF800C with the timer cleared. */
void ending::d_step_timer(void)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		game_timer_b = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Counts 0xFF800E up to 0x40, flickering layer 3 between y 0x300 and 0 by the frame's flag (table 0x017CCE); at 0x40
   steps 0xFF800C with a 0x21C timer, clears 0xFF8012, allocates the ending object 0x94 and announces the overlays.
   'kept_word' word the overlay passes keep (the original's D1). 'spawn_cursor' low word: the spawn ring's write
   cursor (the original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover'
   leftover word the sprite pass leaves (the original's D4). 'p_object' the ending object allocated, then the overlay
   passes' pointer (the original's A4). */
void ending::d_step_flicker(uint32_t &kept_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, ram_ref<struct object> p_object)
{
	game_timer_b++;
	const uint16_t timer = game_timer_b;
	cycles((int16_t)timer >= 0x40 ? 42 : 40);
	if ((int16_t)timer >= 0x40)
	{
		game_step_b += 2u;
		game_timer_b = 0x21Cu;
		game_timer_c = 0u;
		cycles(66);
		uint32_t ignored = 0;
		bool none_free = false;
		obj8_alloc(ignored, p_object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
		{
			cycles(16);
			return;
		}
		p_object->active = 1u;
		p_object->obj_type = OBJ_ENDING_OBJ_94;
		cycles(52);
		overlay_announce_obj8(kept_word, spawn_cursor, sprite_scratch, sprite_leftover, p_object.address);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, spawn_cursor, sprite_scratch, sprite_leftover, p_object.address);
		return;
	}
	const uint8_t flag = ending_d_step_flicker_data[(int16_t)game_timer_b];
	cycles((flag != 0u) ? 36 : 34);
	if (flag != 0u)
	{
		layer3_cam_x = 0u;
		layer3_cam_y = 0x300u;
		cycles(48);
		return;
	}
	layer3_cam_x = 0u;
	layer3_cam_y = 0u;
	cycles(48);
}

/* Counts 0xFF800E down (stepping 0xFF800C at its end); at 0xB4 hides the side labels and puts text list 0x15 over
   the put list, at 0x1A4 allocates the ending object 0x95; flickers the tiles (d_flicker_tiles) and announces the
   overlays every frame. 'last_colour' the put list's attribute, then the last palette word written (the original's
   D1). 'last_position' the put list's last position (the original's D2). 'sprite_scratch' scratch the sprite pass
   leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'p_object'
   the ending object allocated, then what the tiles' flicker and the overlay passes leave (the original's A4). */
void ending::d_step_timed_events(uint32_t &last_colour, uint32_t &last_position, uint32_t &sprite_scratch, uint32_t &sprite_leftover, ram_ref<struct object> p_object)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		game_timer_b = 0u;
		cycles(32);
	}
	const uint16_t timer_2 = game_timer_b;
	cycles((timer_2 != 0xB4u) ? 26 : 24);
	if (timer_2 == 0xB4u)
	{
		side_labels_off = 1u;
		uint32_t list = 0x15u;
		cycles(42);
		last_position = put_list_override(list, last_colour);
	}
	const uint16_t timer_3 = game_timer_b;
	cycles((timer_3 != 0x1A4u) ? 26 : 24);
	if (timer_3 == 0x1A4u)
	{
		cycles(18);
		uint32_t ignored = 0;
		bool none_free = false;
		obj8_alloc(ignored, p_object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			p_object->active = 1u;
			p_object->obj_type = OBJ_ENDING_OBJ_95;
			cycles(32);
		}
	}
	cycles(18);
	ending::d_flicker_tiles(last_colour, p_object.address);
	cycles(20);
	overlay_announce_obj8(last_colour, last_position, sprite_scratch, sprite_leftover, p_object.address);
	cycles(12);
	overlay_announce_sprite_pass(last_colour, last_position, sprite_scratch, sprite_leftover, p_object.address);
}

/* The closing scene's end: on to the next game state with 0xFF800C and 0xFF8012 cleared; announces the overlays.
   'kept_word' word the overlay passes keep (the original's D1). 'spawn_cursor' low word: the spawn ring's write
   cursor (the original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover'
   leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite
   pass's cursor (the original's A4). */
void ending::d_step_finish(uint32_t &kept_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	curr_gamestate += 2u;
	game_step_b = 0u;
	game_timer_c = 0u;
	cycles(68);
	overlay_announce_obj8(kept_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Counts 0xFF8012 round 0x40 frames; on the frames the table 0x017DD4 flags, puts layer 3 at y 0x300 and sets the
   brightness of the 0x10 palette words at 0x900120 to full (0xF), on the others puts it at y 0 with their brightness
   8. 'last_colour' low word: the last palette word written (the original's D1). 'palette_end' address past the last
   palette word written (the original's A4). */
void ending::d_flicker_tiles(uint32_t &last_colour, uint32_t &palette_end)
{
	game_timer_c++;
	game_timer_c &= 0x3Fu;
	const uint8_t flag = ending_d_flicker_tiles_data[(int16_t)game_timer_c];
	cycles((flag != 0u) ? 72 : 70);
	uint32_t palette_word = 0x900120u;
	uint16_t count = 0xFu;
	uint16_t colour = 0;
	if (flag != 0u)
	{
		layer3_cam_x = 0u;
		layer3_cam_y = 0x300u;
		cycles(48);
		do
		{
			colour = io_read16(palette_word) | 0xF000u;
			io_write16(palette_word, colour);
			count--;
			palette_word += 2u;
			cycles((count != 0xFFFFu) ? 42 : 46);
		} while (count != 0xFFFFu);
		cycles(16);
		set_low_word(last_colour, colour);
		palette_end = palette_word;
		return;
	}
	layer3_cam_x = 0u;
	layer3_cam_y = 0u;
	cycles(48);
	do
	{
		colour = (io_read16(palette_word) & 0xFFFu) | 0x8000u;
		io_write16(palette_word, colour);
		count--;
		palette_word += 2u;
		cycles((count != 0xFFFFu) ? 42 : 46);
	} while (count != 0xFFFFu);
	cycles(16);
	set_low_word(last_colour, colour);
	palette_end = palette_word;
}

/* Copies the 0x80 longs of palette from ending_c_palette_load_data_2 into the graphics RAM at 0x900200,
   then 8 longs from ending_c_palette_load_data_3 to 0x9000C0. */
void ending::c_palette_load(void)
{
	uint32_t palette = 0x900200u;
	uint32_t source = ending_c_palette_load_data_2_ADDRESS;
	uint16_t count = 0xFu;
	cycles(28);
	do
	{
		for (int i = 0; i < 8; i++)
		{
			io_write32(palette, DATA32(source));
			palette += 4u;
			source += 4u;
		}
		count--;
		cycles((count != 0xFFFFu) ? 170 : 174);
	} while (count != 0xFFFFu);
	uint32_t from = ending_c_palette_load_data_3_ADDRESS;
	uint32_t to = 0x9000C0u;
	cycles(30);
	copy_8_lwords(from, to);
}

/* Cammy's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x18's tiles), then the others
   (cammy_steps_b2). 'index_word' high word of the step index (the original's D0). 'dispatch_word' low word: the
   step's jump offset, then what the step leaves (the original's D1). */
void ending::cammy_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_cammy_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_cammy_steps_b0_table, ending_cammy_steps_b0_table_ADDRESS, 0x18u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::cammy_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_cammy_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Cammy's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then what
   the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). */
void ending::cammy_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_cammy_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::cammy_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::cammy_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::cammy_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_cammy_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Cammy's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). */
void ending::cammy_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_cammy_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::cammy_steps_b2_c0_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::cammy_steps_b2_c0_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::cammy_steps_b2_c0_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 6:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_cammy_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Cammy's second scene: steps 0xFF8014, sets the layers, paints the test screen's bands, redraws the main plane at
   (0, 0) and the back plane at (0, 0x300), clears the scene cue, spawns stage set 0x1A's objects, starts script 1
   and spawns task 3. 'task_arg' the spawned task's argument (the original's D1). 'script_number' the script started
   (the original's D2). 'rows_put' rows the back plane's redraw puts (the original's D3). 'row_count' count the back
   plane's redraw leaves (the original's D4). 'last_object' the last stage object spawned (the original's A4). */
void ending::cammy_steps_b2_c0_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &rows_put, uint32_t &row_count, uint32_t &last_object)
{
	rows_put = 0; row_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_2, ignored_3);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x300u;
	cycles(60);
	ignored_4 = plane_b_redraw(pointer_to(camera), ignored, rows_put, row_count);
	scene_cue = 0u;
	stage_object_set = 0x1Au;
	cycles(52);
	stage_objects_spawn(ignored_4, ignored, last_object);
	script_number = 1u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, rows_put);
}

/* Once the script task is done, steps 0xFF8014, starts script 2 and sets scene cue 1; announces the overlays either
   way. 'script_result' script_start's result, then what the overlays leave (the original's D1). 'script_number' the
   script started, then the spawn ring's cursor (the original's D2). 'sprite_scratch' scratch the sprite pass leaves
   (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the
   spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::cammy_steps_b2_c0_d2(uint32_t &script_result, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		script_number = 2u;
		cycles(40);
		script_result = ending::script_start((uint16_t)script_number);
		scene_cue = 1u;
		cycles(16);
	}
	cycles(20);
	overlay_announce_obj8(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Scrolls both planes right until the screen's x reaches 0x130 (the main plane 4 a frame, the back plane 0x7CA1A in
   16.16); once the script task is done, steps 0xFF8014, marks the spawn busy and posts spawn request 0xC1C,
   otherwise announces the overlays. 'spawn_mode' the spawn request's mode, then what the overlays leave (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::cammy_steps_b2_c0_d4(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t x = screen_x;
	cycles((x == 0x130u) ? 26 : 24);
	if (x != 0x130u)
	{
		uint32_t camera = 0xFFFF8ECEu;
		camera_follow_mode = 4u;
		screen_x += 4u;
		cycles(64);
		plane_main_columns_step(camera, spawn_mode, spawn_cursor, sprite_scratch);
		camera = 0xFFFF8F4Eu;
		layer_b_follow_mode = 4u;
		AT32(stage_cam_x1, -2) += 0x7CA1Au;
		cycles(76);
		layer_b_tiles(camera, spawn_mode, spawn_cursor, sprite_scratch);
	}
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	spawn_mode = 3u;
	cycles(54);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
}

/* Cammy's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::cammy_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_cammy_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::cammy_steps_b2_c2_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_spawn_36_b(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_cammy_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Cammy's third scene: steps 0xFF8014, sets the layers, paints the test screen's bands, redraws the back plane at
   (0, 0x200), spawns stage set 0x1B's objects, starts script 3 and spawns task 3. 'task_arg' the spawned task's
   argument (the original's D1). 'script_number' the script started (the original's D2). 'rows_put' rows the back
   plane's redraw puts (the original's D3). 'row_count' count the back plane's redraw leaves (the original's D4).
   'last_object' the last stage object spawned (the original's A4). */
void ending::cammy_steps_b2_c2_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &rows_put, uint32_t &row_count, uint32_t &last_object)
{
	rows_put = 0; row_count = 0; uint32_t ignored = 0, ignored_2 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x200u;
	cycles(60);
	ignored = plane_b_redraw(pointer_to(camera), ignored_2, rows_put, row_count);
	stage_object_set = 0x1Bu;
	cycles(36);
	stage_objects_spawn(ignored, ignored_2, last_object);
	script_number = 3u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, rows_put);
}

/* Cammy's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::cammy_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_cammy_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_CAMMY, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(1u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_cammy_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* T. Hawk's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x18's tiles), then the others
   (hawk_steps_b2). 'index_word' high word of the step index (the original's D0). 'dispatch_word' low word: the
   step's jump offset, then what the step leaves (the original's D1). */
void ending::hawk_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_hawk_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_hawk_steps_b0_table, ending_hawk_steps_b0_table_ADDRESS, 0x18u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::hawk_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_hawk_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* T. Hawk's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then
   what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's
   D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the
   sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the
   original's A4). */
void ending::hawk_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_hawk_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::hawk_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::hawk_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_hawk_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* T. Hawk's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::hawk_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_hawk_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands(0u, 0x400u, 0u, 0x400u, 1u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover);
		return;
	case 2:
		ending::hawk_steps_b2_c0_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::hawk_steps_b2_c0_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::hawk_steps_b2_c0_d6(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 8:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_hawk_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* A scene of T. Hawk's or Balrog's ending: steps 0xFF8014, sets the layer control and priorities, paints the test
   screen's bands, redraws the main plane at (view_x, view_y) and the back plane at (back_x, back_y), starts script
   `script` and spawns task 3. The original has a copy for each but for these numbers. 'task_arg' the spawned task's
   argument (the original's D1). 'script_number' the script started (the original's D2). 'rows_put' rows the back
   plane's redraw puts (the original's D3). 'row_count' count the back plane's redraw leaves (the original's D4). */
void ending::scene_bands(uint16_t view_x, uint16_t view_y, uint16_t back_x, uint16_t back_y, uint16_t script, uint32_t &task_arg, uint32_t &script_number, uint32_t &rows_put, uint32_t &row_count)
{
	rows_put = 0; row_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = view_x;
	screen_y = view_y;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_2, ignored_3);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = back_x;
	stage_cam_y1 = back_y;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored, rows_put, row_count);
	script_number = script;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, rows_put);
}

/* Announces the overlays (object 0x10's too) while the script task runs; then steps 0xFF8014, spawns stage set
   0x1C's objects and starts script 2. 'script_result' script_start's result, then what the overlays leave (the
   original's D1). 'script_number' the script started, then the spawn ring's cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the
   original's A4). */
void ending::hawk_steps_b2_c0_d2(uint32_t &script_result, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 24);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj10(script_result, script_number, sprite_scratch);
		cycles(20);
		overlay_announce_obj8(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	stage_object_set = 0x1Cu;
	cycles(52);
	stage_objects_spawn(ignored, ignored_2, spawn_ring);
	script_number = 2u;
	cycles(16);
	script_result = ending::script_start((uint16_t)script_number);
}

/* As hawk_steps_b2_c0_d2, but clearing ending_pending too, with stage set 0x29 and script 3. 'script_result'
   script_start's result, then what the overlays leave (the original's D1). 'script_number' the script started, then
   the spawn ring's cursor (the original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3).
   'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring,
   then the sprite pass's cursor (the original's A4). */
void ending::hawk_steps_b2_c0_d4(uint32_t &script_result, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t ignored = 0, ignored_2 = 0;

	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 24);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj10(script_result, script_number, sprite_scratch);
		cycles(20);
		overlay_announce_obj8(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	ending_pending = 0u;
	stage_object_set = 0x29u;
	cycles(68);
	stage_objects_spawn(ignored, ignored_2, spawn_ring);
	script_number = 3u;
	cycles(16);
	script_result = ending::script_start((uint16_t)script_number);
}

/* Once the script task is done, steps 0xFF8014, clears worker_done and posts spawn request 0x36; announces the
   overlays (object 0x10's too) either way. 'spawn_mode' the spawn request's mode, then what the overlays leave (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::hawk_steps_b2_c0_d6(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj10(spawn_mode, spawn_cursor, sprite_scratch);
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
}

/* T. Hawk's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::hawk_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_hawk_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_HAWK, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_hawk_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Fei Long's ending, by 0xFF800C: its first scene (fei_steps_b0), then the others (fei_steps_b2). 'index_word' high
   word of the step index (the original's D0). 'dispatch_word' low word: the step's jump offset, then what the step
   leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). */
void ending::fei_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &kept_entry, uint32_t &scratch, uint32_t &cleared_end)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_fei_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::fei_steps_b0(step_word, dispatch_word, spawn_cursor, kept_entry, scratch, cleared_end);
		return;
	case 2:
		ending::fei_steps_b2(dispatch_word, spawn_cursor, kept_entry, scratch, cleared_end);
		return;
	default:
		invalid_jump(ending_fei_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Fei Long's ending's first scene, by 0xFF8010: like the others' (first_scene_steps), but its tiles step also
   patches the palette (fei_steps_b0_c2). 'index_word' high word of the step index (the original's D0).
   'dispatch_word' low word: the step's jump offset, then what the step leaves (the original's D1). 'spawn_cursor'
   low word: the spawn ring's write cursor (the original's D2). 'spawn_ring' the spawn request ring, then the sprite
   pass's cursor (the original's A4). */
void ending::fei_steps_b0(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &tile_count, uint32_t &scratch, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_c);
	set_low_word(dispatch_word, ending_fei_steps_b0_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::step_spawn_36(dispatch_word, spawn_cursor, tile_count, scratch, spawn_ring);
		return;
	case 2:
		ending::fei_steps_b0_c2(step_word, dispatch_word, spawn_ring);
		return;
	default:
		invalid_jump(ending_fei_steps_b0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Once the worker task is done, steps 0xFF800C, clears 0xFF8010, loads stage 0x18's tiles and scrolls the scene's
   layer A (as step_tiles_and_advance does), then patches eight longs of the palette at 0x900240 from
   ending_fei_steps_b0_c2_data_2, keeping the top nibble of each word. 'index_word' the step index, handed to
   stage_tiles_load (the original's D0). 'work' what the call tick reset and layer A scroll leave (the original's
   D1). */
void ending::fei_steps_b0_c2(uint32_t index_word, uint32_t &work, uint32_t &cleared_end)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	game_step_c = 0u;
	cycles(50);
	reset_call_tick(work, cleared_end);
	scroll_tiles_scene = 0x18u;
	stage_number_shown = 0x18u;
	cycles(52);
	work = scroll_tiles_scene_layer_a(work);
	cycles(18);
	stage_tiles_load(index_word);
	uint32_t source = ending_fei_steps_b0_c2_data_2_ADDRESS;
	uint32_t palette = 0x900240u;
	cycles(30);
	for (int i = 0; i < 8; i++)
	{
		io_write32(palette, (io_read32(palette) & ~0xFFF0FFFu) | DATA32(source));
		palette += 4u;
		source += 4u;
	}
	cycles(448);
}

/* Fei Long's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then
   what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's
   D2). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). */
void ending::fei_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &kept_entry, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_fei_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::fei_steps_b2_c0(dispatch_word, spawn_cursor, kept_entry, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::fei_steps_b2_c2(dispatch_word, spawn_cursor, kept_entry, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::fei_steps_b2_c4(dispatch_word, spawn_cursor, kept_entry, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_fei_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Fei Long's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). */
void ending::fei_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &kept_entry, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_fei_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		dispatch_word = ending::fei_steps_b2_c0_d0(spawn_cursor, kept_entry, cleared_end);
		return;
	case 2:
		ending::step_spawn_c1c(dispatch_word, spawn_cursor, kept_entry, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_fei_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Outside region 0 skips the scene: steps 0xFF8010, clearing 0xFF8014 and ending_pending. In region 0 steps
   0xFF8014, sets the layers, starts script 2 and spawns task 3. 'task_arg' the spawned task's argument (the
   original's D1). 'script_number' the script started (the original's D2). */
uint32_t ending::fei_steps_b2_c0_d0(uint32_t &script_number, uint32_t &kept_entry, uint32_t &cleared_end)
{
	uint32_t task_arg = 0;

	const uint16_t region_now = region;
	cycles((region_now != 0u) ? 22 : 20);
	if (region_now != 0u)
	{
		game_step_c += 2u;
		game_step_d = 0u;
		ending_pending = 0u;
		cycles(58);
		reset_call_tick(task_arg, cleared_end);
	}
	else
	{
		game_step_d += 2u;
		cps_layer_ctrl = 0x6C0u;
		obj_pri = 0x4560u;
		put_bank = 0xE000u;
		stage_object_set = 0u;
		layer1_cam_x = 0u;
		layer1_cam_y = 0x100u;
		script_number = 2u;
		cycles(136);
		ending::script_start((uint16_t)script_number);
		const uint16_t task_entry = 2u;
		task_arg = 3u;
		cycles(22);
		task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, kept_entry);
	}
	return task_arg;
}

/* Fei Long's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::fei_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_fei_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::fei_steps_b2_c2_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::fei_steps_b2_c2_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_fei_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Fei Long's third scene: steps 0xFF8014, sets the layers, paints the test screen's bands, redraws both planes at
   (0, 0x540), sets a 0x168 timer (0xFF8016), spawns stage set 0x26's objects, starts script 3 (1 outside region 0)
   and spawns task 3. 'task_arg' the spawned task's argument (the original's D1). 'script_number' the script started
   (the original's D2). 'rows_put' rows the back plane's redraw puts (the original's D3). 'row_count' count the back
   plane's redraw leaves (the original's D4). 'last_object' the last stage object spawned (the original's A4). */
void ending::fei_steps_b2_c2_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &rows_put, uint32_t &row_count, uint32_t &last_object)
{
	script_number = 0; rows_put = 0; row_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0x540u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_2, ignored_3);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x540u;
	cycles(60);
	ignored_4 = plane_b_redraw(pointer_to(camera), ignored, rows_put, row_count);
	game_timer_d = 0x168u;
	stage_object_set = 0x26u;
	cycles(52);
	stage_objects_spawn(ignored_4, ignored, last_object);
	script_number = 3u;
	const uint16_t region_now = region;
	cycles((region_now == 0u) ? 26 : 24);
	if (region_now != 0u)
	{
		script_number = 1u;
		cycles(4);
	}
	cycles(20);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, rows_put);
}

/* Counts the timer (0xFF8016) down to 0; then scrolls both planes up a pixel a frame until the back plane's y is
   0x4C0, and once the script task is done steps 0xFF8014, clears worker_done and posts spawn request 0x36. Announces
   the overlays every frame. 'spawn_mode' the spawn request's mode, then what the overlays leave (the original's D1).
   'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch' scratch the sprite
   pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4).
   'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::fei_steps_b2_c2_d2(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_d;
	cycles((timer == 0u) ? 22 : 20);
	if (timer != 0u)
	{
		game_timer_d--;
		cycles(30);
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	uint32_t camera = 0xFFFF8F4Eu;
	const uint16_t cam_y = stage_cam_y1;
	cycles((cam_y == 0x4C0u) ? 34 : 32);
	if (cam_y != 0x4C0u)
	{
		layer_b_follow_mode_y = 8u;
		stage_cam_y1--;
		cycles(56);
		layer_b_tiles(camera, spawn_mode, spawn_cursor, sprite_scratch);
		camera = 0xFFFF8ECEu;
		camera_follow_mode_y = 8u;
		screen_y--;
		cycles(64);
		plane_main_columns_step(camera, spawn_mode, spawn_cursor, sprite_scratch);
	}
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	spawn_mode = 3u;
	cycles(62);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Fei Long's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::fei_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_fei_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_FEI, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_fei_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dee Jay's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x18's tiles), then the others
   (deejay_steps_b2). 'index_word' high word of the step index (the original's D0). 'dispatch_word' low word: the
   step's jump offset, then what the step leaves (the original's D1). */
void ending::deejay_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_deejay_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_deejay_steps_b0_table, ending_deejay_steps_b0_table_ADDRESS, 0x18u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::deejay_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_deejay_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dee Jay's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then
   what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's
   D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the
   sprite pass leaves (the original's D4). */
void ending::deejay_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_deejay_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::deejay_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::deejay_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::deejay_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 6:
		ending::deejay_steps_b2_c6(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_deejay_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dee Jay's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). */
void ending::deejay_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_deejay_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::deejay_steps_b2_c0_d0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::deejay_steps_b2_c0_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::deejay_steps_b2_c0_d4(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_deejay_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dee Jay's second scene: steps 0xFF8014, sets the layers and a 0x28 timer, clears the scene cue, spawns stage set
   0x15's objects, paints the test screen's bands, redraws both planes at (0, 0x100), starts script 0 and spawns task
   3. 'task_arg' the spawned task's argument (the original's D1). 'script_number' the script started (the original's
   D2). 'rows_put' rows the back plane's redraw puts (the original's D3). 'row_count' count the back plane's redraw
   leaves (the original's D4). 'last_object' the last stage object spawned (the original's A4). */
void ending::deejay_steps_b2_c0_d0(uint32_t &task_arg, uint32_t &script_number, uint32_t &rows_put, uint32_t &row_count, uint32_t &last_object)
{
	rows_put = 0; row_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	game_timer_d = 0x28u;
	scene_cue = 0u;
	stage_object_set = 0x15u;
	cycles(132);
	stage_objects_spawn(ignored, ignored_2, last_object);
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(52);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0x100u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored_2, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x100u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored_2, rows_put, row_count);
	script_number = 0u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, rows_put);
}

/* Counts the timer (0xFF8016) down below 1 with the overlays announced; then scrolls the main plane right 4 a frame
   until the screen's x is 0x210 (scene cue 1 at 0x194), and once the script task is done steps 0xFF8014, marks the
   spawn busy and posts spawn request 0xC1C, otherwise announces the overlays. 'spawn_mode' the spawn request's mode,
   then what the overlays leave (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::deejay_steps_b2_c0_d2(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t timer = game_timer_d;
	game_timer_d = timer - 1u;
	cycles((int16_t)timer >= 1 ? 26 : 28);
	if ((int16_t)timer >= 1)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	uint32_t camera = 0xFFFF8ECEu;
	const uint16_t x = screen_x;
	cycles((x != 0x194u) ? 34 : 32);
	if (x == 0x194u)
	{
		scene_cue = 1u;
		cycles(16);
	}
	const uint16_t x_2 = screen_x;
	cycles((x_2 == 0x210u) ? 26 : 24);
	if (x_2 != 0x210u)
	{
		screen_x += 4u;
		camera_follow_mode = 4u;
		cycles(56);
		plane_main_columns_step(camera, spawn_mode, spawn_cursor, sprite_scratch);
	}
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	spawn_mode = 3u;
	cycles(54);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
}

/* Once no spawn is busy, steps 0xFF8010 and clears 0xFF8014. 'kept_word' word the overlay passes keep (the
   original's D1). */
void ending::deejay_steps_b2_c0_d4(uint32_t &kept_word, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		cycles(16);
		return;
	}
	game_step_c += 2u;
	game_step_d = 0u;
	cycles(42);
	reset_call_tick(kept_word, cleared_end);
}

/* Dee Jay's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). */
void ending::deejay_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_deejay_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands_objects(0x6C0u, 0x4560u, 0u, 0x200u, 0x200u, 0x100u, 0x1Du, 1u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::step_spawn_c1c(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_deejay_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* A scene of Dee Jay's, Balrog's, Vega's or M. Bison's ending: steps 0xFF8014, sets the layer control and
   priorities, paints the test screen's bands, redraws the main plane at (view_x, view_y) and the back plane at
   (back_x, back_y), spawns stage set `object_set`'s objects, starts script `script` and spawns task 3. The original
   has a copy for each scene but for these numbers. The words plane_b_redraw leaves go on to stage_objects_spawn.
   'task_arg' the spawned task's argument (the original's D1). 'script_number' the script started (the original's
   D2). 'rows_put' rows the back plane's redraw puts (the original's D3). 'row_count' count the back plane's redraw
   leaves (the original's D4). 'last_object' the last stage object spawned (the original's A4). */
void ending::scene_bands_objects(uint16_t layer_ctrl, uint16_t priorities, uint16_t view_x, uint16_t view_y, uint16_t back_x, uint16_t back_y, uint8_t object_set, uint16_t script, uint32_t &task_arg, uint32_t &script_number, uint32_t &rows_put, uint32_t &row_count, uint32_t &last_object)
{
	rows_put = 0; row_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = layer_ctrl;
	obj_pri = priorities;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = view_x;
	screen_y = view_y;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_2, ignored_3);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = back_x;
	stage_cam_y1 = back_y;
	cycles(60);
	ignored_4 = plane_b_redraw(pointer_to(camera), ignored, rows_put, row_count);
	stage_object_set = object_set;
	cycles(36);
	stage_objects_spawn(ignored_4, ignored, last_object);
	script_number = script;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 2u;
	task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, rows_put);
}

/* Dee Jay's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::deejay_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_deejay_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands_objects(0x6C0u, 0x4560u, 0x10u, 0x314u, 0x400u, 0x100u, 0x27u, 2u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_wait_script_spawn(0x36u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_deejay_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Dee Jay's ending, the scene at 0xFF8010 = 6: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::deejay_steps_b2_c6(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_deejay_steps_b2_c6_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_DEEJAY, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_deejay_steps_b2_c6_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Balrog's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x19's tiles), then the others
   (boxer_steps_b2). 'index_word' high word of the step index (the original's D0). 'dispatch_word' low word: the
   step's jump offset, then what the step leaves (the original's D1). */
void ending::boxer_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_boxer_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_boxer_steps_b0_table, ending_boxer_steps_b0_table_ADDRESS, 0x19u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::boxer_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_boxer_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Balrog's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then what
   the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). */
void ending::boxer_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_boxer_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::boxer_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::boxer_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::boxer_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_boxer_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Balrog's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). */
void ending::boxer_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_boxer_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands(0x400u, 0x100u, 0x400u, 0x100u, 0u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover);
		return;
	case 2:
		ending::step_spawn_c1c(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_boxer_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Balrog's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::boxer_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_boxer_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands_objects(0x6C0u, 0x4560u, 0x400u, 0x200u, 0x400u, 0x200u, 0x1Eu, 1u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::step_spawn_36_b_obj10(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::boxer_steps_b2_c2_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_boxer_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* step_spawn_36_b with object 0x10's overlay announced too (Balrog's and M. Bison's endings, the original has a copy
   in each). 'spawn_mode' the spawn request's mode, then what the overlays leave (the original's D1). 'spawn_cursor'
   low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch' scratch the sprite pass leaves (the
   original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn
   request ring, then the sprite pass's cursor (the original's A4). */
void ending::step_spawn_36_b_obj10(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x36u;
		spawn_mode = 3u;
		cycles(62);
		spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(20);
	overlay_announce_obj10(spawn_mode, spawn_cursor, sprite_scratch);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Once the worker task is done, steps 0xFF8010 and clears 0xFF8014; announces the overlays (object 0x10's too) until
   then. 'kept_word' word the overlay passes keep (the original's D1). 'spawn_cursor' low word: the spawn ring's
   write cursor (the original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3).
   'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring,
   then the sprite pass's cursor (the original's A4). */
void ending::boxer_steps_b2_c2_d4(uint32_t &kept_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done != 0u)
	{
		game_step_c += 2u;
		game_step_d = 0u;
		cycles(42);
		reset_call_tick(kept_word, spawn_ring);
		return;
	}
	cycles(20);
	overlay_announce_obj8(kept_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(20);
	overlay_announce_obj10(kept_word, spawn_cursor, sprite_scratch);
	cycles(12);
	overlay_announce_sprite_pass(kept_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Balrog's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::boxer_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_boxer_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_BOXER, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_boxer_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Vega's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x19's tiles), then the others
   (claw_steps_b2). 'index_word' high word of the step index (the original's D0). 'dispatch_word' low word: the
   step's jump offset, then what the step leaves (the original's D1). */
void ending::claw_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_claw_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_claw_steps_b0_table, ending_claw_steps_b0_table_ADDRESS, 0x19u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::claw_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_claw_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Vega's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then what
   the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2).
   'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite
   pass leaves (the original's D4). */
void ending::claw_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_claw_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::claw_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::claw_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::claw_steps_b2_c4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	default:
		invalid_jump(ending_claw_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Vega's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset,
   then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). */
void ending::claw_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &cleared_end)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_claw_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands_objects(0x780u, 0x5460u, 0x600u, 0x100u, 0x600u, 0x100u, 0x1Fu, 0u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 2:
		ending::step_spawn_c1c(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, cleared_end);
		return;
	case 4:
		ending::step_idle_advance(dispatch_word, cleared_end);
		return;
	default:
		invalid_jump(ending_claw_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Vega's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset,
   then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::claw_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_claw_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands_objects(0x780u, 0x5460u, 0x600u, 0x200u, 0x600u, 0x200u, 0x20u, 1u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::claw_steps_b2_c2_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::claw_steps_b2_c2_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_claw_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Announces the overlays while the script task runs; then steps 0xFF8014, starts script 2 and spawns stage set
   0x2B's objects. 'script_result' script_start's result, then what the overlays leave (the original's D1).
   'script_number' the script started, then the spawn ring's cursor (the original's D2). 'sprite_scratch' scratch the
   sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's
   D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::claw_steps_b2_c2_d2(uint32_t &script_result, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t ignored = 0;

	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	script_number = 2u;
	cycles(40);
	script_result = ending::script_start((uint16_t)script_number);
	stage_object_set = 0x2Bu;
	cycles(28);
	stage_objects_spawn(ignored, script_result, spawn_ring);
}

/* Announces the overlays while the script task runs; then steps 0xFF8014, clears worker_done, posts spawn request
   0x36 and announces the overlays. 'spawn_mode' the spawn request's mode, then what the overlays leave (the
   original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's D2). 'sprite_scratch'
   scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the
   original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::claw_steps_b2_c2_d4(uint32_t &spawn_mode, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	spawn_mode = 3u;
	cycles(62);
	spawn_request_post(task_entry, (uint16_t)spawn_mode, spawn_cursor, spawn_ring);
	cycles(20);
	overlay_announce_obj8(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(12);
	overlay_announce_sprite_pass(spawn_mode, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Vega's ending, the scene at 0xFF8010 = 4: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump offset,
   then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::claw_steps_b2_c4(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_claw_steps_b2_c4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_CLAW, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_claw_steps_b2_c4_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Sagat's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x19's tiles), then the others
   (sagat_steps_b2). 'index_word' high word of the step index (the original's D0). 'dispatch_word' low word: the
   step's jump offset, then what the step leaves (the original's D1). */
void ending::sagat_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_sagat_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_sagat_steps_b0_table, ending_sagat_steps_b0_table_ADDRESS, 0x19u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::sagat_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_sagat_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Sagat's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then what
   the step leaves (the original's D1). 'sprite_scratch' scratch the sprite pass leaves (the original's D3).
   'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring,
   then the sprite pass's cursor (the original's A4). */
void ending::sagat_steps_b2(uint32_t &dispatch_word, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_sagat_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::sagat_steps_b2_c0(dispatch_word, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::sagat_steps_b2_c2(dispatch_word, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_sagat_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Sagat's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'sprite_scratch' scratch the sprite pass leaves (the
   original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn
   request ring, then the sprite pass's cursor (the original's A4). */
void ending::sagat_steps_b2_c0(uint32_t &dispatch_word, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_sagat_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::sagat_steps_b2_c0_d0(dispatch_word, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::sagat_steps_b2_c0_d2(dispatch_word, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::sagat_steps_b2_c0_d4(dispatch_word, script_number);
		return;
	case 6:
		ending::step_spawn_36_b(dispatch_word, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 8:
		ending::step_worker_advance(dispatch_word, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_sagat_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Sagat's second scene: steps 0xFF8014, sets the layers, paints the test screen's bands, redraws both planes at (0,
   0x100), clears the scene cue, spawns stage set 0x21's objects, starts script 0 and spawns tasks 0x12, 0x14 and
   0x18 (argument 3). 'last_task_arg' the last spawned task's argument (the original's D1). 'script_number' the
   script started (the original's D2). 'rows_put' rows the back plane's redraw puts (the original's D3). 'row_count'
   count the back plane's redraw leaves (the original's D4). 'last_object' the last stage object spawned (the
   original's A4). */
void ending::sagat_steps_b2_c0_d0(uint32_t &last_task_arg, uint32_t &script_number, uint32_t &rows_put, uint32_t &row_count, uint32_t &last_object)
{
	rows_put = 0; row_count = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_d += 2u;
	cps_layer_ctrl = 0x780u;
	obj_pri = 0x5460u;
	put_bank = 0xE000u;
	stage_object_set = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(132);
	test_screen_bands_paint();
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	screen_y = 0x100u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_2, ignored_3);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x100u;
	cycles(60);
	ignored_4 = plane_b_redraw(pointer_to(camera), ignored, rows_put, row_count);
	scene_cue = 0u;
	stage_object_set = 0x21u;
	cycles(52);
	stage_objects_spawn(ignored_4, ignored, last_object);
	script_number = 0u;
	cycles(24);
	ending::script_start((uint16_t)script_number);
	uint16_t task_entry = 0x12u;
	uint16_t task_arg = 3u;
	cycles(30);
	task_spawn_when_free(task_entry, task_arg, script_number, rows_put);
	task_entry = 0x14u;
	task_arg = 3u;
	cycles(30);
	task_spawn_when_free(task_entry, task_arg, script_number, rows_put);
	task_entry = 0x18u;
	last_task_arg = 3u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)last_task_arg, script_number, rows_put);
}

/* Announces the overlays while the script task runs; then steps 0xFF8014, starts script 1 and spawns task 0x16
   (argument 8). 'task_arg' the spawned task's argument, then what the overlays leave (the original's D1).
   'script_number' the script started, then the spawn ring's cursor (the original's D2). 'sprite_scratch' scratch the
   sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's
   D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::sagat_steps_b2_c0_d2(uint32_t &task_arg, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(20);
		overlay_announce_obj8(task_arg, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		cycles(12);
		overlay_announce_sprite_pass(task_arg, script_number, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	}
	game_step_d += 2u;
	script_number = 1u;
	cycles(40);
	ending::script_start((uint16_t)script_number);
	const uint16_t task_entry = 0x16u;
	task_arg = 8u;
	cycles(30);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, script_number, sprite_scratch);
}

/* Once the script task is done, steps 0xFF8014, clears ending_pending, sets scene cue 1 and starts script 2.
   'script_result' script_start's result (the original's D1). 'script_number' the script started (2) (the original's
   D2). */
void ending::sagat_steps_b2_c0_d4(uint32_t &script_result, uint32_t &script_number)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
	{
		cycles(16);
		return;
	}
	game_step_d += 2u;
	ending_pending = 0u;
	scene_cue = 1u;
	script_number = 2u;
	cycles(64);
	script_result = ending::script_start((uint16_t)script_number);
}

/* Sagat's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::sagat_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_sagat_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_SAGAT, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_sagat_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* M. Bison's ending, by 0xFF800C: its first scene (first_scene_steps, stage 0x19's tiles), then the others
   (dictator_steps_b2). 'index_word' high word of the step index (the original's D0). 'dispatch_word' low word: the
   step's jump offset, then what the step leaves (the original's D1). */
void ending::dictator_steps(uint32_t index_word, uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t step_word = index_word;
	set_low_word(step_word, game_step_b);
	set_low_word(dispatch_word, ending_dictator_steps_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint16_t)step_word)
	{
	case 0:
		ending::first_scene_steps(ending_dictator_steps_b0_table, ending_dictator_steps_b0_table_ADDRESS, 0x19u, step_word, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::dictator_steps_b2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dictator_steps_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* M. Bison's ending's scenes after the first, by 0xFF8010. 'dispatch_word' low word: the step's jump offset, then
   what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the original's
   D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the
   sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the
   original's A4). */
void ending::dictator_steps_b2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_dictator_steps_b2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::dictator_steps_b2_c0(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::dictator_steps_b2_c2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dictator_steps_b2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* M. Bison's ending, the scene at 0xFF8010 = 0: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::dictator_steps_b2_c0(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_dictator_steps_b2_c0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_bands_objects(0x780u, 0x5460u, 0x200u, 0x100u, 0x200u, 0x160u, 0x14u, 0u, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		ending::dictator_steps_b2_c0_d2(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::dictator_steps_b2_c0_d4(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 6:
		ending::step_spawn_36_b_obj10(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 8:
		ending::step_worker_advance(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dictator_steps_b2_c0_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Once the script task is done, steps 0xFF8014, starts script 1, clears ending_pending and spawns stage set 0x22's
   objects; announces the overlays (object 0x10's too) either way. 'script_result' script_start's result, then what
   the overlays leave (the original's D1). 'script_number' the script started, then the spawn ring's cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::dictator_steps_b2_c0_d2(uint32_t &script_result, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t ignored = 0;

	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_d += 2u;
		script_number = 1u;
		cycles(40);
		script_result = ending::script_start((uint16_t)script_number);
		ending_pending = 0u;
		stage_object_set = 0x22u;
		cycles(52);
		stage_objects_spawn(ignored, script_result, spawn_ring);
	}
	cycles(20);
	overlay_announce_obj8(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(20);
	overlay_announce_obj10(script_result, script_number, sprite_scratch);
	cycles(12);
	overlay_announce_sprite_pass(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
}

/* Scrolls both planes up (the back plane 0x0.8 a frame, the main plane 0x0.3) until the back plane's y is 0x100;
   then, once the script task is done, steps 0xFF8014 and starts script 2. Announces the overlays (object 0x10's too)
   every frame. 'script_result' script_start's result, then what the overlays leave (the original's D1).
   'script_number' the script started, then the spawn ring's cursor (the original's D2). 'sprite_scratch' scratch the
   sprite pass leaves (the original's D3). 'sprite_leftover' leftover word the sprite pass leaves (the original's
   D4). 'spawn_ring' the spawn request ring, then the sprite pass's cursor (the original's A4). */
void ending::dictator_steps_b2_c0_d4(uint32_t &script_result, uint32_t &script_number, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	uint32_t camera = 0xFFFF8F4Eu;
	const uint16_t cam_y = stage_cam_y1;
	cycles((cam_y == 0x100u) ? 34 : 32);
	if (cam_y == 0x100u)
	{
		const uint8_t running = script_task_running;
		cycles((running != 0u) ? 22 : 20);
		if (running == 0u)
		{
			game_step_d += 2u;
			script_number = 2u;
			cycles(40);
			script_result = ending::script_start((uint16_t)script_number);
		}
	}
	else
	{
		layer_b_follow_mode_y = 8u;
		AT32(stage_cam_y1, -2) -= 0x8000u;
		cycles(68);
		layer_b_tiles(camera, script_result, script_number, sprite_scratch);
		camera = 0xFFFF8ECEu;
		camera_follow_mode_y = 8u;
		AT32(screen_y, -2) -= 0x3000u;
		cycles(76);
		plane_main_columns_step(camera, script_result, script_number, sprite_scratch);
		cycles(10);
	}
	cycles(20);
	overlay_announce_obj8(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
	cycles(20);
	overlay_announce_obj10(script_result, script_number, sprite_scratch);
	cycles(12);
	overlay_announce_sprite_pass(script_result, script_number, sprite_scratch, sprite_leftover, spawn_ring);
}

/* M. Bison's ending, the scene at 0xFF8010 = 2: its steps by 0xFF8014. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). 'spawn_cursor' low word: the spawn ring's write cursor (the
   original's D2). 'sprite_scratch' scratch the sprite pass leaves (the original's D3). 'sprite_leftover' leftover
   word the sprite pass leaves (the original's D4). 'spawn_ring' the spawn request ring, then the sprite pass's
   cursor (the original's A4). */
void ending::dictator_steps_b2_c2(uint32_t &dispatch_word, uint32_t &spawn_cursor, uint32_t &sprite_scratch, uint32_t &sprite_leftover, uint32_t &spawn_ring)
{
	const uint16_t step = game_step_d;
	set_low_word(dispatch_word, ending_dictator_steps_b2_c2_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::scene_stage_objects(CHAR_DICTATOR, dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 2:
		dispatch_word = ending::step_spawn_task(3u, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	case 4:
		ending::step_timeout_next(dispatch_word, spawn_cursor, sprite_scratch, sprite_leftover, spawn_ring);
		return;
	default:
		invalid_jump(ending_dictator_steps_b2_c2_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* The scene after the last fight with ending_aux set, its start: requests the sound command, steps 0xFF800C, clears
   the scene cue, sets the palette words at 0x9002C0 to 0xF000, allocates the ending object 0x2A (variant 2 with
   stage_aux set, 0 otherwise) and requests sound 0xD5. 'p_object' pointer the sound requests keep, the ending object
   allocated in it (the original's A4). */
void ending::scene_b_start(uint32_t kept_id, uint32_t &kept_pan, uint32_t &kept_third, ram_ref<struct object> p_object)
{
	const uint16_t sound = 0xD5u;

	cycles(18);
	sound_req_command(kept_id, kept_pan, kept_third, p_object.address);
	game_step_b += 2u;
	scene_cue = 0u;
	cycles(50);
	gfxram_9002c0_words_set_f000();
	cycles(18);
	uint32_t ignored = 0;
	bool none_free = false;
	obj8_alloc(ignored, p_object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (none_free)
	{
		cycles(18);
		sound_req_id(sound, kept_id, kept_pan, kept_third, p_object.address);
		return;
	}
	p_object->active = 1u;
	p_object->obj_type = OBJ_ENDING_OBJ_2A;
	p_object->step_index = 0u;
	uint8_t variant = 0u;
	const uint8_t stage_on = stage_aux;
	cycles((stage_on == 0u) ? 74 : 72);
	if (stage_on != 0u)
	{
		variant = 2u;
		cycles(4);
	}
	p_object->variant = variant;
	cycles(12);
	cycles(18);
	sound_req_id(sound, kept_id, kept_pan, kept_third, p_object.address);
}

/* The scene after the last fight with ending_aux set, by 0xFF8010: the script task with script 0 (straight to step 6
   with stage_aux set), its wait and a 0x78 timer to the next game state; or, from step 6, script 1 at scene cue 4
   and the next game state at scene cue 3. Returns the script started. 'script_number' the script number handed back
   when no script starts (the original's D2). */
uint32_t ending::scene_b_steps(uint32_t script_number)
{
	const uint16_t step = game_step_c;
	const uint16_t offset = ending_scene_b_steps_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		return ending::scene_b_steps_c0(script_number);
	case 2:
		ending::scene_b_steps_c2();
		return script_number;
	case 4:
		ending::scene_b_steps_c4();
		return script_number;
	case 6:
		return ending::scene_b_steps_c6(script_number);
	case 8:
		ending::scene_b_steps_c8();
		return script_number;
	default:
		invalid_jump(ending_scene_b_steps_table_ADDRESS + (int16_t)offset);
	}
}

/* Steps 0xFF8010; with stage_aux set goes to step 6; otherwise marks the script task running and creates it (task
   0xA0, session_script_task_entry, argument 0x11) with script 0. 'script_number' the script number handed back when
   no script starts (the original's D2). */
uint32_t ending::scene_b_steps_c0(uint32_t script_number)
{
	game_step_c += 2u;
	const uint8_t stage_on = stage_aux;
	cycles((stage_on == 0u) ? 38 : 36);
	if (stage_on != 0u)
	{
		game_step_c = 6u;
		cycles(32);
		return script_number;
	}
	const uint32_t script = 0u;
	cycles(14);
	const uint16_t argument = 0x11u;
	script_task_running = 1u;
	const uint16_t task = 0xA0u;
	cycles(50);
	task_create(task, argument, (uint16_t)script, session_script_task_entry_ADDRESS, 0u);
	return script;
}

/* Once the script task is done, steps 0xFF8010 with a 0x78 timer (0xFF8012). */
void ending::scene_b_steps_c2(void)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running == 0u)
	{
		game_step_c += 2u;
		game_timer_c = 0x78u;
		cycles(32);
	}
	cycles(16);
}

/* Counts the timer (0xFF8012) down, then on to the next game state with the step words cleared. */
void ending::scene_b_steps_c4(void)
{
	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		curr_gamestate += 2u;
		game_step_b = 0u;
		game_step_c = 0u;
		game_step_d = 0u;
		cycles(64);
	}
	cycles(16);
}

/* At scene cue 4, steps 0xFF8010, marks the script task running and creates it (as scene_b_steps_c0) with
   script 1. 'script_number' the script number (D2) handed back when no script starts (the original's D2). */
uint32_t ending::scene_b_steps_c6(uint32_t script_number)
{
	const uint8_t cue = scene_cue;
	cycles((cue != 4u) ? 26 : 24);
	if (cue != 4u)
	{
		cycles(16);
		return script_number;
	}
	game_step_c += 2u;
	const uint32_t script = 1u;
	cycles(30);
	const uint16_t argument = 0x11u;
	script_task_running = 1u;
	const uint16_t task = 0xA0u;
	cycles(50);
	task_create(task, argument, (uint16_t)script, session_script_task_entry_ADDRESS, 0u);
	return script;
}

/* At scene cue 3, on to the next game state with the step words cleared. */
void ending::scene_b_steps_c8(void)
{
	const uint8_t cue = scene_cue;
	cycles((cue != 3u) ? 26 : 24);
	if (cue == 3u)
	{
		curr_gamestate += 2u;
		game_step_b = 0u;
		game_step_c = 0u;
		game_step_d = 0u;
		cycles(64);
	}
	cycles(16);
}

/* The short ending (ending_aux set), its first part by 0xFF8010: spawns task 0x36 (argument 5), waits for the
   worker, spawns task 2 with a 0xA timer and steps 0xFF800C at its end. 'dispatch_word' low word: the step's jump
   offset, then what the step leaves (the original's D1). */
void ending::short_steps_a(uint32_t &dispatch_word, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &scratch, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(dispatch_word, ending_short_steps_a_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::short_steps_a_c0(dispatch_word, entry_offset, kept_entry, scratch, cleared_end);
		return;
	case 2:
		ending::short_steps_a_c2(dispatch_word, entry_offset, kept_entry, cleared_end);
		return;
	case 4:
		ending::short_steps_a_c4();
		return;
	default:
		invalid_jump(ending_short_steps_a_table_ADDRESS + (int16_t)dispatch_word);
	}
}

/* Steps 0xFF8010, clears worker_done, spawns task 0x36 (argument 5) and arms the latchable sprite pass. 'task_arg'
   the spawned task's argument (the original's D1). 'entry_offset' the spawn's entry offset (the original's D2). */
void ending::short_steps_a_c0(uint32_t &task_arg, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &scratch, uint32_t &queue_stack)
{
	entry_offset = 0;

	game_step_c += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	task_arg = 5u;
	cycles(62);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, kept_entry);
	cycles(12);
	sprite::pass_arm_latchable(task_arg, entry_offset, kept_entry, scratch, queue_stack);
}

/* Once the worker task is done, steps 0xFF8010 with a 0xA timer, spawns task 2 (argument 3) and resets the call
   tick. 'kept_word' word the overlay passes keep (the original's D1). */
void ending::short_steps_a_c2(uint32_t &kept_word, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &cleared_end)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
		cycles(16);
	else
	{
		game_step_c += 2u;
		game_timer_c = 0xAu;
		const uint16_t task_entry = 2u;
		const uint16_t task_arg = 3u;
		cycles(62);
		task_spawn_when_free(task_entry, task_arg, entry_offset, kept_entry);
		cycles(10);
		reset_call_tick(kept_word, cleared_end);
	}
}

/* Counts the timer (0xFF8012) down, then steps 0xFF800C and clears 0xFF8010 (Zangief's scene after the last
   fight ends with it too). */
void ending::short_steps_a_c4(void)
{
	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		game_step_c = 0u;
		cycles(32);
	}
	cycles(16);
}

/* The short ending, its second part by 0xFF8010: in region 0 with stage_aux set the script task with
   script 2 (step 4), then task 0x1A, the wait for the worker and back to step 2; step 2 goes on to the next
   game state. 'step_word' low word: the step's jump table entry, then as the step leaves it (the original's D1).
   'step_result' as the step leaves it (the original's D2). 'slept_entry' the task entry, if the task slept (the
   original's D3). */
void ending::short_steps_b(uint32_t &step_word, uint32_t &step_result, uint32_t &slept_entry)
{
	const uint16_t step = game_step_c;
	set_low_word(step_word, ending_short_steps_b_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		ending::short_steps_b_c0(step_word, step_result);
		return;
	case 2:
		ending::short_steps_b_c2();
		return;
	case 4:
		ending::short_steps_b_c4(step_word, step_result, slept_entry);
		return;
	case 6:
		ending::short_steps_b_c6();
		return;
	default:
		invalid_jump(ending_short_steps_b_table_ADDRESS + (int16_t)step_word);
	}
}

/* In region 0 with stage_aux set, goes to step 4, marks the script task running and creates it (task 0xA0,
   session_script_task_entry, argument 0x11) with script 2; otherwise steps 0xFF8010. 'task_arg' the script task's
   argument (0x11) (the original's D1). 'script_number' the script started (2) (the original's D2). */
void ending::short_steps_b_c0(uint32_t &task_arg, uint32_t &script_number)
{
	const uint8_t stage_on = stage_aux;
	cycles((stage_on == 0u) ? 22 : 20);
	if (stage_on != 0u)
	{
		const uint16_t region_now = region;
		cycles((region_now != 0u) ? 22 : 20);
		if (region_now == 0u)
		{
			game_step_c = 4u;
			script_number = 2u;
			cycles(30);
			task_arg = 0x11u;
			script_task_running = 1u;
			const uint16_t task = 0xA0u;
			cycles(50);
			task_create(task, (uint16_t)task_arg, (uint16_t)script_number, session_script_task_entry_ADDRESS, 0u);
			return;
		}
	}
	game_step_c += 2u;
	cycles(32);
}

/* Clears ending_pending and goes on to the next game state with the step words cleared. */
void ending::short_steps_b_c2(void)
{
	ending_pending = 0u;
	curr_gamestate += 2u;
	game_step_b = 0u;
	game_step_c = 0u;
	game_step_d = 0u;
	cycles(96);
}

/* Once the script task is done, steps 0xFF8010, clears worker_done and spawns task 0x1A (argument 6). 'task_arg' the
   spawned task's argument (6) (the original's D1). 'entry_offset' the task's table offset, if the task slept (the
   original's D2). 'slept_entry' the task entry, if the task slept (the original's D3). */
void ending::short_steps_b_c4(uint32_t &task_arg, uint32_t &entry_offset, uint32_t &slept_entry)
{
	const uint8_t running = script_task_running;
	cycles((running != 0u) ? 22 : 20);
	if (running != 0u)
		cycles(16);
	else
	{
		game_step_c += 2u;
		worker_done = 0u;
		const uint16_t task_entry = 0x1Au;
		task_arg = 6u;
		cycles(54);
		task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, slept_entry);
	}
}

/* Once the worker task is done, back to step 2 (0xFF8010). */
void ending::short_steps_b_c6(void)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done != 0u)
	{
		game_step_c = 2u;
		cycles(16);
	}
	cycles(16);
}

/* The credits' text start: steps ending_state's high byte, puts the first stage camera and layer 1 at (0, 0), the
   scroll at a pixel every 3 frames (every 2 with ending_aux set or ending_select_2 clear), 8 rows to a page and the
   text at its start (ending_text_ptr), then fill_setup775_c, returning its result. 'stage_camera' the first stage
   camera's address (the original's A6). */
uint32_t ending::credits_text_start(uint32_t stage_camera)
{
	uint32_t fill_tile = 0;

	AT8(ending_state, 1) += 2u;
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0u;
	layer_a_follow_mode = 0u;
	ending_scroll_timer = 3u;
	ending_scroll_rate = 3u;
	const uint8_t aux = ending_aux;
	cycles((aux != 0u) ? 150 : 148);
	if (aux == 0u)
	{
		const uint8_t select_2 = ending_select_2;
		cycles((select_2 != 0u) ? 22 : 20);
		if (select_2 == 0u)
		{
			ending_scroll_timer = 2u;
			ending_scroll_rate = 2u;
			cycles(32);
		}
	}
	else
	{
		ending_scroll_timer = 2u;
		ending_scroll_rate = 2u;
		cycles(32);
	}
	ending_page_rows = 8u;
	ending_text_ptr = ending_c_step_stage_cam0_plane_0_ending_text_ptr_ADDRESS;
	cycles(50);
	return fill_setup775_c(fill_tile);
}

/* The credits' text run: clears the scrolled flag, scrolls the text by ending_state's low byte (credits_text_scroll,
   then nothing once it is done) and puts layer 1 at the first stage camera. 'text_result' the text step's result
   (the original's D2). 'stage_camera' the first stage camera's address (the original's A6). */
uint32_t ending::credits_text_run(uint32_t text_state, uint32_t text_result, uint32_t stage_camera)
{
	ending_text_scrolled = 0u;
	const uint8_t state = ending_state;
	const uint16_t offset = ending_credits_text_run_table[state / 2u];
	cycles(64);
	switch (state)
	{
	case 0:
		text_result = ending::credits_text_scroll(text_result, stage_camera);
		break;
	case 2:
		ending::credits_text_idle();
		break;
	default:
		invalid_jump(ending_credits_text_run_table_ADDRESS + (int16_t)offset);
	}
	layer1_cam_x = stage_cam_x0;
	layer1_cam_y = stage_cam_y0;
	cycles(56);
	return text_result;
}

/* Every ending_scroll_rate frames scrolls the text up a pixel (and marks it scrolled); every 8 rows draws its next
   page (c_text_page_draw), and at the text's end ('@') steps ending_state's low byte and marks the text done.
   'stage_camera' the first stage camera's address (the original's A6). */
uint32_t ending::credits_text_scroll(uint32_t text_result, uint32_t stage_camera)
{
	uint32_t page_result = text_result;
	const uint32_t camera = stage_camera;
	const uint8_t timer = ending_scroll_timer;
	ending_scroll_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		ending_scroll_timer = ending_scroll_rate;
		stage_cam_y0--;
		ending_text_scrolled = 1u;
		const uint8_t rows = ending_page_rows;
		ending_page_rows = rows - 1u;
		cycles((rows != 1u) ? 78 : 76);
		if (rows == 1u)
		{
			ending_page_rows = 8u;
			cycles(34);
			bool more = false;
			ending::c_text_page_draw(camera, page_result, more);
			cycles(more ? 10 : 8);
			if (!more)
			{
				AS8(ending_state) += 2u;
				ending_text_done = 1u;
				cycles(32);
				ending::credits_text_idle();
				return page_result;
			}
		}
	}
	ending::credits_text_idle();
	return page_result;
}

/* Does nothing (the text done). */
void ending::credits_text_idle(void)
{
	cycles(16);
}

/* Draws the credits' next page on layer A below the first stage camera: the line at ending_c_text_page_draw_data_2
   at row 0x100, then from row 0x1F0 the text at ending_text_ptr, a letter a row down the column (tile = the letter,
   with the attribute layer_a_follow_mode), where '*' sets the attribute from the next byte, '$' draws the region's
   block (0x1C rows of two tiles), ';' the logo block (0x10 rows of three tiles, 7 rows down), '/' ends the page and
   '@' the text. p_more is false at the text's end ('@'), true otherwise; the text pointer is left past the page.
   'stage_camera' the first stage camera's address (the original's A6). 'text_result' low word: the column tile the
   page leaves (the original's D2). */
void ending::c_text_page_draw(uint32_t stage_camera, uint32_t &text_result, bool &p_more)
{
	uint32_t column_tile = 0, ignored = 0;

	uint16_t pos_x = 0x50u;
	uint32_t pos_y = (uint16_t)(0x100u + stage_cam_y0);
	cycles(46);
	uint32_t map_address = tile_slice_layer_a(pos_x, pos_y, ignored);
	uint32_t text = ending_c_text_page_draw_data_2_ADDRESS;
	cycles(26);
	ending::c_text_line_draw(map_address, text);
	pos_x = 0x50u;
	pos_y = (uint16_t)(0x1F0u + stage_cam_y0);
	cycles(46);
	map_address = tile_slice_layer_a(pos_x, pos_y, column_tile);
	text = ending_text_ptr;
	cycles(16);
	for (;;)
	{
		const uint8_t letter = mem_read8(text);
		text++;
		cycles((letter == 0x24u) ? 26 : 28);
		if (letter == '$')
		{
			uint32_t block = ending_c_text_page_draw_data_4_ADDRESS;
			const uint16_t region_now = region;
			cycles((region_now == 0u) ? 30 : 28);
			if (region_now != 0u)
			{
				block = ending_c_text_page_draw_data_5_ADDRESS;
				cycles(8);
			}
			uint16_t count = 0x1Bu;
			cycles(4);
			do
			{
				const uint16_t tile = DATA16(block);
				io_write16(map_address, tile);
				io_write16(map_address + 2u, layer_a_follow_mode);
				io_write16(map_address + 4u, tile + 0x10u);
				io_write16(map_address + 6u, layer_a_follow_mode);
				count--;
				block += 2u;
				map_address += 0x80u;
				cycles((count != 0xFFFFu) ? 106 : 110);
			} while (count != 0xFFFFu);
			cycles(10);
			break;
		}
		cycles((letter == 0x3Bu) ? 18 : 20);
		if (letter == ';')
		{
			uint32_t block = ending_c_text_page_draw_data_3_ADDRESS;
			uint16_t count = 0xFu;
			map_address += 0x380u;
			cycles(20);
			do
			{
				io_write16(map_address, DATA16(block));
				io_write16(map_address + 2u, layer_a_follow_mode);
				block += 2u;
				io_write16(map_address + 4u, DATA16(block));
				io_write16(map_address + 6u, layer_a_follow_mode);
				block += 2u;
				io_write16(map_address + 8u, DATA16(block));
				io_write16(map_address + 0xAu, layer_a_follow_mode);
				count--;
				block += 2u;
				map_address += 0x80u;
				cycles((count != 0xFFFFu) ? 162 : 166);
			} while (count != 0xFFFFu);
			cycles(10);
			break;
		}
		cycles((letter == 0x40u) ? 18 : 16);
		if (letter == '@')
		{
			ending_text_ptr = text;
			cycles(36);
			set_low_word(text_result, column_tile);
			p_more = false;
			return;
		}
		cycles((letter == 0x2Fu) ? 18 : 16);
		if (letter == '/')
			break;
		cycles((letter != 0x2Au) ? 18 : 16);
		if (letter != '*')
		{
			io_write16(map_address, (int8_t)letter);
			io_write16(map_address + 2u, layer_a_follow_mode);
			map_address += 0x80u;
			cycles(62);
			continue;
		}
		layer_a_follow_mode = (int8_t)mem_read8(text);
		text++;
		cycles(34);
	}
	ending_text_ptr = text;
	cycles(36);
	set_low_word(text_result, column_tile);
	p_more = true;
}

/* Draws the text at 'text' down the column at 'map_address' (a letter a row, attribute 0) up to its '/'. 'map_address' tile map
   address of the column, a letter a row (the original's A0). 'text' text, a letter a byte up to its '/' (the
   original's A1). */
void ending::c_text_line_draw(uint32_t map_address, uint32_t text)
{
	for (;;)
	{
		const uint8_t letter = mem_read8(text);
		text++;
		cycles((letter == 0x2Fu) ? 26 : 24);
		if (letter == '/')
			break;
		io_write16(map_address, (int8_t)letter);
		io_write16(map_address + 2u, 0u);
		map_address += 0x80u;
		cycles(58);
	}
	cycles(16);
}

/* Steps the main plane's columns (camera 0xFF8ECE) and the back plane's tiles (camera 0xFF8F4E). 'scroll_word' word
   the plane scrolls leave (the original's D1). 'scroll_scratch' scratch the plane scrolls leave (the original's D2).
   */
void ending::planes_step(uint32_t &scroll_word, uint32_t &scroll_scratch, uint32_t &rows_put)
{
	uint32_t camera = 0xFFFF8ECEu;
	cycles(26);
	plane_main_columns_step(camera, scroll_word, scroll_scratch, rows_put);
	camera = 0xFFFF8F4Eu;
	cycles(18);
	layer_b_tiles(camera, scroll_word, scroll_scratch, rows_put);
}

/* Marks the script task running and creates it (task 0xA0, session_script_task_entry) with the ending's character
   and script 'script'; returns the character. 'script' script's number (the original's D2). */
uint32_t ending::script_start(uint16_t script)
{
	const uint32_t character = ending_character;
	script_task_running = 1u;
	const uint16_t task = 0xA0u;
	cycles(62);
	task_create(task, (uint16_t)character, script, session_script_task_entry_ADDRESS, 0u);
	return character;
}
