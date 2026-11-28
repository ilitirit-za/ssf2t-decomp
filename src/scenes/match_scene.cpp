/**
 *    Name:        scenes/match_scene.cpp
 *    Description: slot 1's scene of the attract sequence (and of the linked boards' demo): the intro with its
 *                 two views, the worker pauses, the two stage stills, the demo fights with the challenger
 *                 who comes in, the stage with the players' poses, and the linked demo with its handshakes,
 *                 its intro (whose steps the linked game shares), its fight and the winner's screen
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The scene runs by scene_step (match_scene::STEP_..., in steps of 2), each step by scene_substep, and
 *    some substeps by curr_gamestate, game_step_b, game_step_c and game_step_d below them. With the link
 *    up (net_link_active) the intro, the handshakes and the demo take their linked forms.
 */
#include "game.h"

namespace
{

/* The scroll layers' camera records the redraws take (their first field's address, as the original
   loads it). */
constexpr uint32_t LAYER_A_CAMERA = 0xFFFF8E4Eu;    /* scroll_a_redraw's */
constexpr uint32_t MAIN_CAMERA = 0xFFFF8ECEu;       /* plane_main_redraw's */
constexpr uint32_t PLANE_B_CAMERA = 0xFFFF8F4Eu;    /* plane_b_redraw's */

/* Loads the intro's tile and palette blocks (first_set at 0x24000, set at 0x24400 and 0x24800) and
   copies set's block from 0x2F0400 to 0x924C00. The original has it twice (0x0, the intro's: sets 0x20
   and 0xC; the linked intro's: 0x1A and 0x1A). */
void intro_gfx_load(const uint32_t first_set, const uint32_t set)
{
	cycles(22);
	gfxram::block_load_at_24000(first_set);
	cycles(22);
	gfxram::block_load_at_24400(set);
	cycles(22);
	gfxram::block_load_at_24800(set);
	cycles(14);
	const uint32_t to = 0x924C00u;
	const uint32_t from = 0x2F0400u + ((set << 8) << 2);
	cycles(78);
	gfxram::copy_or_f000(from, to);
}

/* Exchanges the shown view (the screen position, the layer 2 and 3 cameras and the layer, priority and
   bank registers) with the one kept in a swap set. */
void views_exchange(uint16_t &kept_screen_x, uint16_t &kept_screen_y, uint32_t &kept_layer2_cam,
	uint32_t &kept_layer3_cam, uint16_t &kept_layer_ctrl, uint16_t &kept_obj_pri, uint16_t &kept_put_bank)
{
	uint16_t word = screen_x;
	screen_x = kept_screen_x;
	kept_screen_x = word;
	word = screen_y;
	screen_y = kept_screen_y;
	kept_screen_y = word;
	uint32_t camera = ((uint32_t)layer2_cam_x << 16u) | layer2_cam_y;
	layer2_cam_x = (uint16_t)(kept_layer2_cam >> 16u);
	layer2_cam_y = (uint16_t)kept_layer2_cam;
	kept_layer2_cam = camera;
	camera = ((uint32_t)layer3_cam_x << 16u) | layer3_cam_y;
	layer3_cam_x = (uint16_t)(kept_layer3_cam >> 16u);
	layer3_cam_y = (uint16_t)kept_layer3_cam;
	kept_layer3_cam = camera;
	word = cps_layer_ctrl;
	cps_layer_ctrl = kept_layer_ctrl;
	kept_layer_ctrl = word;
	word = obj_pri;
	obj_pri = kept_obj_pri;
	kept_obj_pri = word;
	word = put_bank;
	put_bank = kept_put_bank;
	kept_put_bank = word;
}

/* The intro's view schedule: once the frames the shown view has had reach the count its table gives at
   swap_time_index, the other view (kept in the swap set: swap_... for the intro, swap_b_.../saved_...
   for the linked intro) is shown. Coming back to the main view steps swap_time_index. */
void intro_view_schedule(const bool linked, const uint32_t main_counts, const uint32_t other_counts)
{
	const uint8_t other_view = gfx_base_mode;
	cycles((other_view != 0u) ? 22 : 20);
	if (other_view != 0u)
	{
		const int16_t shown = (int16_t)swap_frames_other;
		const int16_t count = (int16_t)DATA16(other_counts + (uint32_t)(int16_t)swap_time_index);
		cycles(shown < count ? 56 : 54);
		if (count <= shown)
		{
			swap_time_index += 2u;
			gfx_base_mode = 0u;
			if (linked)
				views_exchange(swap_b_screen_x, swap_b_screen_y, saved_camera_publish_xy, saved_layer_b_plane_xy,
					saved_cps_layer_ctrl, saved_obj_pri, saved_put_bank);
			else
				views_exchange(swap_screen_x, swap_screen_y, swap_camera_publish, swap_layer_b_plane,
					swap_layer_ctrl, swap_obj_pri, swap_put_bank);
			cycles(372);
		}
		cycles(10);
	}
	else
	{
		const int16_t shown = (int16_t)swap_frames_main;
		const int16_t count = (int16_t)DATA16(main_counts + (uint32_t)(int16_t)swap_time_index);
		cycles(shown < count ? 56 : 54);
		if (count <= shown)
		{
			gfx_base_mode = 1u;
			if (linked)
				views_exchange(swap_b_screen_x, swap_b_screen_y, saved_camera_publish_xy, saved_layer_b_plane_xy,
					saved_cps_layer_ctrl, saved_obj_pri, saved_put_bank);
			else
				views_exchange(swap_screen_x, swap_screen_y, swap_camera_publish, swap_layer_b_plane,
					swap_layer_ctrl, swap_obj_pri, swap_put_bank);
			cycles(356);
		}
		cycles(10);
	}
}

/* The other view's frame after its objects: the class-0x10 overlays and the sprite pass from the slot
   0x2C0, with the scroll 1 columns filled. The same for the intro and the linked intro. 'pass_scratch' the overlay
   and sprite pass's scratch (the original's D1). */
void intro_other_view_sprites(uint32_t &pass_scratch, uint32_t &count, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	cycles(20);
	overlay_announce_obj10(pass_scratch, count, tile_count);
	cycles(12);
	sprite_pass_armed = 0xFFu;
	sprite_pass_done = 1u;
	uint32_t columns = 5u;
	cycles(54);
	scroll1_column_fill((uint16_t)columns, pass_scratch, count);
	uint32_t list = 0x708FA8u;
	uint32_t sprites = 0x1F4u;
	sprite_slot_cursor = 0x2C0u;
	cycles(54);
	sprite::order_b0(pass_scratch, count, tile_count, scratch, sprites, list, queue_stack);
	cycles(18);
	sprite::list_clear(columns, (uint16_t)sprites, list);
	cycles(10);
	sprite::pass_tail(columns);
}

/* The end of a worker wait: steps the scene (or, with the link up, the substep and to game state 0 for
   the handshake), kills the tagged tasks if a kill is pending, and resets the scene's fill. 'fill_first' the fill's
   first word (the kill tag before) (the original's D1). 'fill_second' the fill's second word (the original's D2).
   'last_block' the last task control block the kill looked at (the original's A4). */
void worker_finish(uint32_t &fill_first, uint32_t &fill_second, uint32_t &last_block)
{
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked == 0u)
	{
		scene_step += 2u;
		scene_substep = 0u;
		cycles(32);
	}
	else
	{
		scene_substep += 2u;
		curr_gamestate = 0u;
		cycles(42);
	}
	const uint16_t kill_pending = kill_tag_pending;
	cycles((kill_pending == 0u) ? 22 : 20);
	if (kill_pending != 0u)
	{
		kill_tag_pending = 0u;
		kill_tag_request = 1u;
		cycles(50);
		task_kill_tagged(fill_first, last_block);
	}
	cycles(10);
	fill_setup74_bc(fill_first, fill_second);
}

/* Waits (a frame at a time, pumping the link's channels) for a byte on the link's channel 1; true when
   the link asked for the scene's bring-up instead, which was started (the caller ends). 'link_ring' the link channel
   ring the pump read last (the original's A4). 'kept_word' word handed to the scene bringup task (the original's
   D1). 'kept_pan' second word handed to the scene bringup task (the original's D2). */
bool link_byte_wait(const uint32_t kept_word, const uint32_t kept_pan, uint32_t &link_ring)
{
	uint32_t ignored = 0, ignored_3 = 0;
	uint8_t received = 0;

	do
	{
		const uint8_t bringup = link_scene_request;
		cycles((bringup != 0u) ? 22 : 24);
		if (bringup != 0u)
		{
			cycles(10);
			scene_bringup((uint16_t)kept_word, (uint16_t)kept_pan, ignored, ignored_3);
			return true;
		}
		cycles(22);
		task_sleep(1u);
		cycles(18);
		ignored = channel_pump(link_ring);
		received = link_ch1_full;
		cycles((received == 0u) ? 22 : 20);
	} while (received == 0u);
	return false;
}

} /* namespace */

/* Starts slot 1's task with the scene's body (match_scene::task with the link up, task_b without) and
   resets the scene state. 'scratch' scratch handed through to the scene state reset (the original's D0). 'task_word'
   word whose low half is the new task's argument, left with what the scene state reset returns (the original's
   D1). */
void match_scene::task_start(uint16_t arg1, uint32_t &scratch, uint32_t &task_word)
{
	uint32_t kept_pointer = 0;
	const uint16_t spawn_word = (uint16_t)task_word;

	unread_e388 = 1u;
	scene_exit_pending = 0u;
	scene_service_off = 0u;
	uint32_t body = match_scene_task_ADDRESS;
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 90 : 88);
	if (linked == 0u)
	{
		body = match_scene_task_b_ADDRESS;
		cycles(12);
	}
	cycles(18);
	task_create(0x20u, spawn_word, arg1, body, 0u);
	task_word = scene_state_reset_exit(scratch, kept_pointer);
}

/* Slot 1's scene task with the link up (0x009C46): the graphics spawn and a sound command, then the
   boards' setup over the link. A board other than the first sends its id, takes the difficulty and the
   region's coinage from the first board's byte and the linked match limit from the next, and answers;
   the first board waits for the others' commands and sends the difficulty with the region option, the
   match limit and the go. Then the scene's frame loop. 'kept_word' word handed through to the scene's callees (the
   original's D1). 'kept_pan' second word handed through to the scene's callees (the original's D2). 'kept_third'
   third word handed through to the scene's callees (the original's D3). 'scratch' scratch word handed on to the
   frame loop (the original's D4). */
void match_scene::task(uint32_t kept_word, uint32_t kept_pan, uint32_t kept_third, uint16_t scratch)
{
	uint32_t work = kept_word;
	uint32_t sound_pan = kept_pan;
	uint32_t third = kept_third;
	uint32_t ring = 0;
	uint32_t ignored = 0;

	demo_input_mode = 1u;
	game_cleared = 0u;
	linked_demo_index = 0u;
	cycles(66);
	spawn_request_c00_gfx_mode0(work, sound_pan, ring);
	cycles(18);
	sound_req_command(work, sound_pan, third, ring);
	unread_e388 = 0u;
	cycles(38);
	task_sleep(8u);
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 24);
	if (board != 0u)
	{
		set_low_byte(work, link_board_id);
		cycles(30);
		net_slot_drain_wait_4((uint16_t)work, (uint16_t)sound_pan, ignored, ring);
		link_tx_byte = link_board_id;
		link_tx_full = 1u;
		cycles(36);
		if (link_byte_wait(work, sound_pan, ring))
			return;
		link_ch1_full = 0u;

		/* the first board's byte: the difficulty in the high nibble, the region option in the low */
		uint16_t setting = link_ch1_byte;
		set_low_byte(work, setting);
		set_low_byte(work, (uint8_t)work >> 4);
		difficulty_setting = (difficulty_setting & 0xFF00u) | (work & 0xFFu);
		setting &= 0xFu;
		region8_option = (uint8_t)setting;
		const uint16_t coinage = TABLE16(match_scene_task_data, setting);
		coinage_1 = coinage;
		coinage_2 = coinage;
		free_play = 0u;
		const uint8_t option = region8_option;
		cycles((option != 8u) ? 170 : 168);
		if (option == 8u)
		{
			free_play = 1u;
			cycles(16);
		}
		if (link_byte_wait(work, sound_pan, ring))
			return;
		link_ch1_full = 0u;
		linked_match_limit = link_ch1_byte;
		link_tx_byte = link_board_id;
		link_tx_byte++;
		link_tx_full = 1u;
		const uint32_t slot = 2u;
		cycles(110);
		net_slot_drain_wait_4((uint16_t)slot, (uint16_t)sound_pan, ignored, ring);
		cycles(10);
		match_scene::frame_loop(slot, sound_pan, third, scratch, ring);
		return;
	}

	link_tx_1_byte = 1u;
	const uint8_t two_boards = net_link_flag_b;
	cycles((two_boards != 0u) ? 38 : 36);
	if (two_boards == 0u)
	{
		link_tx_2_byte = 2u;
		link_tx_3_byte = 3u;
		link_tx_2_full = 1u;
		link_tx_3_full = 1u;
		cycles(64);
	}
	link_tx_1_full = 1u;
	cycles(38);
	net_slot_drain_wait_1(1u, (uint16_t)sound_pan, ignored, ring);
	const uint8_t two_boards_2 = net_link_flag_b;
	cycles((two_boards_2 != 0u) ? 22 : 20);
	if (two_boards_2 == 0u)
	{
		cycles(22);
		ring = channel_wait_command(2u, (uint16_t)sound_pan, ring);
		cycles(22);
		channel_wait_command_b(3u, (uint16_t)sound_pan, ignored, ring);
	}
	uint32_t setting = (uint8_t)difficulty_setting;
	setting = (uint8_t)(setting << 4);
	setting = setting | region8_option;
	cycles(60);
	net_link_post_and_wait(setting);
	const uint8_t limit = linked_match_limit;
	cycles(30);
	net_link_post(limit);
	uint32_t slot = 2u;
	cycles(22);
	net_slot_drain_wait_1((uint16_t)slot, (uint16_t)sound_pan, ignored, ring);
	const uint8_t two_boards_3 = net_link_flag_b;
	cycles((two_boards_3 != 0u) ? 22 : 20);
	if (two_boards_3 == 0u)
	{
		cycles(22);
		ring = channel_wait_command(3u, (uint16_t)sound_pan, ring);
		slot = 4u;
		cycles(22);
		channel_wait_command_b((uint16_t)slot, (uint16_t)sound_pan, ignored, ring);
	}
	cycles(26);
	net_link_post_and_wait(2u);
	cycles(10);
	match_scene::frame_loop(slot, sound_pan, third, scratch, ring);
}

/* Slot 1's scene task without the link (0x009D92): the graphics spawn and a sound command, then the
   scene's frame loop. 'kept_word' word handed through to the scene's callees (the original's D1). 'kept_pan' second
   word handed through to the scene's callees (the original's D2). 'kept_third' third word handed through to the
   scene's callees (the original's D3). 'scratch' scratch word handed on to the frame loop (the original's D4). */
void match_scene::task_b(uint32_t kept_word, uint32_t kept_pan, uint32_t kept_third, uint16_t scratch)
{
	uint32_t sound_id = kept_word;
	uint32_t sound_pan = kept_pan;
	uint32_t third = kept_third;
	uint32_t ring = 0;

	demo_input_mode = 1u;
	game_cleared = 0u;
	cycles(50);
	spawn_request_c00_gfx_mode0(sound_id, sound_pan, ring);
	cycles(18);
	sound_req_command(sound_id, sound_pan, third, ring);
	match_scene::frame_loop(sound_id, sound_pan, third, scratch, ring);
}

/* The scene's loop (0x009DE8): each frame counts the frame, tests for the scene's exit, stirs the random
   numbers, pumps the link, runs the scene's step, then the coin outputs, the linked players, the scroll 1
   columns and the frame's sleep. 'kept_pan' second word handed through to the step handlers (the original's D2).
   'kept_third' third word handed through to the step handlers (the original's D3). 'scratch' scratch word handed
   through to the step handlers (the original's D4). 'kept_pointer' pointer handed through to the step handlers (the
   original's A4). */
void match_scene::frame_loop(uint32_t slot, uint32_t kept_pan, uint32_t kept_third, uint32_t scratch, uint32_t kept_pointer)
{
	uint32_t jump_offset = slot;
	uint32_t carried_pan = kept_pan;
	uint32_t carried_third = kept_third;
	uint32_t carried_scratch = scratch;
	uint32_t carried_pointer = kept_pointer;
	bool zero = false;

	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 20);
	if (linked != 0u)
	{
		cycles(18);
		net_link_match_sync((uint16_t)carried_pan, jump_offset, carried_pointer);
	}
	for (;;)
	{
		frame_number++;
		frame_heartbeat = 0xFFu;
		cycles(50);
		scene_exit_test((uint16_t)carried_pan, jump_offset, carried_pointer);
		cycles(18);
		rng(jump_offset, zero);
		const uint8_t linked_2 = net_link_active;
		cycles((linked_2 == 0u) ? 22 : 20);
		if (linked_2 != 0u)
		{
			cycles(18);
			channel_pump(carried_pointer);
		}
		const uint32_t step = scene_step;
		set_low_word(jump_offset, match_scene_frame_loop_table[(int16_t)step / 2]);
		cycles(48);
		switch (step)
		{
		case STEP_SETUP:
			match_scene::setup(jump_offset, carried_pan, carried_third, carried_pointer);
			break;
		case STEP_INTRO:
			match_scene::intro(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
			break;
		case STEP_INTRO_WORKER:
		case STEP_STAGE_RELOAD_WORKER:
		case STEP_RANKING_WORKER:
			match_scene::worker_pause_announce(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
			break;
		case STEP_STAGE_RELOAD:
			match_scene::stage_reload(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
			break;
		case STEP_STAGE_RELOAD_SOUND:
			match_scene::stage_reload_sound(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
			break;
		case STEP_STAGE_RELOAD_SOUND_WORKER:
		case STEP_DEMO_WORKER:
			match_scene::worker_pause(jump_offset, carried_pan, carried_third, carried_pointer);
			break;
		case STEP_DEMO:
			match_scene::demo(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
			break;
		case STEP_RANKING:
			match_scene::ranking(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
			break;
		case STEP_END:
			jump_offset = match_scene::end(carried_pointer);
			break;
		default:
			invalid_jump(match_scene_frame_loop_table_ADDRESS + (int16_t)jump_offset);
		}
		cycles(18);
		coin_outputs_update();
		cycles(18);
		match_link_players_update(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		cycles(18);
		scroll1_column_restore(jump_offset, carried_pan);
		cycles(18);
		match_frame_sleep();
		cycles(10);
	}
}

/* Step 0: the link's spawn (task 0x1000 with the link up), a sound command, the layers and cameras set,
   a frame's sleep and the world's reset. 'kept_word' word handed through to the sound request and world reset (the
   original's D1). 'kept_pan' second word handed through to the spawn and sound requests (the original's D2).
   'kept_pointer' pointer handed through to the requests and world reset (the original's A4). */
void match_scene::setup(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	scene_step += 2u;
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 38 : 36);
	if (linked != 0u)
	{
		cycles(26);
		spawn_request_post(0x1000u, (uint16_t)kept_word, kept_pan, kept_pointer);
	}
	swap_frames_main = 0u;
	swap_frames_other = 0u;
	swap_time_index = 0u;
	cycles(66);
	sound_req_command(kept_word, kept_pan, kept_third, kept_pointer);
	cps_layer_ctrl = 0xB40u;
	obj_pri = 0x4630u;
	put_bank = 0xE000u;
	kill_tag_pending = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(118);
	task_sleep(1u);
	cycles(10);
	world_reset(kept_word, kept_pointer);
}

/* Steps 0xC and 0x10 (0x00A23C): the worker's start, its wait, then the link's handshake. 'jump_offset' left holding
   the substep's jump offset (the original's D1). 'kept_pan' second word handed through to the worker steps (the
   original's D2). */
void match_scene::worker_pause(uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &spawn_entry, uint32_t &last_block)
{
	const uint16_t substep = scene_substep;
	set_low_word(jump_offset, match_scene_worker_pause_table[(int16_t)substep / 2]);
	cycles(40);
	switch (substep)
	{
	case 0x0u:
		kept_pan = match_scene::worker_start(jump_offset, spawn_entry);
		return;
	case 0x2u:
		match_scene::worker_wait(jump_offset, kept_pan, last_block);
		return;
	case 0x4u:
		jump_offset = match_scene::link_handshake(jump_offset);
		return;
	default:
		invalid_jump(match_scene_worker_pause_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Steps the substep, clears worker_done and starts the worker (task 0x1A, 3) when a task is free. The
   original has it twice (0x00A242 and 0x00A3DA). Returns the task table offset task_spawn_when_free leaves (the
   original's D2). 'spawn_arg' the task's argument, handed back (the original's D1). 'spawn_entry' the task entry
   task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t match_scene::worker_start(uint32_t &spawn_arg, uint32_t &spawn_entry)
{
	uint32_t spawn_offset = 0;

	scene_substep += 2u;
	worker_done = 0u;
	const uint16_t task_arg = 3u;
	cycles(58);
	task_spawn_when_free(0x1Au, task_arg, spawn_offset, spawn_entry);
	set_low_word(spawn_arg, task_arg);
	return spawn_offset;
}

/* Waits for the worker, then finishes the pause. 'fill_first' the fill's first word (the kill tag before) (the
   original's D1). 'fill_second' the fill's second word (the original's D2). 'last_block' the last task control block
   the kill looked at (the original's A4). */
void match_scene::worker_wait(uint32_t &fill_first, uint32_t &fill_second, uint32_t &last_block)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	worker_finish(fill_first, fill_second, last_block);
}

/* The link's handshake (0x00A28E) by curr_gamestate: the first board's (link_board_id 0) through the
   table at 0x00A302, the others' through the one at 0x00A2A0. 'jump_offset' word whose low half receives the
   gamestate's jump offset (the original's D1). */
uint32_t match_scene::link_handshake(uint32_t jump_offset)
{
	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 20);
	const uint16_t gamestate = curr_gamestate;
	if (board == 0u)
	{
		set_low_word(jump_offset, match_scene_link_handshake_table_2[(int16_t)gamestate / 2]);
		cycles(40);
		switch (gamestate)
		{
		case 0x0u:
			match_scene::handshake_hello();
			return jump_offset;
		case 0x2u:
			match_scene::handshake_collect();
			return jump_offset;
		default:
			invalid_jump(match_scene_link_handshake_table_2_ADDRESS + (int16_t)jump_offset);
		}
	}
	else
	{
		set_low_word(jump_offset, match_scene_link_handshake_table[(int16_t)gamestate / 2]);
		cycles(40);
		switch (gamestate)
		{
		case 0x0u:
			match_scene::handshake_answer();
			return jump_offset;
		case 0x2u:
			match_scene::handshake_await_go();
			return jump_offset;
		default:
			invalid_jump(match_scene_link_handshake_table_ADDRESS + (int16_t)jump_offset);
		}
	}
	unreachable();
}

/* Another board's handshake, game state 0: waits for the first board's hello to it (0x80 + its id) and
   answers (its id - 0x80). */
void match_scene::handshake_answer(void)
{
	const uint8_t received = link_ch1_full;
	cycles((received == 0u) ? 22 : 20);
	if (received != 0u)
	{
		const uint8_t hello = (uint8_t)(link_ch1_byte + 0x80u);
		const uint8_t board = link_board_id;
		cycles((hello != board) ? 42 : 40);
		if (hello == board)
		{
			link_ch1_full = 0u;
			curr_gamestate += 2u;
			link_tx_byte = link_board_id - 0x80u;
			link_tx_full = 1u;
			cycles(80);
		}
	}
	cycles(16);
}

/* Another board's handshake, game state 2: waits for the first board's go (0x84), then steps the
   scene. */
void match_scene::handshake_await_go(void)
{
	const uint8_t received = link_ch1_full;
	cycles((received == 0u) ? 22 : 20);
	if (received != 0u)
	{
		const uint8_t byte = link_ch1_byte;
		cycles((byte != 0x84u) ? 30 : 28);
		if (byte != 0x84u)
		{
			cycles(16);
			return;
		}
		link_ch1_full = 0u;
		scene_step += 2u;
		scene_substep = 0u;
		curr_gamestate = 0u;
		cycles(80);
		return;
	}
	cycles(16);
}

/* The first board's handshake, game state 0: sends its hello to the other boards (0x81, and 0x82 and
   0x83 with four boards) and clears the answers' bits. */
void match_scene::handshake_hello(void)
{
	curr_gamestate += 2u;
	link_tx_1_byte = 0x81u;
	const uint8_t two_boards = net_link_flag_b;
	cycles((two_boards != 0u) ? 54 : 52);
	if (two_boards == 0u)
	{
		link_tx_2_byte = 0x82u;
		link_tx_3_byte = 0x83u;
		link_tx_2_full = 1u;
		link_tx_3_full = 1u;
		cycles(64);
	}
	link_tx_1_full = 1u;
	linked_hello_bits = 0u;
	cycles(48);
}

namespace
{

/* Takes the answer a board sends the first board on one channel (bit: the board's bit in
   linked_hello_bits) if it has come. */
void hello_answer_take(const uint8_t bit, uint8_t &channel_full, const uint8_t &channel_byte, const uint8_t answer)
{
	const uint8_t answered = linked_hello_bits;
	cycles((answered & bit) != 0u ? 26 : 24);
	if ((answered & bit) == 0u)
	{
		const uint8_t received = channel_full;
		cycles((received == 0u) ? 22 : 20);
		if (received != 0u)
		{
			const uint8_t byte = channel_byte;
			cycles((byte != answer) ? 26 : 24);
			if (byte == answer)
			{
				channel_full = 0u;
				linked_hello_bits |= bit;
				cycles(36);
			}
		}
	}
}

/* Sends the go (0x84) to the other boards and steps the scene. */
void handshake_go(void)
{
	cycles(26);
	net_link_post(0x84u);
	scene_step += 2u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	cycles(48);
}

} /* namespace */

/* The first board's handshake, game state 2: collects the other boards' answers (0x81 on channel 2, and
   0x82 and 0x83 on channels 3 and 4 with four boards); with all of them, sends the go. */
void match_scene::handshake_collect(void)
{
	hello_answer_take(1u, link_ch2_full, link_ch2_byte, 0x81u);
	const uint8_t two_boards = net_link_flag_b;
	cycles((two_boards == 0u) ? 22 : 20);
	if (two_boards != 0u)
	{
		const uint8_t answered = linked_hello_bits;
		cycles((answered & 1u) != 0u ? 26 : 24);
		if ((answered & 1u) != 0u)
			handshake_go();
		else
			cycles(10);
		cycles(16);
		return;
	}
	hello_answer_take(2u, link_ch3_full, link_ch3_byte, 0x82u);
	hello_answer_take(4u, link_ch4_full, link_ch4_byte, 0x83u);
	const uint8_t answered = linked_hello_bits;
	cycles((answered != 7u) ? 26 : 24);
	if (answered != 7u)
	{
		cycles(16);
		return;
	}
	handshake_go();
	cycles(16);
}

/* Steps 4, 8 and 0x14 (0x00A3D4): the worker's start, its wait drawing the announcements, then the
   link's handshake. 'jump_offset' left holding the substep's jump offset (the original's D1). 'scratch' scratch word
   handed through to the announce wait (the original's D4). 'kept_pointer' pointer handed through to the announce
   wait (the original's A4). */
void match_scene::worker_pause_announce(uint32_t &jump_offset, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t substep = scene_substep;
	set_low_word(jump_offset, match_scene_worker_wait_announce_table[(int16_t)substep / 2]);
	cycles(40);
	switch (substep)
	{
	case 0x0u:
		spawn_offset = match_scene::worker_start(jump_offset, spawn_entry);
		return;
	case 0x2u:
		match_scene::worker_wait_announce(jump_offset, spawn_offset, spawn_entry, scratch, kept_pointer);
		return;
	case 0x4u:
		jump_offset = match_scene::link_handshake(jump_offset);
		return;
	default:
		invalid_jump(match_scene_worker_wait_announce_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Draws the announcements (the class-0x08 and 0x10 overlays and the sprite pass) until the worker is
   done, then finishes the pause. 'kept_word' word handed through to the announce overlays (the original's D1).
   'kept_pan' second word handed through to the announce overlays (the original's D2). 'kept_third' third word handed
   through to the announce overlays (the original's D3). 'scratch' scratch word handed through to the announce
   overlays (the original's D4). 'kept_pointer' pointer handed through to the overlays and worker finish (the
   original's A4). */
void match_scene::worker_wait_announce(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		cycles(20);
		overlay_announce_obj10(kept_word, kept_pan, kept_third);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		return;
	}
	worker_finish(kept_word, kept_pan, kept_pointer);
}

namespace
{

/* Runs the intro's substep for the main view: the intro's table at 0x00B06A or the linked intro's at
   0x00BE64. The two tables lead to the same substeps but the first (the load), which the original has
   twice; the rest it has twice too, the same C at their own addresses. 'substep_offset' the substep's jump table
   offset (the original's D1). 'kept_pan' second word handed through to the intro substeps (the original's D2).
   'kept_third' third word handed through to the intro substeps, left holding the flash count (the original's D3).
   'scratch' scratch word handed through to the intro substeps (the original's D4). */
void intro_substep(const bool linked, uint32_t &substep_offset, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &object)
{
	const uint16_t substep = scene_substep;
	set_low_word(substep_offset, (linked ? match_scene_fight_table_3 : match_scene_fight_table)[(int16_t)substep / 2]);
	cycles(64);
	switch (substep)
	{
	case 0x0u:
		if (linked)
			match_scene::linked_intro_load(substep_offset, kept_pan, kept_third, scratch, object);
		else
			match_scene::intro_load(substep_offset, kept_pan, kept_third, scratch, object);
		break;
	case 0x2u:
		match_scene::intro_cue_redraw(substep_offset, kept_third, scratch);
		break;
	case 0x4u:
		match_scene::intro_redraw_left(substep_offset, kept_third, scratch);
		break;
	case 0x6u:
		match_scene::intro_redraw_sound(substep_offset, kept_pan, kept_third, scratch, object);
		break;
	case 0x8u:
		match_scene::intro_redraw_spawn(substep_offset, kept_third, scratch, object);
		break;
	case 0xAu:
		match_scene::intro_layer1_up();
		break;
	case 0xCu:
		kept_third = match_scene::intro_flash(kept_third);
		break;
	case 0xEu:
		match_scene::intro_redraw_bottom(substep_offset, kept_pan, kept_third, scratch, object);
		break;
	case 0x10u:
		kept_third = match_scene::intro_flash_end(kept_third);
		break;
	case 0x12u:
		match_scene::intro_timer_spawn(0x18u, substep_offset, object);
		break;
	case 0x14u:
		match_scene::intro_cue_redraw_far(substep_offset, kept_third, scratch);
		break;
	case 0x16u:
		match_scene::intro_layers_set(substep_offset, kept_pan);
		break;
	case 0x18u:
		match_scene::intro_timer_spawn(0x19u, substep_offset, object);
		break;
	case 0x1Au:
		match_scene::intro_cue_wait(0x28u);
		break;
	case 0x1Cu:
		match_scene::intro_spawn_cue(substep_offset, object);
		break;
	case 0x1Eu:
		match_scene::intro_cue_wait(0x1E0u);
		break;
	case 0x20u:
		match_scene::intro_end();
		break;
	default:
		invalid_jump((linked ? match_scene_fight_table_3_ADDRESS : match_scene_fight_table_ADDRESS) + (int16_t)substep_offset);
	}
}

} /* namespace */

/* Step 2, the intro (0x00A436): its two views take turns on the schedule. The other view runs its
   countdown by curr_gamestate, the scene's objects and its sprite pass; the main view runs the intro's
   substep and the overlays (without the link: the intro timer's sound 0xD4 when it runs out and the coin
   counters too). With the link up the linked intro's tables, swap set, substeps and objects. 'jump_word' left
   holding the intro's last jump offset (the original's D1). 'kept_pan' second word handed through to the intro steps
   and overlays (the original's D2). 'kept_third' third word handed through to the intro steps and overlays (the
   original's D3). 'scratch' scratch word handed through to the intro steps and overlays (the original's D4).
   'kept_pointer' pointer handed through to the intro steps and overlays (the original's A4). */
void match_scene::intro(uint32_t &jump_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	uint32_t jump_offset = jump_word;

	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 24);
	if (linked == 0u)
	{
		cycles(10);
		intro_view_schedule(false, match_scene_step_3_data_ADDRESS, match_scene_fight_data_ADDRESS);
		const uint8_t other_view = gfx_base_mode;
		cycles((other_view != 0u) ? 22 : 20);
		if (other_view != 0u)
		{
			swap_frames_other++;
			const uint16_t gamestate = curr_gamestate;
			set_low_word(jump_offset, match_scene_fight_table_2[(int16_t)gamestate / 2]);
			cycles(64);
			switch (gamestate)
			{
			case 0x0u:
				match_scene::intro_view_countdown();
				break;
			case 0x2u:
				match_scene::intro_view_idle();
				break;
			default:
				invalid_jump(match_scene_fight_table_2_ADDRESS + (int16_t)jump_offset);
			}
			cycles(20);
			match_scene::objects_step(jump_offset, kept_pan, kept_third);
			intro_other_view_sprites(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
			jump_word = jump_offset;
			return;
		}
		swap_frames_main++;
		intro_substep(false, jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		const uint16_t intro_timer = match_intro_timer;
		cycles((intro_timer == 0u) ? 22 : 20);
		if (intro_timer != 0u)
		{
			const uint16_t left = match_intro_timer;
			match_intro_timer = left - 1u;
			cycles((left != 1u) ? 26 : 24);
			if (left == 1u)
			{
				cycles(28);
				sound_req_id(0xD4u, jump_offset, kept_pan, kept_third, kept_pointer);
			}
		}
		cycles(20);
		overlay_announce_obj8(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		cycles(18);
		coin_counters_show(jump_offset, kept_pan, scratch);
		cycles(20);
		overlay_announce_obj10(jump_offset, kept_pan, kept_third);
		cycles(12);
		jump_word = jump_offset;
		overlay_announce_sprite_pass(jump_word, kept_pan, kept_third, scratch, kept_pointer);
		return;
	}
	cycles(10);
	/* (a test the original always passes: its other branch, never reached, exchanged the views on player
	   1's fresh press of button 1 in place of the schedule) */
	cycles(26);
	intro_view_schedule(true, match_scene_fight_data_2_ADDRESS, match_scene_fight_data_3_ADDRESS);
	const uint8_t other_view = gfx_base_mode;
	cycles((other_view != 0u) ? 22 : 20);
	if (other_view != 0u)
	{
		swap_frames_other++;
		const uint16_t gamestate = curr_gamestate;
		set_low_word(jump_offset, match_scene_fight_table_4[(int16_t)gamestate / 2]);
		cycles(64);
		switch (gamestate)
		{
		case 0x0u:
			match_scene::linked_intro_view_countdown(jump_offset, kept_pan, kept_third, kept_pointer);
			break;
		case 0x2u:
			match_scene::intro_view_idle();
			break;
		default:
			invalid_jump(match_scene_fight_table_4_ADDRESS + (int16_t)jump_offset);
		}
		cycles(20);
		match_scene::linked_objects_step(jump_offset, kept_pan);
		intro_other_view_sprites(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		jump_word = jump_offset;
		return;
	}
	swap_frames_main++;
	intro_substep(true, jump_offset, kept_pan, kept_third, scratch, kept_pointer);
	cycles(20);
	overlay_announce_obj8(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
	cycles(20);
	overlay_announce_obj10(jump_offset, kept_pan, kept_third);
	cycles(12);
	jump_word = jump_offset;
	overlay_announce_sprite_pass(jump_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* Step 6 (0x00A44E): a still of the stage scenery 0x14, then a wait. 'jump_word' left holding the substep's jump
   offset (the original's D1). 'kept_pan' second word handed through to the reload's load step (the original's D2).
   'kept_third' third word handed through to the reload's load step (the original's D3). 'scratch' scratch word
   handed through to the reload's load step (the original's D4). */
void match_scene::stage_reload(uint32_t &jump_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &ring_base)
{
	uint32_t jump_offset = jump_word;

	const uint16_t substep = scene_substep;
	set_low_word(jump_offset, match_scene_stage_reload_table[(int16_t)substep / 2]);
	cycles(40);
	switch (substep)
	{
	case 0x0u:
		match_scene::stage_reload_load(jump_offset, kept_pan, kept_third, scratch, ring_base);
		break;
	case 0x2u:
		match_scene::stage_reload_wait();
		break;
	default:
		invalid_jump(match_scene_stage_reload_table_ADDRESS + (int16_t)jump_offset);
	}
	jump_word = jump_offset;
}

/* Loads the still: the world's reset, the common blocks, the scenery's layer A, the coin text (0x3812,
   0x3813 on free play), layer A's camera at (0, 0x700) redrawn, the layers set, and 0x17 rows of the
   slice from (0x6C, 0x73C) cleared; then task 2 (3). The still lasts 0xB4 frames. 'fill_out' left holding the slice
   fill word with the spawned task's argument (the original's D1). 'entry_offset' cleared, handed to the task spawn
   (the original's D2). 'kept_entry' cleared, handed to the layer redraw and task spawn (the original's D3).
   'redraw_count' cleared, left holding the layer redraw's count (the original's D4). */
void match_scene::stage_reload_load(uint32_t &fill_out, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &redraw_count, uint32_t &ring_base)
{
	entry_offset = 0;
	kept_entry = 0;
	redraw_count = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	scene_substep += 2u;
	scene_cue = 0u;
	stage_object_set = 0u;
	scroll_tiles_scene = 0x14u;
	cycles(82);
	world_reset(ignored, ignored_2);
	cycles(18);
	gfxram::common_blocks_load();
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	scene_timer_b = 0xB4u;
	uint16_t coin_text = 0x3812u;
	const uint8_t free_play_on = free_play;
	cycles((free_play_on == 0u) ? 46 : 44);
	if (free_play_on != 0u)
	{
		coin_text++;
		cycles(4);
	}
	cycles(26);
	spawn_request_post(coin_text, 0x101u, ignored_3, ring_base);
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0x700u;
	cycles(60);
	scroll_a_redraw(pointer_to(LAYER_A_CAMERA), ignored_4, ignored, kept_entry, redraw_count);
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	uint32_t fill_word = 0x73Cu;
	cycles(82);
	uint32_t slice = tile_slice_layer_a(0x6Cu, fill_word, ignored_3);
	uint16_t rows = 0x16u;
	fill_word = 0x200000u;
	cycles(16);
	uint16_t left = 0;
	do
	{
		io_write32(slice + 8u, fill_word);
		io_write32(slice + 4u, fill_word);
		io_write32(slice, fill_word);
		left = rows - 1u;
		rows = left;
		slice += 0x80u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	fill_word |= 3u;
	cycles(26);
	task_spawn_when_free(2u, (uint16_t)fill_word, entry_offset, kept_entry);
	fill_out = fill_word;
}

/* Counts the still's frames down; then the next step, with a kill of the tagged tasks pending. */
void match_scene::stage_reload_wait(void)
{
	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		scene_step += 2u;
		scene_substep = 0u;
		kill_tag_pending = 1u;
		cycles(48);
	}
	cycles(16);
}

/* Step 0xA (0x00A50E): another still of the stage scenery 0x14, with its sounds, then a wait. 'jump_word' left
   holding the substep's jump offset (the original's D1). 'kept_pan' second word handed through to the reload's load
   step (the original's D2). 'kept_third' third word handed through to the reload's load step (the original's D3).
   'scratch' scratch word handed through to the reload's load step (the original's D4). 'kept_pointer' pointer handed
   through to the reload's load step (the original's A4). */
void match_scene::stage_reload_sound(uint32_t &jump_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	uint32_t jump_offset = jump_word;

	const uint16_t substep = scene_substep;
	set_low_word(jump_offset, match_scene_stage_reload_sound_table[(int16_t)substep / 2]);
	cycles(40);
	switch (substep)
	{
	case 0x0u:
		match_scene::stage_reload_sound_load(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		break;
	case 0x2u:
		match_scene::stage_reload_sound_wait();
		break;
	default:
		invalid_jump(match_scene_stage_reload_sound_table_ADDRESS + (int16_t)jump_offset);
	}
	jump_word = jump_offset;
}

/* Loads the still as stage_reload_load does, with the coin text 0x3814 (0x3815 on free play), layer A's
   camera at (0, 0x600) and 0x30 rows of the slice from (0x1C, 0x67C) cleared; then tasks 0x43B (with
   scene_busy) and 2 (3), and the sounds 0x3D and 0xD1. 'kept_word' left holding the last sound request's id (the
   original's D1). 'sound_pan' handed to the spawn and slice, left holding the sound request's pan (the original's
   D2). 'third' handed to the redraw and task spawns, left holding the sound request's third word (the original's
   D3). 'redraw_count' cleared, left holding the layer redraw's count (the original's D4). 'kept_pointer' pointer
   handed to the requests, left as the sound post leaves it (the original's A4). */
void match_scene::stage_reload_sound_load(uint32_t &kept_word, uint32_t &sound_pan, uint32_t &third, uint32_t &redraw_count, uint32_t &kept_pointer)
{
	redraw_count = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	scene_substep += 2u;
	scene_cue = 0u;
	stage_object_set = 0u;
	scroll_tiles_scene = 0x14u;
	cycles(82);
	world_reset(ignored, ignored_2);
	cycles(18);
	gfxram::common_blocks_load();
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	scene_timer_b = 0xB4u;
	uint16_t coin_text = 0x3814u;
	const uint8_t free_play_on = free_play;
	cycles((free_play_on == 0u) ? 46 : 44);
	if (free_play_on != 0u)
	{
		coin_text++;
		cycles(4);
	}
	cycles(26);
	spawn_request_post(coin_text, 0x101u, sound_pan, kept_pointer);
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0x600u;
	cycles(60);
	scroll_a_redraw(pointer_to(LAYER_A_CAMERA), ignored_3, ignored, third, redraw_count);
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	uint32_t fill_word = 0x67Cu;
	cycles(82);
	uint32_t slice = tile_slice_layer_a(0x1Cu, fill_word, sound_pan);
	uint16_t rows = 0x2Fu;
	fill_word = 0x200000u;
	cycles(16);
	uint16_t left = 0;
	do
	{
		io_write32(slice + 0x10u, fill_word);
		io_write32(slice + 8u, fill_word);
		io_write32(slice, fill_word);
		left = rows - 1u;
		rows = left;
		slice += 0x80u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	scene_busy = 1u;
	fill_word |= 0x100u;
	cycles(50);
	task_spawn_when_free(0x43Bu, (uint16_t)fill_word, sound_pan, third);
	set_low_word(fill_word, 3u);
	cycles(34);
	task_spawn_when_free(2u, (uint16_t)fill_word, sound_pan, third);
	cycles(26);
	sound_req_id(0x3Du, fill_word, sound_pan, third, kept_pointer);
	sound_pan = 0x11000u;
	set_low_word(third, 0x80u);
	set_low_word(fill_word, 0xD1u);
	cycles(38);
	kept_pointer = sound_req_post(fill_word, sound_pan, third, kept_pointer);
	kept_word = fill_word;
}

/* Counts the still's frames down; then the next step (with the link up, the kill pending's high byte
   set). */
void match_scene::stage_reload_sound_wait(void)
{
	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		scene_step += 2u;
		scene_substep = 0u;
		const uint8_t linked = net_link_active;
		cycles((linked == 0u) ? 54 : 52);
		if (linked != 0u)
		{
			kill_tag_pending = (kill_tag_pending & 0xFFu) | 0x100u;
			cycles(16);
		}
	}
	cycles(16);
}

/* Step 0xE, the demo (0x00C608), with a kill of the tagged tasks pending: without the link, the demo
   fight with the challenger who comes in; with the link up and four boards, the linked demo (0x00CC84);
   with two boards, none (the next step). 'jump_offset' the scene's carried word, left with the step table's offset
   in its low word (the original's D1). 'carried_pointer' the pointer carried through the frames (the original's A4). */
void match_scene::demo(uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &left_body_offset, uint32_t &carried_pointer)
{
	kill_tag_pending = 1u;
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 38 : 36);
	if (linked != 0u)
	{
		const uint8_t two_boards = net_link_flag_b;
		cycles((two_boards != 0u) ? 22 : 20);
		if (two_boards == 0u)
		{
			cycles(12);
			const uint16_t substep = scene_substep;
			set_low_word(jump_offset, match_scene_demo_table_2[(int16_t)substep / 2]);
			cycles(40);
			switch (substep)
			{
			case 0x0u:
				match_scene::linked_demo_start(jump_offset, kept_pan, kept_third, carried_pointer);
				return;
			case 0x2u:
				match_scene::linked_demo(jump_offset, kept_pan, kept_third, left_body_offset, carried_pointer);
				return;
			default:
				invalid_jump(match_scene_demo_table_2_ADDRESS + (int16_t)jump_offset);
			}
		}
		scene_step += 2u;
		cycles(32);
		return;
	}
	cycles(12);
	const uint16_t substep = scene_substep;
	set_low_word(jump_offset, match_scene_demo_table[(int16_t)substep / 2]);
	cycles(40);
	switch (substep)
	{
	case 0x0u:
		match_scene::demo_start(jump_offset, kept_pan, kept_third, carried_pointer);
		return;
	case 0x2u:
		match_scene::demo_fight(jump_offset, kept_pan, kept_third, left_body_offset, carried_pointer);
		return;
	case 0x4u:
		match_scene::challenger_match(jump_offset, kept_pan, kept_third, left_body_offset, carried_pointer);
		return;
	default:
		invalid_jump(match_scene_demo_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Step 0x12 (0x00A654): a random stage (another than the last) with its character's players, faded in,
   held, then the next step; each frame the players' win and lose poses, the shadows, the camera and the
   overlays. 'jump_word' left holding the substep's jump offset as the callees leave it (the original's D1).
   'kept_pan' second word handed through to the ranking steps and overlays (the original's D2). 'kept_third' third
   word handed through to the ranking steps and overlays (the original's D3). 'scratch' scratch word handed through
   to the ranking steps and overlays (the original's D4). 'kept_pointer' pointer handed to the steps, left as the
   first shadow (the original's A4). */
void match_scene::ranking(uint32_t &jump_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	uint32_t jump_offset = jump_word;
	uint32_t ignored = 0;

	const uint16_t substep = scene_substep;
	set_low_word(jump_offset, match_scene_ranking_table[(int16_t)substep / 2]);
	cycles(48);
	switch (substep)
	{
	case 0x0u:
		match_scene::ranking_load(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		break;
	case 0x2u:
		match_scene::ranking_fade_start(jump_offset, kept_pan, kept_third, kept_pointer);
		break;
	case 0x4u:
		match_scene::ranking_fade_in();
		break;
	case 0x6u:
		match_scene::ranking_hold();
		break;
	default:
		invalid_jump(match_scene_ranking_table_ADDRESS + (int16_t)jump_offset);
	}
	const uint32_t player = 0xFFFF844Eu;
	cycles(32);
	player_arm_winlose(pointer_to(player), jump_offset, kept_pan, kept_third, ignored, kept_pointer);
	cycles(20);
	player_methods(pointer_to(player)).player_record_probe();
	cycles(20);
	kept_pointer = shadows_first();
	cycles(20);
	camera_task_layer_c(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
	cycles(20);
	overlay_announce_obj10(jump_offset, kept_pan, kept_third);
	cycles(20);
	overlay_announce_obj8(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
	cycles(12);
	jump_word = jump_offset;
	overlay_announce_sprite_pass(jump_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* Loads the stage: the world's reset, a random demo stage other than the last (0 to 0xF), its palette
   page, its character's players, its layers, camera and objects, the three planes redrawn; then the coin
   text (0x3812, 0x3813 on free play) and task 0x1002. 'kept_word' handed to the pool allocation, left as the spawned
   task's argument (the original's D1). 'new_cursor' cleared, left as the spawn request leaves it (the original's
   D2). 'rows_put' cleared, left as plane B's redraw leaves it (the original's D3). 'redraw_count' cleared, left
   holding plane B's redraw count (the original's D4). 'anim_loader' left as the demo players' setup leaves it (the
   original's A4). */
void match_scene::ranking_load(uint32_t &kept_word, uint32_t &new_cursor, uint32_t &rows_put, uint32_t &redraw_count, uint32_t &anim_loader)
{
	bool zero = false;
	uint32_t random = 0;
	new_cursor = 0;
	rows_put = 0;
	redraw_count = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0, ignored_5 = 0, ignored_6 = 0;

	scene_substep += 2u;
	cycles(34);
	world_reset(ignored, ignored_2);
	round_winner = 0u;
	match_round = (match_round & 0xFFu) | 0x100u;
	cycles(32);
	uint16_t last = 0;
	do
	{
		cycles(18);
		random = rng(ignored, zero);
		random = random & 0xFu;
		last = demo_stage;
		cycles((random == last) ? 30 : 28);
	} while (random == last);
	demo_stage = random;
	stage_number = demo_stage;
	stage_number_shown = stage_number;
	cycles(70);
	palette_page_load();
	cycles(18);
	gfxram::words_or_f000();
	const uint8_t character = (uint8_t)demo_stage;    /* (the stage's own character) */
	cycles(30);
	anim_loader = demo_players_setup(character);
	cycles(22);
	task_sleep(1u);
	cycles(20);
	scroll_tiles_stage_layer_a();
	cycles(20);
	scroll_tiles_stage_main();
	cycles(20);
	scroll_tiles_stage_layer_b();
	cycles(20);
	stage_layer_control_set();
	cycles(20);
	stage_camera_load(ignored);
	cycles(20);
	stage_plane_params_set();
	cycles(20);
	stage_row_scroll_offset_set();
	cycles(20);
	stage_pool_objects_alloc(kept_word, anim_loader);
	cycles(28);
	scroll_a_redraw(pointer_to(LAYER_A_CAMERA), ignored_3, ignored, ignored_4, ignored_5);
	video_layer_mode = 1u;
	cycles(44);
	plane_main_redraw(pointer_to(MAIN_CAMERA), ignored, ignored_4, ignored_5);
	layer2_cam_x = 0x100u;
	cycles(44);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, rows_put, redraw_count);
	cycles(22);
	task_sleep(1u);
	scene_timer_b = 2u;
	uint16_t coin_text = 0x3812u;
	const uint8_t free_play_on = free_play;
	cycles((free_play_on == 0u) ? 46 : 44);
	if (free_play_on != 0u)
	{
		coin_text++;
		cycles(4);
	}
	cycles(26);
	spawn_request_post(coin_text, 0x101u, ignored_6, ignored_2);
	const uint16_t task_arg = 0u;
	cycles(26);
	spawn_request_post(0x1002u, task_arg, new_cursor, anim_loader);
	kept_word = task_arg;
}

/* After two frames: task 0x38 (4), the layers 1 to 3 on, and the sound 0x3A; the fade in starts. 'task_word' word
   whose low half is the fade task's argument (the original's D1). 'kept_pan' second word handed through to the task
   spawn and sound request (the original's D2). 'kept_third' third word handed through to the task spawn and sound
   request (the original's D3). */
void match_scene::ranking_fade_start(uint32_t &task_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(16);
		return;
	}
	scene_substep += 2u;
	set_low_word(task_word, 4u);
	cycles(50);
	task_spawn_when_free(0x38u, (uint16_t)task_word, kept_pan, kept_third);
	cps_layer_ctrl |= 0xEu;
	scene_timer_b = 4u;
	cycles(54);
	sound_req_id(0x3Au, task_word, kept_pan, kept_third, kept_pointer);
}

/* Until the worker is done, every fourth frame raises the brightness of the 16 palette words from
   0x9001A0 by one step (undone on a word it would overflow); once the last word is at full brightness,
   the hold of 0xF0 frames starts, with round_winner set. */
void match_scene::ranking_fade_in(void)
{
	const uint16_t done = worker_done;
	cycles((done != 0u) ? 22 : 20);
	if (done == 0u)
	{
		const uint16_t left = scene_timer_b;
		scene_timer_b = left - 1u;
		cycles((left != 1u) ? 26 : 24);
		if (left != 1u)
		{
			cycles(16);
			return;
		}
		scene_timer_b = 4u;
		uint32_t word = 0x9001A0u;
		uint16_t count = 0xFu;
		cycles(36);
		uint16_t count_left = 0;
		do
		{
			const uint16_t colour = io_read16(word);
			const bool carry = (uint16_t)(colour + 0x1000u) < colour;
			io_write16(word, colour + 0x1000u);
			word += 2u;
			cycles((!carry) ? 26 : 24);
			if (carry)
			{
				io_write16(word - 2u, io_read16(word - 2u) - 0x1000u);
				cycles(20);
			}
			count_left = count - 1u;
			count = count_left;
			cycles((count_left != 0xFFFFu) ? 10 : 14);
		} while (count_left != 0xFFFFu);
		const uint16_t last = io_read16(word - 2u);
		cycles((last < 0xF000u) ? 26 : 24);
		if (last >= 0xF000u)
		{
			scene_substep += 2u;
			scene_timer_b = 0xF0u;
			round_winner = 1u;
			cycles(52);
		}
	}
	cycles(16);
}

/* Counts the hold down; then the next step. */
void match_scene::ranking_hold(void)
{
	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		scene_step += 2u;
		scene_substep = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Step 0x16: back to step 0 with every step and game state cleared, and the tagged tasks killed; returns the
   kill's tag as the kill leaves it (the original's D1). 'last_block' the last task control block the kill looked at
   (the original's A4). */
uint32_t match_scene::end(uint32_t &last_block)
{
	uint32_t kill_tag = 0;

	scene_step = STEP_SETUP;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	kill_tag_request = 1u;
	cycles(90);
	task_kill_tagged(kill_tag, last_block);
	return kill_tag;
}

/* The intro's load (substep 0): the Cammy stage's objects (set 0x48) and graphics with layer A's and B's
   columns at the first view's positions and the slice of layer B from (0x10, 0x1F0) filled; the other
   view's swap set; then the scenery 0x14's objects and graphics, the screen, the palettes, the coin text
   (0x380E in region 0xA, 0x3810 elsewhere; one more on free play), the layers and task 2 (3). The intro
   timer runs 0x30 frames. 'y_offset' cleared, the slice's y offset, left as the spawned task's argument (the
   original's D1). 'tile_word' the fill setup's word, handed to the slice, spawn and task requests (the original's
   D2). 'palette_count' cleared, left holding the intro palettes' count (the original's D3). 'screen_scratch'
   cleared, handed to the intro screen setup (the original's D4). 'cleared_end' left as the world reset and spawns
   leave it (the original's A4). */
void match_scene::intro_load(uint32_t &y_offset, uint32_t &tile_word, uint32_t &palette_count, uint32_t &screen_scratch, uint32_t &cleared_end)
{
	y_offset = 0;
	palette_count = 0;
	screen_scratch = 0;
	uint32_t ignored = 0, ignored_2 = 0;

	scene_substep += 2u;
	cycles(34);
	world_reset(ignored, cleared_end);
	stage_object_set = 0x48u;
	coin_counters_shown = 0u;
	stage_number = STAGE_CAMMY;
	stage_number_shown = STAGE_CAMMY;
	scroll_tiles_scene = 0xCu;
	cycles(100);
	stage_objects_spawn(ignored_2, ignored, cleared_end);
	cycles(18);
	intro_gfx_load(0x20u, 0xCu);
	io_write16(GFX_RAM_924FE2, 0xFFFu);
	cycles(40);
	scroll_tiles_scene_layer_a(ignored);
	cycles(18);
	tile_word = fill_setup7794();
	screen_x = 0x1C0u;
	screen_y = 0x100u;
	cycles(60);
	scene_layer_a_columns_put(pointer_to(MAIN_CAMERA));
	screen_x = 0x2C0u;
	screen_y = 0x100u;
	cycles(60);
	scene_layer_a_columns_put(pointer_to(MAIN_CAMERA));
	screen_y = 0u;
	layer2_cam_y = 0u;
	stage_cam_x1 = 0x1C0u;
	stage_cam_y1 = 0u;
	cycles(92);
	scene_layer_b_columns_put(pointer_to(PLANE_B_CAMERA));
	y_offset = 0x1F0u;
	cycles(34);
	uint32_t map_at = tile_slice_layer_b(0x10u, y_offset, tile_word);

	/* the slice's 0x18 rows of 8 tiles 0x5601 (attributes 0x1F), from layer B's tile map into 0x91C000's */
	uint16_t rows = 0x17u;
	map_at = map_at - 0x908000u + 0x91C000u;
	cycles(40);
	uint16_t rows_left = 0;
	do
	{
		for (uint32_t tile = 0; tile < 8u; tile++)
		{
			mem_write16(map_at, 0x5601u);
			map_at += 2u;
			mem_write16(map_at, 0x1Fu);
			map_at += 2u;
		}
		rows_left = rows - 1u;
		rows = rows_left;
		cycles((rows_left != 0xFFFFu) ? 202 : 206);
	} while (rows_left != 0xFFFFu);

	swap_screen_x = 0x1C0u;
	swap_screen_y = 0u;
	swap_camera_publish = 0x1C00000u;
	swap_layer_b_plane = 0x1C00000u;
	cycles(98);
	/* (a test the original always passes: the other branch, never taken, kept 0x6CE, 0x3560 and 0x8000,
	   with 58 cycles) */
	swap_layer_ctrl = 0xB4Eu;
	swap_obj_pri = 0x4630u;
	swap_put_bank = 0xE000u;
	cycles(48);
	scene_cue = 0u;
	stage_object_set = 0u;
	stage_number = 0x14u;
	stage_number_shown = 0x14u;
	scroll_tiles_scene = 0x14u;
	cycles(100);
	stage_objects_spawn(ignored_2, ignored, cleared_end);
	cycles(18);
	gfxram::common_blocks_load();
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	match_intro_timer = 0x30u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(66);
	screen_scratch = match_scene::intro_screen_setup();
	cycles(18);
	palette_count = match_scene::intro_palettes_load(palette_count);
	uint16_t coin_text = 0x380Eu;
	const uint8_t region_now = region;
	cycles((region_now == 0xAu) ? 34 : 32);
	if (region_now != 0xAu)
	{
		coin_text = 0x3810u;
		cycles(8);
	}
	const uint8_t free_play_on = free_play;
	cycles((free_play_on == 0u) ? 22 : 20);
	if (free_play_on != 0u)
	{
		coin_text++;
		cycles(4);
	}
	scene_timer_b = 0x12Cu;
	cycles(42);
	spawn_request_post(coin_text, 0x101u, tile_word, cleared_end);
	cps_layer_ctrl = 0xB40u;
	obj_pri = 0x4630u;
	put_bank = 0xE000u;
	const uint32_t task_arg = 3u;
	cycles(74);
	task_spawn_when_free(2u, (uint16_t)task_arg, tile_word, palette_count);
	y_offset = task_arg;
}

/* Substep 2: once the scene's objects cue 2, redraws the main plane at (0x200, 0x500) with layer 3's
   camera at (0, 0x500); four frames to the next. 'kept_third' word whose low half receives the redraw's column
   scratch (the original's D3). 'scratch' word whose low half receives the redraw's columns left (the original's D4). */
void match_scene::intro_cue_redraw(uint32_t &page_bits, uint32_t &kept_third, uint32_t &scratch)
{
	uint32_t column_scratch = 0, columns_left = 0;

	const uint8_t cue = scene_cue;
	cycles((cue != 2u) ? 26 : 24);
	if (cue != 2u)
	{
		cycles(16);
		return;
	}
	scene_substep += 2u;
	scene_timer_b = 4u;
	layer3_cam_x = 0u;
	layer3_cam_y = 0x500u;
	screen_x = 0x200u;
	screen_y = 0x500u;
	cycles(116);
	plane_main_redraw(pointer_to(MAIN_CAMERA), page_bits, column_scratch, columns_left);
	set_low_word(kept_third, column_scratch);
	set_low_word(scratch, columns_left);
}

/* Substep 4: after the frames, redraws the main plane at (0, 0x500); four frames to the next. 'kept_third' word
   whose low half receives the redraw's column scratch (the original's D3). 'scratch' word whose low half receives
   the redraw's columns left (the original's D4). */
void match_scene::intro_redraw_left(uint32_t &page_bits, uint32_t &kept_third, uint32_t &scratch)
{
	uint32_t column_scratch = 0, columns_left = 0;

	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(16);
		return;
	}
	scene_substep += 2u;
	scene_timer_b = 4u;
	screen_x = 0u;
	screen_y = 0x500u;
	cycles(84);
	plane_main_redraw(pointer_to(MAIN_CAMERA), page_bits, column_scratch, columns_left);
	set_low_word(kept_third, column_scratch);
	set_low_word(scratch, columns_left);
}

/* Substep 6: after the frames, redraws the main plane at (0x200, 0x600) and plays the sound 0x19E panned
   to the screen's 0x54 (the sound request saved and restored around it); four frames to the next. 'kept_pointer'
   pointer handed through to the sound save, post and restore (the original's A4). */
void match_scene::intro_redraw_sound(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &count, uint32_t &kept_pointer)
{
	uint32_t page_bits = 0, ignored = 0;

	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
		cycles(16);
	else
	{
		scene_substep += 2u;
		scene_timer_b = 4u;
		screen_x = 0x200u;
		screen_y = 0x600u;
		cycles(92);
		plane_main_redraw(pointer_to(MAIN_CAMERA), page_bits, third, count);
		cycles(18);
		sound_req_save(page_bits, sound_pan, third, 0u, kept_pointer);
		cycles(26);
		const uint32_t pan = sound_pan_from_screen_x(0x54u);
		cycles(26);
		sound_req_post(0x19Eu, pan, third, kept_pointer);
		cycles(10);
		sound_request_restore(sound_id, sound_pan, third, ignored, kept_pointer);
	}
}

/* Substep 8: after the frames, redraws the main plane at (0, 0x600) and spawns the objects of set 0x17;
   0x5A frames to the next. 'column_scratch' the main plane redraw's column scratch (the original's D3). */
void match_scene::intro_redraw_spawn(uint32_t &page_bits, uint32_t &column_scratch, uint32_t &p_count, uint32_t &p_object)
{
	uint32_t count = p_count;
	uint32_t ignored = 0;

	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		scene_substep += 2u;
		screen_x = 0u;
		screen_y = 0x600u;
		cycles(76);
		plane_main_redraw(pointer_to(MAIN_CAMERA), page_bits, column_scratch, count);
		scene_timer_b = 0x5Au;
		stage_object_set = 0x17u;
		cycles(52);
		stage_objects_spawn(ignored, page_bits, p_object);
	}
	cycles(16);
	set_low_word(p_count, count);
}

/* Substep 0xA: after the frames, layer 1's camera up to 0. */
void match_scene::intro_layer1_up(void)
{
	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		scene_substep += 2u;
		layer1_cam_y = 0u;
		cycles(32);
	}
	cycles(16);
}

/* Substep 0xC: the flash: the 0x100 palette words' pairs from 0x900800 turned white (their colour bits
   set, their brightness kept); two frames to the next. */
uint32_t match_scene::intro_flash(uint32_t count)
{
	scene_substep += 2u;
	uint32_t pair = 0x900800u;
	set_low_word(count, 0xFFu);
	cycles(36);
	uint16_t left = 0;
	do
	{
		const uint32_t white = io_read32(pair) | 0xFFF0FFFu;
		io_write16(pair + 2u, white);
		io_write16(pair, white >> 16);
		left = count - 1u;
		set_low_word(count, left);
		pair += 4u;
		cycles((left != 0xFFFFu) ? 38 : 42);
	} while (left != 0xFFFFu);
	scene_timer_b = 2u;
	cycles(32);
	return count;
}

/* Substep 0xE: after the frames, redraws the main plane at (0, 0x700), layer 1's camera down to 0x100,
   and plays the sound 0x19F centred. 'sound_id' left holding the sound requested (the original's D1). 'sound_pan'
   pan handed through to the sound request (the original's D2). 'third' the redraw's column scratch, handed on to the
   sound request (the original's D3). 'redraw_count' word whose low half receives the redraw's columns left (the
   original's D4). 'kept_pointer' pointer handed through to the sound request (the original's A4). */
void match_scene::intro_redraw_bottom(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &redraw_count, uint32_t &kept_pointer)
{
	uint32_t columns_left = 0, ignored = 0;

	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(16);
		return;
	}
	scene_substep += 2u;
	screen_x = 0u;
	screen_y = 0x700u;
	cycles(76);
	plane_main_redraw(pointer_to(MAIN_CAMERA), ignored, third, columns_left);
	layer1_cam_y = 0x100u;
	sound_id = 0x19Fu;
	cycles(34);
	sound_req_centred_1000(sound_id, sound_pan, third, kept_pointer);
	set_low_word(redraw_count, columns_left);
}

/* Substep 0x10: the flash's end: the palette words' colours from the ROM's at 0x2ED000 (their brightness
   kept); a frame to the next. */
uint32_t match_scene::intro_flash_end(uint32_t count)
{
	scene_substep += 2u;
	uint32_t pair = 0x900800u;
	uint32_t from = 0x2ED000u;
	set_low_word(count, 0xFFu);
	cycles(48);
	uint16_t left = 0;
	do
	{
		const uint32_t colours = (io_read32(pair) & ~0xFFF0FFFu) | DATA32(from);
		const uint32_t to = pair;
		pair += 4u;
		io_write32(to, colours);
		left = count - 1u;
		set_low_word(count, left);
		from += 4u;
		cycles((left != 0xFFFFu) ? 64 : 68);
	} while (left != 0xFFFFu);
	scene_timer_b = 1u;
	cycles(32);
	return count;
}

/* Substeps 0x12 and 0x18 (the original has them twice, but for the set): after the frames, spawns the
   objects of the set with the cue 1. 'kept_word' word handed through to the stage object allocator (the original's
   D1). */
void match_scene::intro_timer_spawn(const uint8_t set, uint32_t &kept_word, uint32_t &p_object)
{
	uint32_t ignored = 0;

	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(16);
		return;
	}
	scene_substep += 2u;
	scene_cue = 1u;
	stage_object_set = set;
	cycles(60);
	stage_objects_spawn(ignored, kept_word, p_object);
}

/* Substep 0x14: once the objects clear the cue, redraws the main plane at (0x400, 0x400) with layer 3's
   camera there; four frames to the next. 'kept_third' word whose low half receives the redraw's column scratch (the
   original's D3). */
void match_scene::intro_cue_redraw_far(uint32_t &page_bits, uint32_t &kept_third, uint32_t &p_count)
{
	uint32_t column_scratch = 0, columns_left = 0;

	const uint8_t cue = scene_cue;
	cycles((cue != 0u) ? 22 : 20);
	if (cue != 0u)
	{
		cycles(16);
		return;
	}
	scene_substep += 2u;
	scene_timer_b = 4u;
	screen_x = 0x400u;
	screen_y = 0x400u;
	cycles(92);
	plane_main_redraw(pointer_to(MAIN_CAMERA), page_bits, column_scratch, columns_left);
	layer3_cam_x = 0x400u;
	layer3_cam_y = 0x400u;
	cycles(48);
	set_low_word(kept_third, column_scratch);
	set_low_word(p_count, columns_left);
}

/* Substep 0x16: after the frames, the layers set, layer 1's camera at (0, 0x100) and the scene's fill;
   0x3C frames to the next. */
void match_scene::intro_layers_set(uint32_t &fill_tile, uint32_t &fill_attr)
{
	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
		cycles(16);
	else
	{
		scene_substep += 2u;
		cps_layer_ctrl = 0x6CEu;
		obj_pri = 0x4560u;
		put_bank = 0xE000u;
		scene_timer_b = 0x3Cu;
		layer1_cam_x = 0u;
		layer1_cam_y = 0x100u;
		cycles(122);
		fill_attr = fill_setup775_c(fill_tile);
	}
}

/* Substeps 0x1A and 0x1E (the original has them twice, but for the frames): once the objects clear the
   cue, the frames to the next. */
void match_scene::intro_cue_wait(const uint16_t frames)
{
	const uint8_t cue = scene_cue;
	cycles((cue != 0u) ? 22 : 20);
	if (cue == 0u)
	{
		scene_substep += 2u;
		scene_timer_b = frames;
		cycles(32);
	}
	cycles(16);
}

/* Substep 0x1C: after the frames, spawns the objects of set 0x16 with the cue 1. 'kept_word' word handed through to
   the stage object allocator (the original's D1). */
void match_scene::intro_spawn_cue(uint32_t &kept_word, uint32_t &p_object)
{
	uint32_t ignored = 0;

	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		stage_object_set = 0x16u;
		cycles(36);
		stage_objects_spawn(ignored, kept_word, p_object);
		scene_substep += 2u;
		scene_cue = 1u;
		cycles(32);
	}
	cycles(16);
}

/* Substep 0x20: after the frames, the next step with a kill of the tagged tasks pending: in region 2 the
   worker's pause and the first still, elsewhere straight to the pause after it. */
void match_scene::intro_end(void)
{
	const uint16_t left = scene_timer_b;
	scene_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		scene_step += 2u;
		kill_tag_pending = 1u;
		scene_substep = 0u;
		curr_gamestate = 0u;
		const uint8_t region_now = region;
		cycles((region_now == 2u) ? 90 : 88);
		if (region_now != 2u)
		{
			scene_step = STEP_STAGE_RELOAD_WORKER;
			cycles(16);
		}
	}
	cycles(16);
}

/* The intro's screen (the same for the linked intro; the original has it twice): the main plane redrawn
   at (0x200, 0x400) and (0, 0x400), the text layer from 0x90C000 filled with 0x800 tiles 0x80 and 0x800
   tiles 0x8E, then plane B redrawn at its camera's positions about (0x400 to 0x600, 0x400 to 0x700), a
   frame's sleep after each pair. 'redraw_count' cleared, left holding the last plane B redraw's count (the
   original's D4). */
uint32_t match_scene::intro_screen_setup()
{
	uint32_t redraw_count = 0;
	uint32_t plane_page = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	screen_x = 0x200u;
	screen_y = 0x400u;
	cycles(60);
	plane_main_redraw(pointer_to(MAIN_CAMERA), ignored, ignored_2, ignored_3);
	screen_x = 0u;
	screen_y = 0x400u;
	cycles(52);
	plane_main_redraw(pointer_to(MAIN_CAMERA), ignored, ignored_2, ignored_3);
	cycles(22);
	task_sleep(1u);
	uint32_t cell = 0x90C000u;
	uint16_t tile = 0x80u;
	uint16_t count = 0x7FFu;
	cycles(28);
	uint16_t left = 0;
	do
	{
		io_write16(cell, tile);
		cell += 2u;
		io_write16(cell, 0u);
		left = count - 1u;
		count = left;
		cell += 2u;
		cycles((left != 0xFFFFu) ? 30 : 34);
	} while (left != 0xFFFFu);
	tile = 0x8Eu;
	count = 0x7FFu;
	cycles(16);
	do
	{
		io_write16(cell, tile);
		cell += 2u;
		io_write16(cell, 0u);
		left = count - 1u;
		count = left;
		cell += 2u;
		cycles((left != 0xFFFFu) ? 30 : 34);
	} while (left != 0xFFFFu);
	/* (plane B redrawn here with the main plane's camera record: so the original) */
	screen_x = 0x600u;
	screen_y = 0x400u;
	cycles(52);
	plane_b_redraw(pointer_to(MAIN_CAMERA), ignored, ignored_2, ignored_3);
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x400u;
	cycles(60);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, ignored_2, ignored_3);
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x500u;
	cycles(52);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, ignored_2, ignored_3);
	cycles(22);
	task_sleep(1u);
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x600u;
	cycles(52);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, ignored_2, ignored_3);
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x700u;
	cycles(52);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, ignored_2, ignored_3);
	cycles(22);
	task_sleep(1u);
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x500u;
	cycles(52);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, ignored_2, ignored_3);
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x600u;
	cycles(52);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, ignored_2, ignored_3);
	cycles(22);
	task_sleep(1u);
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x700u;
	cycles(52);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, ignored_2, ignored_3);
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0x400u;
	cycles(52);
	plane_b_redraw(pointer_to(PLANE_B_CAMERA), plane_page, ignored_2, redraw_count);
	cycles(14);
	task_sleep(1u);
	return redraw_count;
}

/* The other view's countdown (game state 0): curr_gamestate_timer's frames, then game state 2. */
void match_scene::intro_view_countdown(void)
{
	const uint16_t left = curr_gamestate_timer;
	curr_gamestate_timer = left - 1u;
	cycles((int16_t)left > 1 ? 26 : 24);
	if ((int16_t)left > 1)
	{
		match_scene::intro_view_idle();
		return;
	}
	curr_gamestate += 2u;
	cycles(40);
}

/* The other view's game state 2: nothing (the original has it twice, for either intro). */
void match_scene::intro_view_idle(void)
{
	cycles(16);
}

/* Writes the intro's palette rows from the ROM's 0x00B940 into the graphics RAM: two blocks of eight
   longs each at 0x900340, 0x9009C0 and 0x900DC0. */
uint32_t match_scene::intro_palettes_load(uint32_t count)
{
	uint32_t to = 0x900340u;
	uint32_t from = 0xB940u;
	cycles(38);
	gfxram::eight_longs_put(count, to, from);
	cycles(18);
	gfxram::eight_longs_put(count, to, from);
	to = 0x9009C0u;
	cycles(30);
	gfxram::eight_longs_put(count, to, from);
	cycles(18);
	gfxram::eight_longs_put(count, to, from);
	to = 0x900DC0u;
	cycles(30);
	gfxram::eight_longs_put(count, to, from);
	cycles(10);
	gfxram::eight_longs_put(count, to, from);
	return count;
}

/* The linked intro's load (substep 0): the scenery 0x1A's objects (set 0x45) and graphics, with the
   board's offset into the linked scene (its id x 0x10, 0x40 more every other time); layer A's columns at
   the screen positions (0 to 0x300, 0x700 to 0x500) and layer B's at its camera's (0 to 0x100, 0 to
   0x700), a frame's sleep after each pair; the other view's swap set; then the scenery 0x14's as the
   intro's load. The other view's countdown runs 0x80 frames. 'task_word' left as the spawned task's argument (the
   original's D1). 'entry_offset' cleared, handed to the task spawn (the original's D2). 'palette_count' cleared,
   left holding the intro palettes' count (the original's D3). 'screen_scratch' cleared, handed to the intro screen
   setup (the original's D4). 'cleared_end' left as the world reset and spawns leave it (the original's A4). */
void match_scene::linked_intro_load(uint32_t &task_word, uint32_t &entry_offset, uint32_t &palette_count, uint32_t &screen_scratch, uint32_t &cleared_end)
{
	entry_offset = 0;
	palette_count = 0;
	screen_scratch = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	scene_substep += 2u;
	cycles(34);
	world_reset(ignored, cleared_end);
	stage_object_set = 0x45u;
	stage_number = 0x1Au;
	stage_number_shown = 0x1Au;
	scroll_tiles_scene = 0x1Au;
	uint16_t offset = (uint16_t)((uint32_t)link_board_id << 4);
	const uint8_t count = linked_scene_count;
	cycles((count & 1u) == 0u ? 120 : 118);
	if ((count & 1u) != 0u)
	{
		offset += 0x40u;
		cycles(8);
	}
	linked_scene_count++;
	linked_scene_offset = offset;
	cycles(48);
	stage_objects_spawn(ignored_2, ignored, cleared_end);
	cycles(18);
	intro_gfx_load(0x1Au, 0x1Au);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	for (uint32_t put = 0; put < 12u; put++)
	{
		screen_x = (uint16_t)((put & 3u) << 8);
		screen_y = (uint16_t)(0x700u - ((put >> 2) << 8));
		cycles((put == 0u) ? 60 : 52);
		scene_layer_a_columns_put(pointer_to(MAIN_CAMERA));
		if ((put & 1u) != 0u)
		{
			cycles(22);
			task_sleep(1u);
		}
	}
	for (uint32_t put = 0; put < 16u; put++)
	{
		stage_cam_x1 = (uint16_t)((put >> 3) << 8);
		stage_cam_y1 = (uint16_t)((put & 7u) << 8);
		cycles((put == 0u) ? 60 : 52);
		scene_layer_b_columns_put(pointer_to(PLANE_B_CAMERA));
		if ((put & 1u) != 0u && put != 15u)
		{
			cycles(22);
			task_sleep(1u);
		}
	}
	swap_b_screen_x = 0u;
	swap_b_screen_y = 0u;
	saved_camera_publish_xy = 0u;
	saved_layer_b_plane_xy = 0x80000u;
	cycles(98);
	/* (a test the original always passes: the other branch, never taken, kept 0x6CE, 0x3560 and 0x8000,
	   with 58 cycles) */
	saved_cps_layer_ctrl = 0xB4Eu;
	saved_obj_pri = 0x4630u;
	saved_put_bank = 0xE000u;
	cycles(48);
	scene_cue = 0u;
	stage_object_set = 0u;
	stage_number = 0x14u;
	stage_number_shown = 0x14u;
	scroll_tiles_scene = 0x14u;
	cycles(100);
	stage_objects_spawn(ignored_2, ignored, cleared_end);
	cycles(18);
	gfxram::common_blocks_load();
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	curr_gamestate_timer = 0x80u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0x100u;
	cycles(66);
	screen_scratch = match_scene::intro_screen_setup();
	cycles(18);
	palette_count = match_scene::intro_palettes_load(palette_count);
	uint16_t coin_text = 0x380Eu;
	const uint8_t region_now = region;
	cycles((region_now == 0xAu) ? 34 : 32);
	if (region_now != 0xAu)
	{
		coin_text = 0x3810u;
		cycles(8);
	}
	const uint8_t free_play_on = free_play;
	cycles((free_play_on == 0u) ? 22 : 20);
	if (free_play_on != 0u)
	{
		coin_text++;
		cycles(4);
	}
	scene_timer_b = 0x12Cu;
	cycles(42);
	spawn_request_post(coin_text, 0x101u, ignored_3, cleared_end);
	cps_layer_ctrl = 0xB40u;
	obj_pri = 0x4630u;
	put_bank = 0xE000u;
	const uint32_t task_arg = 3u;
	cycles(74);
	task_spawn_when_free(2u, (uint16_t)task_arg, entry_offset, palette_count);
	task_word = task_arg;
}

/* The linked intro's other view, game state 0: as intro_view_countdown, with the sound 0x33 at its
   end. */
void match_scene::linked_intro_view_countdown(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint16_t left = curr_gamestate_timer;
	curr_gamestate_timer = left - 1u;
	cycles((int16_t)left > 1 ? 26 : 24);
	if ((int16_t)left > 1)
	{
		match_scene::intro_view_idle();
		return;
	}
	curr_gamestate += 2u;
	cycles(34);
	sound_req_id(0x33u, kept_id, kept_pan, kept_third, kept_pointer);
}

/* The demo's start (substep 0, 0x00C61A) by curr_gamestate: the pick, then the reset. 'jump_offset' left holding the
   gamestate's jump offset (the original's D1). 'kept_pan' second word handed through to the demo reset (the
   original's D2). */
void match_scene::demo_start(uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint16_t gamestate = curr_gamestate;
	set_low_word(jump_offset, match_scene_demo_start_table[(int16_t)gamestate / 2]);
	cycles(40);
	switch (gamestate)
	{
	case 0x0u:
		match_scene::demo_pick();
		return;
	case 0x2u:
		match_scene::demo_reset(jump_offset, kept_pan, kept_third, kept_pointer);
		return;
	default:
		invalid_jump(match_scene_demo_start_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Picks the next of the eight demos: its ladder entry (the stage), its two players' input recordings
   (with debug switches 0x80 and 0x40 on: the graphics RAM at 0x924000 and 0x926000, cleared, where they
   are recorded) and its entry at 0x00C66E: each player's character, portrait and whether that side is
   the one a challenger joins on. Both players' session fields are cleared first. */
void match_scene::demo_pick(void)
{
	curr_gamestate += 2u;
	scene_cue = 0u;
	ending_fight = 0u;
	uint16_t demo_x2 = demo_index;
	demo_index++;
	demo_index &= 7u;
	demo_x2 = (uint16_t)(demo_x2 * 2u);
	demo_ladder_entry = match_scene_step_6_substep_0_gamestate_0_demo_ladder_entry[(int16_t)demo_x2 / 2];
	ladder_group = (uint8_t)demo_ladder_entry;
	const uint16_t demo_x4 = (uint16_t)(demo_x2 * 2u);
	uint32_t p1_inputs = TABLE32(match_scene_demo_pick_data, (uint32_t)(int16_t)demo_x4);
	uint32_t p2_inputs = TABLE32(match_scene_demo_pick_data_2, (uint32_t)(int16_t)demo_x4);
	const uint8_t switches = debug_switches_a;
	cycles((switches & 0x80u) == 0u ? 224 : 222);
	if ((switches & 0x80u) != 0u)
	{
		const uint8_t switches_2 = debug_switches_a;
		cycles((switches_2 & 0x40u) == 0u ? 26 : 24);
		if ((switches_2 & 0x40u) != 0u)
		{
			p1_inputs = GFX_RAM_924000;
			p2_inputs = GFX_RAM_926000;
			io_write16(GFX_RAM_924002, 0u);
			io_write16(GFX_RAM_924000, 0u);
			io_write16(GFX_RAM_926002, 0u);
			io_write16(GFX_RAM_926000, 0u);
			cycles(72);
		}
	}
	demo_input_p1 = p1_inputs;
	demo_input_p2 = p2_inputs;
	demo_record_end_p1 = 0x925FFCu;
	demo_record_end_p2 = 0x927FFCu;
	demo_run_p1 = 1u;
	demo_run_p2 = 1u;
	const uint32_t entry = 0xC66Eu + (int16_t)(demo_x4 * 2u);
	players[0]->session_arm = 0u;
	players[0]->session_step = 0u;
	players[0]->session_word = 0u;
	players[1]->session_arm = 0u;
	players[1]->session_step = 0u;
	players[1]->session_word = 0u;
	players[0]->session_hold = 0u;
	players[1]->session_hold = 0u;
	players[0]->credit_wait = 0u;
	players[1]->credit_wait = 0u;
	players[0]->human_controlled = 0u;
	players[1]->human_controlled = 0u;
	players[0]->formerly_human = 0u;
	players[1]->formerly_human = 0u;
	players[0]->select_locked = 0u;
	players[1]->select_locked = 0u;
	players[0]->colour = 0u;
	players[1]->colour = 0u;
	players[0]->char_old = 0u;
	players[1]->char_old = 0u;
	players[0]->char_akuma = 0u;
	players[1]->char_akuma = 0u;
	players[0]->versus_win_streak = 0u;
	players[0]->akuma_eligible = 0u;
	players[1]->versus_win_streak = 0u;
	players[1]->akuma_eligible = 0u;
	players[0]->challenged = 0u;
	players[1]->challenged = 0u;
	players[0]->index = PLAYER_1;
	players[1]->index = PLAYER_2;
	players[1]->opponent = 0x844Eu;
	players[0]->opponent = 0x884Eu;
	players[0]->character = CHAR_RYU;
	players[1]->character = CHAR_RYU;
	players[0]->char_saved = 0xFFu;
	players[1]->char_saved = 0xFFu;
	players[0]->restore_saved_char = 0u;
	players[1]->restore_saved_char = 0u;
	players[0]->character = DATA8(entry);
	players[0]->colour = DATA8(entry + 1u);
	const uint8_t p1_joined = DATA8(entry + 2u);
	cycles((p1_joined == 0u) ? 662 : 660);
	if (p1_joined != 0u)
	{
		players[0]->select_locked = 1u;
		players[0]->session_hold = 2u;
		players[0]->session_arm = 4u;
		demo_side_p1 = 1u;
		cycles(64);
	}
	players[1]->character = DATA8(entry + 4u);
	players[1]->colour = DATA8(entry + 5u);
	const uint8_t p2_joined = DATA8(entry + 6u);
	cycles((p2_joined == 0u) ? 62 : 60);
	if (p2_joined != 0u)
	{
		players[1]->select_locked = 1u;
		players[1]->session_hold = 2u;
		players[1]->session_arm = 4u;
		demo_side_p1 = 0u;
		cycles(64);
	}
	cycles(16);
}

/* The demo's reset: a random time limit for the demo fight (from the table at 0x00C86C), a sound
   command, the world's and the match work's reset with the difficulty, the ladder built with the demo's
   stage, and the scene's fill; the demo fight next. 'rng_taps' handed to the rng, sound request and fill setup (the
   original's D1). 'kept_pan' second word handed through to the sound request and fill setup (the original's D2). */
void match_scene::demo_reset(uint32_t &rng_taps, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	bool zero = false;
	uint32_t ignored = 0;

	scene_substep += 2u;
	curr_gamestate = 0u;
	unread_8314 = 0u;
	cycles(66);
	const uint32_t random = rng(rng_taps, zero);
	match_scene_timeout = match_scene_demo_reset_data[(random & 0x1Eu) / 2u];
	cycles(48);
	sound_req_command(rng_taps, kept_pan, kept_third, kept_pointer);
	cycles(18);
	world_reset(ignored, kept_pointer);
	cycles(18);
	match_work_reset_and_difficulty();
	ladder_built = 1u;
	ladder_group = (uint8_t)demo_ladder_entry;
	stage_number = demo_ladder_entry;
	cycles(66);
	fill_setup76_bc(rng_taps, kept_pan);
}

/* The demo fight (substep 2, 0x00C898) by curr_gamestate: the match state's reset, the fight's load, its
   intro, the fight itself until its time limit or its end, then the challenger. 'jump_offset' the scene's carried
   word, left with the step table's offset in its low word (the original's D1). 'carried_pan' the second word carried
   through the frames, as a sound pan (the original's D2). 'carried_pointer' the pointer carried through the frames
   (the original's A4). */
void match_scene::demo_fight(uint32_t &jump_offset, uint32_t &carried_pan, uint32_t &kept_entry, uint32_t &left_body_offset, uint32_t &carried_pointer)
{
	const uint16_t gamestate = curr_gamestate;
	set_low_word(jump_offset, match_scene_demo_fight_table[(int16_t)gamestate / 2]);
	cycles(40);
	switch (gamestate)
	{
	case 0x0u:
		jump_offset = match_state_reset_next_gamestate(carried_pan);
		return;
	case 0x2u:
		match_scene::demo_fight_load(jump_offset, carried_pan, kept_entry, left_body_offset, carried_pointer);
		return;
	case 0x4u:
		jump_offset = match_scene::fight_intro_wait(carried_pan, kept_entry, left_body_offset, carried_pointer);
		return;
	case 0x6u:
		match_scene::demo_fight_play(jump_offset, carried_pan, kept_entry, left_body_offset, carried_pointer);
		return;
	case 0x8u:
		match_scene::challenger(jump_offset, carried_pan, kept_entry, carried_pointer);
		return;
	default:
		invalid_jump(match_scene_demo_fight_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The fight's load (0x00C8B6) by game_step_b: the world and the difficulty's camera, the graphics and
   portraits, the timer and objects, the HUD once the stage's camera is ready, then the start. Also the
   challenger match's (game state 6 of it). 'jump_offset' left holding the step's jump offset (the original's D1).
   'kept_entry' word handed through to the HUD and start steps (the original's D3). */
void match_scene::demo_fight_load(uint32_t &jump_offset, uint32_t &copy_count_2, uint32_t &kept_entry, uint32_t &left_body_offset, uint32_t &object)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_offset, match_scene_demo_fight_load_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		/* (the original's own copy at 0x00C8C0: the same C) */
		match_scene::fight_load_reset(jump_offset, copy_count_2, object);
		return;
	case 0x2u:
		match_scene::demo_fight_load_gfx(jump_offset, copy_count_2);
		return;
	case 0x4u:
		match_scene::demo_fight_load_objects(jump_offset, object);
		return;
	case 0x6u:
		match_scene::demo_fight_load_hud(jump_offset, copy_count_2, kept_entry, left_body_offset, object);
		return;
	case 0x8u:
		match_scene::demo_fight_load_start(jump_offset, copy_count_2, kept_entry, left_body_offset, object);
		return;
	default:
		invalid_jump(match_scene_demo_fight_load_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The fight's load, game step 2: the palette page, the stage's graphics word and both players'
   portraits. 'copy_count' the portrait copy's count left (the original's D1). 'copy_count_2' the portrait copy's
   inner count left (the original's D2). */
void match_scene::demo_fight_load_gfx(uint32_t &copy_count, uint32_t &copy_count_2)
{
	copy_count = 0;
	copy_count_2 = 0;

	game_step_b += 2u;
	cycles(34);
	palette_page_load();
	cycles(18);
	stage_gfx_word_set();
	cycles(12);
	player_colours_load(copy_count, copy_count_2);
}

/* The fight's load, game step 4: the round timer at 99 (its divider 0x3C), the objects 0x88 and 0x89 and
   the stage's pool objects. 'kept_word' word handed through to the stage pool allocation (the original's D1).
   'kept_object' object the spawns start from, left as the last spawned (the original's A4). */
void match_scene::demo_fight_load_objects(uint32_t &kept_word, uint32_t &kept_object)
{
	game_step_b += 2u;
	round_timer = 0x99u;
	round_timer_div = 0x3Cu;
	cycles(52);
	kept_object = address_of(object_methods(pointer_to(kept_object)).spawn_glide_88_pair());
	cycles(20);
	kept_object = object_methods(pointer_to(kept_object)).spawn_ending_intro_89();
	cycles(12);
	stage_pool_objects_alloc(kept_word, kept_object);
}

/* The fight's load, game step 6: the camera's overlays until the stage's camera is ready; then the high
   score, the round timer and the players placed. */
void match_scene::demo_fight_load_hud(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &object)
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

/* The fight's load, game step 8: runs the camera's overlays until the screen stops moving, then the
   fight's intro: the test frame tick, Akuma's sound, the players frozen for the round's opening, and
   task 2 (3). 'task_word' handed to the overlay and sound, left as the spawned task's argument (the original's D1). */
void match_scene::demo_fight_load_start(uint32_t &task_word, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	uint16_t before = 0, now = 0;

	do
	{
		game_timer_c = screen_x;
		cycles(40);
		overlay_announce_camera(task_word, entry_offset, kept_entry, left_body_offset, kept_pointer);
		before = game_timer_c;
		now = screen_x;
		cycles((before != now) ? 34 : 32);
	} while (before != now);
	curr_gamestate += 2u;
	game_step_b = 0u;
	cycles(52);
	test_frame_tick_arm();
	cycles(18);
	sound_req_d5_if_akuma(task_word, entry_offset, kept_entry, kept_pointer);
	players_frozen = 1u;
	round_intro_phase = 1u;
	round_opening = 1u;
	const uint32_t task_arg = 3u;
	cycles(70);
	task_spawn_when_free(2u, (uint16_t)task_arg, entry_offset, kept_entry);
	task_word = task_arg;
}

/* The fight's intro: the frame service and the sprite pass until the players are freed, then the fight.
   The original has it twice (0x00C95C and the linked demo's 0x00CF00). */
uint32_t match_scene::fight_intro_wait(uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	const uint8_t frozen = players_frozen;
	cycles((frozen != 0u) ? 22 : 20);
	if (frozen == 0u)
	{
		curr_gamestate += 2u;
		cycles(16);
	}
	cycles(20);
	uint32_t origin_y = frame_service_step(attributes, tile_count, scratch, queue_stack);
	cycles(12);
	overlay_announce_sprite_pass(origin_y, attributes, tile_count, scratch, queue_stack);
	return origin_y;
}

namespace
{

/* The demo fight's end (the original has it twice in demo_fight_play): the challenger next, the latchable
   sprite pass, and the sound 0x38, centred when the challenger joins on player 1's side, else panned. 'sound_id'
   handed to the sprite pass, left holding the sound requested (the original's D1). */
void demo_fight_over(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third, uint32_t &scratch, uint32_t &kept_pointer)
{
	curr_gamestate += 2u;
	cycles(36);
	sprite::pass_arm_latchable(sound_id, sound_pan, third, scratch, kept_pointer);
	set_low_word(sound_id, 0x38u);
	const uint8_t p1_side = demo_side_p1;
	cycles((p1_side != 0u) ? 30 : 28);
	if (p1_side != 0u)
	{
		cycles(10);
		sound_req_centred(sound_id, sound_pan, third, kept_pointer);
		return;
	}
	cycles(10);
	sound_req_pan_fixed(sound_id, sound_pan, third, kept_pointer);
}

} /* namespace */

/* The demo fight: until its time limit runs out or the round's result ends it, the round's result, the
   life and super bars and the fight's frame. 'work' work word the round's result, life bars and frame passes leave
   (the original's D1). 'carried_pan' the second word carried through the frames, as a sound pan (the original's D2).
   'carried_third' the third word carried through the frames (the original's D3). 'carried_scratch' the scratch word
   carried through the frames (the original's D4). */
void match_scene::demo_fight_play(uint32_t &work, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint16_t left = match_scene_timeout;
	match_scene_timeout = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left == 1u)
	{
		demo_fight_over(work, carried_pan, carried_third, carried_scratch, kept_pointer);
		return;
	}
	cycles(20);
	resolve_round_result(work, carried_pan, carried_third);
	const uint8_t ended = round_end_suppress;
	cycles((ended != 0u) ? 22 : 20);
	if (ended != 0u)
	{
		demo_fight_over(work, carried_pan, carried_third, carried_scratch, kept_pointer);
		return;
	}
	cycles(20);
	life_bars_gate(work, carried_third);
	cycles(20);
	super_bars_p1_gate(work, carried_pan, carried_third, carried_scratch);
	cycles(10);
	scene_fight_frame_step(work, carried_pan, carried_third, carried_scratch, kept_pointer);
}

/* The challenger (0x00C9BC) by game_step_b: the text, its blinking, then the challenger joins. 'jump_offset' left
   holding the step's jump offset (the original's D1). */
void match_scene::challenger(uint32_t &jump_offset, uint32_t &last_position, uint32_t &kept_entry, uint32_t &cleared_end)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_offset, match_scene_challenger_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		last_position = match_scene::challenger_text(jump_offset);
		return;
	case 0x2u:
		match_scene::challenger_text_blink(jump_offset, last_position, kept_entry);
		return;
	case 0x4u:
		match_scene::challenger_join(jump_offset, cleared_end);
		return;
	default:
		invalid_jump(match_scene_challenger_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Puts the challenger's text (lists 0x23 and 0x24), for 0x78 frames blinking every six. */
uint32_t match_scene::challenger_text(uint32_t &line_attr)
{
	game_step_b += 2u;
	curr_gamestate_timer = 0x78u;
	game_timer_b = 6u;
	game_timer_c = 0u;
	uint32_t list = 0x23u;
	cycles(90);
	put_list(list, line_attr);
	list = 0x24u;
	cycles(18);
	return put_list(list, line_attr);
}

/* Every sixth frame puts the text's other look (lists 0x25 and 0x26, or 0x23 and 0x24 again); after the
   frames, task 0xC1C (2) with spawn_busy. 'line_attr' the text lines' attributes, left as the spawned task's
   argument (the original's D1). 'last_position' left as the text put leaves it, handed to the task spawn (the
   original's D2). */
void match_scene::challenger_text_blink(uint32_t &line_attr, uint32_t &last_position, uint32_t &kept_entry)
{
	uint32_t list = 0;

	const uint16_t left = curr_gamestate_timer;
	curr_gamestate_timer = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		const uint16_t blink_left = game_timer_b;
		game_timer_b = blink_left - 1u;
		cycles((blink_left == 1u) ? 26 : 24);
		if (blink_left != 1u)
		{
			cycles(16);
			return;
		}
		game_timer_b = 6u;
		const uint8_t other_look = (uint8_t)(game_timer_c >> 8u) ^ 1u;
		game_timer_c = (game_timer_c & 0xFFu) | ((other_look & 0xFFu) << 8u);
		cycles((other_look != 0u) ? 46 : 44);
		if (other_look != 0u)
		{
			list = 0x25u;
			cycles(26);
			put_list(list, line_attr);
			list = 0x26u;
			cycles(18);
			last_position = put_list(list, line_attr);
			return;
		}
		list = 0x23u;
		cycles(26);
		put_list(list, line_attr);
		list = 0x24u;
		cycles(18);
		last_position = put_list(list, line_attr);
		return;
	}
	game_step_b += 2u;
	spawn_busy = 1u;
	line_attr = 2u;
	cycles(54);
	task_spawn_when_free(0xC1Cu, (uint16_t)line_attr, last_position, kept_entry);
}

/* Once the task is done: the challenger match next, with the world's reset, its time limit (0x708), the
   challenger's side joining (its player's session armed, the opponent's byte 0x38E set). 'kept_word' word handed
   through to the world reset (the original's D1). */
void match_scene::challenger_join(uint32_t &kept_word, uint32_t &cleared_end)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		scene_substep += 2u;
		curr_gamestate = 0u;
		game_step_b = 0u;
		cycles(66);
		world_reset(kept_word, cleared_end);
		match_scene_timeout = 0x708u;
		const uint8_t p1_side = (uint8_t)demo_side_p1;
		players_joining |= shl32(1u, (int)(p1_side & 7u));
		ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);
		cycles(p1_side == 0u ? 66 : 64);
		if (p1_side != 0u)
		{
			player = pointer_to(0xFFFF884Eu);
			cycles(8);
		}
		player->session_hold = 2u;
		player->session_arm = 4u;
		mem_write8((int16_t)player->opponent + 0x38Eu, 1u);
		cycles(60);
	}
	cycles(16);
}

/* The challenger match (substep 4, 0x00CA8A) by curr_gamestate: the select screen, the versus screen,
   the match state's reset, the fight's load, its intro, the fight, then its end. 'jump_offset' the scene's carried
   word, left with the step table's offset in its low word (the original's D1). 'carried_pan' the second word carried
   through the frames, as a sound pan (the original's D2). 'carried_third' the third word carried through the frames
   (the original's D3). 'carried_scratch' the scratch word carried through the frames (the original's D4).
   'carried_pointer' the pointer carried through the frames (the original's A4). */
void match_scene::challenger_match(uint32_t &jump_offset, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &carried_pointer)
{
	const uint16_t gamestate = curr_gamestate;
	set_low_word(jump_offset, match_scene_challenger_match_table[(int16_t)gamestate / 2]);
	cycles(40);
	switch (gamestate)
	{
	case 0x0u:
		jump_offset = match_scene::challenger_select(carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0x2u:
		match_scene::versus_screen(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0x4u:
		jump_offset = match_state_reset_next_gamestate(carried_pan);
		return;
	case 0x6u:
		match_scene::demo_fight_load(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0x8u:
		jump_offset = match_scene::fight_intro_wait(carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0xAu:
		match_scene::challenger_fight_play(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0xCu:
		match_scene::challenger_match_end(jump_offset, carried_pan, carried_third, carried_pointer);
		return;
	default:
		invalid_jump(match_scene_challenger_match_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The select screen with the inputs distributed (and mirrored by facing), until it is finished. 'p2_x' left holding
   player 2's x from the input mirror, handed to the select dispatch (the original's D1). 'scratch' scratch word
   handed through to the select dispatch (the original's D4). */
uint32_t match_scene::challenger_select(uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &ring)
{
	uint32_t p2_x = 0;
	uint32_t p2_inputs = 0;

	cycles(18);
	input_distribute();
	cycles(18);
	input_facing_mirror(p2_inputs, p2_x);
	cycles(24);
	select::dispatch(0u, p2_x, spawn_offset, spawn_entry, scratch, ring);
	const uint8_t finished = select_finished;
	cycles((finished == 0u) ? 22 : 20);
	if (finished != 0u)
	{
		curr_gamestate += 2u;
		cycles(16);
	}
	cycles(16);
	return p2_x;
}

/* The versus screen (0x00CAC0) by game_step_b: its load, its scroll, then the wait for its task. 'kept_word' word
   handed through to the versus steps (the original's D1). 'kept_pan' second word handed through to the versus steps
   (the original's D2). 'kept_third' third word handed through to the versus steps (the original's D3). 'scratch'
   scratch word handed through to the versus steps (the original's D4). 'kept_pointer' pointer handed through to the
   versus steps (the original's A4). */
void match_scene::versus_screen(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;
	const uint16_t offset = match_scene_versus_screen_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0x0u:
		match_scene::versus_screen_load(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		return;
	case 0x2u:
		match_scene::versus_screen_scroll(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		return;
	case 0x4u:
		match_scene::versus_screen_wait();
		return;
	default:
		invalid_jump(match_scene_versus_screen_table_ADDRESS + (int16_t)offset);
	}
}

/* Loads the versus screen: the layers set, the world's reset, the objects of set 0x12, the scenery 0x11
   with plane B at (0, 0), the tiles, player 2's portrait, two palette words 0xA, the sound 0x35 and task
   2 (2); 0x3C frames. 'task_word' cleared, handed to the portrait and sound, left as the spawned task's argument
   (the original's D1). 'kept_pan' second word handed through to the portrait, sound and task spawn (the original's
   D2). 'rows_put' left as plane B's redraw leaves it, handed on to the portrait, sound and task (the original's D3).
   'scratch' cleared, handed to the portrait blit (the original's D4). 'cleared_end' left as the world reset and
   spawns leave it (the original's A4). */
void match_scene::versus_screen_load(uint32_t &task_word, uint32_t &kept_pan, uint32_t &rows_put, uint32_t &scratch, uint32_t &cleared_end)
{
	task_word = 0;
	scratch = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_b += 2u;
	game_timer_b = 0x3Cu;
	cps_layer_ctrl = 0x12CEu;
	obj_pri = 0x4570u;
	put_bank = 0xC000u;
	scroll_tiles_scene = 0x11u;
	cycles(114);
	world_reset(ignored, cleared_end);
	stage_object_set = 0x12u;
	cycles(36);
	stage_objects_spawn(ignored_2, ignored, cleared_end);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	cycles(92);
	const uint32_t last_run = plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, rows_put, ignored_3);
	cycles(18);
	stage_tiles_load(last_run);
	cycles(20);
	portrait_p2_blit_b(task_word, kept_pan, rows_put, scratch);
	io_write16(GFX_RAM_9003EC, 0xAu);
	io_write16(GFX_RAM_9003EE, 0xAu);
	cycles(74);
	sound_req_id(0x35u, task_word, kept_pan, rows_put, cleared_end);
	task_word = 2u;
	cycles(22);
	task_spawn_when_free(2u, (uint16_t)task_word, kept_pan, rows_put);
}

/* Scrolls plane B (two right and one down a frame) with the class-0x08 overlays and the sprite pass for
   the frames; then task 0xC1C (2) with spawn_busy and the latchable sprite pass. 'kept_word' word handed to the
   layer and overlays, left as the spawned task's argument (the original's D1). 'kept_pan' second word handed through
   to the layer, overlays and task spawn (the original's D2). 'kept_third' third word handed through to the layer,
   overlays and task spawn (the original's D3). 'scratch' scratch word handed through to the overlays (the original's
   D4). 'kept_pointer' pointer handed through to the overlays (the original's A4). */
void match_scene::versus_screen_scroll(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t left = game_timer_b;
	game_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		layer_b_follow_mode = 4u;
		layer_b_follow_mode_y = 0u;
		stage_cam_x1 += 2u;
		stage_cam_y1++;
		cycles(92);
		layer_b_tiles(PLANE_B_CAMERA, kept_word, kept_pan, kept_third);
		cycles(20);
		overlay_announce_obj8(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		return;
	}
	game_step_b += 2u;
	spawn_busy = 1u;
	kept_word = 2u;
	cycles(62);
	task_spawn_when_free(0xC1Cu, (uint16_t)kept_word, kept_pan, kept_third);
	cycles(12);
	sprite::pass_arm_latchable(kept_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* Once the task is done, the next game state. (The original's copy of an ending's wait, the same C at
   its own addresses.) */
void match_scene::versus_screen_wait(void)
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

/* The challenger match's fight: as the demo fight's; at its time limit or its end, the latchable sprite
   pass and the worker (task 0x36, 2). 'work' work word the round's result, life bars and frame passes leave (the
   original's D1). 'carried_pan' the second word carried through the frames, as a sound pan (the original's D2).
   'carried_third' the third word carried through the frames (the original's D3). 'carried_scratch' the scratch word
   carried through the frames (the original's D4). */
void match_scene::challenger_fight_play(uint32_t &work, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &queue_stack)
{
	const uint16_t left = match_scene_timeout;
	match_scene_timeout = left - 1u;
	cycles((left == 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(20);
		resolve_round_result(work, carried_pan, carried_third);
		const uint8_t ended = round_end_suppress;
		cycles((ended != 0u) ? 22 : 20);
		if (ended == 0u)
		{
			cycles(20);
			life_bars_gate(work, carried_third);
			cycles(20);
			super_bars_p1_gate(work, carried_pan, carried_third, carried_scratch);
			cycles(10);
			scene_fight_frame_step(work, carried_pan, carried_third, carried_scratch, queue_stack);
			return;
		}
	}
	curr_gamestate += 2u;
	cycles(36);
	sprite::pass_arm_latchable(work, carried_pan, carried_third, carried_scratch, queue_stack);
	worker_done = 0u;
	set_low_word(work, 2u);
	cycles(42);
	task_spawn_when_free(0x36u, (uint16_t)work, carried_pan, carried_third);
}

/* Once the worker is done: the next step, every game step cleared, a sound command, the world's reset
   and the tagged tasks killed. 'killed_tag' handed to the sound and reset, left as the tagged kill leaves it (the
   original's D1). 'last_block' handed to the sound and reset, left as the tagged kill leaves it (the original's A4). */
void match_scene::challenger_match_end(uint32_t &killed_tag, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &last_block)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	scene_step += 2u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	cycles(82);
	sound_req_command(killed_tag, kept_pan, kept_third, last_block);
	cycles(18);
	world_reset(killed_tag, last_block);
	kill_tag_request = 1u;
	cycles(26);
	task_kill_tagged(killed_tag, last_block);
}

/* The linked demo's start (substep 0): the next of the three linked demos (its ladder entry, and from
   its entry at 0x00CC8E the board's two players' characters by its id, the slots' sources and the linked
   characters), both players' session fields cleared and locked in, a sound command, the world's and the
   match work's reset, the ladder built, the scene's fill and the coin text (0x3812, 0x3813 on free
   play). 'kept_word' handed to the sound and fill setup, left as the coin text's task argument (the original's D1).
   'kept_pan' second word handed through to the sound, fill setup and spawn (the original's D2). 'kept_pointer'
   pointer handed through to the sound request and spawn (the original's A4). */
void match_scene::linked_demo_start(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0, ignored_2 = 0;

	scene_substep += 2u;
	scene_cue = 0u;
	versus_backdrop_flag = 0u;
	ending_fight = 0u;
	uint16_t demo = linked_demo_index;
	linked_demo_index++;
	const uint16_t next = linked_demo_index;
	cycles((next != 3u) ? 118 : 116);
	if (next == 3u)
	{
		linked_demo_index = 0u;
		cycles(16);
	}
	linked_demo_current = demo;
	demo = (uint16_t)(demo * 2u);
	demo_ladder_entry = TABLE16(match_scene_linked_demo_start_data, (uint32_t)(int16_t)demo);
	const uint32_t entry = 0xCC8Eu + (int16_t)((uint32_t)demo << 2);
	uint16_t slot = (uint16_t)(link_board_id * 2u);
	players[0]->character = DATA8(entry + slot);
	players[0]->colour = (uint8_t)slot;
	slot++;
	players[1]->character = DATA8(entry + slot);
	players[1]->colour = (uint8_t)slot;
	slot_source_a(0) = (slot_source_a(0) & 0xFFFFFFu) | ((DATA8(entry) & 0xFFu) << 24u);
	linked_characters(0) = DATA8(entry + 1u);
	linked_characters(1) = DATA8(entry + 2u);
	linked_characters(2) = DATA8(entry + 3u);
	slot_source_4 = DATA8(entry + 4u);
	slot_source_5 = DATA8(entry + 5u);
	slot_source_6 = DATA8(entry + 6u);
	slot_source_7 = DATA8(entry + 7u);
	players[0]->session_arm = 0u;
	players[0]->session_step = 0u;
	players[0]->session_word = 0u;
	players[1]->session_arm = 0u;
	players[1]->session_step = 0u;
	players[1]->session_word = 0u;
	players[0]->session_hold = 0u;
	players[1]->session_hold = 0u;
	players[0]->credit_wait = 0u;
	players[1]->credit_wait = 0u;
	players[0]->char_old = 0u;
	players[1]->char_old = 0u;
	players[0]->char_akuma = 0u;
	players[1]->char_akuma = 0u;
	players[0]->versus_win_streak = 0u;
	players[0]->akuma_eligible = 0u;
	players[1]->versus_win_streak = 0u;
	players[1]->akuma_eligible = 0u;
	players[0]->challenged = 0u;
	players[1]->challenged = 0u;
	players[0]->human_controlled = 0u;
	players[1]->human_controlled = 0u;
	players[0]->formerly_human = 0u;
	players[1]->formerly_human = 0u;
	players[0]->select_locked = 0u;
	players[1]->select_locked = 0u;
	players[0]->index = PLAYER_1;
	players[1]->index = PLAYER_2;
	players[1]->opponent = 0x844Eu;
	players[0]->opponent = 0x884Eu;
	players[0]->char_saved = 0xFFu;
	players[1]->char_saved = 0xFFu;
	players[0]->restore_saved_char = 0u;
	players[1]->restore_saved_char = 0u;
	/* (player 1's session_arm is not set here, player 2's is set: so the original) */
	players[0]->select_locked = 1u;
	players[0]->session_hold = 2u;
	players[1]->session_arm = 4u;
	players[1]->select_locked = 1u;
	players[1]->session_hold = 2u;
	players[1]->session_arm = 4u;
	unread_8314 = 0u;
	cycles(866);
	sound_req_command(kept_word, kept_pan, kept_third, kept_pointer);
	cycles(18);
	world_reset(ignored, ignored_2);
	cycles(18);
	match_work_reset_and_difficulty();
	ladder_built = 1u;
	stage_number = demo_ladder_entry;
	slot_round_8 = (uint8_t)linked_demo_current;
	cycles(74);
	fill_setup74_bc(kept_word, kept_pan);
	uint16_t coin_text = 0x3812u;
	const uint8_t free_play_on = free_play;
	cycles((free_play_on == 0u) ? 30 : 28);
	if (free_play_on != 0u)
	{
		coin_text = 0x3813u;
		cycles(8);
	}
	kept_word = 0x101u;
	cycles(18);
	spawn_request_post(coin_text, (uint16_t)kept_word, kept_pan, kept_pointer);
}

/* The linked demo (substep 2, 0x00CC84's second entry) by curr_gamestate: its intro (the linked game's
   own steps), the match state's reset, the fight's load, its intro, the fight, its after-fight, the
   results, then the end. 'jump_offset' the scene's carried word, left with the step table's offset in its low word
   (the original's D1). 'carried_pan' the second word carried through the frames, as a sound pan (the original's D2).
   'carried_third' the third word carried through the frames (the original's D3). 'carried_scratch' the scratch word
   carried through the frames (the original's D4). 'carried_pointer' the pointer carried through the frames (the
   original's A4). */
void match_scene::linked_demo(uint32_t &jump_offset, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &carried_pointer)
{
	const uint16_t gamestate = curr_gamestate;
	set_low_word(jump_offset, match_scene_linked_demo_table[(int16_t)gamestate / 2]);
	cycles(40);
	switch (gamestate)
	{
	case 0x0u:
		match_scene::linked_demo_intro(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0x2u:
		/* (the original's own copy at 0x00CE42: the same C) */
		jump_offset = match_state_reset_next_gamestate(carried_pan);
		return;
	case 0x4u:
		match_scene::linked_demo_fight_load(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0x6u:
		jump_offset = match_scene::fight_intro_wait(carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0x8u:
		match_scene::linked_demo_fight_play(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0xAu:
		match_scene::linked_demo_fight_after(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0xCu:
		match_scene::linked_results(jump_offset, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case 0xEu:
		match_scene::linked_demo_end(jump_offset, carried_pan, carried_third, carried_pointer);
		return;
	default:
		invalid_jump(match_scene_linked_demo_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The linked demo's intro by game_step_b, through the linked game's table (0x0111F6). 'jump_offset' left holding the
   step's jump offset (the original's D1). 'scratch' scratch word handed through to the intro steps (the original's
   D4). 'kept_pointer' pointer handed through to the intro steps (the original's A4). */
void match_scene::linked_demo_intro(uint32_t &jump_offset, uint32_t &fill_second, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	cycles(12);
	const uint32_t step = game_step_b;
	set_low_word(jump_offset, linked_fight_round_setup_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		match_scene::linked_demo_intro_load(step, jump_offset, fill_second, kept_third, scratch, kept_pointer);
		return;
	case 0x2u:
		match_scene::linked_demo_intro_rows(jump_offset, fill_second, kept_third, scratch, kept_pointer);
		return;
	case 0x4u:
		match_scene::linked_demo_intro_worker_wait(jump_offset, fill_second, kept_third, kept_pointer);
		return;
	case 0x6u:
		match_scene::second_handshake(jump_offset, kept_pointer);
		return;
	case 0x8u:
		match_scene::linked_demo_versus_load(jump_offset, fill_second, kept_third, scratch, kept_pointer);
		return;
	case 0xAu:
		match_scene::linked_demo_versus_hold(jump_offset, fill_second, kept_third, scratch, kept_pointer);
		return;
	case 0xCu:
		match_scene::linked_demo_versus_done(jump_offset, fill_second);
		return;
	default:
		invalid_jump(linked_fight_round_setup_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The linked demo fight's load (0x00CE56) by game_step_b: as the demo fight's, with the words' OR, the
   pool objects after the HUD and a time limit of 0x384 frames. 'jump_offset' left holding the step's jump offset
   (the original's D1). 'kept_entry' word handed through to the HUD and start steps (the original's D3).
   'kept_object' object handed to the steps, left as the object load leaves it (the original's A4). */
void match_scene::linked_demo_fight_load(uint32_t &jump_offset, uint32_t &copy_count_2, uint32_t &kept_entry, uint32_t &left_body_offset, uint32_t &kept_object)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_offset, match_scene_linked_demo_fight_load_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		match_scene::fight_load_reset(jump_offset, copy_count_2, kept_object);
		return;
	case 0x2u:
		match_scene::linked_demo_fight_load_gfx(jump_offset, copy_count_2);
		return;
	case 0x4u:
		kept_object = match_scene::linked_demo_fight_load_objects(pointer_to(kept_object));
		return;
	case 0x6u:
		match_scene::linked_demo_fight_load_hud(jump_offset, copy_count_2, kept_entry, left_body_offset, kept_object);
		return;
	case 0x8u:
		match_scene::linked_demo_fight_load_start(jump_offset, copy_count_2, kept_entry, left_body_offset, kept_object);
		return;
	default:
		invalid_jump(match_scene_linked_demo_fight_load_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The fight's load, game step 0 (also the demo fight's): the world's reset and the difficulty's
   camera. 'kept_word' word handed through to the world reset and difficulty setup (the original's D1). 'kept_pan'
   second word handed through to the difficulty setup (the original's D2). */
void match_scene::fight_load_reset(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &cleared_end)
{
	game_step_b += 2u;
	cycles(34);
	world_reset(kept_word, cleared_end);
	cycles(10);
	kept_word = match_setup_difficulty_camera(kept_pan);
}

/* The linked fight's load, game step 2: the palette page, the words' OR, the stage's graphics word and
   both players' portraits. 'copy_count' the portrait copy's count left (the original's D1). 'copy_count_2' the
   portrait copy's inner count left (the original's D2). */
void match_scene::linked_demo_fight_load_gfx(uint32_t &copy_count, uint32_t &copy_count_2)
{
	copy_count = 0;
	copy_count_2 = 0;

	game_step_b += 2u;
	cycles(34);
	palette_page_load();
	cycles(18);
	gfxram::words_or_f000();
	cycles(18);
	stage_gfx_word_set();
	cycles(12);
	player_colours_load(copy_count, copy_count_2);
}

/* The linked fight's load, game step 4: the round timer at 99 (its divider 0x3C) and the objects 0x88
   and 0x89. */
uint32_t match_scene::linked_demo_fight_load_objects(ram_ptr<struct object> object)
{
	game_step_b += 2u;
	round_timer = 0x99u;
	round_timer_div = 0x3Cu;
	cycles(52);
	object = object_methods(object).spawn_glide_88_pair();
	cycles(12);
	return object_methods(object).spawn_ending_intro_89();
}

/* The linked fight's load, game step 6: the camera's overlays until the stage's camera is ready; then the
   high score, the round timer, the stage's pool objects and the players placed. 'kept_object' object handed to the
   overlay, high score table and pool allocation (the original's A4). */
void match_scene::linked_demo_fight_load_hud(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &kept_object)
{
	const uint8_t ready = stage_camera_ready;
	cycles((ready != 0u) ? 22 : 20);
	if (ready == 0u)
	{
		cycles(12);
		overlay_announce_camera(timer_byte, started, attr_word, left_body_offset, kept_object);
		return;
	}
	game_step_b += 2u;
	cycles(36);
	timer_byte = high_score_table_draw(attr_word, left_body_offset, kept_object);
	cycles(18);
	started = draw_round_timer(timer_byte, attr_word);
	cycles(20);
	stage_pool_objects_alloc(timer_byte, kept_object);
	cycles(10);
	players_place_on_screen();
}

/* The linked fight's load, game step 8: as demo_fight_load_start, without the test frame tick and with
   the time limit 0x384. 'task_word' handed to the overlay and sound, left as the spawned task's argument (the
   original's D1). */
void match_scene::linked_demo_fight_load_start(uint32_t &task_word, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	uint16_t before = 0, now = 0;

	do
	{
		game_timer_c = screen_x;
		cycles(40);
		overlay_announce_camera(task_word, entry_offset, kept_entry, left_body_offset, kept_pointer);
		before = game_timer_c;
		now = screen_x;
		cycles((before != now) ? 34 : 32);
	} while (before != now);
	curr_gamestate += 2u;
	game_step_b = 0u;
	cycles(50);
	sound_req_d5_if_akuma(task_word, entry_offset, kept_entry, kept_pointer);
	match_scene_timeout = 0x384u;
	players_frozen = 1u;
	round_intro_phase = 1u;
	round_opening = 1u;
	const uint32_t task_arg = 3u;
	cycles(86);
	task_spawn_when_free(2u, (uint16_t)task_arg, entry_offset, kept_entry);
	task_word = task_arg;
}

/* The linked fight: the sound channels pumped and the round's result; once it ends the round, the
   after-fight with the round counted; otherwise the life bars and, but in a slowdown, the frame service
   with the hit pass. In a slowdown (the KO's), the frames between the skips only run the camera's
   overlays (on the stage 0xC) and the latchable sprite pass, with the frame not counted. 'work' work word the
   round's result, life bars and frame passes leave (the original's D1). 'carried_pan' the second word carried
   through the frames, as a sound pan (the original's D2). 'carried_third' the third word carried through the frames
   (the original's D3). 'carried_scratch' the scratch word carried through the frames (the original's D4).
   'carried_pointer' the pointer carried through the frames (the original's A4). */
void match_scene::linked_demo_fight_play(uint32_t &work, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &carried_pointer)
{
	uint32_t ignored = 0;

	cycles(18);
	link_choices_pump(work, carried_pan, carried_pointer);
	cycles(20);
	resolve_round_result(work, carried_pan, carried_third);
	const uint8_t ended = round_end_suppress;
	cycles((ended != 0u) ? 22 : 20);
	if (ended != 0u)
	{
		curr_gamestate += 2u;
		match_round++;
		cycles(52);
		life_bars_gate(ignored, carried_third);
		cycles(20);
		work = frame_service_step(carried_pan, carried_third, carried_scratch, carried_pointer);
		cycles(12);
		overlay_announce_sprite_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	}
	cycles(20);
	life_bars_gate(work, carried_third);
	cycles(10);
	const uint8_t slow = slowdown;
	cycles((slow == 0u) ? 22 : 20);
	if (slow == 0u)
	{
		cycles(18);
		work = frame_service_step(carried_pan, carried_third, carried_scratch, carried_pointer);
		cycles(20);
		strike_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		cycles(12);
		overlay_announce_sprite_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	}
	const uint8_t slow_left = slowdown;
	slowdown = slow_left - 1u;
	cycles((slow_left != 1u) ? 26 : 24);
	if (slow_left == 1u)
	{
		ko_effect_spawned = 0u;
		cycles(16);
	}
	const uint8_t skip_left = frame_skip_count;
	frame_skip_count = skip_left - 1u;
	cycles((skip_left != 1u) ? 26 : 24);
	if (skip_left != 1u)
	{
		const uint16_t stage = stage_number;
		cycles((stage != 0xCu) ? 26 : 24);
		if (stage == 0xCu)
		{
			cycles(20);
			overlay_announce_camera(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		}
		frame_number--;
		cycles(28);
		sprite::pass_arm_latchable(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	}
	frame_skip_count = frame_skip_reload;
	cycles(20);
	cycles(18);
	work = frame_service_step(carried_pan, carried_third, carried_scratch, carried_pointer);
	cycles(20);
	strike_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
	cycles(12);
	overlay_announce_sprite_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
}

/* After the linked fight: the sound channels pumped, the life bars and the frame's step. 'work' work word the
   round's result, life bars and frame passes leave (the original's D1). */
void match_scene::linked_demo_fight_after(uint32_t &work, uint32_t &received_word, uint32_t &count_2, uint32_t &scratch, uint32_t &last_ring)
{
	cycles(18);
	link_choices_pump(work, received_word, last_ring);
	cycles(20);
	life_bars_gate(work, count_2);
	cycles(12);
	frame_step_dispatch(work, received_word, count_2, scratch, last_ring);
}

/* The linked demo's results (0x00CF68) by game_step_b: the worker's pause, then the winner's screen. 'jump_offset'
   left holding the step's jump offset (the original's D1). */
void match_scene::linked_results(uint32_t &jump_offset, uint32_t &fill_attr, uint32_t &kept_entry, uint32_t &scratch, uint32_t &last_ring)
{
	const uint32_t step = game_step_b;
	set_low_word(jump_offset, match_scene_linked_results_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		match_scene::linked_results_worker(jump_offset, fill_attr, kept_entry, scratch, last_ring);
		return;
	case 0x2u:
		match_scene::linked_winner(jump_offset, fill_attr, kept_entry, scratch, last_ring);
		return;
	default:
		invalid_jump(match_scene_linked_results_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* The results' worker pause (0x00CF7C) by game_step_c, with the sound channels pumped: its start, then
   its wait. 'jump_offset' left holding the step's jump offset (the original's D1). */
void match_scene::linked_results_worker(uint32_t &jump_offset, uint32_t &fill_attr, uint32_t &kept_entry, uint32_t &scratch, uint32_t &last_ring)
{
	cycles(18);
	link_choices_pump(jump_offset, fill_attr, last_ring);
	const uint16_t step = game_step_c;
	set_low_word(jump_offset, match_scene_linked_results_worker_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		match_scene::linked_results_worker_start(jump_offset, fill_attr, kept_entry, scratch, last_ring);
		return;
	case 0x2u:
		match_scene::linked_results_worker_wait(jump_offset, fill_attr, last_ring);
		return;
	default:
		invalid_jump(match_scene_linked_results_worker_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Starts the worker (task 0x1A, 2) with worker_done cleared, and the latchable sprite pass. 'task_word' cleared, the
   worker task's argument, handed on to the sprite pass (the original's D1). 'entry_offset' cleared, handed to the
   task spawn and sprite pass (the original's D2). */
void match_scene::linked_results_worker_start(uint32_t &task_word, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &scratch, uint32_t &queue_stack)
{
	task_word = 0;
	entry_offset = 0;

	game_step_c += 2u;
	worker_done = 0u;
	task_word = 2u;
	cycles(66);
	task_spawn_when_free(0x1Au, (uint16_t)task_word, entry_offset, kept_entry);
	cycles(12);
	sprite::pass_arm_latchable(task_word, entry_offset, kept_entry, scratch, queue_stack);
}

/* Once the worker is done: the winner's screen next, the world's reset and the scene's fill. */
void match_scene::linked_results_worker_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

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
	world_reset(ignored, cleared_end);
	cycles(10);
	fill_setup74_bc(fill_tile, fill_attr);
}

/* The winner's screen (0x00CFEC) by game_step_c: its load, a pause, the boards' exchange of the result,
   the next demo's slots, the versus timer, then a hold; each frame the class-0x08 overlays, the hit pass
   and the sprite pass. 'jump_word' left holding the step's jump offset as the callees leave it (the original's D1).
   'kept_pan' second word handed through to the winner steps and overlays (the original's D2). 'kept_third' third
   word handed through to the winner steps and overlays (the original's D3). 'scratch' scratch word handed through to
   the winner steps and overlays (the original's D4). 'kept_pointer' pointer handed through to the winner steps and
   overlays (the original's A4). */
void match_scene::linked_winner(uint32_t &jump_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	uint32_t jump_offset = jump_word;

	const uint32_t step = game_step_c;
	set_low_word(jump_offset, match_scene_linked_winner_table[(int16_t)step / 2]);
	cycles(48);
	switch (step)
	{
	case 0x0u:
		match_scene::linked_winner_load(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		break;
	case 0x2u:
		match_scene::linked_winner_pause(jump_offset, kept_pan, kept_pointer);
		break;
	case 0x4u:
		match_scene::linked_winner_exchange(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		break;
	case 0x6u:
		match_scene::linked_winner_next(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		break;
	case 0x8u:
		match_scene::linked_winner_versus_timer(jump_offset, kept_pan, kept_third, scratch);
		break;
	case 0xAu:
		match_scene::linked_winner_hold(jump_offset, kept_pan, kept_third);
		break;
	default:
		invalid_jump(match_scene_linked_winner_table_ADDRESS + (int16_t)jump_offset);
	}
	cycles(20);
	overlay_announce_obj8(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
	cycles(20);
	strike_pass(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
	cycles(12);
	jump_word = jump_offset;
	overlay_announce_sprite_pass(jump_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* Loads the winner's screen: the world's reset, a sound command, the cameras and layers, the scenery
   0x1E with its tiles and palettes, plane B for the slot, the winners' portraits, the objects of set
   0x40, the sound 0x36 and task 2 (2); 0x1E frames of pause. 'plane_word' the slot's plane B redraw word, handed to
   the portraits, spawn and sound, left as the task's argument (the original's D1). 'kept_pan' second word handed
   through to the portraits, sound and task spawn (the original's D2). 'kept_third' third word handed through to the
   sound, portraits and task spawn (the original's D3). 'scratch' cleared, handed to the portraits blit (the
   original's D4). 'cleared_end' left as the world reset and spawns leave it (the original's A4). */
void match_scene::linked_winner_load(uint32_t &plane_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &cleared_end)
{
	plane_word = 0;
	scratch = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_c += 2u;
	cycles(34);
	world_reset(ignored, cleared_end);
	cycles(18);
	sound_req_command(ignored, ignored_2, kept_third, cleared_end);
	game_timer_b = 0x1Eu;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0u;
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	scroll_tiles_scene = 0x1Eu;
	cycles(162);
	stage_tiles_load(0u);    /* (the D0 the dispatch left: game_step_c, 0 here) */
	cycles(18);
	gfxram::words_or_f000();
	cycles(18);
	palette_rows_copy_at_0020();
	cycles(20);
	palette_pair_brighten_load();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	cycles(18);
	plane_word = plane_b_redraw_for_slot();
	cycles(20);
	versus_winner_portraits_blit(plane_word, kept_pan, kept_third, scratch);
	stage_object_set = 0x40u;
	cycles(36);
	stage_objects_spawn(ignored_3, plane_word, cleared_end);
	scene_cue = 0u;
	cycles(42);
	sound_req_id(0x36u, plane_word, kept_pan, kept_third, cleared_end);
	set_low_word(plane_word, 2u);
	cycles(26);
	task_spawn_when_free(2u, (uint16_t)plane_word, kept_pan, kept_third);
}

/* The pause, with the sound channels pumped; then the exchange. 'kept_word' word handed through to the sound channel
   pump (the original's D1). 'kept_pan' second word handed through to the sound channel pump (the original's D2). */
void match_scene::linked_winner_pause(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &last_ring)
{
	cycles(18);
	link_choices_pump(kept_word, kept_pan, last_ring);
	const uint16_t left = game_timer_b;
	game_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left == 1u)
	{
		game_step_c += 2u;
		game_step_d = 0u;
		cycles(32);
	}
	cycles(16);
}

/* The boards' exchange of the result by game_step_d: another board's through the table at 0x00D0A8, the
   first board's through the one at 0x00D1BC. 'jump_offset' left holding the step's jump offset (the original's D1).
   'last_ring' pointer handed through to the exchange steps (the original's A4). */
void match_scene::linked_winner_exchange(uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 24);
	const uint16_t step = game_step_d;
	if (board != 0u)
	{
		set_low_word(jump_offset, match_scene_linked_winner_exchange_table[(int16_t)step / 2]);
		cycles(40);
		switch (step)
		{
		case 0x0u:
			match_scene::linked_winner_send();
			return;
		case 0x2u:
			match_scene::linked_winner_await(jump_offset, kept_pan, kept_third, push_depth, last_ring);
			return;
		case 0x4u:
			jump_offset = match_scene::linked_winner_play(kept_pan, kept_third, push_depth, last_ring);
			return;
		default:
			invalid_jump(match_scene_linked_winner_exchange_table_ADDRESS + (int16_t)jump_offset);
		}
	}
	set_low_word(jump_offset, match_scene_linked_winner_exchange_table_2[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		match_scene::linked_winner_keep();
		return;
	case 0x2u:
		match_scene::linked_winner_ready(jump_offset, kept_pan, kept_third, push_depth, last_ring);
		return;
	case 0x4u:
		jump_offset = match_scene::linked_winner_play_b(kept_pan, kept_third, push_depth, last_ring);
		return;
	case 0x6u:
		last_ring = match_scene::linked_winner_collect(last_ring);
		return;
	default:
		invalid_jump(match_scene_linked_winner_exchange_table_2_ADDRESS + (int16_t)jump_offset);
	}
}

/* Another board, game step 0: sends its round's winner (- 0x80) to the first board and keeps it;
   0x1C frames. */
void match_scene::linked_winner_send(void)
{
	game_step_d += 2u;
	game_timer_c = 0x1Cu;
	link_tx_byte = round_winner;
	link_tx_byte -= 0x80u;
	link_tx_full = 1u;
	round_winner_kept = round_winner;
	round_winner = 0u;
	cycles(140);
}

namespace
{

/* The palette words set, both players' portrait tiles, the rows merged and the players placed: the
   winner's screen's ready (the same in linked_winner_await and linked_winner_ready but for where
   linked_no_damage is set and a charge). 'palette_count' left as the palette loops leave their count (the original's
   D1). 'portrait_index' left holding player 2's portrait (the original's D3). 'char_id' left holding player 2's
   character (the original's D4). */
void winner_portraits_load(const bool no_damage_here, const int charge, uint32_t &palette_count, uint32_t &count, uint32_t &portrait_index, uint32_t &char_id)
{
	gfxram_900800_words_set_4000();
	cycles(18);
	palette_count = gfxram_900a00_words_set_4000(palette_count);
	if (no_damage_here)
		linked_no_damage = 1u;
	portrait_index = players[0]->colour;
	char_id = players[0]->character;
	cycles(charge);
	player_colours_merge(0u, count, portrait_index, char_id);
	portrait_index = players[1]->colour;
	char_id = players[1]->character;
	cycles(52);
	player_colours_merge(1u, count, portrait_index, char_id);
	cycles(18);
	palette_count = palette_rows_merge_at_0220(palette_count);
	cycles(10);
	players_place_on_screen();
}

} /* namespace */

/* Another board, game step 2: pumping the link's channels, a byte other than 1 from the first board
   starts the versus round; after the frames, the portraits with the cue 1. 'kept_word' word handed through to the
   round start and portraits load (the original's D1). 'kept_pan' second word handed through to the round start and
   portraits load (the original's D2). 'push_depth' word whose low half is kept, or receives player 2's character
   (the original's D4). */
void match_scene::linked_winner_await(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	const uint16_t kept_depth = (uint16_t)push_depth;
	uint32_t portrait_char = 0;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t received = link_ch1_full;
	cycles((received == 0u) ? 22 : 20);
	if (received != 0u)
	{
		const uint8_t byte = link_ch1_byte;
		cycles((byte != 1u) ? 26 : 24);
		if (byte != 1u)
		{
			versus_round_start(kept_word, kept_pan, kept_third, last_ring);
			set_low_word(push_depth, kept_depth);
			return;
		}
	}
	const uint16_t left = game_timer_c;
	game_timer_c = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(16);
		return;
	}
	game_step_d += 2u;
	scene_cue = 1u;
	cycles(50);
	winner_portraits_load(true, 68, kept_word, kept_pan, kept_third, portrait_char);
	set_low_word(push_depth, portrait_char);
}

/* Another board, game step 4: pumping the link's channels, a byte other than 1 starts the versus round;
   otherwise the players' step and the class-0x04 overlays. 'kept_word' word handed through to the round start,
   player steps and overlay (the original's D1). */
uint32_t match_scene::linked_winner_play(uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	uint32_t kept_word = 0;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t received = link_ch1_full;
	cycles((received == 0u) ? 22 : 24);
	if (received != 0u)
	{
		const uint8_t byte = link_ch1_byte;
		cycles((byte == 1u) ? 26 : 24);
		if (byte != 1u)
		{
			versus_round_start(kept_word, kept_pan, kept_third, last_ring);
			return kept_word;
		}
	}
	cycles(20);
	kept_word = player_step_driver(kept_pan, kept_third, push_depth, last_ring);
	cycles(12);
	overlay_announce_obj4(kept_word, kept_pan, kept_third, last_ring);
	return kept_word;
}

/* The first board, game step 0: its own sound channel ready, its round's winner kept. */
void match_scene::linked_winner_keep(void)
{
	game_step_d += 2u;
	sound_channels_ready |= 1u;
	round_winner_kept = round_winner;
	round_winner = 0u;
	cycles(112);
}

/* The first board, game step 2: with every board's sound channel ready, the versus round starts;
   otherwise the portraits with the cue 1. 'kept_word' word handed through to the pump, round start and portraits
   load (the original's D1). 'kept_pan' second word handed through to the pump, round start and portraits load (the
   original's D2). 'push_depth' word whose low half is kept, or receives player 2's character (the original's D4). */
void match_scene::linked_winner_ready(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	const uint16_t kept_depth = (uint16_t)push_depth;
	uint32_t portrait_char = 0;

	game_step_d += 2u;
	cycles(34);
	link_choices_pump(kept_word, kept_pan, last_ring);
	const uint8_t ready = sound_channels_ready;
	cycles((ready == 0xFu) ? 26 : 24);
	if (ready == 0xFu)
	{
		versus_next_round_start(kept_word, kept_pan, kept_third, last_ring);
		set_low_word(push_depth, kept_depth);
		return;
	}
	scene_cue = 1u;
	linked_no_damage = 1u;
	cycles(50);
	winner_portraits_load(false, 52, kept_word, kept_pan, kept_third, portrait_char);
	set_low_word(push_depth, portrait_char);
}

/* The first board, game step 4: with every board's sound channel ready, the versus round starts;
   otherwise the players' step and the class-0x04 overlays. 'kept_word' word handed through to the player steps,
   overlay and round start (the original's D1). */
uint32_t match_scene::linked_winner_play_b(uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	uint32_t kept_word = 0;
	uint32_t ignored = 0;

	cycles(18);
	link_choices_pump(ignored, kept_pan, last_ring);
	const uint8_t ready = sound_channels_ready;
	cycles((ready != 0xFu) ? 26 : 24);
	if (ready != 0xFu)
	{
		cycles(20);
		kept_word = player_step_driver(kept_pan, kept_third, push_depth, last_ring);
		cycles(12);
		overlay_announce_obj4(kept_word, kept_pan, kept_third, last_ring);
		return kept_word;
	}
	versus_next_round_start(kept_word, kept_pan, kept_third, last_ring);
	return kept_word;
}

namespace
{

/* Takes a board's answer (0xC1 to 0xC3) on one channel into game_timer_d's high byte (bit: the board's
   bit there) if it has come. */
void winner_answer_take(const uint8_t bit, uint8_t &channel_full, const uint8_t &channel_byte, const uint8_t answer)
{
	const uint8_t answered = (uint8_t)(game_timer_d >> 8u);
	cycles((answered & bit) != 0u ? 26 : 24);
	if ((answered & bit) == 0u)
	{
		const uint8_t received = channel_full;
		cycles((received == 0u) ? 22 : 20);
		if (received != 0u)
		{
			const uint8_t byte = channel_byte;
			cycles((byte != answer) ? 30 : 28);
			if (byte == answer)
			{
				channel_full = 0u;
				game_timer_d |= (uint16_t)(bit << 8u);
				cycles(36);
			}
		}
	}
}

} /* namespace */

/* The first board, game step 6: pumping the link's channels, collects the other boards' answers (0xC1
   to 0xC3 on channels 2 to 4); with all three, the next game step. 'last_ring' ring pointer handed to the channel
   pump and back (the original's A4). */
uint32_t match_scene::linked_winner_collect(uint32_t last_ring)
{
	cycles(18);
	channel_pump(last_ring);
	winner_answer_take(1u, link_ch2_full, link_ch2_byte, 0xC1u);
	winner_answer_take(2u, link_ch3_full, link_ch3_byte, 0xC2u);
	winner_answer_take(4u, link_ch4_full, link_ch4_byte, 0xC3u);
	const uint8_t answered = (uint8_t)(game_timer_d >> 8u);
	cycles((answered != 7u) ? 26 : 24);
	if (answered == 7u)
	{
		game_step_c += 2u;
		game_step_d = 0u;
		game_timer_d = 0u;
		cycles(48);
	}
	cycles(16);
	return last_ring;
}

/* The next demo's slots (0x00D328) by game_step_d: the backdrop object (or, after the last round, the
   end), then the slots. 'jump_offset' left holding the step's jump offset (the original's D1). 'kept_pan' second
   word handed through to the backdrop and slots steps (the original's D2). 'kept_third' third word handed through to
   the backdrop and slots steps (the original's D3). 'scratch' scratch word handed through to the slots step (the
   original's D4). 'kept_pointer' pointer handed through to the backdrop and slots steps (the original's A4). */
void match_scene::linked_winner_next(uint32_t &jump_offset, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_d;
	set_low_word(jump_offset, match_scene_linked_winner_next_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0x0u:
		match_scene::linked_winner_backdrop(jump_offset, kept_pan, kept_third, kept_pointer);
		return;
	case 0x2u:
		match_scene::linked_winner_slots(jump_offset, kept_pan, kept_third, scratch, kept_pointer);
		return;
	default:
		invalid_jump(match_scene_linked_winner_next_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Unless this was the round 2: spawns the backdrop (a class-0x08 object 0x89, variant 2) when a slot is
   free; after round 2, the worker (task 0x1A, 2) and the end (game state 0xE). 'task_word' word whose low half
   receives the worker task's argument (the original's D1). 'kept_pan' word whose low half receives what the task
   spawn leaves (the original's D2). 'kept_third' word whose low half receives what the task spawn leaves (the
   original's D3). 'p_object' the backdrop object the allocation hands back (the original's A4). */
void match_scene::linked_winner_backdrop(uint32_t &task_word, uint32_t &kept_pan, uint32_t &kept_third, ram_ref<struct object> p_object)
{
	uint32_t kept_entry = kept_third;
	bool none_free = false;
	uint32_t entry_offset = 0, ignored = 0;

	game_step_d += 2u;
	const uint8_t round = slot_round_8;
	cycles((round == 2u) ? 42 : 44);
	if (round != 2u)
	{
		cycles(18);
		obj8_alloc(ignored, p_object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			p_object->active = 1u;
			p_object->obj_type = OBJ_ENDING_INTRO_89;
			p_object->variant = 2u;
			game_timer_d = 0u;
			versus_backdrop_flag = 1u;
			cycles(80);
		}
		cycles(16);
		return;
	}
	curr_gamestate = 0xEu;
	game_step_b = 0u;
	game_step_c = 0u;
	game_step_d = 0u;
	const uint16_t task_arg = 2u;
	cycles(90);
	task_spawn_when_free(0x1Au, task_arg, entry_offset, kept_entry);
	set_low_word(task_word, task_arg);
	set_low_word(kept_pan, entry_offset);
	set_low_word(kept_third, kept_entry);
}

/* Once the backdrop sets game_timer_d: the slots assigned, the palette words set, the cue 2, the versus
   timer (0x95A), the palette rows of the board's two slots, and the words OR'd at the slots that moved.
   (The second test's bit is D1 as the first OR's call left it: so the original.) 'work' handed to the slot
   assignment, then the palette count, slot rows and board bit (the original's D1). 'moved_mask' handed to the slot
   assignment, left with the slots-moved mask in its low byte (the original's D2). 'kept_third' third word handed
   through to the slot assignment (the original's D3). 'scratch' scratch word handed through to the slot assignment
   (the original's D4). 'kept_pointer' pointer handed through to the slot assignment (the original's A4). */
void match_scene::linked_winner_slots(uint32_t &work, uint32_t &moved_mask, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t set = game_timer_d;
	cycles((set != 0u) ? 22 : 20);
	if (set == 0u)
	{
		cycles(16);
		return;
	}
	game_step_c += 2u;
	game_step_d = 0u;
	game_timer_d = 0u;
	versus_backdrop_flag = 0u;
	linked_portraits_drawn = 0u;
	cycles(100);
	linked_slots_assign(work, moved_mask, kept_third, scratch, kept_pointer);
	cycles(18);
	gfxram_900800_words_set_4000();
	cycles(18);
	work = gfxram_900a00_words_set_4000(work);
	scene_cue = 2u;
	game_timer_b = 0x95Au;
	versus_timer_expired = 0u;
	uint32_t slot_offset = link_board_id;
	slot_offset = (uint8_t)(slot_offset * 2u);
	const uint8_t first_slot = slot_permutation(slot_offset);
	set_low_byte(work, slot_permutation(1 + slot_offset));
	cycles(124);
	slot_offset = palette_rows_pair_load(first_slot, (uint8_t)work, slot_offset);
	set_low_byte(work, link_board_id);
	set_low_byte(work, work * 2u);
	moved_mask = (slot_offset & ~0xFFu) | slot_moved_mask;
	const uint32_t bit = shl32(1u, (int)(work & 0x1Fu));
	cycles((moved_mask & bit) == 0u ? 48 : 46);
	if ((moved_mask & bit) != 0u)
	{
		cycles(18);
		work = gfxram_900800_words_or_f000(work);
	}
	const uint32_t bit_2 = shl32(1u, (int)(work & 0x1Fu));
	cycles((moved_mask & bit_2) == 0u ? 16 : 14);
	if ((moved_mask & bit_2) != 0u)
	{
		cycles(10);
		work = gfxram_900a00_words_or_f000(work);
		return;
	}
	cycles(16);
}

/* The versus timer: while it runs, once its high byte reaches 7 the main tiles drawn at the board's
   sides whose slots moved (once); when it runs out, the next game step with the cue 3, the versus
   portraits and the words OR'd; 0x78 frames of hold. 'moved_mask' word whose low byte takes the slots-moved mask,
   handed to the draws and palette ors (the original's D1). 'kept_pan' second word handed through to the tile draws
   and portraits blit (the original's D2). 'kept_third' third word handed through to the tile draws and portraits
   blit (the original's D3). 'scratch' scratch word handed through to the tile draws and portraits blit (the
   original's D4). */
void match_scene::linked_winner_versus_timer(uint32_t &moved_mask, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch)
{
	cycles(20);
	const bool running = !versus_timer_tick();
	cycles(running ? 10 : 8);
	if (running)
	{
		const uint8_t drawn = linked_portraits_drawn;
		cycles((drawn != 0u) ? 22 : 20);
		if (drawn == 0u)
		{
			const uint8_t high = (uint8_t)(game_timer_b >> 8u);
			cycles((high != 7u) ? 26 : 24);
			if (high == 7u)
			{
				linked_portraits_drawn = 1u;
				set_low_byte(moved_mask, slot_moved_mask);
				const uint32_t bit = shl32(1u, (int)((link_board_id * 2u) & 0x1Fu));
				cycles((moved_mask & bit) == 0u ? 60 : 58);
				if ((moved_mask & bit) != 0u)
				{
					cycles(24);
					main_tiles_draw_at_side(0u, moved_mask, kept_pan, kept_third, scratch);
				}
				set_low_byte(moved_mask, slot_moved_mask);
				const uint32_t bit_2 = shl32(1u, (int)((link_board_id * 2u + 1u) & 0x1Fu));
				cycles((moved_mask & bit_2) == 0u ? 48 : 46);
				if ((moved_mask & bit_2) != 0u)
				{
					cycles(24);
					main_tiles_draw_at_side(1u, moved_mask, kept_pan, kept_third, scratch);
				}
			}
		}
		cycles(16);
	}
	else
	{
		game_step_c += 2u;
		scene_cue = 3u;
		game_timer_b = 0x78u;
		cycles(68);
		versus_portraits_blit(moved_mask, kept_pan, kept_third, scratch);
		cycles(18);
		moved_mask = gfxram_900800_words_or_f000(moved_mask);
		cycles(10);
		moved_mask = gfxram_900a00_words_or_f000(moved_mask);
	}
}

/* The hold; then the worker (task 0x1A, 2) and the end (game state 0xE). 'task_word' word whose low half receives
   the worker task's argument (the original's D1). */
void match_scene::linked_winner_hold(uint32_t &task_word, uint32_t &entry_offset, uint32_t &kept_entry)
{
	uint16_t task_arg = (uint16_t)task_word;

	const uint16_t left = game_timer_b;
	game_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
		cycles(16);
	else
	{
		curr_gamestate = 0xEu;
		game_step_b = 0u;
		game_step_c = 0u;
		game_step_d = 0u;
		task_arg = 2u;
		cycles(90);
		task_spawn_when_free(0x1Au, task_arg, entry_offset, kept_entry);
	}
	set_low_word(task_word, task_arg);
}

/* The linked demo's end, once the worker is done: the next step, every game step cleared, a sound
   command, the world's reset, the scene's fill and the tagged tasks killed. 'killed_tag' handed to the sound and
   fill setup, left as the tagged kill leaves it (the original's D1). 'kept_pan' second word handed through to the
   sound and fill setup (the original's D2). 'last_block' handed to the sound and reset, left as the tagged kill
   leaves it (the original's A4). */
void match_scene::linked_demo_end(uint32_t &killed_tag, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &last_block)
{
	uint32_t ignored = 0;

	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	scene_step += 2u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	cycles(82);
	sound_req_command(killed_tag, kept_pan, kept_third, last_block);
	cycles(18);
	world_reset(ignored, last_block);
	cycles(18);
	fill_setup74_bc(killed_tag, kept_pan);
	kill_tag_request = 1u;
	cycles(26);
	task_kill_tagged(killed_tag, last_block);
}

/* The linked demo's intro, game step 0 (also the linked game's): the layers set, the scenery 0x1D with
   its tiles and palettes, layer A at (0, 0), the main plane's columns at (0x100, the round x 2), the
   rows, plane B at (0, 0), the objects of set 0x3F with the cue 1, the sound 0x3F and task 2 (1); 0x258
   frames. 'step_word' the step dispatched on, handed to the stage tiles load (the original's D0). 'plane_page'
   cleared, left by plane B's redraw, left as the spawned task's argument (the original's D1). 'spent_count' left by
   the columns put and rows setup, handed to the sound and task (the original's D2). 'column_offset' left by the
   columns put and plane B's redraw, handed to the sound and task (the original's D3). 'redraw_count' cleared, left
   holding plane B's redraw count (the original's D4). 'cleared_end' left as the world reset and spawns leave it (the
   original's A4). */
void match_scene::linked_demo_intro_load(uint32_t step_word, uint32_t &plane_page, uint32_t &spent_count, uint32_t &column_offset, uint32_t &redraw_count, uint32_t &cleared_end)
{
	plane_page = 0;
	redraw_count = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	game_step_b += 2u;
	game_timer_b = 0x258u;
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x3460u;
	put_bank = 0xE000u;
	scroll_tiles_scene = 0x1Du;
	cycles(114);
	stage_tiles_load(step_word);
	cycles(18);
	gfxram::words_or_f000();
	cycles(18);
	world_reset(ignored, cleared_end);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	cycles(18);
	palette_rows_copy_at_02a0();
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0u;
	cycles(60);
	scroll_a_redraw(pointer_to(LAYER_A_CAMERA), ignored_2, ignored, ignored_3, ignored_4);
	screen_x = 0x100u;
	screen_y = (screen_y & 0xFF00u) | (slot_round_8 * 2u & 0xFFu);
	cycles(72);
	column_offset = scene_layer_columns_put(spent_count);
	screen_y = 0u;
	cycles(44);
	spent_count = scene_rows_setup(spent_count);
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0u;
	cycles(60);
	ignored_2 = plane_b_redraw(pointer_to(PLANE_B_CAMERA), plane_page, column_offset, redraw_count);
	stage_object_set = 0x3Fu;
	cycles(36);
	stage_objects_spawn(ignored_2, plane_page, cleared_end);
	scene_cue = 1u;
	cycles(42);
	sound_req_id(0x3Fu, plane_page, spent_count, column_offset, cleared_end);
	plane_page = 1u;
	cycles(22);
	task_spawn_when_free(2u, (uint16_t)plane_page, spent_count, column_offset);
}

/* Game step 2: the rows stepped with the class-0x08 overlays and the sprite pass while the cue lasts and
   the frames run; then the worker (task 0x1A, 1) and the latchable sprite pass. 'kept_word' word handed to the rows
   step and overlays, left as the worker task's argument (the original's D1). 'kept_pan' second word handed through
   to the rows step, overlays and task spawn (the original's D2). 'kept_third' third word handed through to the rows
   step, overlays and task spawn (the original's D3). 'scratch' scratch word handed through to the overlays (the
   original's D4). 'kept_pointer' pointer handed through to the overlays (the original's A4). */
void match_scene::linked_demo_intro_rows(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t left = game_timer_b;
	game_timer_b = left - 1u;
	cycles((left == 1u) ? 26 : 28);
	if (left != 1u)
	{
		const uint8_t cue = scene_cue;
		cycles((cue == 0u) ? 22 : 24);
		if (cue != 0u)
		{
			cycles(28);
			scene_rows_step(kept_word, kept_third, kept_pan);
			cycles(20);
			overlay_announce_obj8(kept_word, kept_pan, kept_third, scratch, kept_pointer);
			cycles(12);
			overlay_announce_sprite_pass(kept_word, kept_pan, kept_third, scratch, kept_pointer);
			return;
		}
	}
	game_step_b += 2u;
	worker_done = 0u;
	kept_word = 1u;
	cycles(62);
	task_spawn_when_free(0x1Au, (uint16_t)kept_word, kept_pan, kept_third);
	cycles(12);
	sprite::pass_arm_latchable(kept_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* Game step 4: once the worker is done, a sound command and the scene's fill. 'kept_word' word handed through to the
   sound request and fill setup (the original's D1). 'kept_pan' second word handed through to the sound request and
   fill setup (the original's D2). */
void match_scene::linked_demo_intro_worker_wait(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &kept_pointer)
{
	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	cycles(34);
	sound_req_command(kept_word, kept_pan, kept_third, kept_pointer);
	cycles(10);
	fill_setup74_bc(kept_word, kept_pan);
}

/* Game step 6, the boards' second handshake by game_step_c: the first board's (link_board_id 0) through
   the table at 0x011378, the others' through the one at 0x01131A. 'jump_offset' the step's jump table offset (the
   original's D1). 'link_ring' the link channel ring the pump read last (the original's A4). */
void match_scene::second_handshake(uint32_t &jump_offset, uint32_t &link_ring)
{
	uint16_t offset = 0;

	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 20);
	const uint16_t step = game_step_c;
	if (board == 0u)
	{
		offset = match_scene_second_handshake_table_2[(int16_t)step / 2];
		cycles(40);
		switch (step)
		{
		case 0x0u:
			match_scene::second_hello();
			break;
		case 0x2u:
			link_ring = match_scene::second_hello_collect(link_ring);
			break;
		default:
			invalid_jump(match_scene_second_handshake_table_2_ADDRESS + (int16_t)offset);
		}
	}
	else
	{
		offset = match_scene_second_handshake_table[(int16_t)step / 2];
		cycles(40);
		switch (step)
		{
		case 0x0u:
			link_ring = match_scene::second_hello_answer(link_ring);
			break;
		case 0x2u:
			link_ring = match_scene::second_hello_await_go(link_ring);
			break;
		default:
			invalid_jump(match_scene_second_handshake_table_ADDRESS + (int16_t)offset);
		}
	}
	set_low_word(jump_offset, offset);
}

/* Another board, game step 0: pumping the link's channels, waits for the first board's hello (0x81) and
   answers (0x90 + its id). */
uint32_t match_scene::second_hello_answer(uint32_t link_ring)
{
	cycles(18);
	channel_pump(link_ring);
	const uint8_t received = link_ch1_full;
	cycles((received == 0u) ? 22 : 20);
	if (received != 0u)
	{
		const uint8_t byte = link_ch1_byte;
		cycles((byte != 0x81u) ? 26 : 24);
		if (byte == 0x81u)
		{
			link_ch1_full = 0u;
			game_step_c += 2u;
			link_tx_byte = link_board_id + 0x90u;
			link_tx_full = 1u;
			cycles(80);
		}
	}
	cycles(16);
	return link_ring;
}

/* Another board, game step 2: pumping the link's channels, waits for the first board's go (0x82), then
   the next game step. */
uint32_t match_scene::second_hello_await_go(uint32_t link_ring)
{
	cycles(18);
	channel_pump(link_ring);
	const uint8_t received = link_ch1_full;
	cycles((received == 0u) ? 22 : 20);
	if (received != 0u)
	{
		const uint8_t byte = link_ch1_byte;
		cycles((byte != 0x82u) ? 26 : 24);
		if (byte == 0x82u)
		{
			link_ch1_full = 0u;
			game_step_b += 2u;
			game_step_c = 0u;
			cycles(64);
			return link_ring;
		}
	}
	cycles(16);
	return link_ring;
}

/* The first board, game step 0: sends its hello (0x81) with the answers' bits cleared. */
void match_scene::second_hello(void)
{
	game_step_c += 2u;
	game_timer_d = 0u;
	cycles(50);
	net_link_post(0x81u);
}

namespace
{

/* Takes a board's answer (0x91 to 0x93) on one channel into the answers' bits if it has come. */
void second_answer_take(const uint32_t bit, uint8_t &channel_full, const uint8_t &channel_byte, const uint8_t answer, uint32_t &answered)
{
	const uint8_t received = channel_full;
	cycles((received == 0u) ? 22 : 20);
	if (received != 0u)
	{
		const uint8_t byte = channel_byte;
		cycles((byte != answer) ? 26 : 24);
		if (byte == answer)
		{
			channel_full = 0u;
			answered = answered | bit;
			cycles(24);
		}
	}
}

} /* namespace */

/* The first board, game step 2: pumping the link's channels, collects the other boards' answers (0x91 on
   channel 2, with four boards 0x92 and 0x93 on channels 3 and 4) in game_timer_d; with all of them, the
   next game step and the go (0x82), waited for. */
uint32_t match_scene::second_hello_collect(uint32_t link_ring)
{
	cycles(18);
	channel_pump(link_ring);
	uint32_t answered = game_timer_d;
	const uint8_t received = link_ch2_full;
	cycles((received == 0u) ? 34 : 32);
	if (received != 0u)
	{
		const uint8_t byte = link_ch2_byte;
		cycles((byte != 0x91u) ? 26 : 24);
		if (byte == 0x91u)
		{
			link_ch2_full = 0u;
			answered = answered | 1u;
			cycles(24);
		}
	}
	const uint8_t two_boards = net_link_flag_b;
	cycles((two_boards == 0u) ? 22 : 20);
	if (two_boards != 0u)
	{
		/* (any answer's bit will do with two boards) */
		cycles((uint8_t)answered != 0u ? 14 : 12);
		if ((uint8_t)answered != 0u)
		{
			game_step_b += 2u;
			game_step_c = 0u;
			set_low_byte(answered, 0x82u);
			cycles(50);
			net_link_post_and_wait(answered);
			return link_ring;
		}
		cycles(10);
		game_timer_d = answered;
		cycles(28);
		return link_ring;
	}
	second_answer_take(2u, link_ch3_full, link_ch3_byte, 0x92u, answered);
	second_answer_take(4u, link_ch4_full, link_ch4_byte, 0x93u, answered);
	cycles((uint8_t)answered != 7u ? 18 : 16);
	if ((uint8_t)answered != 7u)
	{
		game_timer_d = answered;
		cycles(28);
		return link_ring;
	}
	game_step_b += 2u;
	game_step_c = 0u;
	set_low_byte(answered, 0x82u);
	cycles(50);
	net_link_post_and_wait(answered);
	return link_ring;
}

/* Game step 8: the layers set, the world's reset, the objects of set 0x2C, the scenery 0x1E with layer A
   at (0, 0) and plane B at the board's place (its id x 0x200 + 0x40, the players in play x 0x100), its
   tiles and palettes, player 2's portrait, the sound 0x35 and task 2 (1); 0x78 frames. 'task_word' cleared, handed
   to the portrait and sound, left as the spawned task's argument (the original's D1). 'kept_pan' second word handed
   through to the portrait, sound and task spawn (the original's D2). 'rows_put' left as the layer redraws leave it,
   handed on to the portrait, sound and task (the original's D3). 'scratch' cleared, handed to the portrait blit (the
   original's D4). 'cleared_end' left as the world reset and spawns leave it (the original's A4). */
void match_scene::linked_demo_versus_load(uint32_t &task_word, uint32_t &kept_pan, uint32_t &rows_put, uint32_t &scratch, uint32_t &cleared_end)
{
	task_word = 0;
	scratch = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_b += 2u;
	game_timer_b = 0x78u;
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	scroll_tiles_scene = 0x1Eu;
	cycles(114);
	world_reset(ignored, cleared_end);
	scene_cue = 0u;
	stage_object_set = 0x2Cu;
	cycles(52);
	stage_objects_spawn(ignored_2, ignored, cleared_end);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0u;
	cycles(92);
	scroll_a_redraw(pointer_to(LAYER_A_CAMERA), ignored_2, ignored, rows_put, ignored_3);
	stage_cam_x1 = ((uint32_t)link_board_id << 8) * 2u + 0x40u;
	stage_cam_y1 = (uint32_t)players_in_play << 8;
	cycles(140);
	const uint32_t last_run = plane_b_redraw(pointer_to(PLANE_B_CAMERA), ignored, rows_put, ignored_3);
	cycles(18);
	stage_tiles_load(last_run);
	cycles(18);
	gfxram::words_or_f000();
	cycles(20);
	palette_pair_brighten_load();
	cycles(18);
	palette_rows_copy_at_03c0();
	cycles(20);
	portrait_p2_blit(task_word, kept_pan, rows_put, scratch);
	cycles(26);
	sound_req_id(0x35u, task_word, kept_pan, rows_put, cleared_end);
	task_word = 1u;
	cycles(22);
	task_spawn_when_free(2u, (uint16_t)task_word, kept_pan, rows_put);
}

/* Game step 0xA: the class-0x08 overlays and the sprite pass for the frames; then the worker (task 0x1A,
   1) and the latchable sprite pass. 'kept_word' word handed to the overlays, left as the worker task's argument (the
   original's D1). 'kept_pan' second word handed through to the overlays and task spawn (the original's D2).
   'kept_third' third word handed through to the overlays and task spawn (the original's D3). 'scratch' scratch word
   handed through to the overlays (the original's D4). 'kept_pointer' pointer handed through to the overlays (the
   original's A4). */
void match_scene::linked_demo_versus_hold(uint32_t &kept_word, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t left = game_timer_b;
	game_timer_b = left - 1u;
	cycles((left != 1u) ? 26 : 24);
	if (left != 1u)
	{
		cycles(20);
		overlay_announce_obj8(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(kept_word, kept_pan, kept_third, scratch, kept_pointer);
		return;
	}
	game_step_b += 2u;
	worker_done = 0u;
	kept_word = 1u;
	cycles(62);
	task_spawn_when_free(0x1Au, (uint16_t)kept_word, kept_pan, kept_third);
	cycles(12);
	sprite::pass_arm_latchable(kept_word, kept_pan, kept_third, scratch, kept_pointer);
}

/* Game step 0xC: once the worker is done, the next game state and the scene's fill. 'fill_first' the fill's first
   word (the original's D1). 'fill_second' the fill's second word (the original's D2). */
void match_scene::linked_demo_versus_done(uint32_t &fill_first, uint32_t &fill_second)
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
	fill_setup74_bc(fill_first, fill_second);
}

/* The linked game's copy of linked_winner_keep (the same C at 0x013044), kept
   under its own name for its callers. */
void match_scene::linked_winner_keep_linked(void)
{
	match_scene::linked_winner_keep();
}

/* Runs the intro's class-0x08 objects of types 0x13, 0x1A and 0x16 by hand (the scroll 1 columns filled
   first), then attract_intro_13's step. 'kept_word' word handed through to the column fill and the objects' scene
   steps (the original's D1). 'columns_spent' left by the column fill, handed to the objects' scene steps (the
   original's D2). */
void match_scene::objects_step(uint32_t &kept_word, uint32_t &columns_spent, uint32_t &next_tile)
{
	cycles(22);
	scroll1_column_fill(2u, kept_word, columns_spent);
	ram_ptr<struct object> object = pointer_to(0xFFFFA9A2u);
	uint16_t count = 0x3Bu;
	cycles(16);
	uint16_t left = 0;
	do
	{
		const uint8_t active = object->active;
		cycles((active == 0u) ? 22 : 20);
		if (active != 0u)
		{
			const uint8_t type = object->obj_type;
			cycles((type == 0x13u) ? 30 : 28);
			if (type == 0x13u)
			{
				cycles(20);
				kept_word = attract_intro_13_scene_step(kept_word, object);
			}
			else
			{
				const uint8_t type_2 = object->obj_type;
				cycles((type_2 == 0x1Au) ? 26 : 24);
				if (type_2 == 0x1Au)
				{
					cycles(20);
					kept_word = attract_intro_1a_scene_step(kept_word, object);
					cycles(10);
				}
				else
				{
					const uint8_t type_3 = object->obj_type;
					cycles((type_3 != 0x16u) ? 26 : 24);
					if (type_3 == 0x16u)
					{
						cycles(20);
						attract_intro_16_scene_step(object, kept_word, columns_spent, next_tile);
						cycles(10);
					}
				}
			}
		}
		object = object + 1;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	attract_intro_13::step();
}

/* Runs the linked intro's class-0x08 objects of type 0x30 by hand (the scroll 1 columns filled first),
   then linked_scene_obj_30's step. 'kept_word' word handed through to the column fill and the objects' scene steps
   (the original's D1). 'scene_offset' left by the column fill, handed to the objects' scene steps (the original's
   D2). */
void match_scene::linked_objects_step(uint32_t &kept_word, uint32_t &scene_offset)
{
	cycles(22);
	scroll1_column_fill(2u, kept_word, scene_offset);
	ram_ptr<struct object> object = pointer_to(0xFFFFA9A2u);
	uint16_t count = 0x3Bu;
	cycles(16);
	uint16_t left = 0;
	do
	{
		const uint8_t active = object->active;
		cycles((active == 0u) ? 22 : 20);
		if (active != 0u)
		{
			const uint8_t type = object->obj_type;
			cycles((type != 0x30u) ? 26 : 24);
			if (type == 0x30u)
			{
				cycles(24);
				linked_scene_obj_30_scene_step(object, kept_word, scene_offset);
			}
		}
		object = object + 1;
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 18 : 22);
	} while (left != 0xFFFFu);
	linked_scene_obj_30::step();
}
