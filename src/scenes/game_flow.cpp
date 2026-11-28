/**
 *    Name:        scenes/game_flow.cpp
 *    Description: the game task (slot 4): its scenes (the select screen, the match, the ending, the match's
 *                 end, the game over and the challenger) and the match's gamestates, from the start screen
 *                 and the VS screen to the round's opening, the fight and the round's result; and the
 *                 linked demo's round starts, channel pump, fight frame and palette rows, which the match
 *                 scene calls
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace {

/* scene_step in the game task. */
enum : uint16_t { SCENE_RESET = 0, SCENE_PLAY = 2 };

/* scene_substep in SCENE_PLAY. */
enum : uint16_t
{
	PLAY_SELECT = 0, PLAY_TO_MATCH = 2, PLAY_MATCH = 4, PLAY_ENDING = 6, PLAY_MATCH_OVER = 8, PLAY_GAME_OVER = 0xA,
	PLAY_CHALLENGER = 0xC
};

/* curr_gamestate in PLAY_MATCH. */
enum : uint16_t
{
	MATCH_RESET = 0, MATCH_START = 2, MATCH_VERSUS_SCREEN = 4, MATCH_STAGE_INTRO = 6, MATCH_ROUND_START = 8,
	MATCH_FIGHT = 0xA, MATCH_ROUND_END = 0xC, MATCH_ROUND_ADVANCE = 0xE, MATCH_ROUND_RESULT = 0x10,
	MATCH_VERSUS_OVER = 0x12
};

/* game_step_b in MATCH_START, and game_step_c in its START_SHOW and START_LEAVE. */
enum : uint16_t { START_SETUP = 0, START_SHOW = 2, START_LEAVE = 4 };
enum : uint16_t { SHOW_WAIT = 0, SHOW_CUE = 2, SHOW_HOLD = 4 };
enum : uint16_t { LEAVE_SPAWN = 0, LEAVE_WAIT = 2 };

/* game_step_b in MATCH_VERSUS_SCREEN. */
enum : uint16_t { VS_SETUP = 0, VS_SCROLL_IN = 2, VS_HOLD = 4, VS_FINISH = 6 };

/* game_step_b in MATCH_STAGE_INTRO. */
enum : uint16_t
{
	INTRO_SETUP = 0, INTRO_LOAD_GRAPHICS = 2, INTRO_TIMER_AND_OBJECTS = 4, INTRO_WAIT_CAMERA = 6,
	INTRO_SETTLE_CAMERA = 8
};

/* game_step_b in MATCH_ROUND_START (game_round_open, the linked games' too). */
enum : uint16_t
{
	OPEN_BEGIN = 0, OPEN_AKUMA_CHECK = 2, OPEN_WAIT = 4, OPEN_REGION_SCREEN = 6, OPEN_ANNOUNCE = 8,
	OPEN_ANNOUNCE_WAIT = 0xA, OPEN_ANNOUNCE_2 = 0xC, OPEN_FINISH = 0xE,
	/* the step the opening's end leaves behind, which stands until the scene moves on: the table's ninth and last
	   word (0x0098) is OPEN_WAIT's, the same code */
	OPEN_DONE = 0x10
};

/* game_step_b in MATCH_ROUND_RESULT. */
enum : uint16_t { RESULT_SPAWN = 0, RESULT_RESET = 2, RESULT_WAIT = 4 };

/* game_step_b in MATCH_VERSUS_OVER. */
enum : uint16_t
{
	VOVER_LADDER = 0, VOVER_SPAWN_WORKER = 2, VOVER_SCREEN = 4, VOVER_SCROLL_IN = 6, VOVER_COUNTDOWN = 8,
	VOVER_SPAWN_WAIT = 0xA, VOVER_LEAVE = 0xC
};

/* curr_gamestate in PLAY_MATCH_OVER. */
enum : uint16_t
{
	OVER_SPAWN_WORKER = 0, OVER_SCREEN = 2, OVER_SCROLL_IN = 4, OVER_COUNTDOWN = 6, OVER_STAGE_SCREEN = 8,
	OVER_CONTINUE_SETUP = 0xA, OVER_CONTINUE_SHOW = 0xC, OVER_CONTINUE = 0xE, OVER_MUSIC = 0x10,
	OVER_WORKER_WAIT = 0x12
};

/* curr_gamestate in PLAY_GAME_OVER. */
enum : uint16_t { GAME_OVER_START = 0, GAME_OVER_WAIT_PLAYERS = 2, GAME_OVER_SHOW = 4, GAME_OVER_LEAVE = 6 };

/* curr_gamestate in PLAY_CHALLENGER. */
enum : uint16_t { CHALLENGER_START = 0, CHALLENGER_FLASH = 2, CHALLENGER_SPAWN_WAIT = 4, CHALLENGER_SELECT = 6 };

/* The camera record layer_b_tiles and plane_b_redraw read (stage_cam_x1 and on). */
constexpr uint32_t STAGE_CAMERA = 0xFFFF8F4Eu;

/* The frame service with the hit and sprite overlays: the fight's frame when nothing slows it; hands back the word
   the frame chain carries from step to step (the original's D1). 'carried_cursor' cursor the frame chain carries
   from step to step (the original's D2). 'carried_count' count the frame chain carries from step to step (the
   original's D3). 'carried_scratch' scratch the frame chain carries from step to step (the original's D4).
   'kept_pointer' pointer the frame chain carries (shadows, objects, task ring) (the original's A4). */
uint32_t service_and_draw(uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	cycles(18);
	uint32_t carried_work = frame_service_step(carried_cursor, carried_count, carried_scratch, kept_pointer);
	cycles(20);
	strike_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
	return carried_work;
}

/* The fight's frame with no player locked: with no slowdown the full frame; in a slowdown its count (the
   KO effect allowed again at its end) and, on the frames the skip count leaves out, only the sprites (and
   the camera on stage 0xC) with frame_number held back. scene_fight_frame_step's and game_match_fight's,
   the same code in the original. 'carried_work' word the frame chain carries from step to step (the original's D1).
   'carried_cursor' cursor the frame chain carries from step to step (the original's D2). 'carried_count' count the
   frame chain carries from step to step (the original's D3). 'carried_scratch' scratch the frame chain carries from
   step to step (the original's D4). 'kept_pointer' pointer the frame chain carries (shadows, objects, task ring)
   (the original's A4). */
void fight_frame_by_slowdown(uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint8_t slowing = slowdown;
	cycles((slowing == 0u) ? 22 : 20);
	if (slowing == 0u)
	{
		carried_work = service_and_draw(carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	const uint8_t slowdown_was = slowdown;
	slowdown = slowdown_was - 1u;
	cycles((slowdown_was != 1u) ? 26 : 24);
	if (slowdown_was == 1u)
	{
		ko_effect_spawned = 0u;
		cycles(16);
	}
	const uint8_t skip_was = frame_skip_count;
	frame_skip_count = skip_was - 1u;
	cycles((skip_was != 1u) ? 26 : 24);
	if (skip_was != 1u)
	{
		const uint16_t stage = stage_number;
		cycles((stage != 0xCu) ? 26 : 24);
		if (stage == 0xCu)
		{
			cycles(20);
			overlay_announce_camera(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		}
		frame_number--;
		cycles(28);
		sprite::pass_arm_latchable(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	frame_skip_count = frame_skip_reload;
	cycles(20);
	carried_work = service_and_draw(carried_cursor, carried_count, carried_scratch, kept_pointer);
}

/* Scrolls the back layer on (layer_b_scroll_step) and draws the class-8 objects and the sprites (the
   second sprite pass): the frame of the screens after a match. 'scroll_word' word the layer scroll, object steps and
   sprite pass leave (the original's D1). 'scroll_cursor' tile cursor the layer scroll and column fill leave (the
   original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the original's D3).
   'object_scratch' scratch the class-8 objects' steps leave (the original's D4). 'sprite_cursor' pointer the object
   steps and sprite pass leave (the original's A4). */
void back_layer_scroll_and_draw(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	cycles(18);
	layer_b_scroll_step(scroll_word, scroll_cursor, scroll_scratch);
	cycles(20);
	overlay_announce_obj8(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
	cycles(12);
	overlay_announce_sprite_pass_b(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
}

}    /* namespace */

/* Steps the gamestate on and resets the match state (game_match's first gamestate; the linked games'); hands back
   the work the match reset leaves (the human bits, the random mask) (the original's D1). 'committed' value the
   stage's commit leaves (the original's D2). */
uint32_t match_state_reset_next_gamestate(uint32_t &committed)
{
	curr_gamestate += 2u;
	cycles(26);
	return match_state_reset(committed);
}

/* The linked fight's frame: with a player locked (a throw, a super's freeze), the players' step and the
   shared sprite pass; otherwise the frame by the slowdown (fight_frame_by_slowdown). 'carried_work' word the frame
   chain carries from step to step (the original's D1). 'carried_cursor' cursor the frame chain carries from step to
   step (the original's D2). 'carried_count' count the frame chain carries from step to step (the original's D3).
   'carried_scratch' scratch the frame chain carries from step to step (the original's D4). 'kept_pointer' pointer
   the frame chain carries (shadows, objects, task ring) (the original's A4). */
void scene_fight_frame_step(uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint8_t locked = players[0]->action_lock | players[1]->action_lock;
	cycles((locked != 0u) ? 34 : 32);
	if (locked != 0u)
	{
		slowdown = 0u;
		ko_effect_spawned = 0u;
		cycles(52);
		carried_work = player_step_driver(carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(20);
		kept_pointer = shadows_first();
		cycles(12);
		sprite::pass_arm_shared(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	fight_frame_by_slowdown(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
}

/* Starts the linked round: takes the slot pair the other cabinet sent on channel 1, sends this board's id
   less 0x40 back, clears the players, restores the round's winner, plays sound 0x34, sleeps 30 frames and
   loads the tiles and the brightened palettes. 'scratch' scratch the players' clear and the sound request leave;
   handed back with the brightened palette load's result (the original's D1). 'kept_pointer' pointer the players'
   clear and the sound request leave (the original's A4). */
void versus_round_start(uint32_t &scratch, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	link_ch1_full = 0u;
	slot_pair_swap = link_ch1_byte;
	link_tx_byte = link_board_id;
	link_tx_byte -= 0x40u;
	link_tx_full = 1u;
	game_step_c += 2u;
	game_step_d = 0u;
	game_timer_d = 0u;
	cycles(158);
	players_clear(scratch, kept_pointer);
	round_winner = round_winner_kept;
	cycles(46);
	sound_req_id(0x34u, scratch, kept_pan, kept_third, kept_pointer);
	cycles(22);
	task_sleep(0x1Eu);
	linked_no_damage = 0u;
	cycles(42);
	gfxram::tile_block_copy(0x1Eu);
	cycles(20);
	palette_pair_brighten_load();
	cycles(12);
	scratch = palette_pair_brighten_load_b();
}

/* Starts the next linked round: clears the players, restores the round's winner, sleeps 30 frames, adds
   the winner to the slot pair and posts it over the link, loads the tiles and the brightened palettes and
   plays sound 0x34. 'scratch' scratch the players' clear and the sound request leave; handed back with the
   brightened palette load's result (the original's D1). 'kept_pointer' pointer the players' clear and the sound
   request leave (the original's A4). */
void versus_next_round_start(uint32_t &scratch, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	game_step_d += 2u;
	cycles(34);
	players_clear(scratch, kept_pointer);
	round_winner = round_winner_kept;
	cycles(42);
	task_sleep(0x1Eu);
	linked_no_damage = 0u;
	game_timer_d = 0u;
	const uint8_t slot_pair = slot_pair_swap | round_winner;
	slot_pair_swap = slot_pair;
	cycles(86);
	net_link_post(slot_pair);
	cycles(26);
	gfxram::tile_block_copy(0x1Eu);
	cycles(20);
	palette_pair_brighten_load();
	cycles(20);
	scratch = palette_pair_brighten_load_b();
	cycles(18);
	sound_req_id(0x34u, scratch, kept_pan, kept_third, kept_pointer);
}

/* The linked game's channel pump, on the master board (link_board_id 0) only and not while
   sound_channels_ready is 0xE: pumps the channels, then takes the two-bit choice each of channels 2, 3 and
   4 has received (a byte with bit 7 set) into bits 2-3, 4-5 and 6-7 of slot_pair_swap, setting the
   channel's flag (2, 4, 8) in sound_channels_ready. 'slot_word' word whose low byte is left with the slot pair (the
   original's D1). 'received_word' word whose low word is left with the last link byte received (the original's D2). */
void link_choices_pump(uint32_t &slot_word, uint32_t &received_word, uint32_t &last_ring)
{
	uint8_t slot_pair = (uint8_t)slot_word;
	uint16_t received = (uint16_t)received_word;

	const uint8_t board_id = link_board_id;
	cycles((board_id != 0u) ? 22 : 20);
	if (board_id == 0u)
	{
		const uint8_t ready_was = sound_channels_ready;
		cycles((ready_was == 0xEu) ? 26 : 24);
		if (ready_was != 0xEu)
		{
			cycles(18);
			channel_pump(last_ring);
			uint8_t ready = sound_channels_ready;
			slot_pair = slot_pair_swap;
			const uint8_t ch2_full = link_ch2_full;
			cycles((ch2_full == 0u) ? 46 : 44);
			if (ch2_full != 0u)
			{
				set_low_byte(received, link_ch2_byte);
				cycles((received & 0x80u) == 0u ? 32 : 30);
				if ((received & 0x80u) != 0u)
				{
					received &= 3u;
					link_ch2_full = 0u;
					received = (uint8_t)((uint32_t)received << 2);
					slot_pair |= received;
					ready |= 2u;
					cycles(46);
				}
			}
			const uint8_t ch3_full = link_ch3_full;
			cycles((ch3_full == 0u) ? 22 : 20);
			if (ch3_full != 0u)
			{
				set_low_byte(received, link_ch3_byte);
				cycles((received & 0x80u) == 0u ? 32 : 30);
				if ((received & 0x80u) != 0u)
				{
					received &= 3u;
					link_ch3_full = 0u;
					received = (uint8_t)((uint32_t)received << 4);
					slot_pair |= received;
					ready |= 4u;
					cycles(50);
				}
			}
			const uint8_t ch4_full = link_ch4_full;
			cycles((ch4_full == 0u) ? 22 : 20);
			if (ch4_full != 0u)
			{
				set_low_byte(received, link_ch4_byte);
				cycles((received & 0x80u) == 0u ? 32 : 30);
				if ((received & 0x80u) != 0u)
				{
					received &= 3u;
					link_ch4_full = 0u;
					received = (uint8_t)((uint32_t)received << 6);
					slot_pair |= received;
					ready |= 8u;
					cycles(54);
				}
			}
			sound_channels_ready = ready;
			slot_pair_swap = slot_pair;
			cycles(24);
		}
	}
	cycles(16);
	set_low_byte(slot_word, slot_pair);
	set_low_word(received_word, received);
}

/* Copies 22 rows of eight longs from 0x0D3E5C into the graphics RAM from 0x900020. */
void palette_rows_copy_at_0020(void)
{
	uint32_t source = palette_fade_37_from_white_data_2_ADDRESS;
	uint32_t target = GFX_RAM_900020;
	uint16_t rows_left = 0x15u;
	uint16_t left = 0;

	cycles(32);
	do
	{
		for (int i = 0; i < 8; i++)
		{
			io_write32(target, DATA32(source));
			target += 4u;
			source += 4u;
		}
		left = rows_left - 1u;
		rows_left = left;
		cycles((left != 0xFFFFu) ? 170 : 174);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* Merges eight longs from 0x00D57C into the graphics RAM from 0x900220, keeping the bits outside
   0xFFF0FFF; hands back the count register (its low word run out to 0xFFFF). */
uint32_t palette_rows_merge_at_0220(uint32_t count)
{
	uint32_t target = 0x900220u;
	uint32_t source = 0xD57Cu;
	uint16_t left = 0;

	set_low_word(count, 7u);
	cycles(28);
	do
	{
		const uint32_t merged = (io_read32(target) & ~0xFFF0FFFu) | DATA32(source);
		io_write32(target, merged);
		target += 4u;
		left = count - 1u;
		set_low_word(count, left);
		source += 4u;
		cycles((left != 0xFFFFu) ? 64 : 68);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Slot 4's game task, created by game_start: waits for its spawn request, then each frame sets the
   heartbeat, counts frame_number, distributes the inputs, runs the scene (game_scene_step), restores the
   overlay band and sleeps (match_frame_sleep), until the test switch (outside the service mode) or, in the
   debug mode, debug switch 0x80 let go; then the scene's exit. 'start_word' the task's starting work word (the
   original's D1). 'start_cursor' the task's starting cursor (the scene exit's first argument) (the original's D2).
   'start_count' the task's starting count register (the original's D3). 'start_scratch' the task's starting scratch
   (the original's D4). */
void game_task(uint32_t start_word, uint32_t start_cursor, uint32_t start_count, uint32_t start_scratch)
{
	uint32_t carried_work = start_word;
	uint32_t carried_cursor = start_cursor;
	uint32_t carried_count = start_count;
	uint32_t carried_scratch = start_scratch;
	uint32_t kept_pointer = 0;
	uint32_t mirror_word = 0;

	cycles(22);
	spawn_request_c00_wait_busy(1u, carried_work, carried_cursor, kept_pointer);
	for (;;)
	{
		frame_heartbeat = 0xFFu;
		frame_number++;
		cycles(50);
		input_distribute();
		cycles(18);
		input_facing_mirror(mirror_word, carried_work);
		cycles(18);
		game_scene_step(mirror_word, carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(18);
		scroll1_column_restore(carried_work, carried_cursor);
		const uint8_t service = service_mode_enable;
		cycles((service != 0u) ? 22 : 20);
		if (service == 0u)
		{
			const uint8_t panel = (uint8_t)(panel_state >> 24u);
			cycles((panel & 0x40u) != 0u ? 26 : 24);
			if ((panel & 0x40u) != 0u)
				break;
		}
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 22 : 20);
		if (debug != 0u)
		{
			const uint8_t switches = debug_switches_a;
			cycles((switches & 0x80u) == 0u ? 26 : 24);
			if ((switches & 0x80u) == 0u)
				break;
		}
		/* (match_frame_sleep: the original has its own copy here) */
		cycles(18);
		match_frame_sleep();
		cycles(10);
	}
	cycles(10);
	scene_exit_start_task_e0((uint16_t)carried_cursor, carried_work, kept_pointer);
}

/* The game task's frame: its scene by scene_step (the table 0x00D698). The jump value handed on keeps the table's
   offset in its low word. 'dispatch_word' the task's mirror word, whose upper half the jump value keeps (the
   original's D0). 'carried_scratch' scratch the frame chain carries from step to step (the original's D4). */
void game_scene_step(uint32_t dispatch_word, uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &kept_third, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint16_t step = scene_step;
	const uint32_t jump = (dispatch_word & ~0xFFFFu) | game_scene_step_table[(int16_t)step / 2];

	cycles(40);
	switch (step)
	{
	case SCENE_RESET:
		game_scene_reset(fill_tile, fill_attr, kept_third, kept_pointer);
		return;
	case SCENE_PLAY:
		game_scene_play(jump, fill_tile, fill_attr, kept_third, carried_scratch, kept_pointer);
		return;
	default:
		invalid_jump(game_scene_step_table_ADDRESS + (int16_t)jump);
	}
}

/* SCENE_RESET: steps on to SCENE_PLAY, sets ending_select_1 when both players are in, sends the sound
   command and resets the world, the match's work and the difficulty. 'fill_tile' id the sound command keeps, then
   the fill's tile (the original's D1). 'fill_attr' pan the sound command keeps, then the fill's attribute (the
   original's D2). */
void game_scene_reset(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	scene_step += 2u;
	ending_select_1 = 0u;
	const uint8_t in_play = players_in_play;
	cycles((in_play != 3u) ? 58 : 56);
	if (in_play == 3u)
	{
		ending_select_1 = 1u;
		cycles(16);
	}
	cycles(18);
	sound_req_command(fill_tile, fill_attr, kept_third, kept_pointer);
	cycles(18);
	world_reset(ignored, kept_pointer);
	cycles(18);
	match_work_reset_and_difficulty();
	cycles(10);
	fill_setup76_bc(fill_tile, fill_attr);
}

/* SCENE_PLAY: its part by scene_substep (the table 0x00D6CE): the select screen, the match, the ending,
   the match's end, the game over and a challenger's interruption. 'dispatch_word' word whose upper half the jump
   value keeps (the original's D0). 'carried_work' word the frame chain carries from step to step (the original's
   D1). 'carried_cursor' cursor the frame chain carries from step to step (the original's D2). 'carried_count' count
   the frame chain carries from step to step (the original's D3). 'carried_scratch' scratch the frame chain carries
   from step to step (the original's D4). 'kept_pointer' pointer the frame chain carries (shadows, objects, task
   ring) (the original's A4). */
void game_scene_play(uint32_t dispatch_word, uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint16_t substep = scene_substep;
	const uint32_t jump = (dispatch_word & ~0xFFFFu) | game_scene_play_table[(int16_t)substep / 2];

	cycles(40);
	switch (substep)
	{
	case PLAY_SELECT:
		game_select(jump, carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case PLAY_TO_MATCH:
		game_scene_play_to_match();
		return;
	case PLAY_MATCH:
		game_match(jump, carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case PLAY_ENDING:
		game_ending(jump, carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case PLAY_MATCH_OVER:
		game_match_over(jump, carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case PLAY_GAME_OVER:
		game_over_screen(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case PLAY_CHALLENGER:
		game_challenger(jump, carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	default:
		invalid_jump(game_scene_play_table_ADDRESS + (int16_t)jump);
	}
}

/* PLAY_SELECT: the select screen, until it has finished. 'select_word' word the select screen's steps leave (the
   original's D1). 'select_scratch' scratch the select screen's steps leave (the original's D4). */
void game_select(uint32_t jump, uint32_t &select_word, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &select_scratch, uint32_t &ring)
{
	cycles(20);
	select::dispatch(jump, select_word, spawn_offset, spawn_entry, select_scratch, ring);
	const uint8_t finished = select_finished;
	cycles((finished == 0u) ? 22 : 20);
	if (finished != 0u)
	{
		scene_substep += 2u;
		cycles(16);
	}
	cycles(16);
}

/* PLAY_TO_MATCH: on to the match. */
void game_scene_play_to_match(void)
{
	scene_substep += 2u;
	cycles(32);
}

/* PLAY_MATCH: its gamestate by curr_gamestate (the table 0x00D700). 'jump_word' the gamestate table word, then the
   work the match steps leave (the original's D1). 'carried_cursor' cursor the frame chain carries from step to step
   (the original's D2). 'carried_count' count the frame chain carries from step to step (the original's D3).
   'carried_scratch' scratch the frame chain carries from step to step (the original's D4). 'kept_pointer' pointer
   the frame chain carries (shadows, objects, task ring) (the original's A4). */
void game_match(uint32_t jump, uint32_t &jump_word, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint16_t state = curr_gamestate;
	const uint32_t state_word = (jump & ~0xFFFFu) | state;

	set_low_word(jump_word, game_match_table[(int16_t)state / 2]);
	cycles(40);
	switch (state)
	{
	case MATCH_RESET:
		/* (the original has its own copy of match_state_reset_next_gamestate here) */
		jump_word = match_state_reset_next_gamestate(carried_cursor);
		return;
	case MATCH_START:
		game_match_start(state_word, jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case MATCH_VERSUS_SCREEN:
		game_match_versus_screen(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case MATCH_STAGE_INTRO:
		game_match_stage_intro(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case MATCH_ROUND_START:
		game_match_round_start(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case MATCH_FIGHT:
		game_match_fight(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case MATCH_ROUND_END:
		game_match_round_end(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case MATCH_ROUND_ADVANCE:
		game_match_round_advance(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case MATCH_ROUND_RESULT:
		game_match_round_result(jump_word, carried_cursor, carried_count, kept_pointer);
		return;
	case MATCH_VERSUS_OVER:
		game_match_versus_over(state_word, jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	default:
		invalid_jump(game_match_table_ADDRESS + (int16_t)jump_word);
	}
}

/* MATCH_START: on at once when a player has joined at the select screen; otherwise, with the buttons read
   (input_any_button_held_paid), its step by game_step_b (the table 0x00EDEA): the match's opening screen
   set up, shown and left. 'buttons_held' word the button read leaves; its upper half kept in the step's dispatch
   word (the original's D0). 'player2_input' player 2's input read, then the step's table word (the original's D1).
   'attributes' attributes the opening screen's steps and sprite pass leave (the original's D2). 'kept_pointer'
   pointer the opening screen's steps leave (its objects, the task ring) (the original's A4). */
void game_match_start(uint32_t buttons_held, uint32_t &player2_input, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint8_t joined = select_joined;
	cycles((joined != 0u) ? 22 : 20);
	if (joined != 0u)
	{
		curr_gamestate += 2u;
		select_joined = 0u;
		cycles(48);
		return;
	}
	cycles(12);
	cycles(18);
	input_any_button_held_paid(buttons_held, player2_input);
	const uint16_t step = game_step_b;
	const uint32_t step_word = (buttons_held & ~0xFFFFu) | step;
	set_low_word(player2_input, game_match_start_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case START_SETUP:
		player2_input = game_match_start_setup(step_word, attributes, tile_count, scratch, kept_pointer);
		return;
	case START_SHOW:
		game_match_start_show(player2_input, attributes, tile_count, scratch, kept_pointer);
		return;
	case START_LEAVE:
		game_match_start_leave(player2_input, attributes, tile_count, scratch, kept_pointer);
		return;
	default:
		invalid_jump(game_match_start_table_ADDRESS + (int16_t)player2_input);
	}
}

/* MATCH_VERSUS_SCREEN: with the buttons read, its step by game_step_b (the table 0x00F3EC): the VS
   screen set up, scrolled in, held and finished. 'scroll_cursor' tile cursor the layer scroll and column fill leave
   (the original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the original's D3).
   'object_scratch' scratch the class-8 objects' steps leave (the original's D4). 'sprite_cursor' pointer the object
   steps and sprite pass leave (the original's A4). */
void game_match_versus_screen(uint32_t &player2_input, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	uint32_t ignored = 0;

	cycles(12);
	cycles(18);
	input_any_button_held_paid(ignored, player2_input);
	const uint16_t step = game_step_b;
	const uint16_t jump = game_match_versus_screen_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case VS_SETUP:
		game_match_versus_screen_setup(player2_input, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case VS_SCROLL_IN:
		game_match_versus_screen_scroll_in(player2_input, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case VS_HOLD:
		game_match_versus_screen_hold(player2_input, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case VS_FINISH:
		game_match_versus_screen_finish();
		return;
	default:
		invalid_jump(game_match_versus_screen_table_ADDRESS + (int16_t)jump);
	}
}

/* MATCH_STAGE_INTRO: its step by game_step_b (the table 0x00D744): the stage set up, its graphics, the
   round timer and the stage's objects, then the camera's wait and settling. 'work' the step's table word, then the
   intro steps' work (the original's D1). 'scratch' scratch the intro steps leave (the portraits' load, the round
   timer) (the original's D2). */
void game_match_stage_intro(uint32_t &work, uint32_t &scratch, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &object)
{
	const uint16_t step = game_step_b;

	set_low_word(work, game_match_stage_intro_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case INTRO_SETUP:
		game_match_stage_intro_setup(work, scratch, object);
		return;
	case INTRO_LOAD_GRAPHICS:
		scratch = game_match_stage_intro_load_graphics(scratch);
		return;
	case INTRO_TIMER_AND_OBJECTS:
		game_match_stage_intro_timer_and_objects(work, object);
		return;
	case INTRO_WAIT_CAMERA:
		game_match_stage_intro_wait_camera(work, scratch, attr_word, left_body_offset, object);
		return;
	case INTRO_SETTLE_CAMERA:
		game_match_stage_intro_settle_camera(work, scratch, attr_word, left_body_offset, object);
		return;
	default:
		invalid_jump(game_match_stage_intro_table_ADDRESS + (int16_t)work);
	}
}

/* INTRO_SETUP: tells each player whether the other is Akuma, resets the world and sets the difficulty and
   the camera. 'work' work the world reset and the camera setup leave (the original's D1). 'scratch' scratch the
   difficulty and camera setup leaves (the original's D2). */
void game_match_stage_intro_setup(uint32_t &work, uint32_t &scratch, uint32_t &cleared_end)
{
	game_step_b += 2u;
	players[1]->opponent_akuma = players[0]->char_akuma;
	players[0]->opponent_akuma = players[1]->char_akuma;
	cycles(74);
	world_reset(work, cleared_end);
	cycles(10);
	work = match_setup_difficulty_camera(scratch);
}

/* INTRO_LOAD_GRAPHICS: the palette page, the graphics words, the stage's graphics word and both players'
   portraits. 'inner_left' count the portraits' load leaves, handed back (the original's D2). */
uint32_t game_match_stage_intro_load_graphics(uint32_t inner_left)
{
	uint32_t loaded_left = inner_left;
	uint32_t ignored = 0;

	game_step_b += 2u;
	cycles(34);
	palette_page_load();
	cycles(18);
	gfxram::words_or_f000();
	cycles(18);
	stage_gfx_word_set();
	cycles(12);
	player_colours_load(ignored, loaded_left);
	return loaded_left;
}

/* INTRO_TIMER_AND_OBJECTS: the round timer at 99 (its frames per count 0x28, 0x24 in regions 8 and 6),
   the object 0x88 and, but in the first round against the computer's Akuma, the object 0x89; then the
   stage's pool of objects. 'work' work the stage pool's allocation leaves (the original's D1). 'object' the object
   pointer: the spawned objects 0x88 and 0x89 (the original's A4). */
void game_match_stage_intro_timer_and_objects(uint32_t &work, uint32_t &object)
{
	game_step_b += 2u;
	round_timer = 0x99u;
	round_timer_div = 0x28u;
	const uint16_t region_1 = region;
	cycles((region_1 == 8u) ? 58 : 56);
	if (region_1 == 8u)
	{
		round_timer = 0x99u;
		round_timer_div = 0x24u;
		cycles(16);
	}
	else
	{
		const uint16_t region_2 = region;
		cycles((region_2 != 6u) ? 26 : 24);
		if (region_2 == 6u)
		{
			round_timer = 0x99u;
			round_timer_div = 0x24u;
			cycles(16);
		}
	}
	cycles(20);
	object = address_of(object_methods(pointer_to(object)).spawn_glide_88_pair());
	bool cpu_is_akuma = false;
	const uint16_t round = match_round;
	cycles((round != 0u) ? 22 : 20);
	if (round == 0u)
	{
		cycles(18);
		cpu_akuma_gate(cpu_is_akuma);
		cycles(cpu_is_akuma ? 10 : 8);
	}
	if (!cpu_is_akuma)
	{
		cycles(20);
		object = object_methods(pointer_to(object)).spawn_ending_intro_89();
	}
	cycles(12);
	stage_pool_objects_alloc(work, object);
}

/* INTRO_WAIT_CAMERA: the camera's step until the stage's camera is ready; then the high score table, the
   round timer and the players placed on the screen. */
void game_match_stage_intro_wait_camera(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &object)
{
	const uint8_t ready = stage_camera_ready;
	cycles((ready != 0u) ? 22 : 20);
	if (ready == 0u)
	{
		cycles(12);
		overlay_announce_camera(timer_byte, started, attr_word, left_body_offset, object);
		return;
	}
	game_step_b += 2u;
	cycles(36);
	timer_byte = high_score_table_draw(attr_word, left_body_offset, object);
	cycles(18);
	started = draw_round_timer(timer_byte, attr_word);
	cycles(10);
	players_place_on_screen();
}

/* INTRO_SETTLE_CAMERA: steps the camera until its x settles, then the match's gamestate on and the frame
   tick rate by the speed (turbo_word; with 4, Free select's, the select option's, one more outside region
   0). 'camera_word' word the camera's step leaves (the original's D1). 'camera_scratch' scratch the camera's step
   leaves (the original's D2). 'object' object pointer the camera's step leaves (the original's A4). */
void game_match_stage_intro_settle_camera(uint32_t &camera_word, uint32_t &camera_scratch, uint32_t &right_edge, uint32_t &left_body_offset, uint32_t &object)
{
	uint16_t camera_x = 0, now_x = 0;

	do
	{
		game_timer_b = screen_x;
		cycles(40);
		overlay_announce_camera(camera_word, camera_scratch, right_edge, left_body_offset, object);
		camera_x = game_timer_b;
		now_x = screen_x;
		cycles((camera_x != now_x) ? 34 : 32);
	} while (camera_x != now_x);
	curr_gamestate += 2u;
	game_step_b = 0u;
	cycles(44);
	frame_tick_enabled = 1u;
	uint16_t speed = turbo_word;
	cycles((speed != 4u) ? 54 : 52);
	if (speed == 4u)
	{
		speed = select_option;
		const uint16_t region_now = region;
		cycles((region_now == 0u) ? 34 : 32);
		if (region_now != 0u)
		{
			speed++;
			cycles(4);
		}
	}
	frame_tick_rate = game_match_stage_intro_settle_camera_frame_tick_rate[(int16_t)(speed * 2u) / 2];
	cycles(42);
}

/* MATCH_ROUND_START: the round's opening (game_round_open). 'carried_work' word the frame chain carries
   from step to step (the original's D1). 'carried_cursor' cursor the frame chain carries from step to step (the
   original's D2). 'carried_count' count the frame chain carries from step to step (the original's D3).
   'carried_scratch' scratch the frame chain carries from step to step (the original's D4). 'kept_pointer' pointer
   the frame chain carries (shadows, objects, task ring) (the original's A4). */
void game_match_round_start(uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	cycles(12);
	game_round_open(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
}

/* MATCH_FIGHT: while a challenger joins (mode_reset_gate has sent the scene to PLAY_CHALLENGER), the bars
   and the sprites only; otherwise the difficulty's time step and the round's result, and with the round
   decided the gamestate on, the round counted and its win marks drawn; else the bars and the fight's
   frame (scene_fight_frame_step's, with the locked objects' step). 'carried_work' word the frame chain carries from
   step to step (the original's D1). 'carried_cursor' cursor the frame chain carries from step to step (the
   original's D2). 'carried_count' count the frame chain carries from step to step (the original's D3).
   'carried_scratch' scratch the frame chain carries from step to step (the original's D4). 'kept_pointer' pointer
   the frame chain carries (shadows, objects, task ring) (the original's A4). */
void game_match_fight(uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	const bool none_joining = mode_reset_gate();
	cycles((!none_joining) ? 10 : 8);
	if (!none_joining)
	{
		cycles(20);
		life_bars_gate(carried_work, carried_count);
		cycles(20);
		super_bars_p1_gate(carried_work, carried_cursor, carried_count, carried_scratch);
		cycles(12);
		sprite::pass_arm_latchable(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	cycles(18);
	carried_work = difficulty_time_step(carried_work);
	cycles(20);
	resolve_round_result(carried_work, carried_cursor, carried_count);
	const uint8_t decided = round_end_suppress;
	cycles((decided != 0u) ? 22 : 20);
	if (decided != 0u)
	{
		curr_gamestate += 2u;
		match_round++;
		cycles(52);
		round_win_marks_draw();
		cycles(20);
		life_bars_gate(ignored, carried_count);
		cycles(20);
		super_bars_p1_gate(ignored, carried_cursor, carried_count, carried_scratch);
		cycles(18);
		carried_work = frame_service_step(carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	cycles(20);
	life_bars_gate(carried_work, carried_count);
	cycles(20);
	super_bars_p1_gate(carried_work, carried_cursor, carried_count, carried_scratch);
	cycles(10);
	const uint8_t locked = players[0]->action_lock | players[1]->action_lock;
	cycles((locked != 0u) ? 34 : 32);
	if (locked != 0u)
	{
		slowdown = 0u;
		ko_effect_spawned = 0u;
		cycles(52);
		carried_work = player_step_driver(carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(20);
		carried_cursor = action_lock_objects_step(carried_cursor);
		cycles(20);
		kept_pointer = shadows_first();
		cycles(12);
		sprite::pass_arm_shared(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	fight_frame_by_slowdown(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
}

/* MATCH_ROUND_END: the bars and the scene's step (frame_step_dispatch: the round's end, the time over,
   the next round or the match's end). 'carried_work' word the frame chain carries from step to step (the original's
   D1). 'carried_count' count the frame chain carries from step to step (the original's D3). 'kept_pointer' pointer
   the frame chain carries (shadows, objects, task ring) (the original's A4). */
void game_match_round_end(uint32_t &carried_work, uint32_t &text_row, uint32_t &carried_count, uint32_t &gauge_tile, uint32_t &kept_pointer)
{
	cycles(20);
	life_bars_gate(carried_work, carried_count);
	cycles(20);
	super_bars_p1_gate(carried_work, text_row, carried_count, gauge_tile);
	cycles(12);
	frame_step_dispatch(carried_work, text_row, carried_count, gauge_tile, kept_pointer);
}

/* MATCH_ROUND_ADVANCE: the next round, the difficulty's additions (presses, the count at 0x8DD8, the hit
   ratio, the round's time) and, but with two players, the difficulty moved by the round: after a draw up
   by the draws' table (0x30 from the tenth draw on); after a win, by the winner's life left, up by the
   first amount (kept in difficulty_add_result) when the winner is on saved_stage_index_p1's side, else
   down by the second. 'difficulty_work' the difficulty additions' work, then the life left or the draw's amount (the
   original's D1). 'amount_up' the amount the difficulty goes up after a win (the original's D2). 'amount_down' the
   amount the difficulty goes down after a loss (the original's D3). 'scratch' scratch the round time's addition
   leaves (the original's D4). 'kept_pointer' pointer the round's advance hands back (the original's A4). */
void game_match_round_advance(uint32_t &difficulty_work, uint32_t &amount_up, uint32_t &amount_down, uint32_t &scratch, uint32_t &kept_pointer)
{
	uint32_t strength = 0, strength_table = 0;

	cycles(20);
	kept_pointer = advance_match_round(kept_pointer);
	cycles(18);
	difficulty_work = difficulty_add_by_presses(difficulty_work);
	cycles(18);
	difficulty_work = difficulty_add_by_count_8dd8(difficulty_work);
	cycles(18);
	difficulty_add_by_hit_ratio(difficulty_work, amount_up);
	cycles(18);
	difficulty_add_by_round_time(difficulty_work, amount_up, amount_down, scratch, kept_pointer);
	cycles(10);
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 26 : 28);
	if (sides == 3u)
		cycles(16);
	else
	{
		const uint8_t winner = round_winner;
		cycles((int8_t)winner < 0 ? 22 : 24);
		if ((int8_t)winner < 0)
		{
			difficulty_work = 0x30u;
			const uint8_t draws = difficulty_draws;
			cycles((draws >= 9u) ? 42 : 40);
			if (draws < 9u)
			{
				difficulty_work = game_match_round_advance_data[(int16_t)(int8_t)draws];
				difficulty_draws++;
				cycles(34);
			}
			difficulty_level += difficulty_work;
			cycles(26);
			difficulty_range_set(strength, difficulty_work, strength_table);
		}
		else
		{
			set_low_word(difficulty_work, players[0]->life);
			uint8_t winner_index = players[0]->index;
			const uint8_t winner_again = round_winner;
			cycles((winner_again & 1u) != 0u ? 50 : 48);
			if ((winner_again & 1u) == 0u)
			{
				set_low_word(difficulty_work, players[1]->life);
				winner_index = players[1]->index;
				cycles(24);
			}
			set_low_word(amount_up, 4u);
			amount_down = 0xCu;
			cycles((uint16_t)difficulty_work >= 0x71u ? 30 : 28);
			if ((uint16_t)difficulty_work < 0x71u)
			{
				set_low_word(amount_up, 3u);
				amount_down = 9u;
				cycles((uint16_t)difficulty_work >= 0x51u ? 30 : 28);
				if ((uint16_t)difficulty_work < 0x51u)
				{
					set_low_word(amount_up, 1u);
					amount_down = 3u;
					cycles((uint16_t)difficulty_work >= 0x31u ? 34 : 32);
					if ((uint16_t)difficulty_work < 0x31u)
					{
						/* (the original sets the same amounts again) */
						set_low_word(amount_up, 1u);
						amount_down = 3u;
						cycles((uint16_t)difficulty_work >= 0x11u ? 34 : 32);
						if ((uint16_t)difficulty_work < 0x11u)
						{
							amount_up = 3u;
							amount_down = 6u;
							cycles(12);
						}
					}
				}
			}
			const uint8_t side = saved_stage_index_p1;
			cycles((winner_index == side) ? 22 : 20);
			if (winner_index == side)
			{
				difficulty_add_result = amount_up;
				difficulty_level += amount_up;
				cycles(38);
				difficulty_range_set(strength, difficulty_work, strength_table);
			}
			else
			{
				difficulty_level -= amount_down;
				amount_down = (uint16_t)(0u - amount_down);
				difficulty_add_result = amount_down;
				cycles(42);
				difficulty_range_set(strength, difficulty_work, strength_table);
			}
		}
	}
}

/* MATCH_ROUND_RESULT: its step by game_step_b (the table 0x00D906): the result task's spawn, the reset
   after it and the wait before the next round's stage intro. 'spawn_arg' the step's table word, then the steps' task
   argument or sound id (the original's D1). */
void game_match_round_result(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;

	set_low_word(spawn_arg, game_match_round_result_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case RESULT_SPAWN:
		game_match_round_result_spawn(spawn_arg, spawn_offset, spawn_entry);
		return;
	case RESULT_RESET:
		game_match_round_result_reset(spawn_arg, spawn_offset, spawn_entry, kept_pointer);
		return;
	case RESULT_WAIT:
		game_match_round_result_wait(spawn_arg, spawn_offset, spawn_entry, kept_pointer);
		return;
	default:
		invalid_jump(game_match_round_result_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* RESULT_SPAWN: spawns the task 0xC1C (argument 2) once free, spawn_busy set for its end. 'spawn_arg' the task's
   argument (2) (the original's D1). 'spawn_offset' the task table offset task_spawn_when_free leaves (the original's
   D2). 'spawn_entry' the task entry task_spawn_when_free leaves if it slept (the original's D3). */
void game_match_round_result_spawn(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry)
{
	spawn_offset = 0;

	game_step_b += 2u;
	spawn_busy = 1u;
	spawn_arg = 2u;
	cycles(56);
	task_spawn_when_free(0xC1Cu, (uint16_t)spawn_arg, spawn_offset, spawn_entry);
}

/* RESULT_RESET: once the task has ended, the sounds 0xFF01 and 0xFF03, five frames on the timer, the round
   undecided, the setup at 0x750 filled and the world reset. 'kept_id' id the sound requests keep, then the world
   reset's work (the original's D1). 'third' third word the sound requests keep (the original's D3). */
void game_match_round_result_reset(uint32_t &kept_id, uint32_t &fill_attr, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	cycles(34);
	sound_req_ff01(kept_id, fill_attr, third, kept_pointer);
	cycles(18);
	sound_req_ff03(kept_id, fill_attr, third, kept_pointer);
	game_timer_b = 5u;
	round_decided = 0u;
	cycles(50);
	fill_setup750_a(ignored, fill_attr);
	cycles(10);
	world_reset(kept_id, kept_pointer);
}

/* RESULT_WAIT: after the timer's frames, back to MATCH_STAGE_INTRO for the next round (or to the
   challenger, game_mode_reset_check). 'sound_id' the challenger's sound id (0x38) when one joins (the original's
   D1). */
void game_match_round_result_wait(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	curr_gamestate = MATCH_STAGE_INTRO;
	game_step_b = 0u;
	cycles(42);
	game_mode_reset_check(ignored, sound_id, sound_pan, third, kept_pointer, zero);
}

/* MATCH_VERSUS_OVER, the match won: its step by game_step_b (the table 0x00D96A): the ladder on (or the
   ending), the winner's screen (its worker, set up, scrolled in, counted down) and the way on to the next
   match. 'state_word' dispatch word; its upper half kept with the step (the original's D0). 'scroll_word' word the
   layer scroll, object steps and sprite pass leave (the original's D1). 'scroll_cursor' tile cursor the layer scroll
   and column fill leave (the original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the
   original's D3). */
void game_match_versus_over(uint32_t state_word, uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	const uint16_t step = game_step_b;
	const uint32_t step_word = (state_word & ~0xFFFFu) | step;

	set_low_word(scroll_word, game_match_versus_over_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case VOVER_LADDER:
		scroll_word = game_match_versus_over_ladder(scroll_word);
		return;
	case VOVER_SPAWN_WORKER:
		game_match_versus_over_spawn_worker(scroll_cursor, scroll_scratch);
		return;
	case VOVER_SCREEN:
		game_match_versus_over_screen(step_word, scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case VOVER_SCROLL_IN:
		game_match_versus_over_scroll_in(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case VOVER_COUNTDOWN:
		game_match_versus_over_countdown(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case VOVER_SPAWN_WAIT:
		scroll_word = game_match_versus_over_spawn_wait(scroll_word);
		return;
	case VOVER_LEAVE:
		game_match_versus_over_leave(scroll_word, scroll_cursor, scroll_scratch, sprite_cursor);
		return;
	default:
		invalid_jump(game_match_versus_over_table_ADDRESS + (int16_t)scroll_word);
	}
}

/* VOVER_LADDER: steps on, and but with two players the ladder on and the difficulty's random drop; then
   the next stage by the ladder; after the last (stage 0x20) the ending: its character, Akuma flag, side
   and player record from the winner's saved choices, the game cleared, the ending pending, the session
   holds released and the gamestate back to 0 for the ending's scene. 'kept_word' word handed back, or the ending's
   clear_tail result (the original's D1). */
uint32_t game_match_versus_over_ladder(uint32_t kept_word)
{
	game_step_b += 2u;
	const uint8_t sides = player_sides;
	cycles((sides == 3u) ? 42 : 40);
	if (sides != 3u)
	{
		ladder_index++;
		cycles(34);
		difficulty_random_drop();
	}
	cycles(18);
	ladder_walk_and_stage();
	const uint16_t stage = stage_number;
	cycles((stage != 0x20u) ? 26 : 24);
	if (stage != 0x20u)
	{
		cycles(16);
		return kept_word;
	}
	scene_substep += 2u;
	ending_character = saved_stage_char_p1;
	ending_aux = saved_stage_aux_p1;
	ending_side = saved_stage_index_p1;
	uint16_t ending_record = 0x844Eu;    /* (players[0]'s record, 0xFF844E; players[1]'s is 0xFF884E) */
	const uint8_t side = ending_side;
	cycles((side == 0u) ? 106 : 104);
	if (side != 0u)
	{
		ending_record = 0x884Eu;
		cycles(8);
	}
	ending_player = ending_record;
	cycles(30);
	kept_word = clear_tail();
	game_cleared = 1u;
	ending_pending = 1u;
	players[0]->session_hold = 0u;
	players[1]->session_hold = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	cycles(96);
	cycles(16);
	return kept_word;
}

namespace {

/* Steps on and spawns the worker task 0x36 (argument 2) once free, worker_done cleared for its end: the
   first step of the screens after a match, VOVER_SPAWN_WORKER and OVER_SPAWN_WORKER (each its own copy in
   the original). 'spawn_offset' low word: the task table offset task_spawn_when_free leaves (the original's D2).
   'spawn_entry' low word: the task entry task_spawn_when_free leaves if it slept (the original's D3). */
void screen_worker_spawn(uint16_t &step, uint32_t &spawn_offset, uint32_t &spawn_entry)
{
	uint32_t slept_entry = spawn_entry;
	uint32_t table_offset = 0;

	step += 2u;
	worker_done = 0u;
	cycles(58);
	task_spawn_when_free(0x36u, 2u, table_offset, slept_entry);
	set_low_word(spawn_offset, table_offset);
	set_low_word(spawn_entry, slept_entry);
}

/* Once the scene's task has ended (scene_busy), steps on with 180 frames on the timer and the Akuma
   request and the button count cleared; each frame the back layer's scroll, the class-8 objects and the
   sprites: VOVER_SCROLL_IN and OVER_SCROLL_IN (each its own copy in the original). 'scroll_word' word the layer
   scroll, object steps and sprite pass leave (the original's D1). 'scroll_cursor' tile cursor the layer scroll and
   column fill leave (the original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the
   original's D3). 'object_scratch' scratch the class-8 objects' steps leave (the original's D4). 'sprite_cursor'
   pointer the object steps and sprite pass leave (the original's A4). */
void screen_scroll_in(uint16_t &step, uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	const uint8_t busy = scene_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		step += 2u;
		game_timer_b = 0xB4u;
		akuma_request = 0u;
		button_hold_frames = 0u;
		cycles(64);
	}
	cycles(18);
	layer_b_scroll_step(scroll_word, scroll_cursor, scroll_scratch);
	cycles(20);
	overlay_announce_obj8(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
	cycles(12);
	overlay_announce_sprite_pass(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
}

}    /* namespace */

/* VOVER_SPAWN_WORKER: the worker task 0x36. 'spawn_offset' the task table offset task_spawn_when_free leaves (the
   original's D2). 'spawn_entry' the task entry task_spawn_when_free leaves if it slept (the original's D3). */
void game_match_versus_over_spawn_worker(uint32_t &spawn_offset, uint32_t &spawn_entry)
{
	screen_worker_spawn(game_step_b, spawn_offset, spawn_entry);
}

/* VOVER_SCREEN: once the worker has ended, the winner's screen: the world reset, the sound command, the
   scene 0x12's tiles, the layers and cameras, sound 0x36, the back plane, the stage objects 0x92, the
   backdrop and the ambient objects, and the task 2 (argument 2) once free. 'step_word' dispatch word handed to the
   stage tiles' load (the original's D0). 'task_arg' the spawned task's argument (2) on the way out (the original's
   D1). 'entry_offset' pan the sound requests keep, then the task table offset the spawn leaves (the original's D2).
   'kept_entry' third word the sound requests keep, then the task entry the spawn leaves (the original's D3).
   'object_scratch' scratch whose low word the backdrop's setup leaves (the original's D4). 'object' object pointer:
   the stage objects 0x92 and the backdrop's (the original's A4). */
void game_match_versus_over_screen(uint32_t step_word, uint32_t &task_arg, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &object_scratch, uint32_t &object)
{
	uint32_t work = 0, backdrop_scratch = 0, ignored = 0;

	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 24);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	cycles(34);
	world_reset(work, object);
	cycles(18);
	sound_req_command(work, entry_offset, kept_entry, object);
	scroll_tiles_scene = 0x12u;
	cycles(36);
	stage_tiles_load(step_word);
	cycles(20);
	work = scroll_tiles_scene_layer_a(work);
	cycles(18);
	gfxram::words_or_f000();
	round_decided = 0u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0u;
	cps_layer_ctrl = 0x9C0u;
	obj_pri = 0x4650u;
	put_bank = 0xE000u;
	cycles(154);
	sound_req_id(0x36u, work, entry_offset, kept_entry, object);
	stage_cam_x1 = 0x20u;
	stage_cam_y1 = 0u;
	cycles(60);
	plane_b_redraw(pointer_to(STAGE_CAMERA), work, kept_entry, ignored);
	stage_object_tile_bank = 0xA000u;
	cycles(36);
	object = address_of(object_methods(pointer_to(object)).stage_objects_92_spawn());
	cycles(20);
	stage_backdrop_setup(work, entry_offset, kept_entry, backdrop_scratch, object);
	cycles(20);
	kept_entry = stage_ambient_spawn(kept_entry);
	task_arg = 2u;
	cycles(22);
	task_spawn_when_free(2u, (uint16_t)task_arg, entry_offset, kept_entry);
	set_low_word(object_scratch, backdrop_scratch);
}

/* VOVER_SCROLL_IN: the screen scrolled in until its task ends. */
void game_match_versus_over_scroll_in(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	screen_scroll_in(game_step_b, scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
}

/* VOVER_COUNTDOWN: counts the frames the winner (by saved_stage_index_p1) holds a button; while the timer
   runs, with a challenger joining the scroll, a spin delay and the objects and sprites, else the Akuma
   request cleared and the sprites only; at its end, with the button held 120 frames or more the Akuma
   request set, the dynamic tasks killed and the task 0xC1C (argument 1) posted. 'scroll_word' word the layer scroll,
   object steps and sprite pass leave (the original's D1). 'scroll_cursor' tile cursor the layer scroll and column
   fill leave (the original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the original's
   D3). 'object_scratch' scratch the class-8 objects' steps leave (the original's D4). 'sprite_cursor' pointer the
   object steps and sprite pass leave (the original's A4). */
void game_match_versus_over_countdown(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	uint32_t ignored = 0;

	uint16_t input = players[0]->curr_input;
	const uint8_t winner_side = saved_stage_index_p1;
	cycles((winner_side == 0u) ? 34 : 32);
	if (winner_side != 0u)
	{
		input = players[1]->curr_input;
		cycles(12);
	}
	set_low_byte(scroll_word, button_hold_frames);
	button_hold_frames = 0u;
	const uint16_t buttons = input & 0x770u;
	cycles((buttons == 0u) ? 46 : 44);
	if (buttons != 0u)
	{
		set_low_byte(scroll_word, scroll_word + 1u);
		button_hold_frames = scroll_word;
		cycles(16);
	}
	cycles(18);
	input_any_button_held_paid(ignored, scroll_word);
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(18);
		const bool none_joining = mode_reset_gate();
		cycles(none_joining ? 10 : 8);
		if (!none_joining)
		{
			akuma_request = 0u;
			cycles(34);
			const uint32_t tail_word = clear_tail();
			cycles(12);
			scroll_word = tail_word;
			sprite::pass_arm_latchable(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
			return;
		}
		cycles(18);
		layer_b_scroll_step(scroll_word, scroll_cursor, scroll_scratch);
		cycles(18);
		scroll_word = spin_delay(scroll_word);
		cycles(20);
		overlay_announce_obj8(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		cycles(12);
		overlay_announce_sprite_pass(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	}
	const uint8_t held = button_hold_frames;
	cycles((held < 0x78u) ? 26 : 24);
	if (held >= 0x78u)
	{
		akuma_request = 1u;
		cycles(16);
	}
	game_step_b += 2u;
	cycles(34);
	task_kill_dynamic(sprite_cursor);
	spawn_busy = 1u;
	const uint32_t task_arg = 1u;
	cycles(38);
	spawn_request_post(0xC1Cu, (uint16_t)task_arg, scroll_cursor, sprite_cursor);
	scroll_word = task_arg;
}

/* VOVER_SPAWN_WAIT: with the buttons read, once the task 0xC1C has ended steps on with five frames on the
   timer and the turbo mode off. 'player2_input' player 2's input read, handed back (the original's D1). */
uint32_t game_match_versus_over_spawn_wait(uint32_t player2_input)
{
	uint32_t second_input = player2_input;
	uint32_t ignored = 0;

	cycles(18);
	input_any_button_held_paid(ignored, second_input);
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		game_step_b += 2u;
		game_timer_b = 5u;
		turbo_mode = 0u;
		cycles(48);
	}
	cycles(16);
	return second_input;
}

/* VOVER_LEAVE: while the timer runs, the challenger's check (game_mode_reset_check); at its end the next
   match (MATCH_RESET) with the world reset. 'sound_id' the challenger's sound id (0x38) when one joins, then the
   world reset's work (the original's D1). */
void game_match_versus_over_leave(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(10);
		game_mode_reset_check(ignored, sound_id, sound_pan, third, kept_pointer, zero);
		return;
	}
	curr_gamestate = MATCH_RESET;
	game_step_b = 0u;
	cycles(42);
	world_reset(sound_id, kept_pointer);
}

/* Moves the stage camera's x on by two (back by two, with the follow mode 0xC, when the loser is on side
   1: saved_stage_index_p2) and its y down by one, then redraws the back layer (layer_b_tiles). 'phase_word' word
   whose low byte the back layer's column and row phases pass through (the original's D1). 'rows_done' rows the back
   layer's redraw has put (the original's D2). */
void layer_b_scroll_step(uint32_t &phase_word, uint32_t &rows_done, uint32_t &rows_put)
{
	layer_b_follow_mode = 4u;
	stage_cam_x1 += 2u;
	const uint8_t loser_side = saved_stage_index_p2;
	cycles((loser_side == 0u) ? 62 : 60);
	if (loser_side != 0u)
	{
		layer_b_follow_mode = 0xCu;
		stage_cam_x1 -= 4u;
		cycles(32);
	}
	layer_b_follow_mode_y = 0u;
	stage_cam_y1++;
	cycles(44);
	layer_b_tiles(STAGE_CAMERA, phase_word, rows_done, rows_put);
}

/* A fixed spin delay (0x801 turns of a DBRA loop). 'kept_word' word handed back unchanged (the original's D1). */
uint32_t spin_delay(uint32_t kept_word)
{
	uint16_t count = 0x800u;
	uint16_t left = 0;

	cycles(8);
	do
	{
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 14 : 18);
	} while (left != 0xFFFFu);
	cycles(16);
	return kept_word;
}

/* PLAY_ENDING: the ending (ending::driver). 'work' work the ending's steps leave (the original's D1). 'scratch'
   scratch the ending's steps leave (the original's D2). */
void game_ending(uint32_t jump, uint32_t &work, uint32_t &scratch, uint32_t &slept_entry, uint32_t &sprite_leftover, uint32_t &task_cursor)
{
	cycles(12);
	ending::driver(jump, work, scratch, slept_entry, sprite_leftover, task_cursor);
}

/* PLAY_MATCH_OVER, the match lost (or a versus match over): its gamestate by curr_gamestate (the table
   0x00DBAE): the winner's screen (its worker, set up, scrolled in, counted down), the stage screen, the
   continue and the way on to the challenger's select. 'scroll_word' word the layer scroll, object steps and sprite
   pass leave (the original's D1). 'scroll_cursor' tile cursor the layer scroll and column fill leave (the original's
   D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the original's D3). 'sprite_cursor' pointer
   the object steps and sprite pass leave (the original's A4). */
void game_match_over(uint32_t jump, uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	const uint16_t state = curr_gamestate;
	const uint32_t state_word = (jump & ~0xFFFFu) | state;

	set_low_word(scroll_word, game_match_over_table[(int16_t)state / 2]);
	cycles(40);
	switch (state)
	{
	case OVER_SPAWN_WORKER:
		game_match_over_spawn_worker(scroll_cursor, scroll_scratch);
		return;
	case OVER_SCREEN:
		game_match_over_screen(state_word, scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_SCROLL_IN:
		game_match_over_scroll_in(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_COUNTDOWN:
		game_match_over_countdown(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_STAGE_SCREEN:
		game_match_over_stage_screen(state_word, scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_CONTINUE_SETUP:
		game_match_over_continue_setup(state_word, scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_CONTINUE_SHOW:
		game_match_over_continue_show(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_CONTINUE:
		game_match_over_continue(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_MUSIC:
		game_match_over_music(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	case OVER_WORKER_WAIT:
		game_match_over_worker_wait();
		return;
	default:
		invalid_jump(game_match_over_table_ADDRESS + (int16_t)scroll_word);
	}
}

namespace {

/* The two players' records, as the original addresses them here. */
constexpr uint32_t PLAYER_1_RECORD = 0xFFFF844Eu;
constexpr uint32_t PLAYER_2_RECORD = 0xFFFF884Eu;

}    /* namespace */

/* OVER_SPAWN_WORKER: the worker task 0x36. 'spawn_offset' the task table offset task_spawn_when_free leaves (the
   original's D2). 'spawn_entry' the task entry task_spawn_when_free leaves if it slept (the original's D3). */
void game_match_over_spawn_worker(uint32_t &spawn_offset, uint32_t &spawn_entry)
{
	screen_worker_spawn(curr_gamestate, spawn_offset, spawn_entry);
}

/* OVER_SCREEN: once the worker has ended, the sound command, the world reset, the scene 0x12's tiles and
   the layers; after a draw game straight to the continue (OVER_CONTINUE_SETUP, the session holds released;
   with no continues the stage screen's set up at once); otherwise the winner's screen: the back plane, the
   stage objects 0x92, the backdrop and the ambient objects, the task 2 (argument 2) once free and sound
   0x36. 'state_word' dispatch word handed to the stage tiles' load (the original's D0). 'work' id the sound requests
   keep, then the screen's work and the task's argument (2) (the original's D1). 'entry_offset' pan the sound
   requests keep, then the task table offset the spawn leaves (the original's D2). 'kept_entry' third word the sound
   requests keep, then the task entry the spawn leaves (the original's D3). 'object_scratch' scratch whose low word
   the backdrop's setup leaves (the original's D4). 'object' object pointer: the stage objects 0x92 and the
   backdrop's (the original's A4). */
void game_match_over_screen(uint32_t state_word, uint32_t &work, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &object_scratch, uint32_t &object)
{
	uint32_t backdrop_scratch = 0, ignored = 0;

	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 24);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	cycles(34);
	sound_req_command(work, entry_offset, kept_entry, object);
	cycles(18);
	world_reset(work, object);
	scroll_tiles_scene = 0x12u;
	cycles(36);
	work = scroll_tiles_scene_layer_a(work);
	cycles(20);
	stage_tiles_load(state_word);
	cycles(18);
	gfxram::words_or_f000();
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	layer1_cam_x = 0u;
	layer1_cam_x = 0u;    /* (the original clears layer1_cam_x twice, not layer1_cam_y) */
	screen_x = 0u;
	screen_y = 0u;
	cps_layer_ctrl = 0x9C0u;
	obj_pri = 0x4650u;
	put_bank = 0xE000u;
	const uint8_t draw = draw_game;
	cycles((draw != 0u) ? 146 : 144);
	if (draw != 0u)
	{
		curr_gamestate = OVER_CONTINUE_SETUP;
		const uint32_t zero_word = 0u;
		players[0]->session_hold = 0u;
		players[1]->session_hold = 0u;
		const uint8_t can_continue = continue_enable;
		cycles((can_continue == 0u) ? 66 : 68);
		if (can_continue == 0u)
		{
			game_stage_screen_setup(zero_word, work, entry_offset, kept_entry, object_scratch, object);
			return;
		}
		cycles(16);
		return;
	}
	round_decided = 0u;
	turbo_mode = 0u;
	stage_cam_x1 = 0x20u;
	stage_cam_y1 = 0u;
	cycles(92);
	plane_b_redraw(pointer_to(STAGE_CAMERA), work, kept_entry, ignored);
	stage_object_tile_bank = 0xA000u;
	cycles(36);
	object = address_of(object_methods(pointer_to(object)).stage_objects_92_spawn());
	cycles(20);
	stage_backdrop_setup(work, entry_offset, kept_entry, backdrop_scratch, object);
	cycles(20);
	kept_entry = stage_ambient_spawn(kept_entry);
	work = 2u;
	cycles(30);
	task_spawn_when_free(2u, (uint16_t)work, entry_offset, kept_entry);
	cycles(18);
	sound_req_id(0x36u, work, entry_offset, kept_entry, object);
	set_low_word(object_scratch, backdrop_scratch);
}

/* OVER_SCROLL_IN: the screen scrolled in until its task ends. */
void game_match_over_scroll_in(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	screen_scroll_in(curr_gamestate, scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
}

/* OVER_COUNTDOWN: with the buttons read, while the timer runs: when the winner's side (by the loser's,
   saved_stage_index_p2) is joining, the loser's session hold released, the winner's side for the stage
   screen and on to the challenger (PLAY_CHALLENGER at CHALLENGER_SPAWN_WAIT, its task posted and waited
   for); else with a challenger joining the sprites only, or the scroll, a spin delay and the objects and
   sprites. At the timer's end, the Akuma request when the winner is the computer's Akuma, the gamestate
   on, the turbo mode off and the task 0xC1C (argument 2) posted. 'scroll_word' word the layer scroll, object steps
   and sprite pass leave (the original's D1). 'scroll_cursor' tile cursor the layer scroll and column fill leave (the
   original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the original's D3).
   'object_scratch' scratch the class-8 objects' steps leave (the original's D4). 'sprite_cursor' pointer the object
   steps and sprite pass leave (the original's A4). */
void game_match_over_countdown(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	uint32_t ignored = 0;

	cycles(18);
	input_any_button_held_paid(ignored, scroll_word);
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		const uint8_t winner_human = saved_stage_side_p1;
		cycles((winner_human != 0u) ? 22 : 20);
		if (winner_human == 0u)
		{
			const uint8_t winner_akuma = saved_stage_aux_p1;
			cycles((winner_akuma == 0u) ? 22 : 20);
			if (winner_akuma != 0u)
			{
				akuma_request = 1u;
				cycles(16);
			}
		}
		curr_gamestate += 2u;
		turbo_mode = 0u;
		cycles(50);
		task_kill_dynamic(sprite_cursor);
		spawn_busy = 1u;
		scroll_word = 2u;
		cycles(46);
		spawn_request_post(0xC1Cu, (uint16_t)scroll_word, scroll_cursor, sprite_cursor);
		cycles(12);
		sprite::pass_arm_latchable(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	}
	ram_ptr<struct player> winner = pointer_to(PLAYER_2_RECORD);
	ram_ptr<struct player> loser = pointer_to(PLAYER_1_RECORD);
	const uint8_t loser_side = saved_stage_index_p2;
	cycles((loser_side == 0u) ? 38 : 36);
	if (loser_side != 0u)
	{
		winner = pointer_to(PLAYER_1_RECORD);
		loser = pointer_to(PLAYER_2_RECORD);
		cycles(16);
	}
	const uint8_t index = winner->index;
	const uint8_t joining = players_joining;
	const uint8_t side_bit = shl32(1u, (int)(index & 7u));
	cycles((joining & side_bit) == 0u ? 34 : 32);
	if ((joining & side_bit) == 0u)
	{
		cycles(18);
		const bool none_joining = mode_reset_gate();
		cycles(none_joining ? 10 : 8);
		if (!none_joining)
		{
			cycles(18);
			scroll_word = clear_tail();
			cycles(12);
			sprite::pass_arm_latchable(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
			return;
		}
		cycles(18);
		layer_b_scroll_step(scroll_word, scroll_cursor, scroll_scratch);
		cycles(18);
		scroll_word = spin_delay(scroll_word);
		cycles(20);
		overlay_announce_obj8(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		cycles(12);
		overlay_announce_sprite_pass(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	}
	loser->session_hold = 0u;
	stage_screen_side = index;
	cycles(46);
	scroll_word = spawn_queue_reset();
	cycles(18);
	task_kill_dynamic(sprite_cursor);
	cycles(18);
	spawn_request_and_wait(scroll_word, scroll_cursor, sprite_cursor);
	scene_substep = PLAY_CHALLENGER;
	curr_gamestate = CHALLENGER_SPAWN_WAIT;
	game_step_b = 0u;
	cycles(60);
	sprite::pass_arm_latchable(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
}

/* OVER_STAGE_SCREEN: once the task 0xC1C has ended, the world reset, the loser's session hold released,
   the loser's side for the stage screen and, with no continues, the stage screen's set up. 'state_word' dispatch
   word; its low byte set to the loser's side (the original's D0). 'work' work the world reset and the stage screen's
   setup leave (the original's D1). 'entry_offset' task table offset the stage screen's setup leaves (the original's
   D2). 'kept_entry' task entry the stage screen's setup leaves (the original's D3). 'object_scratch' scratch the
   stage screen's back plane leaves (the original's D4). */
void game_match_over_stage_screen(uint32_t state_word, uint32_t &work, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &object_scratch, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		curr_gamestate += 2u;
		cycles(34);
		world_reset(work, cleared_end);
		ram_ptr<struct player> loser = pointer_to(PLAYER_1_RECORD);
		const uint8_t loser_side = saved_stage_index_p2;
		set_low_byte(state_word, loser_side);
		cycles((loser_side == 0u) ? 30 : 28);
		if (loser_side != 0u)
		{
			loser = pointer_to(PLAYER_2_RECORD);
			cycles(8);
		}
		loser->session_hold = 0u;
		stage_screen_side = state_word;
		const uint8_t can_continue = continue_enable;
		cycles((can_continue == 0u) ? 50 : 48);
		if (can_continue == 0u)
		{
			game_stage_screen_setup(state_word, work, entry_offset, kept_entry, object_scratch, cleared_end);
			return;
		}
	}
	cycles(16);
}

/* The way to the game over: the substep on (PLAY_GAME_OVER) and its gamestate cleared; unless a challenger
   joins (game_mode_reset_check), the scene 0x12's tiles, the joins closed, the layers, the back plane, the
   stage's objects, the task 2 (argument 2) once free and sound 0x37. 'state_word' dispatch word handed to the
   challenger's check and the stage tiles' load (the original's D0). 'work' the sound id kept, the tiles' dispatch
   word, then the task's argument (2) (the original's D1). 'entry_offset' pan the sound requests keep, then the task
   table offset the spawn leaves (the original's D2). 'kept_entry' third word the sound requests keep, then the task
   entry the spawn leaves (the original's D3). 'object_scratch' scratch whose low word the back plane's redraw leaves
   (the original's D4). 'object' object pointer the stage's objects setup leaves (the original's A4). */
void game_stage_screen_setup(uint32_t state_word, uint32_t &work, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &object_scratch, uint32_t &object)
{
	bool zero = false;
	uint32_t plane_count = 0, ignored = 0;

	scene_substep += 2u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	cycles(66);
	game_mode_reset_check(state_word, work, entry_offset, kept_entry, object, zero);
	cycles((!zero) ? 10 : 8);
	if (!zero)
	{
		cycles(16);
		return;
	}
	scroll_tiles_scene = 0x12u;
	cycles(36);
	scroll_tiles_scene_layer_a(work);
	cycles(20);
	stage_tiles_load(state_word);
	joins_closed = 1u;
	cps_layer_ctrl = 0x9C0u;
	obj_pri = 0x4650u;
	put_bank = 0xE000u;
	stage_cam_x1 = 0x20u;
	stage_cam_y1 = 0u;
	cycles(124);
	plane_b_redraw(pointer_to(STAGE_CAMERA), ignored, kept_entry, plane_count);
	cycles(20);
	game_stage_objects_setup(entry_offset, kept_entry, object);
	work = 2u;
	cycles(30);
	task_spawn_when_free(2u, (uint16_t)work, entry_offset, kept_entry);
	cycles(18);
	sound_req_id(0x37u, work, entry_offset, kept_entry, object);
	set_low_word(object_scratch, plane_count);
}

/* OVER_CONTINUE_SETUP: once the stage screen's side has a continue pending, the continue screen: the scene
   0x12's tiles, the turbo mode off, the layers, eight frames on the timer, the continue object (0x1B), the
   back plane, the stage's palette objects, in region 0 below stage variant 0xA a random stage script, the
   task 2 (argument 2) once free, the first frame and sound 0x37. 'state_word' dispatch word handed to the stage
   tiles' load (the original's D0). 'scroll_word' the task's argument (2), then the word the scroll, object steps and
   sprite pass leave (the original's D1). 'scroll_cursor' the stage screen's side in its low byte, then the cursor
   the setup and scroll leave (the original's D2). 'scroll_scratch' scratch the back plane, the setup and the scroll
   leave (the original's D3). 'object_scratch' scratch the back plane and the class-8 objects' steps leave (the
   original's D4). 'p_object' the continue object, as the allocation leaves it (the original's A4). */
void game_match_over_continue_setup(uint32_t state_word, uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, ram_ref<struct object> p_object)
{
	bool zero = false;
	uint32_t plane_page = 0, ignored = 0;

	set_low_byte(scroll_cursor, stage_screen_side);
	const uint8_t pending = continue_pending;
	const uint8_t side_bit = shl32(1u, (int)(scroll_cursor & 7u));
	cycles((pending & side_bit) == 0u ? 34 : 36);
	if ((pending & side_bit) == 0u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	scroll_tiles_scene = 0x12u;
	cycles(52);
	scroll_tiles_scene_layer_a(scroll_word);
	cycles(20);
	stage_tiles_load(state_word);
	turbo_mode = 0u;
	cps_layer_ctrl = 0x9C0u;
	obj_pri = 0x4650u;
	put_bank = 0xE000u;
	curr_gamestate_timer = 8u;
	cycles(98);
	obj8_alloc(ignored, p_object.address, zero);
	/* (the original fills the object in whether or not one was free) */
	p_object->active = 1u;
	p_object->obj_type = OBJ_CONTINUE_OBJ_1B;
	p_object->plane_sel = 0u;
	stage_cam_x1 = 0x20u;
	stage_cam_y1 = 0u;
	cycles(108);
	plane_b_redraw(pointer_to(STAGE_CAMERA), plane_page, scroll_scratch, object_scratch);
	cycles(20);
	stage_palette_objects_setup(scroll_cursor, scroll_scratch, p_object);
	const uint8_t variant = stage_variant;
	cycles((variant >= 0xAu) ? 26 : 24);
	if (variant < 0xAu)
	{
		const uint16_t region_now = region;
		cycles((region_now != 0u) ? 22 : 20);
		if (region_now == 0u)
		{
			stage_script_active = 1u;
			cycles(44);
			stage_script_random_pick(plane_page);
		}
	}
	scroll_word = 2u;
	cycles(30);
	task_spawn_when_free(2u, (uint16_t)scroll_word, scroll_cursor, scroll_scratch);
	cycles(18);
	layer_b_scroll_step(scroll_word, scroll_cursor, scroll_scratch);
	cycles(20);
	overlay_announce_obj8(scroll_word, scroll_cursor, scroll_scratch, object_scratch, p_object.address);
	cycles(20);
	overlay_announce_sprite_pass_b(scroll_word, scroll_cursor, scroll_scratch, object_scratch, p_object.address);
	cycles(18);
	sound_req_id(0x37u, scroll_word, scroll_cursor, scroll_scratch, p_object.address);
}

/* OVER_CONTINUE_SHOW: the screen for the timer's eight frames, then on with the round undecided. 'scroll_word' word
   the layer scroll, object steps and sprite pass leave (the original's D1). 'scroll_cursor' tile cursor the layer
   scroll and column fill leave (the original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave
   (the original's D3). 'object_scratch' scratch the class-8 objects' steps leave (the original's D4).
   'sprite_cursor' pointer the object steps and sprite pass leave (the original's A4). */
void game_match_over_continue_show(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	const uint16_t timer = curr_gamestate_timer;
	curr_gamestate_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 28);
	if (timer == 1u)
	{
		curr_gamestate += 2u;
		round_decided = 0u;
		cycles(48);
		return;
	}
	back_layer_scroll_and_draw(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
}

/* OVER_CONTINUE: the stage screen's player (by stage_screen_side) continues or not. With a continue
   pending, the screen until a player joins; without, when the player restores its saved character the
   stage's music and on (64 frames on the timer), else until a player joins the game over (PLAY_GAME_OVER,
   joins closed, the stage owner's voice: 0x15E for Akuma). A player joining: the spawn queue reset, the
   dynamic tasks killed, the task 0x36 posted and waited for and on to the challenger (PLAY_CHALLENGER at
   CHALLENGER_SPAWN_WAIT). 'scroll_word' word the sound requests, the scroll and sprite pass leave (the original's
   D1). 'scroll_cursor' the stage screen's side in its low byte, then the cursor the scroll leaves (the original's
   D2). 'object_scratch' scratch the class-8 objects' steps leave (the original's D4). 'sprite_cursor' pointer the
   object steps, sprite pass and task posts leave (the original's A4). */
void game_match_over_continue(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &third, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	uint32_t ignored = 0;

	ram_ptr<struct player> player = pointer_to(PLAYER_1_RECORD);
	const uint8_t side = stage_screen_side;
	set_low_byte(scroll_cursor, side);
	cycles((side == 0u) ? 30 : 28);
	if (side != 0u)
	{
		player = pointer_to(PLAYER_2_RECORD);
		cycles(8);
	}
	const uint8_t pending = continue_pending;
	cycles((pending != 0u) ? 22 : 20);
	if (pending != 0u)
	{
		const uint8_t joining = players_joining;
		cycles((joining == 0u) ? 22 : 20);
		if (joining == 0u)
		{
			back_layer_scroll_and_draw(scroll_word, scroll_cursor, third, object_scratch, sprite_cursor);
			return;
		}
	}
	else
	{
		const uint8_t restore_saved_char = player->restore_saved_char;
		cycles((restore_saved_char != 0u) ? 22 : 20);
		if (restore_saved_char != 0u)
		{
			curr_gamestate += 2u;
			game_timer_b = 0x40u;
			cycles(50);
			game_stage_music_post(scroll_word, scroll_cursor, third, sprite_cursor);
			cycles(10);
			back_layer_scroll_and_draw(scroll_word, scroll_cursor, third, object_scratch, sprite_cursor);
			return;
		}
		const uint8_t joining = players_joining;
		cycles((joining != 0u) ? 22 : 20);
		if (joining == 0u)
		{
			scene_substep += 2u;
			curr_gamestate = 0u;
			game_step_b = 0u;
			joins_closed = 1u;
			cycles(82);
			sound_req_save(scroll_word, scroll_cursor, third, 0u, sprite_cursor);
			uint16_t sound_id = game_match_over_continue_data[stage_owner_char];
			const uint8_t akuma = stage_aux;
			cycles((akuma == 0u) ? 56 : 54);
			if (akuma != 0u)
			{
				sound_id = 0x15Eu;
				cycles(8);
			}
			cycles(34);
			sound_req_post(sound_id, 0x71000u, 0u, sprite_cursor);
			cycles(18);
			sound_request_restore(scroll_word, scroll_cursor, third, ignored, sprite_cursor);
			cycles(10);
			back_layer_scroll_and_draw(scroll_word, scroll_cursor, third, object_scratch, sprite_cursor);
			return;
		}
	}
	cycles(18);
	scroll_word = spawn_queue_reset();
	cycles(18);
	task_kill_dynamic(sprite_cursor);
	cycles(18);
	spawn_request_36_wait(scroll_cursor, sprite_cursor);
	cycles(10);
	scene_substep = PLAY_CHALLENGER;
	curr_gamestate = CHALLENGER_SPAWN_WAIT;
	game_step_b = 0u;
	cycles(64);
}

/* Posts the stage's music (the table 0x00DFA6 by the stage owner's character; 0x16D for Akuma), the sound
   requests saved around it. 'kept_id' id the sound requests save and restore (the original's D1). 'kept_third' third
   word the sound request leaves (0) (the original's D3). 'kept_pointer' pointer the sound requests keep (the
   original's A4). */
void game_stage_music_post(uint32_t &kept_id, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	sound_req_save(kept_id, sound_pan, kept_third, 0u, kept_pointer);
	uint16_t sound_id = game_stage_music_post_data[stage_owner_char];
	const uint8_t akuma = stage_aux;
	cycles((akuma == 0u) ? 56 : 54);
	if (akuma != 0u)
	{
		sound_id = 0x16Du;
		cycles(8);
	}
	const uint32_t third = 0u;
	cycles(34);
	sound_req_post(sound_id, 0x71000u, third, kept_pointer);
	cycles(10);
	kept_third = third;
	sound_request_restore(kept_id, sound_pan, kept_third, ignored, kept_pointer);
}

/* OVER_MUSIC: the screen for the timer's frames, then on with the worker task 0x36 (argument 2) posted.
   'scroll_word' word the scroll and sprite pass leave, then the task's argument (2) (the original's D1).
   'scroll_scratch' scratch the layer scroll and object steps leave (the original's D3). 'object_scratch' scratch the
   class-8 objects' steps leave (the original's D4). */
void game_match_over_music(uint32_t &scroll_word, uint32_t &new_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &ring_base)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		back_layer_scroll_and_draw(scroll_word, new_cursor, scroll_scratch, object_scratch, ring_base);
		return;
	}
	curr_gamestate += 2u;
	worker_done = 0u;
	set_low_word(scroll_word, 2u);
	cycles(58);
	spawn_request_post(0x36u, (uint16_t)scroll_word, new_cursor, ring_base);
}

/* OVER_WORKER_WAIT: once the worker has ended, on to the challenger's select (PLAY_CHALLENGER at
   CHALLENGER_SPAWN_WAIT). */
void game_match_over_worker_wait(void)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done != 0u)
	{
		scene_substep = PLAY_CHALLENGER;
		curr_gamestate = CHALLENGER_SPAWN_WAIT;
		game_step_b = 0u;
		cycles(48);
	}
	cycles(16);
}

/* PLAY_GAME_OVER: its gamestate by curr_gamestate (the table 0x00E012): the game over's route set, the
   players' wait, the GAME OVER list and the way back to the attract (match_scene::task_b); each frame the
   class-8 objects and the sprites. 'origin_y' word the sprite pass leaves (its upper half the state's table word's)
   (the original's D1). 'attributes' attributes the steps and the sprite pass leave (the original's D2). 'tile_count'
   count the steps and the sprite pass leave (the original's D3). 'scratch' scratch the objects and sprite pass leave
   (the original's D4). 'queue_stack' pointer the steps, the object steps and sprite pass leave (the original's A4). */
void game_over_screen(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	const uint16_t state = curr_gamestate;
	uint32_t work = (origin_y & ~0xFFFFu) | game_over_screen_table[(int16_t)state / 2];
	cycles(48);
	switch (state)
	{
	case GAME_OVER_START:
		game_over_screen_start();
		break;
	case GAME_OVER_WAIT_PLAYERS:
		game_over_screen_wait_players();
		break;
	case GAME_OVER_SHOW:
		game_over_screen_show(work, attributes, tile_count, queue_stack);
		break;
	case GAME_OVER_LEAVE:
		game_over_screen_leave((uint16_t)attributes, work, queue_stack);
		break;
	default:
		invalid_jump(game_over_screen_table_ADDRESS + (int16_t)work);
	}
	cycles(20);
	overlay_announce_obj8(work, attributes, tile_count, scratch, queue_stack);
	cycles(12);
	origin_y = work;
	overlay_announce_sprite_pass(origin_y, attributes, tile_count, scratch, queue_stack);
}

/* GAME_OVER_START: on, with the game over's route at 1. */
void game_over_screen_start(void)
{
	curr_gamestate += 2u;
	game_over_route = 1u;
	cycles(48);
}

/* GAME_OVER_WAIT_PLAYERS: until no player is in play. */
void game_over_screen_wait_players(void)
{
	const uint8_t in_play = players_in_play;
	cycles((in_play != 0u) ? 22 : 20);
	if (in_play == 0u)
	{
		curr_gamestate += 2u;
		cycles(16);
	}
	cycles(16);
}

/* GAME_OVER_SHOW: once the route is at 2, on with 150 frames on the timer, the side labels off, the list
   0x15 (GAME OVER) put and sound 0x39. 'line_attr' the list's line attribute, then the id the sound request keeps
   (the original's D1). 'last_position' the list's last position, then the pan the sound request keeps (the
   original's D2). */
void game_over_screen_show(uint32_t &line_attr, uint32_t &last_position, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint8_t route = game_over_route;
	cycles((route != 2u) ? 26 : 24);
	if (route != 2u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	game_timer_b = 0x96u;
	side_labels_off = 1u;
	uint32_t list = 0x15u;
	cycles(74);
	last_position = put_list(list, line_attr);
	cycles(18);
	sound_req_id(0x39u, line_attr, last_position, kept_third, kept_pointer);
}

/* GAME_OVER_LEAVE: after the timer's frames, the joins opened, every step of the scenes cleared, the task
   0x60 killed and the task 0x20 created at match_scene::task_b; then this task's exit. 'created_arg' the created
   task's first argument (cleared by the kill) (the original's D1). 'task_blocks' the task control blocks' base the
   kill leaves (the original's A4). */
void game_over_screen_leave(uint16_t arg1, uint32_t &created_arg, uint32_t &task_blocks)
{
	uint32_t ignored = 0, ignored_3 = 0;

	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	joins_closed = 0u;
	scene_step = 0u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	cycles(102);
	task_blocks = task_kill(0x60u, created_arg);
	cycles(38);
	task_create(0x20u, (uint16_t)created_arg, arg1, match_scene_task_b_ADDRESS, 0u);
	cycles(10);
	task_exit(ignored, ignored_3);
}

/* The challenger's check: with a player joining (players_joining), the scene to the challenger
   (PLAY_CHALLENGER at CHALLENGER_START) with the steps cleared and the turbo mode off. True (the zero flag)
   when none joins. */
bool mode_reset_gate(void)
{
	const uint8_t joining = players_joining;
	bool none_joining = joining == 0u;
	cycles((joining == 0u) ? 22 : 20);
	if (joining != 0u)
	{
		scene_substep = PLAY_CHALLENGER;
		curr_gamestate = CHALLENGER_START;
		game_step_b = 0u;
		game_step_c = 0u;
		game_step_d = 0u;
		turbo_mode = 0u;
		none_joining = false;
		cycles(84);
	}
	cycles(16);
	return none_joining;
}

/* The challenger's check straight to its select: with a player joining, the scene to PLAY_CHALLENGER at
   CHALLENGER_SELECT with the steps cleared and the turbo mode off, sound 0x38 (by a fixed pan when the
   joiner is not player 1, else centred) and the join flag set. 'join_flag' set to 1 when a player joins (the
   original's D0). 'sound_id' the challenger's sound id (0x38) when a player joins (the original's D1). 'p_zero' set when none joins
   (the original's zero flag). */
void game_mode_reset_check(uint32_t &join_flag, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer, bool &p_zero)
{
	const uint8_t joining = players_joining;
	cycles((joining == 0u) ? 22 : 20);
	if (joining == 0u)
	{
		cycles(16);
		p_zero = true;
		return;
	}
	scene_substep = PLAY_CHALLENGER;
	curr_gamestate = CHALLENGER_SELECT;
	game_step_b = 0u;
	game_step_c = 0u;
	game_step_d = 0u;
	turbo_mode = 0u;
	set_low_word(sound_id, 0x38u);
	const uint8_t joining_now = players_joining;
	cycles((joining_now & 1u) == 0u ? 118 : 116);
	cycles(18);
	if ((joining_now & 1u) == 0u)
		sound_req_pan_fixed(sound_id, sound_pan, third, kept_pointer);
	else
		sound_req_centred(sound_id, sound_pan, third, kept_pointer);
	join_flag = 1u;
	cycles(20);
	p_zero = false;
}

/* PLAY_CHALLENGER: its gamestate by curr_gamestate (the table 0x00E108): the challenger's banner, its
   flashing, the task's wait and the select screen. 'work' the state's table word, then the steps' work (lists,
   sound, world reset) (the original's D1). 'select_scratch' scratch the select screen's steps leave (the original's
   D4). 'kept_pointer' pointer the steps leave (sound, task ring, world reset) (the original's A4). */
void game_challenger(uint32_t jump, uint32_t &work, uint32_t &spawn_offset, uint32_t &third, uint32_t &select_scratch, uint32_t &kept_pointer)
{
	const uint16_t state = curr_gamestate;
	const uint32_t state_word = (jump & ~0xFFFFu) | state;

	set_low_word(work, game_challenger_table[(int16_t)state / 2]);
	cycles(40);
	switch (state)
	{
	case CHALLENGER_START:
		spawn_offset = game_challenger_start(work, third, kept_pointer);
		return;
	case CHALLENGER_FLASH:
		game_challenger_flash(work, spawn_offset, kept_pointer);
		return;
	case CHALLENGER_SPAWN_WAIT:
		game_challenger_spawn_wait(work, kept_pointer);
		return;
	case CHALLENGER_SELECT:
		game_challenger_select(state_word, work, spawn_offset, third, select_scratch, kept_pointer);
		return;
	default:
		invalid_jump(game_challenger_table_ADDRESS + (int16_t)work);
	}
}

/* CHALLENGER_START: on with 120 frames on the timer and six on the flash's, the round banner's sprites
   cleared, the lists 0x19 and 0x1A put and sound 0x38 (centred when the joiner is not player 1, else by a
   fixed pan); hands back the lists' last position, the sound's pan (the original's D2). 'sound_id' the lists' line
   attribute, then the sound id (0x38) (the original's D1). */
uint32_t game_challenger_start(uint32_t &sound_id, uint32_t &third, uint32_t &kept_pointer)
{
	curr_gamestate += 2u;
	curr_gamestate_timer = 0x78u;
	game_timer_b = 6u;
	game_timer_c = 0u;
	cycles(84);
	round_banner_22::sprites_clear();
	uint32_t list = 0x19u;
	cycles(26);
	put_list(list, sound_id);
	list = 0x1Au;
	cycles(26);
	uint32_t sound_pan = put_list(list, sound_id);
	set_low_word(sound_id, 0x38u);
	const uint8_t joining = players_joining;
	cycles((joining & 1u) == 0u ? 34 : 32);
	cycles(10);
	if ((joining & 1u) == 0u)
		sound_req_centred(sound_id, sound_pan, third, kept_pointer);
	else
		sound_req_pan_fixed(sound_id, sound_pan, third, kept_pointer);
	return sound_pan;
}

/* CHALLENGER_FLASH: for the timer's frames, every six frames the lists 0x1B and 0x1C or 0x19 and 0x1A in
   turn; then on with the spawn queue reset, the dynamic tasks killed and the task 0xC1C (argument 2)
   posted. 'line_attr' the lists' line attribute, then the task's argument (2) (the original's D1). 'last_position'
   the lists' last position, then the cursor the task post leaves (the original's D2). */
void game_challenger_flash(uint32_t &line_attr, uint32_t &last_position, uint32_t &ring_base)
{
	const uint16_t timer = curr_gamestate_timer;
	curr_gamestate_timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		const uint16_t flash = game_timer_b;
		game_timer_b = flash - 1u;
		cycles((flash == 1u) ? 26 : 24);
		if (flash != 1u)
		{
			cycles(16);
			return;
		}
		game_timer_b = 6u;
		const uint16_t lit = game_timer_c ^ 1u;
		game_timer_c = lit;
		cycles((lit != 0u) ? 46 : 44);
		const uint32_t first_list = (lit != 0u) ? 0x1Bu : 0x19u;
		uint32_t list = first_list;
		line_attr &= ~0xFFFFu;
		cycles(34);
		put_list(list, line_attr);
		list = first_list + 1u;
		line_attr &= ~0xFFFFu;
		cycles(26);
		last_position = put_list(list, line_attr);
		return;
	}
	curr_gamestate += 2u;
	cycles(34);
	spawn_queue_reset();
	cycles(18);
	task_kill_dynamic(ring_base);
	spawn_busy = 1u;
	line_attr = 2u;
	cycles(46);
	spawn_request_post(0xC1Cu, (uint16_t)line_attr, last_position, ring_base);
}

/* CHALLENGER_SPAWN_WAIT: once the task 0xC1C has ended, on with the world reset. 'work' work the world reset leaves
   (the original's D1). */
void game_challenger_spawn_wait(uint32_t &work, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	cycles(26);
	world_reset(work, cleared_end);
}

/* CHALLENGER_SELECT: the select screen, until it has finished; then the match (PLAY_MATCH at
   MATCH_RESET). 'state_word' dispatch word handed to the select screen (the original's D0). 'select_word' word the
   select screen's steps leave (the original's D1). 'select_scratch' scratch the select screen's steps leave (the
   original's D4). */
void game_challenger_select(uint32_t state_word, uint32_t &select_word, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &select_scratch, uint32_t &ring)
{
	cycles(20);
	select::dispatch(state_word, select_word, spawn_offset, spawn_entry, select_scratch, ring);
	const uint8_t finished = select_finished;
	cycles((finished == 0u) ? 22 : 20);
	if (finished != 0u)
	{
		scene_substep = PLAY_MATCH;
		curr_gamestate = MATCH_RESET;
		game_step_b = 0u;
		cycles(44);
	}
	cycles(16);
}

/* The frame's service: the players' step, the shadows, the overlays' passes over the object classes 4, 6,
   8 and 10, and the camera's; hands back the word the frame chain carries from step to step (the original's D1).
   'carried_cursor' cursor the frame chain carries from step to step (the original's D2). 'carried_count' count the
   frame chain carries from step to step (the original's D3). 'carried_scratch' scratch the frame chain carries from
   step to step (the original's D4). 'kept_pointer' pointer the frame chain carries (shadows, objects, task ring)
   (the original's A4). */
uint32_t frame_service_step(uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	cycles(20);
	uint32_t carried_work = player_step_driver(carried_cursor, carried_count, carried_scratch, kept_pointer);
	cycles(20);
	kept_pointer = shadows_first();
	cycles(20);
	overlay_announce_obj4(carried_work, carried_cursor, carried_count, kept_pointer);
	cycles(20);
	overlay_announce_obj6(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
	cycles(20);
	overlay_announce_obj8(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
	cycles(20);
	overlay_announce_obj10(carried_work, carried_cursor, carried_count);
	cycles(12);
	overlay_announce_camera(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
	return carried_work;
}

namespace {

/* Fills a prop object (OBJ_STAGE_PROP_92) of the opening screen by a human player's portrait: its side
   (0 left, 1 right), drawn in front, at x, 0x70. */
void portrait_prop_fill(ram_ptr<struct object> object, uint8_t side, int16_t x)
{
	object->active = 1u;
	object->obj_type = OBJ_STAGE_PROP_92;
	object->variant = 0u;
	object->spawn_param = side;
	object->plane_sel = 0xFFu;
	object->pos_x = x;
	object->pos_y = 0x70;
}

/* Fills a stage number object (OBJ_SELECT_OBJ_1E) of the opening screen: its variant (8 and 0xA, the two
   halves), the stage it shows and its place. */
void stage_number_fill(ram_ptr<struct object> object, uint8_t variant, uint8_t stage, int16_t x, int16_t y)
{
	object->active = 1u;
	object->obj_type = OBJ_SELECT_OBJ_1E;
	object->variant = variant;
	object->spawn_param = stage;
	object->pos_x = x;
	object->pos_y = y;
}

}    /* namespace */

/* START_SETUP: the match's opening screen: 60 frames on the timer, the scene cue and the round cleared,
   the layers, the scene 0x10's tiles, the back plane and the stage objects 0x11; for each human player
   its portrait and a prop by it; the stage numbers (stage_number_kept on the left and stage_number on the
   right, the other way round when player 1 is not human; one in the middle when they are the same); each
   human player's list (0x17, 0x18); and the task 2 (argument 1) once free. 'step_word' dispatch word handed to the
   stage tiles' load (the original's D0). Hands back a word with the task's argument (1) in its low word (the
   original's D1). 'entry_offset' the right stage number's register, then the task table offset the spawn leaves (the
   original's D2). 'kept_entry' low word left with the task entry the spawn leaves (the original's D3). 'scratch' low
   word left with the back plane's count (the original's D4). 'p_object' the object pointer, left with the last
   object allocated (the original's A4). */
uint32_t game_match_start_setup(uint32_t step_word, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &scratch, ram_ref<struct object> p_object)
{
	uint32_t right_stage = entry_offset;    /* (then the right stage number) */
	ram_ptr<struct object> object = p_object;
	bool zero = false;
	uint32_t left_stage = 0;    /* (the original's D1; then the left stage number) */
	uint32_t list_number = 0, portrait_char = 0, plane_count = 0, ignored = 0;

	game_step_b += 2u;
	game_timer_c = 0x3Cu;
	scene_cue = 0u;
	round_decided = 0u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	stage_object_tile_bank = 0xA000u;
	scroll_tiles_scene = 0x10u;
	cycles(162);
	stage_tiles_load(step_word);
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	scroll_tiles_scene_layer_a(left_stage);
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x10u;
	cycles(92);
	plane_b_redraw(pointer_to(STAGE_CAMERA), left_stage, portrait_char, plane_count);
	stage_object_set = 0x11u;
	cycles(36);
	stage_objects_spawn(list_number, left_stage, object);
	const uint8_t human_1 = players[0]->human_controlled;
	cycles((human_1 == 0u) ? 22 : 20);
	if (human_1 != 0u)
	{
		set_low_byte(list_number, players[0]->index);
		portrait_char = players[0]->character;
		select_portrait_shown = players[0]->colour;
		cycles(64);
		select::portrait_draw_side((uint16_t)list_number, left_stage, right_stage, portrait_char, plane_count);
		cycles(18);
		list_number = obj8_alloc(ignored, object.address, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			portrait_prop_fill(object, 0u, 0x30);
			cycles(112);
		}
	}
	const uint8_t human_2 = players[1]->human_controlled;
	cycles((human_2 == 0u) ? 22 : 20);
	if (human_2 != 0u)
	{
		set_low_byte(list_number, players[1]->index);
		portrait_char = players[1]->character;
		select_portrait_shown = players[1]->colour;
		cycles(64);
		select::portrait_draw_side((uint16_t)list_number, left_stage, right_stage, portrait_char, plane_count);
		cycles(18);
		obj8_alloc(ignored, object.address, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			portrait_prop_fill(object, 1u, 0x150);
			cycles(112);
		}
	}
	set_low_word(right_stage, stage_number);
	set_low_word(left_stage, stage_number_kept);
	const uint8_t human_1_again = players[0]->human_controlled;
	cycles((human_1_again != 0u) ? 46 : 44);
	if (human_1_again == 0u)
	{
		const uint32_t swap = left_stage;
		left_stage = right_stage;
		right_stage = swap;
		cycles(6);
	}
	cycles((uint8_t)right_stage != (uint8_t)left_stage ? 14 : 12);
	if ((uint8_t)right_stage != (uint8_t)left_stage)
	{
		/* (each object only when the one before it was free) */
		cycles(18);
		obj8_alloc(ignored, object.address, zero);
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			stage_number_fill(object, 8u, left_stage, 0x80, 0xD0);
			cycles(110);
			obj8_alloc(ignored, object.address, zero);
			cycles(zero ? 10 : 12);
			if (!zero)
			{
				stage_number_fill(object, 0xAu, left_stage, 0x80, 0xC0);
				cycles(110);
				obj8_alloc(ignored, object.address, zero);
				cycles(zero ? 10 : 12);
				if (!zero)
				{
					stage_number_fill(object, 8u, right_stage, 0x100, 0xD0);
					cycles(110);
					obj8_alloc(ignored, object.address, zero);
					cycles(zero ? 10 : 12);
					if (!zero)
					{
						stage_number_fill(object, 0xAu, right_stage, 0x100, 0xC0);
						cycles(92);
					}
				}
			}
		}
	}
	else
	{
		cycles(18);
		obj8_alloc(ignored, object.address, zero);
		cycles(zero ? 10 : 12);
		if (!zero)
		{
			stage_number_fill(object, 8u, left_stage, 0xC0, 0xD0);
			cycles(110);
			obj8_alloc(ignored, object.address, zero);
			cycles(zero ? 10 : 12);
			if (!zero)
			{
				stage_number_fill(object, 0xAu, left_stage, 0xC0, 0xC0);
				cycles(102);
			}
		}
	}
	const uint8_t human_1_list = players[0]->human_controlled;
	cycles((human_1_list == 0u) ? 22 : 20);
	if (human_1_list != 0u)
	{
		list_number = 0x17u;
		cycles(26);
		right_stage = put_list(list_number, left_stage);
	}
	const uint8_t human_2_list = players[1]->human_controlled;
	cycles((human_2_list == 0u) ? 22 : 20);
	if (human_2_list != 0u)
	{
		list_number = 0x18u;
		cycles(26);
		right_stage = put_list(list_number, left_stage);
	}
	set_low_word(left_stage, 1u);
	cycles(26);
	task_spawn_when_free(2u, (uint16_t)left_stage, right_stage, portrait_char);
	entry_offset = right_stage;
	set_low_word(kept_entry, portrait_char);
	set_low_word(scratch, plane_count);
	p_object = object;
	return left_stage;
}

/* START_SHOW: its part by game_step_c (the table 0x00F04C): the wait before the stage select object, the
   scene cue's wait and the hold; then, unless a challenger has joined (the sprites only), the class-8
   objects and the sprites. 'origin_y' the part's table word, then the word the sprite pass leaves (the original's
   D1). 'attributes' attributes the object steps and sprite pass leave (the original's D2). 'tile_count' count the
   object steps and sprite pass leave (the original's D3). 'scratch' scratch the object steps and sprite pass leave
   (the original's D4). 'queue_stack' the stage select object, then the pointer the sprite pass leaves (the
   original's A4). */
void game_match_start_show(uint32_t &origin_y, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	bool none_joining = false;

	const uint16_t part = game_step_c;
	set_low_word(origin_y, game_match_start_show_table[(int16_t)part / 2]);
	cycles(48);
	switch (part)
	{
	case SHOW_WAIT:
		game_match_start_show_wait(queue_stack, none_joining);
		break;
	case SHOW_CUE:
		none_joining = game_match_start_show_cue();
		break;
	case SHOW_HOLD:
		none_joining = game_match_start_show_hold();
		break;
	default:
		invalid_jump(game_match_start_show_table_ADDRESS + (int16_t)origin_y);
	}
	cycles(none_joining ? 10 : 8);
	if (none_joining)
	{
		cycles(20);
		overlay_announce_obj8(origin_y, attributes, tile_count, scratch, queue_stack);
		cycles(12);
		overlay_announce_sprite_pass(origin_y, attributes, tile_count, scratch, queue_stack);
		return;
	}
	cycles(12);
	sprite::pass_arm_latchable(origin_y, attributes, tile_count, scratch, queue_stack);
}

/* SHOW_WAIT: after the timer's frames, the stage select object (OBJ_SELECT_OBJ_2E, with stage_select and
   the kept stage number; variant 2, or 3 when player 1 is not human) and on; p_zero always set. */
void game_match_start_show_wait(ram_ref<struct object> p_object, bool &p_zero)
{
	ram_ptr<struct object> object = p_object;
	uint32_t ignored = 0;

	const uint16_t timer = game_timer_c;
	game_timer_c = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		cycles(18);
		obj8_alloc(ignored, object.address, p_zero);
		cycles(p_zero ? 10 : 8);
		if (!p_zero)
		{
			object->active = 1u;
			object->obj_type = OBJ_SELECT_OBJ_2E;
			object->obj_work_81 = stage_select;
			object->obj_work_80 = (uint8_t)stage_number_kept;
			object->variant = 2u;
			const uint8_t human_1 = players[0]->human_controlled;
			cycles((human_1 != 0u) ? 110 : 108);
			if (human_1 == 0u)
			{
				object->variant = 3u;
				cycles(16);
			}
		}
		game_step_c += 2u;
		cycles(16);
	}
	p_zero = true;
	cycles(20);
	p_object = object;
}

/* SHOW_CUE: once the scene cue's bit 7 is set, on with 90 frames on the timer; then the challenger's
   check (mode_reset_gate). */
bool game_match_start_show_cue(void)
{
	const uint8_t cue = scene_cue;
	cycles((int8_t)cue >= 0 ? 22 : 20);
	if ((int8_t)cue < 0)
	{
		game_step_c += 2u;
		game_timer_c = 0x5Au;
		cycles(32);
	}
	cycles(12);
	return mode_reset_gate();
}

/* SHOW_HOLD: after the timer's frames, on to START_LEAVE; then the challenger's check. */
bool game_match_start_show_hold(void)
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
	cycles(12);
	return mode_reset_gate();
}

/* START_LEAVE: its part by game_step_c (the table 0x00F0C6): the task 0xC1C's post and its wait. 'work' the part's
   table word, then the task's argument or the world reset's work (the original's D1). 'new_cursor' low word left
   with the cursor the task post leaves (the original's D2). */
void game_match_start_leave(uint32_t &work, uint32_t &new_cursor, uint32_t &tile_count, uint32_t &scratch, uint32_t &ring_base)
{
	const uint16_t kept_cursor = (uint16_t)new_cursor;
	uint32_t posted_cursor = 0;

	const uint16_t part = game_step_c;
	set_low_word(work, game_match_start_leave_table[(int16_t)part / 2]);
	cycles(40);
	switch (part)
	{
	case LEAVE_SPAWN:
		game_match_start_leave_spawn(work, posted_cursor, tile_count, scratch, ring_base);
		set_low_word(new_cursor, posted_cursor);
		return;
	case LEAVE_WAIT:
		game_match_start_leave_wait(work, ring_base);
		set_low_word(new_cursor, kept_cursor);
		return;
	default:
		invalid_jump(game_match_start_leave_table_ADDRESS + (int16_t)work);
	}
}

/* LEAVE_SPAWN: on, the sprites, and the task 0xC1C (argument 2) posted with spawn_busy set for its end. 'task_arg'
   the posted task's argument (2) (the original's D1). 'new_cursor' cursor the task post leaves (the original's D2). */
void game_match_start_leave_spawn(uint32_t &task_arg, uint32_t &new_cursor, uint32_t &tile_count, uint32_t &scratch, uint32_t &ring_base)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	new_cursor = 0;

	game_step_c += 2u;
	cycles(36);
	sprite::pass_arm_latchable(ignored, ignored_2, tile_count, scratch, ignored_3);
	spawn_busy = 1u;
	task_arg = 2u;
	cycles(38);
	spawn_request_post(0xC1Cu, (uint16_t)task_arg, new_cursor, ring_base);
}

/* LEAVE_WAIT: once the task has ended, on to MATCH_VERSUS_SCREEN with the steps cleared, the turbo mode
   off and the world reset. 'work' work the world reset leaves (the original's D1). */
void game_match_start_leave_wait(uint32_t &work, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	game_step_b = 0u;
	game_step_c = 0u;
	turbo_mode = 0u;
	cycles(74);
	world_reset(work, cleared_end);
}

/* VS_SETUP: the VS screen: ten frames on the timer, the layers, the scene 0x11's tiles, the world reset,
   the stage objects 0x12, the back plane, player 2's portrait, the VS music (0x35) and the task 2
   (argument 2) once free. 'work' cleared, then the portrait's and the sound's work and the task's argument (2) (the
   original's D1). 'entry_offset' pan the sound request keeps, then the task table offset the spawn leaves (the
   original's D2). 'kept_entry' rows the back plane put, then the task entry the spawn leaves (the original's D3).
   'portrait_scratch' cleared, then the scratch the portrait's blit leaves (the original's D4). 'kept_pointer'
   pointer the world reset, stage objects and sound request leave (the original's A4). */
void game_match_versus_screen_setup(uint32_t &work, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &portrait_scratch, uint32_t &kept_pointer)
{
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;
	work = 0;
	portrait_scratch = 0;

	game_step_b += 2u;
	game_timer_b = 0xAu;
	cps_layer_ctrl = 0x12CEu;
	obj_pri = 0x4570u;
	put_bank = 0xC000u;
	stage_object_tile_bank = 0xA000u;
	scroll_tiles_scene = 0x11u;
	cycles(130);
	world_reset(ignored, kept_pointer);
	stage_object_set = 0x12u;
	cycles(36);
	stage_objects_spawn(ignored_2, ignored, kept_pointer);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x20u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	cycles(92);
	const uint32_t last_run = plane_b_redraw(pointer_to(STAGE_CAMERA), ignored, kept_entry, ignored_3);
	cycles(18);
	stage_tiles_load(last_run);
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	portrait_p2_blit_b(work, entry_offset, kept_entry, portrait_scratch);
	cycles(26);
	sound_req_id(0x35u, work, entry_offset, kept_entry, kept_pointer);
	work = 2u;
	cycles(22);
	task_spawn_when_free(2u, (uint16_t)work, entry_offset, kept_entry);
}

namespace {

/* Scrolls the VS screen's back layer up by two (layer_b_tiles with the follow modes 4 and 8). 'phase_word' word
   whose low byte the back layer's column and row phases pass through (the original's D1). 'rows_done' rows the back
   layer's redraw has put (the original's D2). */
void versus_screen_scroll(uint32_t &phase_word, uint32_t &rows_done, uint32_t &rows_put)
{
	layer_b_follow_mode = 4u;
	layer_b_follow_mode_y = 8u;
	stage_cam_y1 -= 2u;
	cycles(76);
	layer_b_tiles(STAGE_CAMERA, phase_word, rows_done, rows_put);
}

}    /* namespace */

/* VS_SCROLL_IN: after ten frames on with 130 on the timer; each frame the scroll, the class-8 objects
   and the sprites. 'scroll_word' word the layer scroll, object steps and sprite pass leave (the original's D1).
   'scroll_cursor' tile cursor the layer scroll and column fill leave (the original's D2). 'scroll_scratch' scratch
   the layer scroll and object steps leave (the original's D3). 'object_scratch' scratch the class-8 objects' steps
   leave (the original's D4). 'sprite_cursor' pointer the object steps and sprite pass leave (the original's A4). */
void game_match_versus_screen_scroll_in(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer == 1u)
	{
		game_step_b += 2u;
		game_timer_b = 0x82u;
		cycles(32);
	}
	versus_screen_scroll(scroll_word, scroll_cursor, scroll_scratch);
	cycles(20);
	overlay_announce_obj8(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
	cycles(12);
	overlay_announce_sprite_pass(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
}

/* VS_HOLD: for the timer's frames the scroll and, unless a challenger joins (the sprites only), the
   class-8 objects and the sprites; then on with the task 0xC1C (argument 2) once free. 'scroll_word' word the layer
   scroll, object steps and sprite pass leave (the original's D1). 'scroll_cursor' tile cursor the layer scroll and
   column fill leave (the original's D2). 'scroll_scratch' scratch the layer scroll and object steps leave (the
   original's D3). 'object_scratch' scratch the class-8 objects' steps leave (the original's D4). 'sprite_cursor'
   pointer the object steps and sprite pass leave (the original's A4). */
void game_match_versus_screen_hold(uint32_t &scroll_word, uint32_t &scroll_cursor, uint32_t &scroll_scratch, uint32_t &object_scratch, uint32_t &sprite_cursor)
{
	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		versus_screen_scroll(scroll_word, scroll_cursor, scroll_scratch);
		cycles(20);
		const bool none_joining = mode_reset_gate();
		cycles(none_joining ? 10 : 8);
		if (none_joining)
		{
			cycles(20);
			overlay_announce_obj8(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
			cycles(12);
			overlay_announce_sprite_pass(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
			return;
		}
		cycles(12);
		sprite::pass_arm_latchable(scroll_word, scroll_cursor, scroll_scratch, object_scratch, sprite_cursor);
		return;
	}
	game_step_b += 2u;
	spawn_busy = 1u;
	scroll_word = 2u;
	cycles(54);
	task_spawn_when_free(0xC1Cu, (uint16_t)scroll_word, scroll_cursor, scroll_scratch);
}

/* VS_FINISH: once the task has ended, on to MATCH_STAGE_INTRO with the turbo mode off. */
void game_match_versus_screen_finish(void)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		curr_gamestate += 2u;
		game_step_b = 0u;
		turbo_mode = 0u;
		cycles(48);
	}
	cycles(16);
}

/* The round's opening, MATCH_ROUND_START (the linked games' too): its step by game_step_b (the table
   0x00F548); then, unless the scene has gone to the challenger (scene_substep PLAY_CHALLENGER), the
   gamestate on once the players are free, and the frame's service and the sprites (the sprites only with
   the challenger). 'jump_word' the opening step table word, then the work the steps leave (the original's D1).
   'carried_cursor' cursor the frame chain carries from step to step (the original's D2). 'carried_count' count the
   frame chain carries from step to step (the original's D3). 'carried_scratch' scratch the frame chain carries from
   step to step (the original's D4). 'kept_pointer' pointer the frame chain carries (shadows, objects, task ring)
   (the original's A4). */
void game_round_open(uint32_t &jump_word, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_word, game_round_open_table[(int16_t)step / 2]);
	cycles(48);
	switch (step)
	{
	case OPEN_BEGIN:
		game_round_open_begin(jump_word, carried_cursor, carried_count, kept_pointer);
		break;
	case OPEN_AKUMA_CHECK:
		game_round_open_akuma_check();
		break;
	case OPEN_WAIT:
	case OPEN_DONE:
		game_round_open_wait();
		break;
	case OPEN_REGION_SCREEN:
		game_round_open_region_screen(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		break;
	case OPEN_ANNOUNCE:
		game_round_open_announce(jump_word, carried_cursor, carried_count);
		break;
	case OPEN_ANNOUNCE_WAIT:
		game_round_open_announce_wait();
		break;
	case OPEN_ANNOUNCE_2:
		game_round_open_announce_2(jump_word, carried_cursor, carried_count);
		break;
	case OPEN_FINISH:
		game_round_open_finish(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		break;
	default:
		invalid_jump(game_round_open_table_ADDRESS + (int16_t)jump_word);
	}
	const uint8_t frozen = players_frozen;
	cycles((frozen != 0u) ? 22 : 20);
	if (frozen == 0u)
	{
		const uint16_t substep = scene_substep;
		cycles((substep == PLAY_CHALLENGER) ? 26 : 24);
		if (substep != PLAY_CHALLENGER)
		{
			curr_gamestate += 2u;
			game_step_b = 0u;
			cycles(32);
		}
	}
	const uint16_t substep = scene_substep;
	cycles((substep != PLAY_CHALLENGER) ? 26 : 24);
	if (substep != PLAY_CHALLENGER)
	{
		cycles(20);
		jump_word = frame_service_step(carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	cycles(12);
	sprite::pass_arm_latchable(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
}

/* OPEN_BEGIN: on with the scene cue cleared; in the first round (and in later rounds with later_round
   set) the sound 0xD5 when Akuma is in; the players frozen, the opening and its phase 1, the task 2
   (argument 2) once free; in region 0, a player holding a session whose start button (0x10, 0x20) is down
   waits for a credit. 'kept_id' id the Akuma sound keeps, then the task's argument (2) (the original's D1). */
void game_round_open_begin(uint32_t &kept_id, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &kept_pointer)
{
	game_step_b += 2u;
	scene_cue = 0u;
	const uint16_t round = match_round;
	cycles((round == 0u) ? 54 : 52);
	if (round == 0u)
	{
		cycles(18);
		sound_req_d5_if_akuma(kept_id, entry_offset, kept_entry, kept_pointer);
	}
	else
	{
		const uint8_t later = later_round;
		cycles((later == 0u) ? 22 : 20);
		if (later != 0u)
		{
			cycles(18);
			sound_req_d5_if_akuma(kept_id, entry_offset, kept_entry, kept_pointer);
		}
	}
	players_frozen = 1u;
	round_opening = 1u;
	round_intro_phase = 1u;
	const uint32_t task_arg = 2u;
	cycles(78);
	task_spawn_when_free(2u, (uint16_t)task_arg, entry_offset, kept_entry);
	const uint16_t region_1 = region;
	cycles((region_1 != 0u) ? 22 : 20);
	if (region_1 == 0u)
	{
		const uint8_t holding = players[0]->session_hold;
		cycles((holding == 0u) ? 22 : 20);
		if (holding != 0u)
		{
			const uint8_t panel = (uint8_t)(panel_state >> 24u);
			cycles((panel & 0x10u) == 0u ? 32 : 30);
			if ((panel & 0x10u) != 0u)
			{
				players[0]->credit_wait = 1u;
				cycles(16);
			}
		}
	}
	const uint16_t region_2 = region;
	cycles((region_2 != 0u) ? 22 : 20);
	if (region_2 == 0u)
	{
		const uint8_t holding = players[1]->session_hold;
		cycles((holding == 0u) ? 22 : 20);
		if (holding != 0u)
		{
			const uint8_t panel = (uint8_t)(panel_state >> 24u);
			cycles((panel & 0x20u) == 0u ? 32 : 30);
			if ((panel & 0x20u) != 0u)
			{
				players[1]->credit_wait = 1u;
				cycles(16);
			}
		}
	}
	cycles(16);
	kept_id = task_arg;
}

/* OPEN_AKUMA_CHECK: on; in the first round against the computer's Akuma past OPEN_WAIT. */
void game_round_open_akuma_check(void)
{
	bool cpu_is_akuma = false;
	game_step_b += 2u;
	cycles(34);
	cpu_akuma_gate(cpu_is_akuma);
	cycles((!cpu_is_akuma) ? 10 : 8);
	if (cpu_is_akuma)
	{
		const uint16_t round = match_round;
		cycles((round != 0u) ? 22 : 20);
		if (round == 0u)
		{
			game_step_b = OPEN_REGION_SCREEN;
			cycles(16);
		}
	}
	cycles(16);
}

/* OPEN_WAIT, and OPEN_DONE after the opening's end (the same word in the table): the challenger's check only
   (mode_reset_gate; its result unused), until the round's opening moves the step on. The opening's end leaves
   OPEN_DONE behind, and the step is dispatched again before the gamestate moves on whenever the players are still
   frozen that frame, as they are while Akuma takes Bison in the arcade ladder. */
void game_round_open_wait(void)
{
	cycles(12);
	mode_reset_gate();
}

namespace {

/* The opening's end, OPEN_FINISH's (and OPEN_REGION_SCREEN's outside region 0, the same code in the
   original): the step on, the high score table, the round timer, the objects let go, the intro's phase
   cleared and the object 0x89. 'bar_scratch' scratch the high score table's super bar frames leave (the original's
   D4). 'p_object' pointer handed through the high score table's draw, then the object 0x89 (the original's A4). */
void round_open_finish(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &bar_scratch, uint32_t &p_object)
{
	game_step_b += 2u;
	cycles(36);
	timer_byte = high_score_table_draw(attr_word, bar_scratch, p_object);
	cycles(20);
	started = draw_round_timer(timer_byte, attr_word);
	objects_halted = 0u;
	round_intro_phase = 0u;
	cycles(44);
	p_object = object_methods(pointer_to(p_object)).spawn_ending_intro_89();
}

}    /* namespace */

/* OPEN_REGION_SCREEN: at the intro's phase 4, in region 0 on with the two region screens' objects
   (OBJ_REGION0_SCREEN_98, variants 0 and 1); elsewhere the opening's end at once. 'bar_scratch' scratch the high
   score table's super bar frames leave (the original's D4). 'p_object' the objects' pointer, handed through the
   opening's end (the original's A4). */
void game_round_open_region_screen(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &bar_scratch, ram_ref<struct object> p_object)
{
	ram_ptr<struct object> object = p_object;
	bool zero = false;
	uint32_t ignored = 0;

	const uint8_t phase = round_intro_phase;
	cycles((phase != 4u) ? 26 : 24);
	if (phase == 4u)
	{
		const uint16_t region_now = region;
		cycles((region_now == 0u) ? 22 : 20);
		if (region_now != 0u)
		{
			/* (the original sets OPEN_FINISH and runs on into its code, which steps past it) */
			game_step_b = OPEN_FINISH;
			cycles(26);
			round_open_finish(timer_byte, started, attr_word, bar_scratch, p_object.address);
			return;
		}
		game_step_b += 2u;
		cycles(34);
		obj8_alloc(ignored, object.address, zero);
		cycles(zero ? 10 : 8);
		if (!zero)
		{
			object->active = 1u;
			object->obj_type = OBJ_REGION0_SCREEN_98;
			object->variant = 0u;
			cycles(66);
			obj8_alloc(ignored, object.address, zero);
			cycles(zero ? 10 : 8);
			if (!zero)
			{
				object->active = 1u;
				object->obj_type = OBJ_REGION0_SCREEN_98;
				object->variant = 1u;
				cycles(48);
			}
		}
	}
	cycles(16);
	p_object = object;
}

/* OPEN_ANNOUNCE: at the intro's phase 5, on with the scene busy and the task 0x2400 (argument 0x8B) once
   free. 'arg_word' low word left with the task's argument (0x8B) when spawned (the original's D1). */
void game_round_open_announce(uint32_t &arg_word, uint32_t &entry_offset, uint32_t &kept_entry)
{
	uint16_t task_arg = (uint16_t)arg_word;

	const uint8_t phase = round_intro_phase;
	cycles((phase != 5u) ? 26 : 24);
	if (phase != 5u)
		cycles(16);
	else
	{
		game_step_b += 2u;
		scene_busy = 1u;
		task_arg = 0x8Bu;
		cycles(58);
		task_spawn_when_free(0x2400u, task_arg, entry_offset, kept_entry);
	}
	set_low_word(arg_word, task_arg);
}

/* OPEN_ANNOUNCE_WAIT: once the scene's task has ended, on with 60 frames on the timer. */
void game_round_open_announce_wait(void)
{
	const uint8_t busy = scene_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		game_step_b += 2u;
		game_timer_b = 0x3Cu;
		cycles(32);
	}
	cycles(16);
}

/* OPEN_ANNOUNCE_2: after the timer's frames, on with the task 0x2400 (argument 0x808B) once free and the
   intro's phase 6. 'arg_word' low word left with the task's argument (0x808B) when spawned (the original's D1). */
void game_round_open_announce_2(uint32_t &arg_word, uint32_t &entry_offset, uint32_t &kept_entry)
{
	uint16_t task_arg = (uint16_t)arg_word;

	const uint16_t timer = game_timer_b;
	game_timer_b = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
		cycles(16);
	else
	{
		game_step_b += 2u;
		task_arg = 0x808Bu;
		cycles(50);
		task_spawn_when_free(0x2400u, task_arg, entry_offset, kept_entry);
		round_intro_phase = 6u;
		cycles(32);
	}
	set_low_word(arg_word, task_arg);
}

/* OPEN_FINISH: at the intro's phase 7, the opening's end (round_open_finish). 'bar_scratch' scratch the high score
   table's super bar frames leave (the original's D4). */
void game_round_open_finish(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &bar_scratch, uint32_t &object)
{
	const uint8_t phase = round_intro_phase;
	cycles((phase != 7u) ? 26 : 24);
	if (phase != 7u)
	{
		cycles(16);
		return;
	}
	round_open_finish(timer_byte, started, attr_word, bar_scratch, object);
}
