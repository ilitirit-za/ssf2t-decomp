/**
 *    Name:        scenes/game_linked.cpp
 *    Description: the linked game task: two boards joined by the link cable playing each other, one side each.
 *                 The handshake, the task's frame and its scenes (the select screen, the fight, the result and
 *                 the slots, the scores' transfer), the link's slot choices, and the helpers the linked select
 *                 and the versus screens share
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
/* The linked game task's scenes (scene_step). */
enum : uint16_t
{
	LINKED_SCENE_RESET = 0,
	LINKED_SCENE_RUN = 2,
};

/* The run's parts (scene_substep). */
enum : uint16_t
{
	LINKED_SELECT = 0,
	LINKED_FIGHT = 2,
	LINKED_RESULT = 4,
	LINKED_LEAVE = 6,
};
}

/* A bare rts. */
void irq_hook_stub(void)
{
	cycles(16);
}

/* Slot 4's game task for a linked start (flag363 clear): the add-on's counters, then each frame the
   inputs and game_linked_scene_step, until the test switch or a pause; then the scene exit. 'first_arg' the task's
   first argument word, carried through the frames (the original's D1). 'second_arg' the task's second argument word,
   carried through the frames (the original's D2). 'third_arg' the task's third argument word, carried through the
   frames (the original's D3). 'fourth_arg' the task's fourth argument word, carried through the frames (the
   original's D4). */
void game_task_linked(uint32_t first_arg, uint32_t second_arg, uint32_t third_arg, uint32_t fourth_arg)
{
	uint32_t carried_work = first_arg;
	uint32_t carried_cursor = second_arg;
	uint32_t carried_count = third_arg;
	uint32_t carried_scratch = fourth_arg;
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon != 0u)
	{
		const uint32_t session_step = 1u;
		cycles(24);
		addon_counters_producer(session_step, carried_work, carried_cursor, carried_count, carried_scratch);
	}
	uint32_t kept_pointer = 0;
	const uint16_t request = 1u;
	cycles(22);
	spawn_request_c00_wait_busy(request, carried_work, carried_cursor, kept_pointer);
	cycles(18);
	kept_pointer = game_linked_handshake((uint16_t)carried_work, (uint16_t)carried_cursor, kept_pointer);
	/* (what input_facing_mirror leaves: the scene step reads its upper half) */
	uint32_t p2_pair = 0;
	for (;;)
	{
		frame_number++;
		frame_heartbeat = 0xFFu;
		cycles(50);
		input_distribute();
		cycles(18);
		input_facing_mirror(p2_pair, carried_work);
		cycles(18);
		game_linked_scene_step(p2_pair, carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(18);
		scroll1_column_restore(carried_work, carried_cursor);
		const uint8_t panel_flags = (uint8_t)(panel_state >> 24u);
		cycles((panel_flags & 0x40u) != 0u ? 26 : 24);
		if ((panel_flags & 0x40u) != 0u)
			break;
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 22 : 20);
		if (debug != 0u)
		{
			const uint8_t switches = debug_switches_a;
			cycles((switches & 0x80u) == 0u ? 26 : 24);
			if ((switches & 0x80u) == 0u)
				break;
		}
		const uint8_t scene_request = link_scene_request;
		cycles((scene_request != 0u) ? 22 : 20);
		if (scene_request != 0u)
		{
			uint32_t task_leftover = 0, new_task = 0;
			cycles(10);
			scene_bringup((uint16_t)carried_work, (uint16_t)carried_cursor, task_leftover, new_task);
			return;
		}
		const uint8_t exit_pending = scene_exit_pending;
		cycles((exit_pending != 0u) ? 22 : 20);
		if (exit_pending != 0u)
			break;
		cycles(18);
		game_task_linked_match_frame_sleep();
		cycles(10);
	}
	cycles(10);
	scene_exit_start_task_e0((uint16_t)carried_cursor, carried_work, kept_pointer);
}

/* A copy of match_frame_sleep (the same C, at its own addresses), reached from game_task_linked only: sleeps ten
   frames with debug switch A's bit 0; else one frame, but with the frame's heartbeat clear only every fourth
   time (the task's scratch_1c counts them). */
void game_task_linked_match_frame_sleep(void)
{
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 1u) == 0u ? 26 : 24);
		if ((switches & 1u) != 0u)
		{
			const uint16_t sleep_frames = 0xAu;
			cycles(18);
			task_sleep(sleep_frames);
			return;
		}
	}
	const uint8_t heartbeat = frame_heartbeat;
	cycles((heartbeat == 0u) ? 22 : 20);
	if (heartbeat == 0u)
	{
		const ram_ptr<struct task> task = pointer_to(curr_tcb);
		task->scratch_1c++;
		const uint8_t count = task->scratch_1c;
		cycles((count == 4u) ? 58 : 56);
		if (count == 4u)
		{
			task->scratch_1c = 0u;
			const uint16_t sleep_frames = 1u;
			cycles(30);
			task_sleep(sleep_frames);
			return;
		}
		cycles(16);
		return;
	}
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	cycles(16);
	task->scratch_1c = 0u;
	const uint16_t sleep_frames = 1u;
	cycles(30);
	task_sleep(sleep_frames);
}

/* The linked game's handshake: the master (link_board_id clear) posts 2, waits for the slots' answers (0x11,
   0x12, 0x13) and posts 3; the other drains its slots 2 and 3 and between them answers with its side plus
   0x10. 'wanted' the slot each wait takes in its low byte (the original's D1). 'link_ring' the link ring's pointer
   the waits keep and hand back (the original's A4). */
uint32_t game_linked_handshake(uint16_t wanted, uint16_t arg1, uint32_t link_ring)
{
	uint32_t last_ring = link_ring;
	uint32_t ignored = 0;

	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board != 0u)
	{
		set_low_byte(wanted, 2u);
		cycles(26);
		net_slot_drain_wait_4(wanted, arg1, ignored, last_ring);
		link_tx_byte = link_board_id + 0x10u;
		link_tx_full = 1u;
		set_low_byte(wanted, 3u);
		cycles(66);
		net_slot_drain_wait_4(wanted, arg1, ignored, last_ring);
		return last_ring;
	}
	const uint8_t hello = 2u;
	cycles(26);
	net_link_post(hello);
	set_low_byte(wanted, 0x11u);
	cycles(26);
	net_slot_drain_wait_1(wanted, arg1, ignored, last_ring);
	set_low_byte(wanted, 0x12u);
	cycles(26);
	last_ring = channel_wait_command(wanted, arg1, last_ring);
	set_low_byte(wanted, 0x13u);
	cycles(26);
	channel_wait_command_b(wanted, arg1, ignored, last_ring);
	const uint32_t ready = 3u;
	cycles(18);
	net_link_post_and_wait(ready);
	return last_ring;
}

/* The linked game task's frame: its scene by scene_step through the table 0x010FF6 (the reset once, then the
   run). 'mirror_word' what input_facing_mirror left, whose upper half the jump keeps (the original's D0). */
void game_linked_scene_step(uint32_t mirror_word, uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &kept_third, uint32_t &sort_passes, uint32_t &kept_pointer)
{
	const uint16_t step = scene_step;
	/* (the jump word: the table's offset in its low word, the rest the caller's, which game_linked_scene_run keeps) */
	uint32_t jump = mirror_word;
	set_low_word(jump, step);
	set_low_word(jump, game_linked_scene_step_table[(int16_t)jump / 2]);
	cycles(40);
	switch (step)
	{
	case LINKED_SCENE_RESET:
		game_linked_scene_reset(fill_tile, fill_attr, kept_third, kept_pointer);
		return;
	case LINKED_SCENE_RUN:
		game_linked_scene_run(jump, fill_tile, fill_attr, kept_third, sort_passes, kept_pointer);
		return;
	default:
		invalid_jump(game_linked_scene_step_table_ADDRESS + (int16_t)jump);
	}
}

/* Scene 0 (entry 0x0 of the table at 0x010FF6): on to the run; quiets the sound, resets the world, the match's
   work and the difficulty, and fills the setup. 'fill_tile' the setup fill's tile word, first the sound command's id
   (the original's D1). 'fill_attr' the setup fill's attribute word, first the sound command's pan (the original's
   D2). */
void game_linked_scene_reset(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &kept_third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	scene_step += 2u;
	cycles(34);
	sound_req_command(fill_tile, fill_attr, kept_third, kept_pointer);
	cycles(18);
	world_reset(ignored, kept_pointer);
	cycles(18);
	match_work_reset_and_difficulty();
	cycles(10);
	fill_setup76_bc(fill_tile, fill_attr);
}

/* Scene 2 (entry 0x2 of the table at 0x010FF6): its part by scene_substep through the table 0x01101A: the
   select, the fight, the result, and the way out to the game's own scene. 'step_word' the scene step's jump word,
   whose upper half is kept (the original's D0). 'carried_work' word the frame chain carries from step to step (the
   original's D1). 'carried_cursor' cursor the frame chain carries from step to step (the original's D2).
   'kept_pointer' pointer the frame chain carries (shadows, objects, task ring) (the original's A4). */
void game_linked_scene_run(uint32_t step_word, uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &third, uint32_t &sort_passes, uint32_t &kept_pointer)
{
	const uint16_t substep = scene_substep;
	/* (the jump word: the table's offset in its low word, the rest the caller's, which the parts keep) */
	uint32_t jump = step_word;
	set_low_word(jump, substep);
	set_low_word(jump, game_linked_scene_run_table[(int16_t)jump / 2]);
	cycles(40);
	switch (substep)
	{
	case LINKED_SELECT:
		linked_select_scene(jump, carried_work, carried_cursor, third, sort_passes, kept_pointer);
		return;
	case LINKED_FIGHT:
		linked_fight_scene(jump, carried_work, carried_cursor, third, sort_passes, kept_pointer);
		return;
	case LINKED_RESULT:
		linked_result_scene(jump, carried_work, carried_cursor, third, sort_passes, kept_pointer);
		return;
	case LINKED_LEAVE:
		kept_pointer = linked_leave_scene((uint16_t)carried_cursor, carried_work);
		return;
	default:
		invalid_jump(game_linked_scene_run_table_ADDRESS + (int16_t)jump);
	}
}

/* The select (substep 0, entry 0x0 of the table at 0x01101A): its step by curr_gamestate through the table
   0x01208A: the screen's start and the joins, the choosing, the CPU's characters and the ladder, the link's
   exchange of the choices. 'jump_word' the select step table word, then the work the steps leave (the original's
   D1). 'carried_cursor' cursor the frame chain carries from step to step (the original's D2). 'carried_count' count
   the frame chain carries from step to step (the original's D3). 'kept_pointer' pointer the frame chain carries
   (shadows, objects, task ring) (the original's A4). */
void linked_select_scene(uint32_t jump, uint32_t &jump_word, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &scratch, uint32_t &kept_pointer)
{
	cycles(12);
	const uint16_t state = curr_gamestate;
	/* (the word as the step leaves it: the state in its low word, handed on to the screen's start) */
	uint32_t state_word = jump;
	set_low_word(state_word, state);
	set_low_word(jump_word, linked_select_scene_table[(int16_t)state_word / 2]);
	cycles(40);
	switch (state)
	{
	case 0:
		linked_select_screen(state_word, jump_word, carried_cursor, carried_count, scratch, kept_pointer);
		return;
	case 2:
		linked_select_choose(jump_word, carried_cursor, carried_count, scratch, kept_pointer);
		return;
	case 4:
		jump_word = linked_select_cpu_characters(carried_cursor, carried_count, scratch, kept_pointer);
		return;
	case 6:
		linked_choices_exchange(jump_word, carried_cursor, kept_pointer);
		return;
	default:
		invalid_jump(linked_select_scene_table_ADDRESS + (int16_t)jump_word);
	}
}

/* The fight (substep 2, entry 0x2 of the table at 0x01101A): its step by curr_gamestate through the table
   0x011034: the match's reset, the round's set-up (the match scene's own steps), the stage's, the fight's
   frames, the round's end, and the next round or the versus screen. 'jump_word' the fight step table word, then the
   work the steps leave (the original's D1). 'carried_cursor' cursor the frame chain carries from step to step (the
   original's D2). 'carried_count' count the frame chain carries from step to step (the original's D3).
   'carried_scratch' scratch the frame chain carries from step to step (the original's D4). 'kept_pointer' pointer
   the frame chain carries (shadows, objects, task ring) (the original's A4). */
void linked_fight_scene(uint32_t jump, uint32_t &jump_word, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	const uint16_t state = curr_gamestate;
	/* (the word as the step leaves it: the state in its low word, handed on) */
	uint32_t state_word = jump;
	set_low_word(state_word, state);
	set_low_word(jump_word, linked_fight_scene_table[(int16_t)state_word / 2]);
	cycles(40);
	switch (state)
	{
	case 0:
		jump_word = linked_fight_match_reset(carried_cursor);
		return;
	case 2:
		linked_fight_round_begin(state_word, jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case 4:
		linked_fight_round_setup(state_word, jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case 6:
		linked_fight_stage_setup(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case 8:
		linked_fight_gamestate_8(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case 10:
		linked_fight_frame(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case 12:
		linked_fight_frame_step(jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	case 14:
		linked_after_match(state_word, jump_word, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	default:
		invalid_jump(linked_fight_scene_table_ADDRESS + (int16_t)jump_word);
	}
}

/* A copy of match_state_reset_next_gamestate (the same C, at its own addresses), reached from
   linked_fight_scene only: the fight's step 0, on to the next and the match's state reset. 'side_bits' player 2's
   side bits the match reset leaves (the original's D1). 'committed' the stage's committed character the match reset
   leaves (the original's D2). */
uint32_t linked_fight_match_reset(uint32_t &committed)
{
	curr_gamestate += 2u;
	cycles(26);
	const uint32_t side_bits = match_state_reset(committed);
	return side_bits;
}

/* The fight's step 2 (entry 0x2 of the table at 0x011034): on to step 4, and runs it at once. 'state_word' the fight
   step's state in its low word, handed on (the original's D0). 'jump_entry' the fight table's entry, then the round
   step's work word (the original's D1). 'scratch' work word handed on to the round's set-up (the original's D4).
   'link_ring' the pointer the round's set-up steps keep (the original's A4). */
void linked_fight_round_begin(uint32_t state_word, uint32_t &jump_entry, uint32_t &fill_second, uint32_t &kept_third, uint32_t &scratch, uint32_t &link_ring)
{
	curr_gamestate += 2u;
	cycles(16);
	linked_fight_round_setup(state_word, jump_entry, fill_second, kept_third, scratch, link_ring);
}

/* The fight's step 4 (entry 0x4 of the table at 0x011034): the round's set-up, by game_step_b through the table
   0x0111F6 into the match scene's own steps (match_scene::linked_demo_intro_load and the steps after it).
   'state_word' the fight step's state in its low word, handed on (the original's D0). 'jump_entry' the round table's
   entry, then the match step's work word (the original's D1). 'scratch' work word handed on to the match scene's
   steps (the original's D4). 'link_ring' the pointer the match scene's steps keep (the original's A4). */
void linked_fight_round_setup(uint32_t state_word, uint32_t &jump_entry, uint32_t &fill_second, uint32_t &kept_third, uint32_t &scratch, uint32_t &link_ring)
{
	cycles(12);
	const uint16_t step = game_step_b;
	/* (the word as the step leaves it: the step in its low word, handed on) */
	uint32_t step_word = state_word;
	set_low_word(step_word, step);
	set_low_word(jump_entry, linked_fight_round_setup_table[(int16_t)step_word / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		match_scene::linked_demo_intro_load(step_word, jump_entry, fill_second, kept_third, scratch, link_ring);
		return;
	case 2:
		match_scene::linked_demo_intro_rows(jump_entry, fill_second, kept_third, scratch, link_ring);
		return;
	case 4:
		match_scene::linked_demo_intro_worker_wait(jump_entry, fill_second, kept_third, link_ring);
		return;
	case 6:
		match_scene::second_handshake(jump_entry, link_ring);
		return;
	case 8:
		match_scene::linked_demo_versus_load(jump_entry, fill_second, kept_third, scratch, link_ring);
		return;
	case 10:
		match_scene::linked_demo_versus_hold(jump_entry, fill_second, kept_third, scratch, link_ring);
		return;
	case 12:
		match_scene::linked_demo_versus_done(jump_entry, fill_second);
		return;
	default:
		invalid_jump(linked_fight_round_setup_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* The fight's step 6 (entry 0x6 of the table at 0x011034): the stage's set-up, by game_step_b through the table
   0x011062: the world and the camera, the palettes and portraits, the round's timer and its objects, the stage's
   objects and the players, and the camera's settling. 'jump_entry' the stage table's entry, then the stage step's
   work word (the original's D1). 'kept_pointer' the pointer the stage steps keep (the last spawned object at step 4)
   (the original's A4). */
void linked_fight_stage_setup(uint32_t &jump_entry, uint32_t &copy_count_2, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_entry, linked_fight_stage_setup_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		linked_stage_world_reset(jump_entry, copy_count_2, kept_pointer);
		return;
	case 2:
		linked_stage_palettes_load(jump_entry, copy_count_2);
		return;
	case 4:
		kept_pointer = linked_stage_timer_objects(pointer_to(kept_pointer));
		return;
	case 6:
		linked_stage_camera_ready(jump_entry, copy_count_2, attr_word, left_body_offset, kept_pointer);
		return;
	case 8:
		linked_stage_camera_settle(jump_entry, copy_count_2, attr_word, left_body_offset, kept_pointer);
		return;
	default:
		invalid_jump(linked_fight_stage_setup_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* A copy of match_scene::fight_load_reset (the same C, at its own addresses): on to the next
   step; resets the world, the difficulty and the camera. 'work' work word the world reset and the difficulty set-up
   leave (the original's D1). 'strength_level' what set_strength_level leaves (the original's D2). */
void linked_stage_world_reset(uint32_t &work, uint32_t &strength_level, uint32_t &cleared_end)
{
	game_step_b += 2u;
	cycles(34);
	world_reset(work, cleared_end);
	cycles(10);
	work = match_setup_difficulty_camera(strength_level);
}

/* A copy of match_scene::demo_fight_load_gfx (the same C, at its own addresses): on to the next step;
   loads the palette page, the stage's graphics word and both players' portraits. 'copy_count' the portrait copy's
   count left (the original's D1). 'copy_count_2' the portrait copy's inner count left (the original's D2). */
void linked_stage_palettes_load(uint32_t &copy_count, uint32_t &copy_count_2)
{
	copy_count = 0; copy_count_2 = 0;

	game_step_b += 2u;
	cycles(34);
	palette_page_load();
	cycles(18);
	stage_gfx_word_set();
	cycles(12);
	player_colours_load(copy_count, copy_count_2);
}

/* The stage's step 4 (entry 0x4 of the table at 0x011062): on to the next; the round's timer at 99 and its
   divider, and the objects 0x88 and 0x89 (each spawns after the one before; the last is handed back). */
uint32_t linked_stage_timer_objects(ram_ptr<struct object> object)
{
	game_step_b += 2u;
	round_timer = 0x99u;
	round_timer_div = 0x28u;
	cycles(52);
	object = object_methods(object).spawn_glide_88_pair();
	cycles(12);
	return object_methods(object).spawn_ending_intro_89();
}

/* A copy of match_scene::linked_demo_fight_load_hud (the same C, at its own addresses): runs the camera
   until the stage's camera is ready; then on to the next step, with the high scores, the round's timer, the
   stage's objects and the players placed. 'pool_object' the object pointer the score table and the stage's pool keep
   (the original's A4). */
void linked_stage_camera_ready(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &pool_object)
{
	const uint8_t camera_ready = stage_camera_ready;
	cycles((camera_ready != 0u) ? 22 : 20);
	if (camera_ready == 0u)
	{
		cycles(12);
		overlay_announce_camera(timer_byte, started, attr_word, left_body_offset, pool_object);
		return;
	}
	game_step_b += 2u;
	cycles(36);
	timer_byte = high_score_table_draw(attr_word, left_body_offset, pool_object);
	cycles(18);
	started = draw_round_timer(timer_byte, attr_word);
	cycles(20);
	stage_pool_objects_alloc(timer_byte, pool_object);
	cycles(10);
	players_place_on_screen();
}

/* The stage's step 8 (entry 0x8 of the table at 0x011062): runs the camera within the frame until it stops
   moving (screen_x the same after a pass as before it); then on to the fight's step 8. 'column_work' scroll 1's
   column fill work word (the original's D1). 'left_edge' the camera follow's left edge (the original's D2).
   'kept_pointer' the pointer the layers' cameras keep (the original's A4). */
void linked_stage_camera_settle(uint32_t &column_work, uint32_t &left_edge, uint32_t &right_edge, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	uint16_t x_before = 0, x_after = 0;

	do
	{
		game_timer_b = screen_x;
		cycles(40);
		overlay_announce_camera(column_work, left_edge, right_edge, left_body_offset, kept_pointer);
		x_before = game_timer_b;
		x_after = screen_x;
		cycles((x_before != x_after) ? 34 : 32);
	} while (x_before != x_after);
	curr_gamestate += 2u;
	game_step_b = 0u;
	cycles(48);
}

/* The fight's step 8 (entry 0x8 of the table at 0x011034): the game's own gamestate 8. 'carried_work' word the frame
   chain carries from step to step (the original's D1). 'carried_cursor' cursor the frame chain carries from step to
   step (the original's D2). 'carried_count' count the frame chain carries from step to step (the original's D3).
   'carried_scratch' scratch the frame chain carries from step to step (the original's D4). 'kept_pointer' pointer
   the frame chain carries (shadows, objects, task ring) (the original's A4). */
void linked_fight_gamestate_8(uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	cycles(12);
	game_round_open(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
}

/* The fight's frame (step 0xA, entry 0xA of the table at 0x011034): the sound's channels and the round's result;
   at the round's end on to the next step (the round counted, its marks drawn); else the frame's players,
   objects and camera, with the slowdown's skipped frames (which step frame_number back and only draw).
   'carried_work' word the frame chain carries from step to step (the original's D1). 'carried_cursor' cursor the
   frame chain carries from step to step (the original's D2). 'carried_count' count the frame chain carries from step
   to step (the original's D3). 'carried_scratch' scratch the frame chain carries from step to step (the original's
   D4). 'kept_pointer' pointer the frame chain carries (shadows, objects, task ring) (the original's A4). */
void linked_fight_frame(uint32_t &carried_work, uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
{
	cycles(20);
	linked_round_winners_gather(carried_work, carried_cursor, kept_pointer);
	cycles(20);
	resolve_round_result(carried_work, carried_cursor, carried_count);
	const uint8_t round_over = round_end_suppress;
	cycles((round_over != 0u) ? 22 : 20);
	if (round_over != 0u)
	{
		curr_gamestate += 2u;
		match_round++;
		cycles(52);
		round_win_marks_draw();
		uint32_t ignored = 0;
		cycles(20);
		life_bars_gate(ignored, carried_count);
		cycles(18);
		carried_work = linked_frame_service_step(carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	cycles(20);
	life_bars_gate(carried_work, carried_count);
	cycles(10);
	const uint8_t slow = slowdown;
	cycles((slow == 0u) ? 22 : 20);
	if (slow == 0u)
	{
		cycles(18);
		carried_work = linked_frame_service_step(carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(20);
		strike_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		cycles(12);
		overlay_announce_sprite_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
		return;
	}
	const uint8_t slow_was = slowdown;
	slowdown = slow_was - 1u;
	cycles((slow_was != 1u) ? 26 : 24);
	if (slow_was == 1u)
	{
		ko_effect_spawned = 0u;
		cycles(16);
	}
	const uint8_t skip_was = frame_skip_count;
	frame_skip_count = skip_was - 1u;
	cycles((skip_was != 1u) ? 26 : 24);
	if (skip_was != 1u)
	{
		/* a skipped frame: the camera on Cammy's stage only, and the sprites */
		const uint16_t stage = stage_number;
		cycles((stage != STAGE_CAMMY) ? 26 : 24);
		if (stage == STAGE_CAMMY)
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
	cycles(18);
	carried_work = linked_frame_service_step(carried_cursor, carried_count, carried_scratch, kept_pointer);
	cycles(20);
	strike_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
	cycles(12);
	overlay_announce_sprite_pass(carried_work, carried_cursor, carried_count, carried_scratch, kept_pointer);
}

/* The fight's step 0xC (entry 0xC of the table at 0x011034): the sound's channels, the life bars, and the
   game's frame step. 'carried_work' word the winners gather, life bars and frame step leave (the original's D1). */
void linked_fight_frame_step(uint32_t &carried_work, uint32_t &last_winner, uint32_t &count_2, uint32_t &scratch, uint32_t &last_ring)
{
	cycles(20);
	linked_round_winners_gather(carried_work, last_winner, last_ring);
	cycles(20);
	life_bars_gate(carried_work, count_2);
	cycles(12);
	frame_step_dispatch(carried_work, last_winner, count_2, scratch, last_ring);
}

/* The fight's step 0xE (entry 0xE of the table at 0x011034): after the match, by game_step_b through the table
   0x012DC8. 'state_word' the fight step's state in its low word, handed on (the original's D0). 'jump_entry' the
   after-match table's entry, then the step's work word (the original's D1). 'scratch' work word handed on to the
   versus screen (the original's D4). */
void linked_after_match(uint32_t state_word, uint32_t &jump_entry, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &last_ring)
{
	cycles(12);
	const uint16_t step = game_step_b;
	/* (the word as the step leaves it: the step in its low word, handed on) */
	uint32_t step_word = state_word;
	set_low_word(step_word, step);
	set_low_word(jump_entry, linked_after_match_table[(int16_t)step_word / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		linked_after_match_worker(jump_entry, spawn_offset, spawn_entry, last_ring);
		return;
	case 2:
		linked_versus_screen(step_word, jump_entry, spawn_offset, spawn_entry, scratch, last_ring);
		return;
	case 4:
		linked_next_fight_worker(jump_entry, spawn_offset, spawn_entry, last_ring);
		return;
	case 6:
		linked_after_match_end_worker(jump_entry, spawn_offset, spawn_entry, last_ring);
		return;
	default:
		invalid_jump(linked_after_match_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* The result (substep 4, entry 0x4 of the table at 0x01101A): its step by curr_gamestate through the table
   0x01157A: the winner's slot, the winner's screen and the scores' transfer, the slots' screen, and the last
   match's end. 'jump_entry' the result table's entry, then the step's work word (the original's D1). */
void linked_result_scene(uint32_t jump, uint32_t &jump_entry, uint32_t &fill_attr, uint32_t &third, uint32_t &sort_passes, uint32_t &cleared_end)
{
	cycles(12);
	const uint16_t state = curr_gamestate;
	/* (the word as the step leaves it: the state in its low word, handed on) */
	uint32_t state_word = jump;
	set_low_word(state_word, state);
	set_low_word(jump_entry, linked_result_scene_table[(int16_t)state_word / 2]);
	cycles(40);
	switch (state)
	{
	case 0:
		jump_entry = game_linked_scene_step_2_substep_4_gamestate_0(jump_entry);
		return;
	case 2:
		game_linked_scene_step_2_substep_4_gamestate_2(state_word, jump_entry, fill_attr, third, sort_passes, cleared_end);
		return;
	case 4:
		game_linked_scene_step_2_substep_4_gamestate_4(jump_entry, fill_attr, third, sort_passes, cleared_end);
		return;
	case 6:
		game_linked_scene_step_2_substep_4_gamestate_6(jump_entry, fill_attr, third, sort_passes, cleared_end);
		return;
	default:
		invalid_jump(linked_result_scene_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* The way out (substep 6, entry 0x6 of the table at 0x01101A): clears the scene's steps, kills the task whose
   record is at 0x60, creates the match scene's task (match_scene::task_b) in the record at 0x20, and exits.
   'created_arg' the created task's first argument (cleared by the kill) (the original's D1). 'task_blocks' the task
   control blocks' base the kill leaves (the original's A4). */
uint32_t linked_leave_scene(uint16_t arg1, uint32_t &created_arg)
{
	uint32_t ignored = 0, ignored_2 = 0;

	joins_closed = 0u;
	scene_step = 0u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	const uint16_t killed_task = 0x60u;
	cycles(102);
	const uint32_t task_blocks = task_kill(killed_task, created_arg);
	const uint16_t new_task = 0x20u;
	const uint32_t entry = match_scene_task_b_ADDRESS;
	cycles(38);
	task_create(new_task, (uint16_t)created_arg, arg1, entry, 0u);
	cycles(10);
	task_exit(ignored, ignored_2);
	return task_blocks;
}

/* The fight's frame for the players and objects: the players, the shadows, the object lists 4, 6, 8 and 10,
   and the camera. 'carried_work' word the frame chain carries from step to step (the original's D1).
   'carried_cursor' cursor the frame chain carries from step to step (the original's D2). 'carried_count' count the
   frame chain carries from step to step (the original's D3). 'carried_scratch' scratch the frame chain carries from
   step to step (the original's D4). 'kept_pointer' pointer the frame chain carries (shadows, objects, task ring)
   (the original's A4). */
uint32_t linked_frame_service_step(uint32_t &carried_cursor, uint32_t &carried_count, uint32_t &carried_scratch, uint32_t &kept_pointer)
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

/* Copies eight longs from 0x01150E into the graphics RAM at 0x9002A0. */
void palette_rows_copy_at_02a0(void)
{
	uint32_t source = game_linked_palette_rows_copy_at_02a0_data_ADDRESS;
	uint32_t dest = 0x9002A0u;
	cycles(30);
	copy_8_lwords(source, dest);
}

/* Copies sixteen longs from 0x01152E into the graphics RAM at 0x9003C0. */
void palette_rows_copy_at_03c0(void)
{
	uint32_t source = game_linked_palette_rows_copy_at_03c0_data_ADDRESS;
	uint32_t dest = 0x9003C0u;
	cycles(38);
	copy_8_lwords(source, dest);
	cycles(10);
	copy_8_lwords(source, dest);
}

/* The result's step 0 (entry 0x0 of the table at 0x01157A): the winner's slot, by game_step_b through the table
   0x01158E. Shared: also game_linked_b_scene_step_2_substep_4_gamestate_0. 'jump_entry' the winner-slot table's
   entry in its low word, handed back (the original's D1). */
uint32_t game_linked_scene_step_2_substep_4_gamestate_0(uint32_t jump_entry)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_entry, game_linked_scene_step_2_substep_4_gamestate_0_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		linked_winner_slot_mark();
		return jump_entry;
	case 2:
		linked_winner_slot_send();
		return jump_entry;
	default:
		invalid_jump(game_linked_scene_step_2_substep_4_gamestate_0_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* The winner's slot, step 0 (entry 0x0 of the table at 0x01158E): on to the next; both players' linked slot
   twice the board's number, and one more for player 2's when round_winner's bit 0 is set, else player 1's. */
void linked_winner_slot_mark(void)
{
	game_step_b += 2u;
	const uint8_t linked_slot = (uint8_t)(link_board_id * 2u);
	players[PLAYER_1]->linked_slot = linked_slot;
	players[PLAYER_2]->linked_slot = linked_slot;
	ram_ptr<struct player> player = players[PLAYER_1];
	const uint8_t winner = round_winner;
	cycles((winner & 1u) == 0u ? 90 : 88);
	if ((winner & 1u) != 0u)
	{
		player = players[PLAYER_2];
		cycles(8);
	}
	player->linked_slot++;
	cycles(32);
}

/* The winner's slot, step 2 (entry 0x2 of the table at 0x01158E): on to the result's step 2. Another board
   sends the master its round_winner (if the link's out byte is free); the master marks its own sound channel
   ready (bit 0) and keeps the winner's bits in slot_pair_swap. */
void linked_winner_slot_send(void)
{
	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 20);
	if (board != 0u)
	{
		const uint8_t tx_full = link_tx_full;
		cycles((tx_full != 0u) ? 22 : 20);
		if (tx_full == 0u)
		{
			link_tx_byte = round_winner;
			link_tx_full = 1u;
			cycles(36);
		}
		curr_gamestate += 2u;
		game_step_b = 0u;
		cycles(48);
		return;
	}
	curr_gamestate += 2u;
	game_step_b = 0u;
	sound_channels_ready |= 1u;
	slot_pair_swap |= round_winner & 3u;
	cycles(112);
}

/* The result's step 2 (entry 0x2 of the table at 0x01157A): the winner's screen, by game_step_b through the table
   0x011608: its set-up, the boards' sync and the scores' transfer, and the wait for the worker task.
   Shared: also game_linked_b_scene_step_2_substep_4_gamestate_2. 'state_word' the result step's state in its low
   word, handed on (the original's D0). 'jump_entry' the winner-screen table's entry, then the step's work word (the
   original's D1). 'third' work word the winner screen's steps carry (a portrait's character) (the original's D3).
   'scratch' work word the winner screen's steps carry (the original's D4). */
void game_linked_scene_step_2_substep_4_gamestate_2(uint32_t state_word, uint32_t &jump_entry, uint32_t &fill_attr, uint32_t &third, uint32_t &scratch, uint32_t &cleared_end)
{
	const uint16_t step = game_step_b;
	/* (the word as the step leaves it: the step in its low word, handed on) */
	uint32_t step_word = state_word;
	set_low_word(step_word, step);
	set_low_word(jump_entry, game_linked_scene_step_2_substep_4_gamestate_2_table[(int16_t)step_word / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		linked_winner_screen_setup(step_word, jump_entry, fill_attr, third, scratch, cleared_end);
		return;
	case 2:
		linked_winner_screen_sync(jump_entry, fill_attr, third, scratch, cleared_end);
		return;
	case 4:
		linked_winner_worker_wait(jump_entry, fill_attr, cleared_end);
		return;
	default:
		invalid_jump(game_linked_scene_step_2_substep_4_gamestate_2_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* The winner's screen, step 0 (entry 0x0 of the table at 0x011608): on to the next; clears the scene's later
   steps and the cameras, loads the tiles and the stage objects' set 0x41, puts the screen at the winner's
   character's place (from the region's table), redraws the plane and both portraits, starts task 2, quiets the
   sound and plays 0x37. Then the coin outputs: updated as usual on another board, with no match limit, for a CPU
   winner, or (player 1 winning, a limit set) when the next match reaches the limit; else set by the credits.
   'step_word' the step in its low word, handed to the stage's tile load (the original's D0). 'work' the worker
   task's argument and the sound's id, then the next match's count (the original's D1). 'sound_pan' the portrait
   draws' and the sound commands' second word (the original's D2). 'portrait_char' the character whose portrait is
   drawn, in its low byte (the original's D3). 'scratch' cleared, then what the second portrait draw leaves (the
   original's D4). 'cleared_end' the pointer the world reset and the stage objects leave (the original's A4). */
void linked_winner_screen_setup(uint32_t step_word, uint32_t &work, uint32_t &sound_pan, uint32_t &portrait_char, uint32_t &scratch, uint32_t &cleared_end)
{
	scratch = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

	game_step_b += 2u;
	game_step_c = 0u;
	game_step_d = 0u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	layer1_cam_x = 0u;
	layer1_cam_y = 0u;
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	scroll_tiles_scene = 0x1Fu;
	cycles(194);
	world_reset(ignored, cleared_end);
	cycles(18);
	stage_tiles_load(step_word);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	stage_object_set = 0x41u;
	cycles(36);
	stage_objects_spawn(ignored_2, ignored, cleared_end);
	uint16_t character = players[PLAYER_1]->character;
	const uint8_t winner = round_winner;
	cycles((winner == 1u) ? 42 : 40);
	if (winner != 1u)
	{
		character = players[PLAYER_2]->character;
		cycles(12);
	}
	const uint16_t offset = (uint16_t)((uint32_t)character << 2);
	uint32_t places = linked_winner_screen_setup_data_2_ADDRESS;
	const uint16_t region_now = region;
	cycles((region_now == 0u) ? 40 : 38);
	if (region_now != 0u)
	{
		places = linked_winner_screen_setup_data_3_ADDRESS;
		cycles(8);
	}
	screen_x = DATA16(places + offset);
	screen_y = DATA16(places + 2u + offset);
	const uint32_t camera = 0xFFFF8ECEu;
	cycles(72);
	plane_main_redraw(pointer_to(camera), ignored, portrait_char, ignored_3);
	uint32_t side = 0u;
	set_low_byte(portrait_char, players[PLAYER_1]->character);
	cycles(36);
	select::portrait_draw_by_side(side, ignored, sound_pan, portrait_char, ignored_3);
	side = 1u;
	set_low_byte(portrait_char, players[PLAYER_2]->character);
	cycles(36);
	select::portrait_draw_by_side(side, ignored, sound_pan, portrait_char, scratch);
	const uint16_t task_entry = 2u;
	work = 1u;
	cycles(30);
	task_spawn_when_free(task_entry, (uint16_t)work, sound_pan, portrait_char);
	cycles(18);
	sound_req_command(work, sound_pan, portrait_char, cleared_end);
	const uint16_t sound = 0x37u;
	cycles(26);
	sound_req_id(sound, work, sound_pan, portrait_char, cleared_end);
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board != 0u)
	{
		cycles(10);
		coin_outputs_update();
	}
	else
	{
		const uint8_t limit = linked_match_limit;
		uint8_t lamps = limit;
		cycles((limit == 0u) ? 22 : 20);
		if (limit == 0u)
		{
			cycles(10);
			coin_outputs_update();
			return;
		}
		const uint8_t winner_now = round_winner;
		cycles((winner_now != 1u) ? 26 : 24);
		if (winner_now != 1u)
		{
			const uint8_t human = players[PLAYER_2]->human_controlled;
			cycles((human == 0u) ? 22 : 20);
			if (human == 0u)
			{
				cycles(10);
				coin_outputs_update();
				return;
			}
			cycles(10);
			const uint8_t separate = separate_credits;
			cycles((separate == 0u) ? 22 : 20);
			if (separate == 0u)
			{
				const uint8_t credits_now = credits;
				cycles((credits_now >= 2u) ? 26 : 24);
				if (credits_now >= 2u)
					coin_outputs_clear_c();
				else
				{
					cycles(10);
					coin_outputs |= 0xCu;
					cycles(48);
				}
			}
			else
			{
				/* (the original tests separate_credits again, which is set here) */
				const uint8_t separate_again = separate_credits;
				cycles((separate_again == 0u) ? 22 : 20);
				if (separate_again == 0u)
					coin_outputs_update();
				else
				{
					lamps = (coin_outputs | 0xCu) & ~8u;
					const uint8_t credits_now = credits;
					cycles((credits_now == 0u) ? 50 : 48);
					if (credits_now != 0u)
					{
						lamps &= ~4u;
						cycles(8);
					}
					coin_outputs = lamps;
					cycles(28);
				}
			}
		}
		else
		{
			/* (a negative limit: none to reach) */
			cycles((int8_t)lamps < 0 ? 14 : 12);
			if ((int8_t)lamps >= 0)
			{
				set_low_byte(work, linked_match_count);
				set_low_byte(work, work + 1u);
				cycles((lamps == (uint8_t)work) ? 30 : 28);
				if (lamps == (uint8_t)work)
				{
					cycles(10);
					coin_outputs_update();
					return;
				}
			}
			const uint8_t human = players[PLAYER_1]->human_controlled;
			cycles((human == 0u) ? 22 : 20);
			if (human == 0u)
			{
				cycles(10);
				coin_outputs_update();
				return;
			}
			cycles(10);
			const uint8_t separate = separate_credits;
			cycles((separate == 0u) ? 22 : 20);
			if (separate == 0u)
			{
				const uint8_t credits_now = credits;
				cycles((credits_now >= 2u) ? 26 : 24);
				if (credits_now >= 2u)
					coin_outputs_clear_c();
				else
				{
					cycles(10);
					coin_outputs |= 0xCu;
					cycles(48);
				}
				return;
			}
			lamps = (coin_outputs | 0xCu) & ~4u;
			const uint8_t passes = coin_pass_count;
			cycles((passes == 0u) ? 50 : 48);
			if (passes != 0u)
			{
				lamps &= ~8u;
				cycles(8);
			}
			coin_outputs = lamps;
			cycles(28);
		}
	}
}

/* The winner's screen, step 2 (entry 0x2 of the table at 0x011608): by game_step_c through the table 0x01179C,
   the boards' sync and then the scores' transfer; and each frame the object list 8 and the sprites. 'work' the
   step's work word, left as the sync table's entry or what its step leaves (the original's D1). 'attributes' the
   sprite pass's attribute word (the original's D2). 'tile_count' the sprite pass's tile count (the original's D3).
   'scratch' the sprite pass's work word (the original's D4). 'queue_stack' the sprite pass's queue pointer (the
   original's A4). */
void linked_winner_screen_sync(uint32_t &work, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t jump_entry = work;

	const uint16_t step = game_step_c;
	set_low_word(jump_entry, linked_winner_screen_sync_table[(int16_t)step / 2]);
	cycles(48);
	switch (step)
	{
	case 0:
		linked_winner_boards_sync(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case 2:
		linked_winner_scores_xfer(jump_entry, attributes, tile_count, queue_stack);
		break;
	default:
		invalid_jump(linked_winner_screen_sync_table_ADDRESS + (int16_t)jump_entry);
	}
	cycles(20);
	overlay_announce_obj8(jump_entry, attributes, tile_count, scratch, queue_stack);
	cycles(12);
	work = jump_entry;
	overlay_announce_sprite_pass(work, attributes, tile_count, scratch, queue_stack);
}

/* The boards' sync after a match (entry 0x0 of the table at 0x01179C). The master waits for every sound channel
   (sound_channels_ready 0xF), posts slot_pair_swap, then waits for the other boards' answers 0xC1, 0xC2 and 0xC3
   (on channels 2 to 4, marked in game_timer_d's bits 0x100, 0x200, 0x400); another board waits for the master's
   slot_pair_swap on channel 1, answers 0xC0 plus its number (its number minus 0x40) and sleeps 16 frames. Then,
   on every board: the scores' transfer armed with both players' scores, the slots assigned, the match counted,
   and the last match's sound 0xC1 when the limit is reached, else the sound of slot A's choice (slot_dest_a's
   top byte). 'kept_third' the sound request's third word, handed back (the original's D3). 'leftover' what the
   slots' assignment leaves in its fourth word, handed back (the original's D4). 'last_ring' the link ring's pointer
   the gather, pump and assignment keep (the original's A4). */
void linked_winner_boards_sync(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &leftover, uint32_t &last_ring)
{
	uint32_t slots_third = 0, slots_scratch = 0;

	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 20);
	if (board == 0u)
	{
		const uint16_t sub = game_step_d;
		cycles((sub != 0u) ? 22 : 20);
		if (sub == 0u)
		{
			cycles(20);
			linked_round_winners_gather(kept_id, kept_pan, last_ring);
			const uint8_t ready = sound_channels_ready;
			cycles((ready != 0xFu) ? 26 : 28);
			if (ready != 0xFu)
			{
				cycles(16);
				return;
			}
			game_step_d += 2u;
			game_timer_d = 0u;
			const uint8_t swap = slot_pair_swap;
			cycles(54);
			net_link_post(swap);
			return;
		}
		cycles(18);
		channel_pump(last_ring);
		uint8_t answer = 0;
		const uint8_t answered_1 = (uint8_t)(game_timer_d >> 8u);
		cycles((answered_1 & 1u) != 0u ? 26 : 24);
		if ((answered_1 & 1u) == 0u)
		{
			const uint8_t full = link_ch2_full;
			cycles((full == 0u) ? 22 : 20);
			if (full != 0u)
			{
				answer = link_ch2_byte;
				link_ch2_full = 0u;
				cycles((answer != 0xC1u) ? 46 : 44);
				if (answer == 0xC1u)
				{
					game_timer_d |= 0x100u;
					cycles(20);
				}
			}
		}
		const uint8_t answered_2 = (uint8_t)(game_timer_d >> 8u);
		cycles((answered_2 & 2u) != 0u ? 26 : 24);
		if ((answered_2 & 2u) == 0u)
		{
			const uint8_t full = link_ch3_full;
			cycles((full == 0u) ? 22 : 20);
			if (full != 0u)
			{
				answer = link_ch3_byte;
				link_ch3_full = 0u;
				cycles((answer != 0xC2u) ? 46 : 44);
				if (answer == 0xC2u)
				{
					game_timer_d |= 0x200u;
					cycles(20);
				}
			}
		}
		const uint8_t answered_3 = (uint8_t)(game_timer_d >> 8u);
		cycles((answered_3 & 4u) != 0u ? 26 : 24);
		if ((answered_3 & 4u) == 0u)
		{
			const uint8_t full = link_ch4_full;
			cycles((full == 0u) ? 22 : 20);
			if (full != 0u)
			{
				answer = link_ch4_byte;
				link_ch4_full = 0u;
				cycles((answer != 0xC3u) ? 46 : 44);
				if (answer == 0xC3u)
				{
					game_timer_d |= 0x400u;
					cycles(20);
				}
			}
		}
		const uint8_t answered = (uint8_t)(game_timer_d >> 8u);
		cycles((answered != 7u) ? 26 : 24);
		if (answered != 7u)
		{
			cycles(16);
			return;
		}
	}
	else
	{
		cycles(18);
		channel_pump(last_ring);
		const uint8_t full = link_ch1_full;
		cycles((full == 0u) ? 22 : 24);
		if (full == 0u)
		{
			cycles(16);
			return;
		}
		slot_pair_swap = link_ch1_byte;
		link_ch1_full = 0u;
		link_tx_byte = link_board_id - 0x40u;
		link_tx_full = 1u;
		const uint16_t sleep_frames = 0x10u;
		cycles(106);
		task_sleep(sleep_frames);
		cycles(10);
	}
	game_step_c += 2u;
	game_step_d = 0u;
	game_timer_d = 0u;
	xfer_started = 1u;
	xfer_phase = 1u;
	xfer_length = 8u;
	xfer_step = 0u;
	xfer_records(0) = players[PLAYER_1]->score;
	xfer_record_1 = players[PLAYER_2]->score;
	cycles(188);
	linked_slots_assign(kept_id, kept_pan, slots_third, slots_scratch, last_ring);
	linked_match_count++;
	const uint8_t limit = linked_match_limit;
	/* (a negative limit or a zero one: no limit) */
	cycles((int8_t)limit < 0 ? 38 : 36);
	if ((int8_t)limit >= 0)
	{
		cycles((limit == 0u) ? 10 : 8);
		if (limit != 0u)
		{
			const uint8_t count = linked_match_count;
			cycles((limit != count) ? 22 : 20);
			if (limit == count)
			{
				linked_last_match = 1u;
				const uint16_t sound = 0xC1u;
				cycles(34);
				kept_third = slots_third;
				sound_req_id(sound, kept_id, kept_pan, kept_third, last_ring);
				leftover = slots_scratch;
				return;
			}
		}
	}
	linked_last_match = 0u;
	cycles(26);
	const uint16_t sound = linked_winner_boards_sync_data[(uint8_t)(slot_dest_a(0) >> 24u)];
	cycles(44);
	kept_third = slots_third;
	sound_req_id(sound, kept_id, kept_pan, kept_third, last_ring);
	leftover = slots_scratch;
}

/* The scores' transfer (entry 0x2 of the table at 0x01179C): steps it; on the master, once a pass has ended
   (xfer_phase negative), copies the 32 longs received at 0xFF1FEC to 0xFF206C and starts the next pass. When the
   transfer is done (xfer_phase 0), on to the winner's screen's next step, with the worker task 0x1A started.
   'entry_offset' the worker spawn's offset word, handed back (the original's D2). 'kept_entry' the worker spawn's
   entry word, handed back (the original's D3). 'last_ring' the link ring's pointer the transfer step keeps (the
   original's A4). */
void linked_winner_scores_xfer(uint32_t &p_count, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &last_ring)
{
	uint32_t spawn_offset = entry_offset;
	uint32_t spawn_entry = kept_entry;
	uint32_t count = 0;

	cycles(20);
	linked_scores_xfer_step(count, last_ring);
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board == 0u)
	{
		const uint8_t phase = xfer_phase;
		cycles((int8_t)phase >= 0 ? 22 : 20);
		if ((int8_t)phase < 0)
		{
			xfer_phase = 1u;
			uint32_t source = 0xFFFF1FECu;
			uint32_t dest = 0xFFFF206Cu;
			count = 0x1Fu;
			cycles(40);
			uint16_t left = 0;
			do
			{
				const uint32_t at = dest;
				dest += 4u;
				mem_write32(at, mem_read32(source));
				left = count - 1u;
				count = left;
				source += 4u;
				cycles((left != 0xFFFFu) ? 30 : 34);
			} while (left != 0xFFFFu);
		}
	}
	const uint8_t phase = xfer_phase;
	cycles((phase != 0u) ? 22 : 20);
	if (phase != 0u)
		cycles(16);
	else
	{
		game_step_b += 2u;
		game_step_c = 0u;
		worker_done = 0u;
		const uint16_t task_entry = 0x1Au;
		count = 1u;
		cycles(74);
		task_spawn_when_free(task_entry, (uint16_t)count, spawn_offset, spawn_entry);
	}
	set_low_word(p_count, count);
	set_low_word(entry_offset, spawn_offset);
	set_low_word(kept_entry, spawn_entry);
}

/* The winner's screen, step 4 (entry 0x4 of the table at 0x011608): waits for the worker task (worker_done); then
   on to the result's step 4, with the world reset and the setup filled. */
void linked_winner_worker_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	curr_gamestate += 2u;
	game_step_b = 0u;
	cycles(50);
	world_reset(ignored, cleared_end);
	cycles(10);
	fill_setup750_a(fill_tile, fill_attr);
}

/* The result's step 4 (entry 0x4 of the table at 0x01157A): the slots' screen, by game_step_b through the table
   0x01196C: its set-up, the boards' sync and the scores' transfer, and the next match or the end.
   Shared: also game_linked_b_scene_step_2_substep_4_gamestate_4. 'jump_entry' the slots-screen table's entry, then
   the step's work word (the original's D1). 'fill_attr' work word the slots screen's steps carry (the setup fill's
   attribute) (the original's D2). 'cleared_end' the pointer the slots screen's steps keep (the original's A4). */
void game_linked_scene_step_2_substep_4_gamestate_4(uint32_t &jump_entry, uint32_t &fill_attr, uint32_t &third, uint32_t &sort_passes, uint32_t &cleared_end)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_entry, game_linked_scene_step_2_substep_4_gamestate_4_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		linked_slots_screen_setup(jump_entry, fill_attr, third, sort_passes, cleared_end);
		return;
	case 2:
		linked_slots_screen_sync(jump_entry, fill_attr, third, sort_passes, cleared_end);
		return;
	case 4:
		linked_next_match(jump_entry, fill_attr, third, cleared_end);
		return;
	default:
		invalid_jump(game_linked_scene_step_2_substep_4_gamestate_4_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* The slots' screen, step 0 (entry 0x0 of the table at 0x01196C): on to the next; the stage objects' set 0x42,
   the scroll A, the plane B at eight camera places (x 0x400 and 0x600, y 0x400 to 0x700) and the main plane at
   (0x400, 0x700) redrawn, the slots' tiles; on the master at the last match in region 2 an object 0x8B
   (variant 2); the object 0x78 for slot A (at 0xC0, 0x20); the scene's cue and timer cleared, the scores'
   snapshot, two objects 0x87 (variants 0 and 1, the second only after the first), and task 2. 'task_arg' the worker
   spawn's argument (1), handed back (the original's D1). 'entry_offset' the scores' snapshot and the spawn's offset
   word (the original's D2). 'kept_entry' the scores' snapshot and the spawn's entry word (the original's D3).
   'kept_pointer' the caller's pointer, left as it is (the original's A4). */
void linked_slots_screen_setup(uint32_t &task_arg, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &sort_passes, ram_ref<struct object> p_object)
{
	bool none_free = false;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0, ignored_5 = 0;
	ram_ptr<struct object> object;

	game_step_b += 2u;
	cps_layer_ctrl = 0x6CEu;
	obj_pri = 0x3560u;
	put_bank = 0xE000u;
	scroll_tiles_scene = 0x1Fu;
	cycles(98);
	world_reset(ignored, object.address);
	stage_object_set = 0x42u;
	cycles(36);
	stage_objects_spawn(ignored_2, ignored, object);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	const uint32_t scroll_camera = 0xFFFF8E4Eu;
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0x700u;
	cycles(92);
	scroll_a_redraw(pointer_to(scroll_camera), ignored_2, ignored, ignored_3, ignored_4);
	uint32_t camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x400u;
	cycles(60);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x500u;
	cycles(52);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x600u;
	cycles(52);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	stage_cam_x1 = 0x400u;
	stage_cam_y1 = 0x700u;
	cycles(52);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x400u;
	cycles(52);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x500u;
	cycles(52);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x600u;
	cycles(52);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	stage_cam_x1 = 0x600u;
	stage_cam_y1 = 0x700u;
	cycles(52);
	plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	camera = 0xFFFF8ECEu;
	screen_x = 0x400u;
	screen_y = 0x700u;
	cycles(60);
	plane_main_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	cycles(20);
	linked_slot_tiles_blit();
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board == 0u)
	{
		const uint8_t last_match = linked_last_match;
		cycles((last_match == 0u) ? 22 : 20);
		if (last_match != 0u)
		{
			const uint16_t region_now = region;
			cycles((region_now != 2u) ? 26 : 24);
			if (region_now == 2u)
			{
				cycles(18);
				obj8_alloc(ignored_5, object.address, none_free);
				cycles(none_free ? 10 : 8);
				if (!none_free)
				{
					object->active = 1u;
					object->obj_type = OBJ_LINKED_OBJ_8B;
					object->variant = 2u;
					cycles(48);
				}
			}
		}
	}
	cycles(18);
	obj8_alloc(ignored_5, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_LINKED_OBJ_78;
		object->variant = (uint8_t)(slot_dest_a(0) >> 24u);
		object->pos_x = 0xC0;
		object->pos_y = 0x20;
		cycles(84);
	}
	scene_cue = 0u;
	game_timer_c = 0u;
	cycles(52);
	linked_scores_snapshot(entry_offset, kept_entry, sort_passes);
	cycles(18);
	obj8_alloc(ignored_5, object.address, none_free);
	cycles(none_free ? 10 : 8);
	if (!none_free)
	{
		object->active = 1u;
		object->obj_type = OBJ_LINKED_OBJ_87;
		object->variant = 0u;
		object->spawn_param = 0u;
		cycles(82);
		obj8_alloc(ignored_5, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_LINKED_OBJ_87;
			object->variant = 1u;
			object->spawn_param = 0u;
			cycles(64);
		}
	}
	const uint16_t task_entry = 2u;
	task_arg = 1u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, kept_entry);
	p_object = object;
}

/* The slots' screen, step 2 (entry 0x2 of the table at 0x01196C): by game_step_c through the table 0x011B32, the
   boards' answers, the ready post, the second answers, the transfer's start and the scores' transfer; and each
   frame the object list 8 and the sprites. 'work' the step's work word, left as the sync table's entry or what its
   step leaves (the original's D1). 'attributes' the sprite pass's attribute word (the original's D2). 'tile_count'
   the sprite pass's tile count (the original's D3). 'scratch' the sprite pass's work word (the original's D4).
   'queue_stack' the link ring's pointer, then the sprite pass's queue pointer (the original's A4). */
void linked_slots_screen_sync(uint32_t &work, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t jump_entry = work;

	const uint16_t step = game_step_c;
	set_low_word(jump_entry, linked_slots_screen_sync_table[(int16_t)step / 2]);
	cycles(48);
	switch (step)
	{
	case 0:
		queue_stack = linked_slots_sync_cue(queue_stack);
		break;
	case 2:
		queue_stack = linked_slots_sync_ready(queue_stack);
		break;
	case 4:
		queue_stack = linked_slots_sync_answers(queue_stack);
		break;
	case 6:
		linked_slots_xfer_arm();
		break;
	case 8:
		linked_slots_scores_xfer(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	default:
		invalid_jump(linked_slots_screen_sync_table_ADDRESS + (int16_t)jump_entry);
	}
	cycles(20);
	overlay_announce_obj8(jump_entry, attributes, tile_count, scratch, queue_stack);
	cycles(12);
	work = jump_entry;
	overlay_announce_sprite_pass(work, attributes, tile_count, scratch, queue_stack);
}

/* The slots' screen's sync, step 0 (entry 0x0 of the table at 0x011B32): collects the boards' answers (the
   master) and waits for the scene's cue 3; then on to the next: another board answers 0x20 plus its number and
   skips the master's ready post (step 2); the master marks its own answer (game_timer_c's bit 0x100). 'link_ring'
   the link ring's pointer the answers' collection keeps (the original's A4). */
uint32_t linked_slots_sync_cue(uint32_t link_ring)
{
	cycles(18);
	link_ring = linked_slot_answers_collect(link_ring);
	const uint8_t cue = scene_cue;
	cycles((cue != 3u) ? 26 : 24);
	if (cue != 3u)
	{
		cycles(16);
		return link_ring;
	}
	game_step_c += 2u;
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 38 : 36);
	if (board != 0u)
	{
		game_step_c += 2u;
		link_tx_byte = board + 0x20u;
		link_tx_full = 1u;
		cycles(68);
		return link_ring;
	}
	game_timer_c |= 0x100u;
	cycles(20);
	cycles(16);
	return link_ring;
}

/* The slots' screen's sync, step 2 (entry 0x2 of the table at 0x011B32), the master's: collects the boards'
   answers until all four are in (game_timer_c's bits 0x100 to 0x800); then on to the next, and posts 0x33.
   'link_ring' the link ring's pointer the answers' collection keeps (the original's A4). */
uint32_t linked_slots_sync_ready(uint32_t link_ring)
{
	cycles(18);
	link_ring = linked_slot_answers_collect(link_ring);
	const uint8_t answered = (uint8_t)(game_timer_c >> 8u);
	cycles((answered != 0xFu) ? 26 : 24);
	if (answered != 0xFu)
	{
		cycles(16);
		return link_ring;
	}
	game_step_c += 2u;
	game_timer_c = 0u;
	const uint8_t ready = 0x33u;
	cycles(50);
	net_link_post(ready);
	return link_ring;
}

/* The slots' screen's sync, step 4 (entry 0x4 of the table at 0x011B32): another board waits for the master's
   0x33 on channel 1, answers 0x30 plus its number and goes on; the master waits for the answers 0x31, 0x32 and
   0x33 on channels 2 to 4 (marked in game_timer_c's bits 0x100, 0x200 and 0x400) and goes on. */
uint32_t linked_slots_sync_answers(uint32_t cleared_end)
{
	uint32_t last_ring = cleared_end;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 20);
	if (board != 0u)
	{
		const uint8_t full = link_ch1_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch1_full = 0u;
			const uint8_t posted = link_ch1_byte;
			cycles((posted != 0x33u) ? 42 : 40);
			if (posted == 0x33u)
			{
				game_step_c += 2u;
				link_tx_byte = link_board_id + 0x30u;
				link_tx_full = 1u;
				cycles(64);
			}
		}
		cycles(16);
		return last_ring;
	}
	uint8_t answer = 0;
	const uint8_t answered_1 = (uint8_t)(game_timer_c >> 8u);
	cycles((answered_1 & 1u) != 0u ? 26 : 24);
	if ((answered_1 & 1u) == 0u)
	{
		const uint8_t full = link_ch2_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			answer = link_ch2_byte;
			link_ch2_full = 0u;
			cycles((answer != 0x31u) ? 46 : 44);
			if (answer == 0x31u)
			{
				game_timer_c |= 0x100u;
				cycles(20);
			}
		}
	}
	const uint8_t answered_2 = (uint8_t)(game_timer_c >> 8u);
	cycles((answered_2 & 2u) != 0u ? 26 : 24);
	if ((answered_2 & 2u) == 0u)
	{
		const uint8_t full = link_ch3_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			answer = link_ch3_byte;
			link_ch3_full = 0u;
			cycles((answer != 0x32u) ? 46 : 44);
			if (answer == 0x32u)
			{
				game_timer_c |= 0x200u;
				cycles(20);
			}
		}
	}
	const uint8_t answered_3 = (uint8_t)(game_timer_c >> 8u);
	cycles((answered_3 & 4u) != 0u ? 26 : 24);
	if ((answered_3 & 4u) == 0u)
	{
		const uint8_t full = link_ch4_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			answer = link_ch4_byte;
			link_ch4_full = 0u;
			cycles((answer != 0x33u) ? 46 : 44);
			if (answer == 0x33u)
			{
				game_timer_c |= 0x400u;
				cycles(20);
			}
		}
	}
	const uint8_t answered = (uint8_t)(game_timer_c >> 8u);
	cycles((answered != 7u) ? 26 : 24);
	if (answered == 7u)
	{
		game_step_c += 2u;
		game_timer_c = 0u;
		cycles(32);
	}
	cycles(16);
	return last_ring;
}

/* The slots' screen's sync, step 6 (entry 0x6 of the table at 0x011B32): on to the next, with the scores'
   transfer armed (phase 1, eight records, from its first step). */
void linked_slots_xfer_arm(void)
{
	game_step_c += 2u;
	xfer_phase = 1u;
	xfer_length = 8u;
	xfer_step = 0u;
	cycles(80);
}

/* The slots' screen's scores' transfer (entry 0x8 of the table at 0x011B32): as the winner's screen's
   (linked_winner_scores_xfer), but when it is done the score records are applied and
   the task 0xC1C is started (spawn_busy set). 'entry_offset' the task spawn's offset word, handed back (the
   original's D2). 'kept_entry' the task spawn's entry word, handed back (the original's D3). 'applied' what
   linked_score_records_apply leaves (the original's D4). 'last_ring' the link ring's pointer the transfer step keeps
   (the original's A4). */
void linked_slots_scores_xfer(uint32_t &p_count, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &applied, uint32_t &last_ring)
{
	uint32_t count = p_count;
	uint32_t spawn_offset = entry_offset;
	uint32_t spawn_entry = kept_entry;

	cycles(20);
	linked_scores_xfer_step(count, last_ring);
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board == 0u)
	{
		const uint8_t phase = xfer_phase;
		cycles((int8_t)phase >= 0 ? 22 : 20);
		if ((int8_t)phase < 0)
		{
			xfer_phase = 1u;
			uint32_t source = 0xFFFF1FECu;
			uint32_t dest = 0xFFFF206Cu;
			set_low_word(count, 0x1Fu);
			cycles(40);
			uint16_t left = 0;
			do
			{
				const uint32_t at = dest;
				dest += 4u;
				mem_write32(at, mem_read32(source));
				left = count - 1u;
				set_low_word(count, left);
				source += 4u;
				cycles((left != 0xFFFFu) ? 30 : 34);
			} while (left != 0xFFFFu);
		}
	}
	const uint8_t phase = xfer_phase;
	cycles((phase != 0u) ? 22 : 20);
	if (phase != 0u)
		cycles(16);
	else
	{
		/* (the ADDQ's carry, into the X flag linked_score_records_apply reads) */
		const uint16_t step_was = game_step_b;
		const bool extend = (uint16_t)(step_was + 2u) < step_was;
		game_step_b = step_was + 2u;
		game_step_c = 0u;
		cycles(52);
		applied = linked_score_records_apply(extend);
		spawn_busy = 1u;
		const uint16_t task_entry = 0xC1Cu;
		count = 2u;
		cycles(38);
		task_spawn_when_free(task_entry, (uint16_t)count, spawn_offset, spawn_entry);
	}
	p_count = count;
	set_low_word(entry_offset, spawn_offset);
	set_low_word(kept_entry, spawn_entry);
}

/* The slots' screen, step 4 (entry 0x4 of the table at 0x01196C): waits for the task 0xC1C (spawn_busy). After
   the last match, on to the result's step 6; with no match limit, or (with the sound 0x180) when slot_pair_bits
   lacks the bit of slot_pair_side (1, or 0 with slot_pair_swap's bit 0), on to the way out. Else the next match:
   the players in play (on the master the pair's bits with slot_pair_swap), both players' records reset, the
   humans' sides locked, the others' characters 0, and the scene back to the select with the world reset. 'pair_bits'
   slot_pair_bits' top byte in its low byte, then the sound's and the fill's first word (the original's D1).
   'sound_pan' the sound request's and the setup fill's second word (the original's D2). */
void linked_next_match(uint32_t &pair_bits, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy != 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t last_match = linked_last_match;
	cycles((last_match == 0u) ? 22 : 20);
	if (last_match != 0u)
	{
		curr_gamestate += 2u;
		game_step_b = 0u;
		game_step_c = 0u;
		game_step_d = 0u;
		cycles(64);
		cycles(16);
		return;
	}
	const uint8_t limit = linked_match_limit;
	cycles((limit == 0u) ? 22 : 24);
	if (limit == 0u)
	{
		scene_substep += 2u;
		curr_gamestate = 0u;
		game_step_b = 0u;
		cycles(64);
		return;
	}
	players_in_play = 0u;
	slot_pair_side = 0u;
	const uint8_t swap = slot_pair_swap;
	cycles((swap & 1u) != 0u ? 58 : 56);
	if ((swap & 1u) == 0u)
	{
		slot_pair_side = 1u;
		cycles(16);
	}
	set_low_byte(pair_bits, slot_pair_bits(0) >> 24u);
	const uint32_t side_bit = shl32(1u, (int)(slot_pair_side & 0x1Fu));
	cycles((pair_bits & side_bit) != 0u ? 40 : 38);
	if ((pair_bits & side_bit) == 0u)
	{
		const uint16_t sound = 0x180u;
		cycles(26);
		sound_req_id_and_ff07(sound, pair_bits, sound_pan, third, kept_pointer);
		cycles(10);
		scene_substep += 2u;
		curr_gamestate = 0u;
		game_step_b = 0u;
		cycles(64);
		return;
	}
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board == 0u)
	{
		players_in_play = (uint8_t)(slot_pair_bits(0) >> 24u) & slot_pair_swap & 3u;
		cycles(48);
	}
	const uint16_t cleared = 0u;
	joins_closed = 0u;
	ladder_final_fight = 0u;
	ending_fight = 0u;
	ending_pending = 0u;
	demo_input_mode = 0u;
	player_sides = 0u;
	credits_shown = 0u;
	players[PLAYER_1]->session_arm = 0u;
	players[PLAYER_1]->session_step = 0u;
	players[PLAYER_1]->session_word = 0u;
	players[PLAYER_2]->session_arm = 0u;
	players[PLAYER_2]->session_step = 0u;
	players[PLAYER_2]->session_word = 0u;
	players[PLAYER_1]->session_hold = 2u;
	players[PLAYER_2]->session_hold = 2u;
	players[PLAYER_1]->credit_wait = 0u;
	players[PLAYER_2]->credit_wait = 0u;
	players[PLAYER_1]->human_controlled = 0u;
	players[PLAYER_2]->human_controlled = 0u;
	players[PLAYER_1]->formerly_human = 0u;
	players[PLAYER_2]->formerly_human = 0u;
	players[PLAYER_1]->select_locked = 0u;
	players[PLAYER_2]->select_locked = 0u;
	players[PLAYER_1]->colour = 0u;
	players[PLAYER_2]->colour = 0u;
	players[PLAYER_1]->index = PLAYER_1;
	players[PLAYER_2]->index = PLAYER_2;
	players[PLAYER_1]->linked_slot = 0u;
	players[PLAYER_2]->linked_slot = 0u;
	/* (each one's opponent: the other's record, by its address's low word) */
	players[PLAYER_1]->opponent = 0x884Eu;
	players[PLAYER_2]->opponent = 0x844Eu;
	players[PLAYER_1]->char_saved = 0xFFu;
	players[PLAYER_2]->char_saved = 0xFFu;
	players[PLAYER_1]->restore_saved_char = 0u;
	players[PLAYER_2]->restore_saved_char = 0u;
	const uint8_t link_slot = (uint8_t)(link_board_id * 2u);
	players[PLAYER_1]->link_slot = link_slot;
	players[PLAYER_2]->link_slot = link_slot + 1u;
	const uint8_t in_play_1 = players_in_play;
	cycles((in_play_1 & 1u) == 0u ? 490 : 488);
	if ((in_play_1 & 1u) == 0u)
	{
		players[PLAYER_1]->character = (uint8_t)cleared;
		cycles(12);
	}
	else
	{
		players[PLAYER_1]->session_arm = 4u;
		players[PLAYER_1]->human_controlled = 1u;
		players[PLAYER_1]->select_locked = 1u;
		cycles(58);
	}
	const uint8_t in_play_2 = players_in_play;
	cycles((in_play_2 & 2u) == 0u ? 26 : 24);
	if ((in_play_2 & 2u) == 0u)
	{
		players[PLAYER_2]->character = (uint8_t)cleared;
		cycles(12);
	}
	else
	{
		players[PLAYER_2]->session_arm = 4u;
		players[PLAYER_2]->human_controlled = 1u;
		players[PLAYER_2]->select_locked = 1u;
		cycles(58);
	}
	scene_substep = cleared;
	scene_timer_b = cleared;
	curr_gamestate = cleared;
	curr_gamestate_timer = cleared;
	game_step_b = cleared;
	game_timer_b = cleared;
	game_step_c = cleared;
	game_timer_c = cleared;
	game_step_d = cleared;
	game_timer_d = cleared;
	cycles(138);
	world_reset(ignored, kept_pointer);
	cycles(18);
	match_work_reset_and_difficulty();
	cycles(10);
	fill_setup76_bc(pair_bits, sound_pan);
}

/* On the master board, pumps the channel and marks each other board's answer (mailboxes 0xFFE376/78/7A)
   in game_timer_c's bits 0x200, 0x400 and 0x800. */
uint32_t linked_slot_answers_collect(uint32_t cleared_end)
{
	uint32_t last_ring = cleared_end;

	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board != 0u)
	{
		cycles(16);
		return last_ring;
	}
	cycles(18);
	channel_pump(last_ring);
	const uint8_t answered_1 = (uint8_t)(game_timer_c >> 8u);
	cycles((answered_1 & 2u) != 0u ? 26 : 24);
	if ((answered_1 & 2u) == 0u)
	{
		const uint8_t full = link_ch2_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch2_full = 0u;
			game_timer_c |= 0x200u;
			cycles(52);
		}
	}
	const uint8_t answered_2 = (uint8_t)(game_timer_c >> 8u);
	cycles((answered_2 & 4u) != 0u ? 26 : 24);
	if ((answered_2 & 4u) == 0u)
	{
		const uint8_t full = link_ch3_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch3_full = 0u;
			game_timer_c |= 0x400u;
			cycles(52);
		}
	}
	const uint8_t answered_3 = (uint8_t)(game_timer_c >> 8u);
	cycles((answered_3 & 8u) != 0u ? 26 : 24);
	if ((answered_3 & 8u) == 0u)
	{
		const uint8_t full = link_ch4_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch4_full = 0u;
			game_timer_c |= 0x800u;
			cycles(52);
		}
	}
	cycles(16);
	return last_ring;
}

/* The result's step 6 (entry 0x6 of the table at 0x01157A): the last match's end, by game_step_b through the
   table 0x011E8E: slot A's stage with player 1 in its win pose, the pose's time, and the way out.
   Shared: also game_linked_b_scene_step_2_substep_4_gamestate_6. 'jump_entry' the last-match table's entry, then the
   step's work word (the original's D1). 'entry_offset' work word the last match's steps carry (the spawn's offset)
   (the original's D2). 'kept_entry' work word the last match's steps carry (the spawn's entry) (the original's D3).
   'scratch' work word the last match's steps carry (the original's D4). 'kept_pointer' the pointer the last match's
   steps keep (the original's A4). */
void game_linked_scene_step_2_substep_4_gamestate_6(uint32_t &jump_entry, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &scratch, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;
	set_low_word(jump_entry, game_linked_scene_step_2_substep_4_gamestate_6_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		linked_last_match_setup(jump_entry, entry_offset, kept_entry, scratch, kept_pointer);
		return;
	case 2:
		linked_last_match_pose(jump_entry, entry_offset, kept_entry, scratch, kept_pointer);
		return;
	case 4:
		linked_last_match_end();
		return;
	default:
		invalid_jump(game_linked_scene_step_2_substep_4_gamestate_6_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* The last match's end, step 0 (entry 0x0 of the table at 0x011E8E): on to the next; 0x1A4 frames of it, player
   1's character kept in game_timer_d's high byte; slot A's stage (its tiles and screen y from the tables by slot
   A's choice), its planes redrawn, player 1 placed on it, its objects (set 0x2F plus the choice), and task 2.
   'task_arg' the worker spawn's argument (1), handed back (the original's D1). 'entry_offset' cleared, then the
   spawn's offset word (the original's D2). 'kept_entry' cleared, then the scroll redraw's and the spawn's entry word
   (the original's D3). 'scratch' cleared, then what the scroll redraw leaves (the original's D4). 'anim_loader' what
   placing player 1 leaves, the stage objects' pointer (the original's A4). */
void linked_last_match_setup(uint32_t &task_arg, uint32_t &entry_offset, uint32_t &kept_entry, uint32_t &scratch, uint32_t &anim_loader)
{
	entry_offset = 0; kept_entry = 0; scratch = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0, ignored_5 = 0;

	game_step_b += 2u;
	game_timer_b = 0x1A4u;
	game_timer_d = (game_timer_d & 0xFFu) | ((players[PLAYER_1]->character & 0xFFu) << 8u);
	game_timer_c = 0u;
	cycles(86);
	world_reset(ignored, ignored_2);
	linked_pose_forced = 1u;
	cps_layer_ctrl = 0x12CEu;
	obj_pri = 0x4570u;
	put_bank = 0xC000u;
	/* (slot A's choice twice; scroll_a_redraw hands back a word in it, which linked_player1_place takes as the
	   animation) */
	uint32_t choice_x2 = (uint8_t)(slot_dest_a(0) >> 24u);
	choice_x2 = (uint16_t)(choice_x2 * 2u);
	scroll_tiles_scene = linked_last_match_setup_data[choice_x2 / 2u];
	stage_number_shown = scroll_tiles_scene;
	screen_y = game_linked_scene_step_2_substep_4_gamestate_6_b0_screen_y[choice_x2 / 2u];
	cycles(174);
	stage_tiles_load(choice_x2);
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	uint32_t camera = 0xFFFF8ECEu;
	screen_x = 0u;
	cycles(44);
	plane_main_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	camera = 0xFFFF8F4Eu;
	stage_cam_x1 = 0u;
	stage_cam_y1 = 0u;
	cycles(60);
	ignored_5 = plane_b_redraw(pointer_to(camera), ignored, ignored_3, ignored_4);
	const uint32_t scroll_camera = 0xFFFF8E4Eu;
	stage_cam_x0 = 0u;
	stage_cam_y0 = 0x700u;
	cycles(60);
	scroll_a_redraw(pointer_to(scroll_camera), choice_x2, ignored, kept_entry, scratch);
	cycles(18);
	anim_loader = linked_player1_place((uint8_t)choice_x2);
	stage_object_set = (uint8_t)(0x2Fu + (uint8_t)(slot_dest_a(0) >> 24u));
	cycles(52);
	stage_objects_spawn(ignored_5, ignored, anim_loader);
	const uint16_t task_entry = 2u;
	task_arg = 1u;
	cycles(22);
	task_spawn_when_free(task_entry, (uint16_t)task_arg, entry_offset, kept_entry);
}

/* The last match's end, step 2 (entry 0x2 of the table at 0x011E8E): while game_timer_b runs down, player 1's
   win pose and records, the object lists 10 and 8 and the sprites; at its end on to the next, with the task
   0xC1C started (spawn_busy set) and the sound 0x180. 'work' the pose's and the sprites' first work word, then the
   task's argument (the original's D1). 'attributes' the sprite pass's attribute word (the original's D2).
   'tile_count' the sprite pass's tile count (the original's D3). 'scratch' the sprite pass's work word (the
   original's D4). 'queue_stack' the sprite pass's queue pointer (the original's A4). */
void linked_last_match_pose(uint32_t &work, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t ignored = 0;

	const uint16_t timer_was = game_timer_b;
	game_timer_b = timer_was - 1u;
	cycles((timer_was != 1u) ? 26 : 24);
	if (timer_was != 1u)
	{
		const uint32_t player_1 = 0xFFFF844Eu;
		cycles(32);
		player_arm_winlose(pointer_to(player_1), work, attributes, tile_count, ignored, queue_stack);
		cycles(20);
		player_methods(pointer_to(player_1)).player_record_probe();
		cycles(20);
		overlay_announce_obj10(work, attributes, tile_count);
		cycles(20);
		overlay_announce_obj8(work, attributes, tile_count, scratch, queue_stack);
		cycles(12);
		overlay_announce_sprite_pass(work, attributes, tile_count, scratch, queue_stack);
		return;
	}
	game_step_b += 2u;
	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	work = 2u;
	cycles(62);
	task_spawn_when_free(task_entry, (uint16_t)work, attributes, tile_count);
	const uint16_t sound = 0x180u;
	cycles(26);
	sound_req_id_and_ff07(sound, work, attributes, tile_count, queue_stack);
	cycles(12);
	sprite::pass_arm_latchable(work, attributes, tile_count, scratch, queue_stack);
}

/* The last match's end, step 4 (entry 0x4 of the table at 0x011E8E): once the task 0xC1C is done (spawn_busy
   clear), player 1's character back from game_timer_d and on to the way out. */
void linked_last_match_end(void)
{
	const uint8_t busy = spawn_busy;
	cycles((busy != 0u) ? 22 : 20);
	if (busy == 0u)
	{
		players[PLAYER_1]->character = (uint8_t)(game_timer_d >> 8u);
		scene_substep += 2u;
		curr_gamestate = 0u;
		game_step_b = 0u;
		cycles(68);
	}
	cycles(16);
}

/* Places player 1 as slot A's character (facing right at x 0xC0, Claw's attack records and flag for Claw, the
   win pose 6, its y from the table by slot A's choice) and sets its animation anim_index. */
uint32_t linked_player1_place(uint8_t anim_index)
{
	uint32_t ignored = 0, ignored_2 = 0;

	throw_hold_mask = 0u;
	slowdown = 0u;
	const ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);
	players[PLAYER_1]->character = (uint8_t)(slot_dest_a(0) >> 24u);
	players[PLAYER_1]->obj_status = 1u;
	players[PLAYER_1]->onscreen = 1u;
	players[PLAYER_1]->facing = FACING_RIGHT;
	players[PLAYER_1]->facing_latch = 1u;
	players[PLAYER_1]->colour = 0u;
	players[PLAYER_1]->pos_x = 0xC0;
	players[PLAYER_1]->winlose_pose = 6u;
	const uint8_t character = players[PLAYER_1]->character;
	cycles((character != CHAR_CLAW) ? 198 : 196);
	if (character == CHAR_CLAW)
	{
		player->attack_record_table_ptr = 0xB8EECu;
		player->claw_flag = 1u;
		cycles(40);
	}
	uint32_t anim_group = 2u;
	cycles(26);
	const uint32_t anim_loader = set_animation_reset(anim_index, player, anim_group, ignored, ignored_2);
	cycles(20);
	player1_colours_load();
	player->pos_y = linked_player1_place_data[(uint8_t)(slot_dest_a(0) >> 24u)];
	cycles(58);
	return anim_loader;
}

/* The select's step 0 (entry 0x0 of the table at 0x01208A): the screen, by game_step_b through the table
   0x01209E: its set-up, the default characters, and task 2. 'state_word' the select step's state in its low word,
   handed on (the original's D0). 'work' the step's work word, left as the screen table's entry or what its step
   leaves (the original's D1). 'spawn_offset' work word the screen's steps carry (the spawn's offset) (the original's
   D2). 'scratch' work word handed on to the set-up (the original's D4). 'kept_pointer' the pointer the set-up keeps
   (the original's A4). */
void linked_select_screen(uint32_t state_word, uint32_t &work, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &kept_pointer)
{
	uint32_t jump_entry = work;

	const uint16_t step = game_step_b;
	/* (the word as the step leaves it: the step in its low word, handed on) */
	uint32_t step_word = state_word;
	set_low_word(step_word, step);
	set_low_word(jump_entry, linked_select_screen_table[(int16_t)step_word / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		linked_select_screen_setup(step_word, jump_entry, spawn_offset, spawn_entry, scratch, kept_pointer);
		break;
	case 2:
		jump_entry = linked_select_defaults(jump_entry);
		break;
	case 4:
		linked_select_screen_done(jump_entry, spawn_offset, spawn_entry);
		break;
	default:
		invalid_jump(linked_select_screen_table_ADDRESS + (int16_t)jump_entry);
	}
	work = jump_entry;
}

/* The select screen's set-up (entry 0x0 of the table at 0x01209E): on to the next; resets the world, quiets the
   sound, clears the confirm timers, the countdown at 30, the tiles 0x1D and the palettes, the plane B at the
   board's side, the select's timer 0x94E, the sound 0x34, the stage objects' set 0x2E, and the coin outputs.
   'step_word' the step in its low word, handed to the stage's tile load (the original's D0). 'work' the redraw's,
   sound's and objects' work word, left as the coin price (the original's D1). 'kept_third' the sound requests' and
   the plane redraw's third word (the original's D3). 'columns_left' cleared, then the plane redraw's columns left
   (the original's D4). 'cleared_end' the pointer the world reset, sound requests and stage objects leave (the
   original's A4). */
void linked_select_screen_setup(uint32_t step_word, uint32_t &work, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &columns_left, uint32_t &cleared_end)
{
	columns_left = 0; uint32_t ignored = 0, ignored_2 = 0;

	game_step_b += 2u;
	cycles(34);
	world_reset(ignored, cleared_end);
	cycles(18);
	sound_req_command(ignored, kept_pan, kept_third, cleared_end);
	players[PLAYER_1]->select_confirm_timer = 0u;
	players[PLAYER_2]->select_confirm_timer = 0u;
	linked_select_countdown = 0x1Eu;
	linked_join_frames = 0u;
	scene_cue = 0u;
	cps_layer_ctrl = 0x6C0u;
	obj_pri = 0x4560u;
	put_bank = 0xE000u;
	scroll_tiles_scene = 0x1Du;
	cycles(162);
	stage_tiles_load(step_word);
	cycles(20);
	palette_pair_brighten_load();
	cycles(20);
	linked_side_palettes_load();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	screen_x = 0u;
	screen_y = 0u;
	layer2_cam_x = 0u;
	layer2_cam_y = 0u;
	cycles(82);
	linked_plane_b_redraw_by_side(work, kept_third, columns_left);
	curr_gamestate_timer = 0x94Eu;
	linked_select_ended = 1u;
	const uint16_t sound = 0x34u;
	cycles(58);
	sound_req_id(sound, work, kept_pan, kept_third, cleared_end);
	stage_object_set = 0x2Eu;
	cycles(36);
	stage_objects_spawn(ignored_2, work, cleared_end);
	work = coin_input_handle(work);
}

/* Sets the coin outputs' bits 0x4 and 0x8 by players_in_play and the credits. With shared credits: both clear
   with both players in; else both set while the credits are below the price (2 with nobody in, 1 with one: put
   in 'price's low byte and handed back), clear at it. With separate credits: each side's set while it is out of play
   and its own credits (credits, coin_pass_count) are 0. 'price' the caller's word, its low byte set to the price
   while shared credits are short (the original's D1). */
uint32_t coin_input_handle(uint32_t price)
{
	const uint8_t separate = separate_credits;
	cycles((separate == 0u) ? 22 : 20);
	if (separate == 0u)
	{
		uint8_t outputs = coin_outputs | 0xCu;
		const uint8_t in_play = players_in_play;
		cycles((in_play == 3u) ? 46 : 44);
		if (in_play == 3u)
		{
			outputs &= ~0xCu;
			cycles(8);
			coin_outputs = outputs;
			cycles(28);
			return price;
		}
		set_low_byte(price, 2u);
		const uint8_t in_play_again = players_in_play;
		cycles((in_play_again == 0u) ? 30 : 28);
		if (in_play_again != 0u)
		{
			set_low_byte(price, 1u);
			cycles(8);
		}
		const uint8_t credits_now = credits;
		cycles((uint8_t)price <= credits_now ? 22 : 20);
		if ((uint8_t)price <= credits_now)
		{
			coin_outputs = outputs;
			cycles(28);
			return price;
		}
		outputs &= ~0xCu;
		cycles(8);
		coin_outputs = outputs;
		cycles(28);
		return price;
	}
	uint8_t outputs = coin_outputs & ~0xCu;
	const uint8_t credits_1 = credits;
	cycles((credits_1 != 0u) ? 42 : 40);
	if (credits_1 == 0u)
	{
		const uint8_t in_play = players_in_play;
		cycles((in_play & 1u) != 0u ? 26 : 24);
		if ((in_play & 1u) == 0u)
		{
			outputs |= 4u;
			cycles(8);
		}
	}
	const uint8_t credits_2 = coin_pass_count;
	cycles((credits_2 != 0u) ? 22 : 20);
	if (credits_2 == 0u)
	{
		const uint8_t in_play = players_in_play;
		cycles((in_play & 2u) != 0u ? 26 : 24);
		if ((in_play & 2u) == 0u)
		{
			outputs |= 8u;
			cycles(8);
		}
	}
	coin_outputs = outputs;
	cycles(28);
	return price;
}

/* The select screen's default characters (entry 0x2 of the table at 0x01209E): on to the next; a human player not
   yet locked starts on Ryu (player 1) or Ken (player 2); the portraits twice the board's number (one more for
   player 2); and the coin outputs. */
uint32_t linked_select_defaults(uint32_t spawn_arg)
{
	game_step_b += 2u;
	const uint8_t human_1 = players[PLAYER_1]->human_controlled;
	cycles((human_1 == 0u) ? 38 : 36);
	if (human_1 != 0u)
	{
		const uint8_t locked_1 = players[PLAYER_1]->select_locked;
		cycles((locked_1 != 0u) ? 22 : 20);
		if (locked_1 == 0u)
		{
			players[PLAYER_1]->character = CHAR_RYU;
			cycles(16);
		}
	}
	players[PLAYER_1]->colour = link_board_id * 2u;
	const uint8_t human_2 = players[PLAYER_2]->human_controlled;
	cycles((human_2 == 0u) ? 50 : 48);
	if (human_2 != 0u)
	{
		const uint8_t locked_2 = players[PLAYER_2]->select_locked;
		cycles((locked_2 != 0u) ? 22 : 20);
		if (locked_2 == 0u)
		{
			players[PLAYER_2]->character = CHAR_KEN;
			cycles(16);
		}
	}
	players[PLAYER_2]->colour = link_board_id * 2u + 1u;
	cycles(42);
	return coin_input_handle(spawn_arg);
}

/* The select screen's last set-up step (entry 0x4 of the table at 0x01209E): on to the select's step 2, with
   task 2 started; and the coin outputs. 'spawn_arg' the task's argument (1), then the price coin_input_handle leaves
   (the original's D1). 'spawn_offset' the task table offset task_spawn_when_free leaves (the original's D2).
   'spawn_entry' the task entry task_spawn_when_free leaves if it slept (the original's D3). */
void linked_select_screen_done(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry)
{
	spawn_arg = 0; spawn_offset = 0;

	curr_gamestate += 2u;
	game_step_b = 0u;
	const uint16_t task_entry = 2u;
	spawn_arg = 1u;
	cycles(66);
	task_spawn_when_free(task_entry, (uint16_t)spawn_arg, spawn_offset, spawn_entry);
	cycles(10);
	spawn_arg = coin_input_handle(spawn_arg);
}

/* The choosing (the select's step 2, entry 0x2 of the table at 0x01208A): the select's frame and timer, the
   countdown; each human player's choice (the sound 0x42 when it changes: player 1's panned, player 2's centred),
   the others locked once the time is up; with both locked and the time up, on to the next step; the object
   list 8, the sprites and the coin outputs. 'select_work' work word: the timer, the sound id, the locks, the coin
   read (the original's D1). 'sound_pan' pan word the select steps and sound requests leave (the original's D2).
   'third' third word the select steps and sound requests leave (the original's D3). 'scratch' scratch the select
   steps leave (the original's D4). 'player_cursor' the player record stepped, then what the sprite pass leaves (the
   original's A4). */
void linked_select_choose(uint32_t &select_work, uint32_t &sound_pan, uint32_t &third, uint32_t &scratch, uint32_t &player_cursor)
{
	/* (the word for linked_select_step and the players' select steps, and player 1's character shown before its
	   step) */
	uint32_t character = 0;

	cycles(18);
	linked_select_step(character, select_work, sound_pan, third, scratch, player_cursor);
	cycles(18);
	select_work = linked_select_timer_step(select_work);
	const uint8_t countdown = linked_select_countdown;
	cycles((countdown == 0u) ? 22 : 20);
	if (countdown != 0u)
	{
		linked_select_countdown--;
		cycles(16);
	}
	const uint8_t human_1 = players[PLAYER_1]->human_controlled;
	cycles((human_1 != 0u) ? 22 : 20);
	if (human_1 != 0u)
	{
		linked_char_shown = players[PLAYER_1]->character;
		player_cursor = 0xFFFF844Eu;
		cycles(54);
		scratch = select(pointer_to(player_cursor)).linked_player_select_step(character, select_work, sound_pan, third);
		character = linked_char_shown;
		const uint8_t now_1 = players[PLAYER_1]->character;
		cycles((character == now_1) ? 34 : 32);
		if (character != now_1)
		{
			select_work = 0x42u;
			cycles(26);
			sound_req_pan_fixed(select_work, sound_pan, third, player_cursor);
		}
	}
	else
	{
		const uint8_t time_up = select_time_up;
		cycles((time_up == 0u) ? 22 : 20);
		if (time_up != 0u)
		{
			players[PLAYER_1]->select_locked = 1u;
			cycles(26);
		}
	}
	const uint8_t human_2 = players[PLAYER_2]->human_controlled;
	cycles((human_2 != 0u) ? 22 : 20);
	if (human_2 != 0u)
	{
		linked_char_shown = players[PLAYER_2]->character;
		player_cursor = 0xFFFF884Eu;
		cycles(54);
		scratch = select(pointer_to(player_cursor)).linked_player_select_step(character, select_work, sound_pan, third);
		const uint8_t was_2 = linked_char_shown;
		const uint8_t now_2 = players[PLAYER_2]->character;
		cycles((was_2 == now_2) ? 34 : 32);
		if (was_2 != now_2)
		{
			select_work = 0x42u;
			cycles(26);
			sound_req_centred(select_work, sound_pan, third, player_cursor);
		}
	}
	else
	{
		const uint8_t time_up = select_time_up;
		cycles((time_up == 0u) ? 22 : 20);
		if (time_up != 0u)
		{
			players[PLAYER_2]->select_locked = 1u;
			cycles(26);
		}
	}
	set_low_byte(select_work, players[PLAYER_2]->select_locked);
	const uint8_t both_locked = players[PLAYER_1]->select_locked & select_work;
	cycles((both_locked == 0u) ? 38 : 36);
	if (both_locked != 0u)
	{
		const uint8_t time_up = select_time_up;
		cycles((time_up == 0u) ? 22 : 20);
		if (time_up != 0u)
		{
			curr_gamestate += 2u;
			cycles(16);
		}
	}
	cycles(20);
	overlay_announce_obj8(select_work, sound_pan, third, scratch, player_cursor);
	cycles(20);
	overlay_announce_sprite_pass(select_work, sound_pan, third, scratch, player_cursor);
	cycles(10);
	select_work = coin_input_handle(select_work);
}

/* The CPU's characters (the select's step 4, entry 0x4 of the table at 0x01208A): on to the next; clears the coin
   outputs; each player out of play a random character (as a former human, armed); the ladder built, the sprites;
   and the select's step 6 at once. 'request_arg' cleared, then what the choices' exchange hands back (the original's
   D1). */
uint32_t linked_select_cpu_characters(uint32_t &ring_cursor, uint32_t &tile_count, uint32_t &scratch, uint32_t &spawn_ring)
{
	uint32_t request_arg = 0;
	bool zero = false;
	uint32_t ignored = 0;

	curr_gamestate += 2u;
	cycles(34);
	coin_outputs_clear_c();
	const uint8_t in_play_1 = players_in_play;
	cycles((in_play_1 & 1u) != 0u ? 26 : 24);
	if ((in_play_1 & 1u) == 0u)
	{
		cycles(18);
		const uint32_t random = rng(ignored, zero);
		players[PLAYER_1]->character = random & 0xFu;
		players[PLAYER_1]->formerly_human = 1u;
		players[PLAYER_1]->session_arm = 2u;
		players[PLAYER_1]->session_hold = 2u;
		cycles(68);
	}
	const uint8_t in_play_2 = players_in_play;
	cycles((in_play_2 & 2u) != 0u ? 26 : 24);
	if ((in_play_2 & 2u) == 0u)
	{
		cycles(18);
		const uint32_t random = rng(ignored, zero);
		players[PLAYER_2]->character = random & 0xFu;
		players[PLAYER_2]->formerly_human = 1u;
		players[PLAYER_2]->session_arm = 2u;
		players[PLAYER_2]->session_hold = 2u;
		cycles(68);
	}
	cycles(18);
	build_ladder(ignored, ring_cursor);
	cycles(20);
	sprite::pass_arm_latchable(ignored, ring_cursor, tile_count, scratch, spawn_ring);
	linked_choices_exchange(request_arg, ring_cursor, spawn_ring);
	return request_arg;
}

/* The link's exchange of the choices (the select's step 6, entry 0x6 of the table at 0x01208A), by game_step_b
   through the table 0x01239A: the slots' defaults, then the exchange. 'request_arg' the exchange step's handed-back
   word in its low word (the original's D1). */
void linked_choices_exchange(uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	uint32_t request_word = 0;

	const uint16_t step = game_step_b;
	const uint16_t jump = linked_choices_exchange_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case 0:
		linked_choices_defaults(request_word, ring_cursor, spawn_ring);
		break;
	case 2:
		linked_choices_exchange_step(request_word, ring_cursor, spawn_ring);
		break;
	default:
		invalid_jump(linked_choices_exchange_table_ADDRESS + (int16_t)jump);
	}
	set_low_word(request_arg, request_word);
}

/* The slots' defaults (entry 0x0 of the table at 0x01239A): on to the next; slot_source_b's eight bytes 0 to 7
   (its first byte's top cleared), and the spawn request. 'request_arg' the request's argument (3), handed back (the
   original's D1). 'ring_cursor' the spawn ring's write cursor left (the original's D2). 'spawn_ring' the spawn
   request ring (the original's A4). */
void linked_choices_defaults(uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	request_arg = 0; ring_cursor = 0;

	game_step_b += 2u;
	slot_source_b(0) &= 0xFFFFFFu;
	linked_portraits(0) = 1u;
	linked_portraits(1) = 2u;
	linked_portraits(2) = 3u;
	slot_source_b_4 = 4u;
	slot_source_b_5 = 5u;
	slot_source_b_6 = 6u;
	slot_source_b_7 = 7u;
	cycles(154);
	spawn_request_and_wait(request_arg, ring_cursor, spawn_ring);
}

/* The exchange (entry 0x2 of the table at 0x01239A), by game_step_c: the master's steps through the table
   0x0123EA, another board's through the table 0x01261E. Board b's players are the slots 2b and 2b + 1; the
   boards' players in play are kept at 0xFF8357 (slot_pair_bits' top byte, board 0's, then linked_settings for
   boards 1 to 3) and the eight slots' characters at 0xFF835B on (slot_source_a's top byte, linked_characters,
   slot_source_4 to 7). 'result_word' the exchange table's entry or what its step hands back, in its low word (the
   original's D1). 'ring_cursor' the gathers' work word (the spawn ring's cursor) (the original's D2). 'spawn_ring'
   the link ring's pointer the exchange steps keep (the original's A4). */
void linked_choices_exchange_step(uint32_t &result_word, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	uint32_t jump_entry = 0;

	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 24);
	if (board != 0u)
	{
		const uint16_t step = game_step_c;
		jump_entry = linked_choices_exchange_step_table_2[(int16_t)step / 2];
		cycles(40);
		switch (step)
		{
		case 0:
			spawn_ring = linked_board_exchange_start(spawn_ring);
			break;
		case 2:
			linked_board_take_in_play(jump_entry, spawn_ring);
			break;
		case 4:
			spawn_ring = linked_board_take_stage(spawn_ring);
			break;
		case 6:
			linked_board_take_master_characters(jump_entry, spawn_ring);
			break;
		case 8:
			linked_board_take_board_1(jump_entry, spawn_ring);
			break;
		case 10:
			linked_board_take_board_2(jump_entry, spawn_ring);
			break;
		case 12:
			linked_board_take_board_3(jump_entry, spawn_ring);
			break;
		case 14:
			spawn_ring = linked_board_exchange_end(spawn_ring);
			break;
		default:
			invalid_jump(linked_choices_exchange_step_table_2_ADDRESS + (int16_t)jump_entry);
		}
	}
	else
	{
		const uint16_t step = game_step_c;
		jump_entry = linked_choices_exchange_step_table[(int16_t)step / 2];
		cycles(40);
		switch (step)
		{
		case 0:
			linked_master_exchange_start();
			break;
		case 2:
			linked_master_gather_in_play(jump_entry, ring_cursor, spawn_ring);
			break;
		case 4:
			linked_master_post_stage();
			break;
		case 6:
			linked_master_gather_characters(jump_entry, ring_cursor, spawn_ring);
			break;
		case 8:
			linked_master_post_board_1(step);
			break;
		case 10:
			linked_master_post_board_2(step);
			break;
		case 12:
			linked_master_post_board_3(step);
			break;
		case 14:
			spawn_ring = linked_master_exchange_end(spawn_ring);
			break;
		default:
			invalid_jump(linked_choices_exchange_step_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	set_low_word(result_word, jump_entry);
}

/* The master's exchange, step 0 (entry 0x0 of the table at 0x0123EA): on to the next; its own players in play
   in game_timer_b's low byte (none answered yet in its high byte), and posts 7. */
void linked_master_exchange_start(void)
{
	game_step_c += 2u;
	game_timer_b &= 0xFFu;
	game_timer_b = (game_timer_b & 0xFF00u) | (players_in_play & 0xFFu);
	const uint8_t start = 7u;
	cycles(70);
	net_link_post(start);
}

/* The master's exchange, step 2 (entry 0x2 of the table at 0x0123EA): gathers the other boards' players in play
   from channels 2 to 4 into game_timer_b's low byte (bits 2-3, 4-5, 6-7; the boards answered in its high byte);
   with all three in, on to the next: the slots 0 and 1 its players' characters, the boards' players in play
   kept, and posts them all. 'board_answers' the boards answered (or board 3's in play) in its low byte (the
   original's D1). 'last_byte' the last channel byte shifted into place, handed back in its low byte (the original's
   D2). */
void linked_master_gather_in_play(uint32_t &board_answers, uint32_t &last_byte, uint32_t &last_ring)
{
	uint8_t shifted = (uint8_t)last_byte;

	cycles(18);
	channel_pump(last_ring);
	uint32_t in_play = (uint8_t)game_timer_b;
	uint8_t answered = (uint8_t)(game_timer_b >> 8u);
	const uint8_t full_2 = link_ch2_full;
	cycles((full_2 == 0u) ? 46 : 44);
	if (full_2 != 0u)
	{
		shifted = link_ch2_byte;
		link_ch2_full = 0u;
		shifted = (uint8_t)((shifted & 3u) << 2);
		in_play = in_play | shifted;
		answered |= 1u;
		cycles(58);
	}
	const uint8_t full_3 = link_ch3_full;
	cycles((full_3 == 0u) ? 22 : 20);
	if (full_3 != 0u)
	{
		shifted = link_ch3_byte;
		link_ch3_full = 0u;
		shifted = (uint8_t)((shifted & 3u) << 4);
		in_play = in_play | shifted;
		answered |= 2u;
		cycles(62);
	}
	const uint8_t full_4 = link_ch4_full;
	cycles((full_4 == 0u) ? 22 : 20);
	if (full_4 != 0u)
	{
		shifted = link_ch4_byte;
		link_ch4_full = 0u;
		shifted = (uint8_t)((shifted & 3u) << 6);
		in_play = in_play | shifted;
		answered |= 4u;
		cycles(66);
	}
	cycles((answered != 7u) ? 18 : 20);
	if (answered != 7u)
	{
		game_timer_b = (game_timer_b & 0xFFu) | ((answered & 0xFFu) << 8u);
		game_timer_b = (game_timer_b & 0xFF00u) | (in_play & 0xFFu);
		cycles(40);
		set_low_byte(board_answers, answered);
		set_low_byte(last_byte, shifted);
		return;
	}
	game_step_c += 2u;
	slot_source_a(0) = (slot_source_a(0) & 0xFFFFFFu) | ((players[PLAYER_1]->character & 0xFFu) << 24u);
	linked_characters(0) = players[PLAYER_2]->character;
	game_timer_b = 0u;
	slot_pair_bits(0) = (slot_pair_bits(0) & 0xFFFFFFu) | ((in_play & 3u & 0xFFu) << 24u);
	linked_settings(0) = (in_play & 0xCu) >> 2;
	linked_settings(1) = (in_play & 0x30u) >> 4;
	/* (board_answers hands back board 3's) */
	answered = (in_play & 0xC0u) >> 6;
	linked_settings(2) = answered;
	cycles(220);
	net_link_post_and_wait(in_play);
	set_low_byte(board_answers, answered);
	set_low_byte(last_byte, shifted);
}

/* The master's exchange, step 4 (entry 0x4 of the table at 0x0123EA): on to the next, and posts the stage
   (game_timer_d's low byte). */
void linked_master_post_stage(void)
{
	game_step_c += 2u;
	const uint8_t stage = (uint8_t)game_timer_d;
	cycles(38);
	net_link_post(stage);
}

/* The master's exchange, step 6 (entry 0x6 of the table at 0x0123EA): gathers the other boards' characters from
   channels 2 to 4 (player 1's in the low nibble, player 2's in the high one) into the slots 2 to 7 (the boards
   answered in game_timer_b's high byte); with all three in, on to the next: the slots' choices refreshed, its
   players' characters from the slots 0 and 1, and posts those (slot 1's in the high nibble). 'character_byte' the
   last channel byte, then its low nibble (a slot's character) (the original's D1). 'high_char' the last high-nibble
   character, handed back in its low byte (the original's D2). */
void linked_master_gather_characters(uint32_t &character_byte, uint32_t &high_char, uint32_t &last_ring)
{
	uint8_t high_nibble = (uint8_t)high_char;

	cycles(18);
	channel_pump(last_ring);
	uint32_t answered = (uint8_t)(game_timer_b >> 8u);
	const uint8_t full_2 = link_ch2_full;
	cycles((full_2 == 0u) ? 34 : 32);
	if (full_2 != 0u)
	{
		link_ch2_full = 0u;
		set_low_byte(character_byte, link_ch2_byte);
		high_nibble = (uint8_t)character_byte;
		character_byte = character_byte & ~0xF0u;
		linked_characters(1) = character_byte;
		high_nibble = high_nibble >> 4;
		linked_characters(2) = high_nibble;
		answered = answered | 1u;
		cycles(86);
	}
	const uint8_t full_3 = link_ch3_full;
	cycles((full_3 == 0u) ? 22 : 20);
	if (full_3 != 0u)
	{
		link_ch3_full = 0u;
		set_low_byte(character_byte, link_ch3_byte);
		high_nibble = (uint8_t)character_byte;
		character_byte = character_byte & ~0xF0u;
		slot_source_4 = character_byte;
		high_nibble = high_nibble >> 4;
		slot_source_5 = high_nibble;
		answered = answered | 2u;
		cycles(86);
	}
	const uint8_t full_4 = link_ch4_full;
	cycles((full_4 == 0u) ? 22 : 20);
	if (full_4 != 0u)
	{
		link_ch4_full = 0u;
		set_low_byte(character_byte, link_ch4_byte);
		high_nibble = (uint8_t)character_byte;
		character_byte = character_byte & ~0xF0u;
		slot_source_6 = character_byte;
		high_nibble = high_nibble >> 4;
		slot_source_7 = high_nibble;
		answered = answered | 4u;
		cycles(86);
	}
	cycles((answered != 7u) ? 18 : 16);
	if (answered != 7u)
	{
		game_timer_b = (game_timer_b & 0xFFu) | ((answered & 0xFFu) << 8u);
		cycles(28);
		set_low_byte(high_char, high_nibble);
		return;
	}
	cycles(18);
	linked_slot_choices_refresh(character_byte);
	players[PLAYER_1]->character = (uint8_t)(slot_source_a(0) >> 24u);
	players[PLAYER_2]->character = linked_characters(0);
	game_step_c += 2u;
	uint32_t posted_chars = linked_characters(0);
	posted_chars = (uint8_t)(posted_chars << 4);
	posted_chars = posted_chars | (uint8_t)(slot_source_a(0) >> 24u);
	cycles(104);
	net_link_post_and_wait(posted_chars);
	set_low_byte(high_char, high_nibble);
}

/* The master's exchange, step 8 (entry 0x8 of the table at 0x0123EA): on to the next, and posts board 1's
   characters (slot 3's in the high nibble, slot 2's in the low one). 'post_word' the step word, its low byte
   replaced by the posted characters (the original's D0). */
void linked_master_post_board_1(uint32_t post_word)
{
	game_step_c += 2u;
	set_low_byte(post_word, linked_characters(2));
	set_low_byte(post_word, post_word << 4);
	post_word = post_word | linked_characters(1);
	cycles(64);
	net_link_post_and_wait(post_word);
}

/* The master's exchange, step 0xA (entry 0xA of the table at 0x0123EA): on to the next, and posts board 2's
   characters (slot 5's in the high nibble, slot 4's in the low one). 'post_word' the step word, its low byte
   replaced by the posted characters (the original's D0). */
void linked_master_post_board_2(uint32_t post_word)
{
	game_step_c += 2u;
	set_low_byte(post_word, slot_source_5);
	set_low_byte(post_word, post_word << 4);
	post_word = post_word | slot_source_4;
	cycles(64);
	net_link_post_and_wait(post_word);
}

/* The master's exchange, step 0xC (entry 0xC of the table at 0x0123EA): on to the next, and posts board 3's
   characters (slot 7's in the high nibble, slot 6's in the low one), game_timer_b cleared for the answers.
   'post_word' the step word, its low byte replaced by the posted characters (the original's D0). */
void linked_master_post_board_3(uint32_t post_word)
{
	game_step_c += 2u;
	set_low_byte(post_word, slot_source_7);
	set_low_byte(post_word, post_word << 4);
	post_word = post_word | slot_source_6;
	game_timer_b = 0u;
	cycles(80);
	net_link_post_and_wait(post_word);
}

/* The master's exchange, step 0xE (entry 0xE of the table at 0x0123EA): waits for the boards' answers 1, 2 and 3
   on channels 2 to 4 (marked in game_timer_b's high byte); with all three in, on to the fight, and posts 8. */
uint32_t linked_master_exchange_end(uint32_t spawn_ring)
{
	uint32_t last_ring = spawn_ring;

	cycles(18);
	channel_pump(last_ring);
	uint16_t answered = (uint8_t)(game_timer_b >> 8u);
	const uint8_t full_2 = link_ch2_full;
	cycles((full_2 == 0u) ? 34 : 32);
	if (full_2 != 0u)
	{
		link_ch2_full = 0u;
		const uint8_t answer = link_ch2_byte;
		cycles((answer != 1u) ? 42 : 40);
		if (answer == 1u)
		{
			answered = answered | 1u;
			cycles(8);
		}
	}
	const uint8_t full_3 = link_ch3_full;
	cycles((full_3 == 0u) ? 22 : 20);
	if (full_3 != 0u)
	{
		link_ch3_full = 0u;
		const uint8_t answer = link_ch3_byte;
		cycles((answer != 2u) ? 42 : 40);
		if (answer == 2u)
		{
			answered = answered | 2u;
			cycles(8);
		}
	}
	const uint8_t full_4 = link_ch4_full;
	cycles((full_4 == 0u) ? 22 : 20);
	if (full_4 != 0u)
	{
		link_ch4_full = 0u;
		const uint8_t answer = link_ch4_byte;
		cycles((answer != 3u) ? 42 : 40);
		if (answer == 3u)
		{
			answered = answered | 4u;
			cycles(8);
		}
	}
	cycles((answered != 7u) ? 18 : 16);
	if (answered != 7u)
	{
		game_timer_b = (game_timer_b & 0xFFu) | ((answered & 0xFFu) << 8u);
		cycles(28);
		return last_ring;
	}
	scene_substep += 2u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	const uint32_t to_fight = 8u;
	cycles(82);
	net_link_post_and_wait(to_fight);
	return last_ring;
}

/* Another board's exchange, step 0 (entry 0x0 of the table at 0x01261E): waits for the master's 7 on channel 1;
   then on to the next, and answers with its players in play. */
uint32_t linked_board_exchange_start(uint32_t spawn_ring)
{
	uint32_t last_ring = spawn_ring;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t posted = link_ch1_byte;
		cycles((posted != 7u) ? 42 : 40);
		if (posted == 7u)
		{
			game_step_c += 2u;
			link_tx_byte = players_in_play;
			link_tx_full = 1u;
			cycles(52);
		}
	}
	cycles(16);
	return last_ring;
}

/* Another board's exchange, step 2 (entry 0x2 of the table at 0x01261E): waits for the boards' players in play
   from the master (two bits a board) and keeps them; then on to the next. 'last_board' board 3's players in play,
   handed back in its low byte (the original's D1). */
void linked_board_take_in_play(uint32_t &last_board, uint32_t &last_ring)
{
	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full == 0u)
	{
		cycles(16);
		return;
	}
	link_ch1_full = 0u;
	game_step_c += 2u;
	const uint8_t in_play = link_ch1_byte;
	slot_pair_bits(0) = (slot_pair_bits(0) & 0xFFFFFFu) | ((in_play & 3u & 0xFFu) << 24u);
	linked_settings(0) = (in_play & 0xCu) >> 2;
	linked_settings(1) = (in_play & 0x30u) >> 4;
	const uint8_t board_3 = (in_play & 0xC0u) >> 6;
	linked_settings(2) = board_3;
	cycles(198);
	set_low_byte(last_board, board_3);
}

/* Another board's exchange, step 4 (entry 0x4 of the table at 0x01261E): waits for the master's stage and sets
   the ladder's background by it (its bits 0x60 cleared); then on to the next, and answers with its players'
   characters (player 2's in the high nibble). */
uint32_t linked_board_take_stage(uint32_t spawn_ring)
{
	uint32_t last_ring = spawn_ring;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full == 0u)
	{
		cycles(16);
		return last_ring;
	}
	game_step_c += 2u;
	link_ch1_full = 0u;
	const uint16_t stage = link_ch1_byte & 0x9Fu;
	cycles(70);
	ladder_background_set(stage);
	link_tx_byte = ((uint32_t)players[PLAYER_2]->character << 4) | players[PLAYER_1]->character;
	link_tx_full = 1u;
	cycles(82);
	return last_ring;
}

/* Another board's exchange, step 6 (entry 0x6 of the table at 0x01261E): waits for the master's characters, the
   slots 0 (low nibble) and 1 (high nibble); then on to the next, and puts its number in the link's out byte.
   'high_slot' slot 1's character, handed back in its low byte (the original's D1). */
void linked_board_take_master_characters(uint32_t &high_slot, uint32_t &last_ring)
{
	uint8_t slot_one = (uint8_t)high_slot;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t characters = link_ch1_byte;
		slot_source_a(0) = (slot_source_a(0) & 0xFFFFFFu) | ((characters & 0xFu & 0xFFu) << 24u);
		slot_one = characters >> 4;
		linked_characters(0) = slot_one;
		game_step_c += 2u;
		/* (a quirk of the original: the out byte is written, but not marked full) */
		link_tx_byte = link_board_id;
		cycles(114);
	}
	cycles(16);
	set_low_byte(high_slot, slot_one);
}

/* Another board's exchange, step 8 (entry 0x8 of the table at 0x01261E): waits for board 1's characters, the
   slots 2 (low nibble) and 3 (high nibble); then on to the next. 'high_slot' slot 3's character, handed back in
   its low byte (the original's D1). */
void linked_board_take_board_1(uint32_t &high_slot, uint32_t &last_ring)
{
	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full == 0u)
	{
		cycles(16);
		return;
	}
	link_ch1_full = 0u;
	const uint8_t characters = link_ch1_byte;
	linked_characters(1) = characters & 0xFu;
	const uint8_t high = characters >> 4;
	linked_characters(2) = high;
	game_step_c += 2u;
	cycles(110);
	set_low_byte(high_slot, high);
}

/* Another board's exchange, step 0xA (entry 0xA of the table at 0x01261E): waits for board 2's characters, the
   slots 4 (low nibble) and 5 (high nibble); then on to the next. 'high_slot' slot 5's character, handed back in
   its low byte (the original's D1). */
void linked_board_take_board_2(uint32_t &high_slot, uint32_t &last_ring)
{
	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full == 0u)
	{
		cycles(16);
		return;
	}
	link_ch1_full = 0u;
	const uint8_t characters = link_ch1_byte;
	slot_source_4 = characters & 0xFu;
	const uint8_t high = characters >> 4;
	slot_source_5 = high;
	game_step_c += 2u;
	cycles(110);
	set_low_byte(high_slot, high);
}

/* Another board's exchange, step 0xC (entry 0xC of the table at 0x01261E): waits for board 3's characters, the
   slots 6 (low nibble) and 7 (high nibble); then on to the next, answers with its number, and takes its
   players' characters from its own two slots. 'high_slot' slot 7's character, handed back in its low byte (the
   original's D1). */
void linked_board_take_board_3(uint32_t &high_slot, uint32_t &last_ring)
{
	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full == 0u)
	{
		cycles(16);
		return;
	}
	link_ch1_full = 0u;
	const uint8_t characters = link_ch1_byte;
	slot_source_6 = characters & 0xFu;
	const uint8_t high = characters >> 4;
	slot_source_7 = high;
	link_tx_byte = link_board_id;
	link_tx_full = 1u;
	game_step_c += 2u;
	/* (the board's two slots in the characters at 0xFF835B) */
	const uint32_t own_slots = 0xFFFF835Bu + (uint16_t)(link_board_id * 2u);
	players[PLAYER_1]->character = mem_read8(own_slots);
	players[PLAYER_2]->character = mem_read8(own_slots + 1u);
	cycles(226);
	set_low_byte(high_slot, high);
}

/* Another board's exchange, step 0xE (entry 0xE of the table at 0x01261E): waits for the master's 8 on channel 1;
   then on to the fight. */
uint32_t linked_board_exchange_end(uint32_t spawn_ring)
{
	uint32_t last_ring = spawn_ring;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 24);
	if (full != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t posted = link_ch1_byte;
		cycles((posted != 8u) ? 42 : 44);
		if (posted != 8u)
		{
			cycles(16);
			return last_ring;
		}
		scene_substep += 2u;
		curr_gamestate = 0u;
		game_step_b = 0u;
		game_step_c = 0u;
		cycles(80);
		return last_ring;
	}
	cycles(16);
	return last_ring;
}

/* Redraws the plane B at the board's place (x 0x40 plus 0x200 a board) and the players in play's (y 0x400 plus
   0x100 a player bit). 'redraw_scratch' the plane redraw's column scratch (the original's D1). 'redraw_run' the
   plane redraw's last run (the original's D3). 'columns_left' the plane redraw's columns left (the original's D4). */
void linked_plane_b_redraw_by_side(uint32_t &redraw_scratch, uint32_t &redraw_run, uint32_t &columns_left)
{
	redraw_run = 0; columns_left = 0;

	const uint32_t camera = 0xFFFF8F4Eu;
	stage_cam_x1 = ((uint32_t)link_board_id << 8) * 2u + 0x40u;
	stage_cam_y1 = ((uint32_t)players_in_play << 8) + 0x400u;
	cycles(140);
	plane_b_redraw(pointer_to(camera), redraw_scratch, redraw_run, columns_left);
}

/* The linked select's frame (linked_select_choose), with the credits and joins first.
   The master marks its own side ready (linked_select_ready_bits' bit 0) once both players are locked, and steps
   by linked_select_state through the table 0x0128D4: the time's post, the boards' answers, their acks. Another
   board steps by it through the table 0x012810: the master's time and its answer, then the master's verdict. 'reply'
   the select state, or the answer another board's step hands back (the original's D0). 'jump_entry' the credits'
   work word, then the select-state table's entry (the original's D1). 'third' the credits and joins' third word (the
   plane redraw's run) (the original's D3). 'scratch' the joins' redraw columns left, handed back in its low word
   (the original's D4). 'link_ring' the link ring's pointer the steps keep (the original's A4). */
void linked_select_step(uint32_t &reply, uint32_t &jump_entry, uint32_t &sound_pan, uint32_t &third, uint32_t &scratch, uint32_t &link_ring)
{
	uint32_t join_scratch = scratch;

	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 24);
	if (board != 0u)
	{
		cycles(18);
		linked_credit_join_step(jump_entry, sound_pan, third, join_scratch, link_ring);
		const uint8_t state = linked_select_state;
		set_low_word(jump_entry, linked_select_step_table[state / 2u]);
		cycles(44);
		switch (state)
		{
		case 0:
			reply = linked_select_board_time(link_ring);
			set_low_word(scratch, join_scratch);
			return;
		case 2:
			reply = linked_select_board_verdict(link_ring);
			set_low_word(scratch, join_scratch);
			return;
		default:
			invalid_jump(linked_select_step_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	cycles(18);
	linked_credit_join_step(jump_entry, sound_pan, third, join_scratch, link_ring);
	const uint8_t both_locked = players[PLAYER_1]->select_locked & players[PLAYER_2]->select_locked;
	cycles((both_locked == 0u) ? 34 : 32);
	if (both_locked != 0u)
	{
		linked_select_ready_bits |= 1u;
		cycles(20);
	}
	reply = linked_select_state;
	set_low_word(jump_entry, linked_select_step_p_d0_table[reply / 2u]);
	cycles(44);
	switch (reply)
	{
	case 0:
		linked_select_master_post_time();
		set_low_word(scratch, join_scratch);
		return;
	case 2:
		reply = linked_select_master_answers(link_ring);
		set_low_word(scratch, join_scratch);
		return;
	case 4:
		reply = linked_select_master_acks(link_ring);
		set_low_word(scratch, join_scratch);
		return;
	default:
		invalid_jump(linked_select_step_p_d0_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* Another board's linked select, state 0 (entry 0x0 of the table at 0x012810): waits for the master's byte on
   channel 1. The time's end (0xFC): on to state 2, answering 0xFA, or 0x11 (and its time up) when nobody joined
   since the last answer. Else the time left (curr_gamestate_timer's high byte), answering with the joins'
   bits, 0x10 for none, or 0x12 with both players locked. 'answer' the answer to the master (or what the pump
   leaves), handed back (the original's D0). */
uint32_t linked_select_board_time(uint32_t &last_ring)
{
	uint32_t answer = 0;

	cycles(18);
	uint32_t reply = channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full == 0u)
	{
		cycles(16);
		answer = reply;
		return answer;
	}
	link_ch1_full = 0u;
	reply = link_ch1_byte;
	cycles((reply == 0xFCu) ? 46 : 44);
	if (reply == 0xFCu)
	{
		linked_select_state += 2u;
		curr_gamestate_timer &= 0xFFu;
		reply = 0xFAu;
		const uint8_t joined = linked_select_join_bits;
		linked_select_join_bits = 0u;
		cycles((joined != 0u) ? 82 : 80);
		if (joined == 0u)
		{
			reply = 0x11u;
			linked_select_time_up = 1u;
			cycles(24);
		}
		link_tx_byte = reply;
		link_tx_full = 1u;
		cycles(44);
		answer = reply;
		return answer;
	}
	curr_gamestate_timer = (curr_gamestate_timer & 0xFFu) | ((reply & 0xFFu) << 8u);
	reply = linked_select_join_bits;
	linked_select_join_bits = 0u;
	cycles((reply != 0u) ? 54 : 52);
	if (reply == 0u)
	{
		reply = 0x10u;
		cycles(8);
	}
	const uint8_t both_locked = players[PLAYER_1]->select_locked & players[PLAYER_2]->select_locked;
	cycles((both_locked == 0u) ? 34 : 32);
	if (both_locked != 0u)
	{
		reply = 0x12u;
		cycles(8);
	}
	link_tx_byte = reply;
	link_tx_full = 1u;
	cycles(28);
	cycles(16);
	answer = reply;
	return answer;
}

/* Another board's linked select, state 2 (entry 0x2 of the table at 0x012810): waits for the master's verdict on
   channel 1: 0xFE ends the select (select_time_up); anything else starts it again (state 0, time not up).
   'pump_level' the interrupt level the pump leaves (the original's D0). 'link_ring' the link channel ring the pump
   read last (the original's A4). */
uint32_t linked_select_board_verdict(uint32_t &link_ring)
{
	cycles(18);
	const uint32_t pump_level = channel_pump(link_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full == 0u)
	{
		cycles(16);
		return pump_level;
	}
	link_ch1_full = 0u;
	const uint8_t verdict = link_ch1_byte;
	cycles((verdict != 0xFEu) ? 42 : 40);
	if (verdict != 0xFEu)
	{
		linked_select_state = 0u;
		linked_select_time_up = 0u;
		cycles(48);
		return pump_level;
	}
	select_time_up = 1u;
	cycles(16);
	cycles(16);
	return pump_level;
}

/* The master's linked select, state 0 (entry 0x0 of the table at 0x0128D4): at each of the timer's steps
   (linked_select_ended), clears the answers and posts the time left (state 2), or 0xFC once the time is up
   (state 4). */
void linked_select_master_post_time(void)
{
	const uint8_t step_ended = linked_select_ended;
	cycles((step_ended == 0u) ? 22 : 20);
	if (step_ended == 0u)
	{
		cycles(16);
		return;
	}
	linked_select_ended = 0u;
	linked_select_nak_bits = 0u;
	linked_select_answer_bits = 0u;
	uint8_t post = (uint8_t)(curr_gamestate_timer >> 8u);
	const uint8_t time_up = linked_select_time_up;
	cycles((time_up == 0u) ? 82 : 80);
	if (time_up == 0u)
	{
		linked_select_state += 2u;
		cycles(26);
		net_link_post(post);
		return;
	}
	linked_select_state += 4u;
	post = 0xFCu;
	cycles(34);
	net_link_post(post);
}

/* The master's linked select, state 2 (entry 0x2 of the table at 0x0128D4): gathers the boards' answers from
   channels 2 to 4 (linked_select_answer_bits 2, 4, 8): 0x12 a board ready (linked_select_ready_bits), 0x10 not
   yet, anything else (a join) fails the timer's step (linked_select_failed). With all three in: every side ready
   ends the time (and posts 0xFC, on to state 4); else back to state 0. 'command' the pump's level, then the byte
   posted on the link (the original's D0). 'link_ring' the link channel ring the pump read last (the original's A4). */
uint32_t linked_select_master_answers(uint32_t &link_ring)
{
	cycles(18);
	uint32_t command = channel_pump(link_ring);
	const uint8_t answers_1 = linked_select_answer_bits;
	cycles((answers_1 & 2u) != 0u ? 26 : 24);
	if ((answers_1 & 2u) == 0u)
	{
		const uint8_t full = link_ch2_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch2_full = 0u;
			linked_select_answer_bits |= 2u;
			const uint8_t answer = link_ch2_byte;
			cycles((answer != 0x12u) ? 62 : 60);
			if (answer != 0x12u)
			{
				const uint8_t answer_again = link_ch2_byte;
				cycles((answer_again == 0x10u) ? 26 : 24);
				if (answer_again != 0x10u)
				{
					linked_select_failed = 1u;
					cycles(16);
				}
			}
			else
			{
				linked_select_ready_bits |= 2u;
				cycles(30);
			}
		}
	}
	const uint8_t answers_2 = linked_select_answer_bits;
	cycles((answers_2 & 4u) != 0u ? 26 : 24);
	if ((answers_2 & 4u) == 0u)
	{
		const uint8_t full = link_ch3_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch3_full = 0u;
			linked_select_answer_bits |= 4u;
			const uint8_t answer = link_ch3_byte;
			cycles((answer != 0x12u) ? 62 : 60);
			if (answer != 0x12u)
			{
				const uint8_t answer_again = link_ch3_byte;
				cycles((answer_again == 0x10u) ? 26 : 24);
				if (answer_again != 0x10u)
				{
					linked_select_failed = 1u;
					cycles(16);
				}
			}
			else
			{
				linked_select_ready_bits |= 4u;
				cycles(30);
			}
		}
	}
	const uint8_t answers_3 = linked_select_answer_bits;
	cycles((answers_3 & 8u) != 0u ? 26 : 24);
	if ((answers_3 & 8u) == 0u)
	{
		const uint8_t full = link_ch4_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch4_full = 0u;
			linked_select_answer_bits |= 8u;
			const uint8_t answer = link_ch4_byte;
			cycles((answer != 0x12u) ? 62 : 60);
			if (answer != 0x12u)
			{
				const uint8_t answer_again = link_ch4_byte;
				cycles((answer_again == 0x10u) ? 26 : 24);
				if (answer_again != 0x10u)
				{
					linked_select_failed = 1u;
					cycles(16);
				}
			}
			else
			{
				linked_select_ready_bits |= 8u;
				cycles(30);
			}
		}
	}
	const uint8_t answers = linked_select_answer_bits;
	cycles((answers != 0xEu) ? 26 : 24);
	if (answers == 0xEu)
	{
		const uint8_t ready = linked_select_ready_bits;
		cycles((ready != 0xFu) ? 26 : 24);
		if (ready == 0xFu)
		{
			curr_gamestate_timer = 0u;
			linked_select_ended = 1u;
			linked_select_time_up = 1u;
			linked_select_state += 2u;
			linked_select_nak_bits = 0u;
			linked_select_answer_bits = 0u;
			command = 0xFCu;
			cycles(114);
			net_link_post((uint8_t)command);
			return command;
		}
		linked_select_state = 0u;
		cycles(16);
	}
	cycles(16);
	return command;
}

/* The master's linked select, state 4 (entry 0x4 of the table at 0x0128D4): gathers the boards' acks of the
   time's end from channels 2 to 4 (anything but 0x11 a nak, in linked_select_nak_bits). With all three in:
   without a nak the select ends (select_time_up) and 0xFE is posted; else it starts again (state 0, the
   timer's step failed, curr_gamestate_timer 0x10) and 0 is posted. 'command' the pump's level, then the byte posted
   on the link (the original's D0). 'link_ring' the link channel ring the pump read last (the original's A4). */
uint32_t linked_select_master_acks(uint32_t &link_ring)
{
	cycles(18);
	uint32_t command = channel_pump(link_ring);
	const uint8_t answers_1 = linked_select_answer_bits;
	cycles((answers_1 & 1u) != 0u ? 26 : 24);
	if ((answers_1 & 1u) == 0u)
	{
		const uint8_t full = link_ch2_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch2_full = 0u;
			const uint8_t answer = link_ch2_byte;
			cycles((answer == 0x11u) ? 42 : 40);
			if (answer != 0x11u)
			{
				linked_select_nak_bits |= 1u;
				cycles(20);
			}
			linked_select_answer_bits |= 1u;
			cycles(20);
		}
	}
	const uint8_t answers_2 = linked_select_answer_bits;
	cycles((answers_2 & 2u) != 0u ? 26 : 24);
	if ((answers_2 & 2u) == 0u)
	{
		const uint8_t full = link_ch3_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch3_full = 0u;
			const uint8_t answer = link_ch3_byte;
			cycles((answer == 0x11u) ? 42 : 40);
			if (answer != 0x11u)
			{
				linked_select_nak_bits |= 2u;
				cycles(20);
			}
			linked_select_answer_bits |= 2u;
			cycles(20);
		}
	}
	const uint8_t answers_3 = linked_select_answer_bits;
	cycles((answers_3 & 4u) != 0u ? 26 : 24);
	if ((answers_3 & 4u) == 0u)
	{
		const uint8_t full = link_ch4_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			link_ch4_full = 0u;
			const uint8_t answer = link_ch4_byte;
			cycles((answer == 0x11u) ? 42 : 40);
			if (answer != 0x11u)
			{
				linked_select_nak_bits |= 4u;
				cycles(20);
			}
			linked_select_answer_bits |= 4u;
			cycles(20);
		}
	}
	const uint8_t answers = linked_select_answer_bits;
	cycles((answers != 7u) ? 26 : 24);
	if (answers != 7u)
	{
		cycles(16);
		return command;
	}
	const uint8_t naks = linked_select_nak_bits;
	cycles((naks != 0u) ? 22 : 20);
	if (naks == 0u)
	{
		select_time_up = 1u;
		command = 0xFEu;
		cycles(34);
		command = net_link_post_and_wait(command);
		return command;
	}
	linked_select_state = 0u;
	linked_select_time_up = 0u;
	linked_select_failed = 1u;
	curr_gamestate_timer = 0x10u;
	command = 0u;
	cycles(82);
	command = net_link_post_and_wait(command);
	return command;
}

/* On the master board, until the time is up, counts the select's timer down: curr_gamestate_timer's low byte the
   frames of a step (0x4E), its high byte the steps left in BCD; at each step's end linked_select_ended is set,
   and below zero the time is up. A failed step (linked_select_failed) starts the timer again at 0x94E.
   'step_ended' the caller's word, set to 1 at a step's end (the original's D1). */
uint32_t linked_select_timer_step(uint32_t step_ended)
{
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board != 0u)
	{
		cycles(16);
		return step_ended;
	}
	const uint8_t time_up = linked_select_time_up;
	cycles((time_up != 0u) ? 22 : 20);
	if (time_up != 0u)
	{
		cycles(16);
		return step_ended;
	}
	const uint8_t frames_was = (uint8_t)curr_gamestate_timer;
	curr_gamestate_timer = (curr_gamestate_timer & 0xFF00u) | (frames_was - 1u & 0xFFu);
	cycles((frames_was != 1u) ? 26 : 24);
	if (frames_was != 1u)
	{
		cycles(16);
		return step_ended;
	}
	linked_select_ended = 1u;
	const uint8_t failed = linked_select_failed;
	cycles((failed == 0u) ? 38 : 36);
	if (failed == 0u)
	{
		curr_gamestate_timer = (curr_gamestate_timer & 0xFF00u) | 0x4Eu;
		step_ended = 1u;
		uint8_t steps = (uint8_t)(curr_gamestate_timer >> 8u);
		/* (ANDI #$EF to CCR before the SBCD: X clear) */
		const bool extend = false;
		const bool borrow = m68k_sbcd_cy(steps, 1u, extend);
		steps = m68k_sbcd(steps, 1u, extend);
		cycles(borrow ? 68 : 66);
		if (borrow)
		{
			curr_gamestate_timer = 0u;
			linked_select_time_up = 1u;
			cycles(48);
			return step_ended;
		}
		curr_gamestate_timer = (curr_gamestate_timer & 0xFFu) | ((steps & 0xFFu) << 8u);
		cycles(12);
		cycles(16);
		return step_ended;
	}
	linked_select_failed = 0u;
	curr_gamestate_timer = 0x94Eu;
	cycles(42);
	cycles(16);
	return step_ended;
}

/* Until the select's time is up, a start press of a side out of play takes a credit (credits; player 2's
   coin_pass_count with separate credits) and joins it: Ryu or Ken, human, its portrait, its coin output cleared.
   With a join: its bits in linked_select_join_bits (on the master the timer's step fails), the sound 0x38 (centred
   with player 2's or both, panned with player 1's alone), and the plane B redrawn. 'sound_id' the join sound's id,
   then the plane redraw's scratch (the original's D1). 'redraw_run' the sound's third word and the plane redraw's
   last run (the original's D3). 'columns_left' the plane redraw's columns left, handed back in its low word (the
   original's D4). */
void linked_credit_join_step(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &redraw_run, uint32_t &columns_left, uint32_t &kept_pointer)
{
	uint32_t columns = 0;

	const uint8_t time_up = linked_select_time_up;
	cycles((time_up != 0u) ? 22 : 24);
	if (time_up == 0u)
	{
		uint8_t joined = 0u;
		const uint8_t pressed = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u) & 0x30u;
		cycles((pressed == 0u) ? 50 : 52);
		if (pressed != 0u)
		{
			const uint32_t credits_1 = 0xFFFF82E9u;
			uint32_t credits_2 = 0xFFFF834Bu;
			const uint8_t separate = separate_credits;
			cycles((separate != 0u) ? 38 : 36);
			if (separate == 0u)
			{
				credits_2 = 0xFFFF82E9u;
				cycles(8);
			}
			const uint8_t in_play_1 = players_in_play;
			cycles((in_play_1 & 1u) != 0u ? 26 : 24);
			if ((in_play_1 & 1u) == 0u)
			{
				cycles((pressed & 0x10u) == 0u ? 20 : 18);
				if ((pressed & 0x10u) != 0u)
				{
					cycles(22);
					const bool no_credit = bcd_counter_decrement(credits_1);
					cycles(no_credit ? 10 : 8);
					if (!no_credit)
					{
						players_in_play |= 1u;
						players[PLAYER_1]->linked_slot = 0u;
						players[PLAYER_1]->character = CHAR_RYU;
						players[PLAYER_1]->colour = link_board_id * 2u;
						players[PLAYER_1]->human_controlled = 1u;
						players[PLAYER_1]->formerly_human = 0u;
						/* (player 2's session_arm, as the original has it) */
						players[PLAYER_2]->session_arm = 2u;
						players[PLAYER_1]->session_hold = 2u;
						joined |= 1u;
						coin_outputs &= ~4u;
						cycles(184);
					}
				}
			}
			const uint8_t in_play_2 = players_in_play;
			cycles((in_play_2 & 2u) != 0u ? 26 : 24);
			if ((in_play_2 & 2u) == 0u)
			{
				cycles((pressed & 0x20u) == 0u ? 20 : 18);
				if ((pressed & 0x20u) != 0u)
				{
					cycles(22);
					const bool no_credit = bcd_counter_decrement(credits_2);
					cycles(no_credit ? 10 : 8);
					if (!no_credit)
					{
						linked_join_frames = 4u;
						players_in_play |= 2u;
						players[PLAYER_2]->linked_slot = 0u;
						players[PLAYER_2]->character = CHAR_KEN;
						players[PLAYER_2]->colour = link_board_id * 2u + 1u;
						players[PLAYER_2]->human_controlled = 1u;
						players[PLAYER_2]->formerly_human = 0u;
						players[PLAYER_2]->session_arm = 4u;
						players[PLAYER_2]->session_hold = 2u;
						joined |= 2u;
						coin_outputs &= ~8u;
						cycles(204);
					}
				}
			}
		}
		cycles((joined == 0u) ? 14 : 12);
		if (joined != 0u)
		{
			linked_select_join_bits |= joined;
			const uint8_t board = link_board_id;
			cycles((board != 0u) ? 38 : 36);
			if (board == 0u)
			{
				linked_select_failed = 1u;
				cycles(16);
			}
			linked_join_frames = 4u;
			set_low_word(sound_id, 0x38u);
			cycles((joined == 3u) ? 42 : 40);
			if (joined == 3u)
			{
				cycles(18);
				sound_req_centred_1000(sound_id, sound_pan, redraw_run, kept_pointer);
				cycles(10);
				linked_plane_b_redraw_by_side(sound_id, redraw_run, columns);
				set_low_word(columns_left, columns);
				return;
			}
			cycles((joined & 1u) == 0u ? 20 : 18);
			if ((joined & 1u) == 0u)
			{
				cycles(18);
				sound_req_centred(sound_id, sound_pan, redraw_run, kept_pointer);
				cycles(10);
				linked_plane_b_redraw_by_side(sound_id, redraw_run, columns);
				set_low_word(columns_left, columns);
				return;
			}
			cycles(18);
			sound_req_pan_fixed(sound_id, sound_pan, redraw_run, kept_pointer);
			cycles(10);
			linked_plane_b_redraw_by_side(sound_id, redraw_run, columns);
			set_low_word(columns_left, columns);
			return;
		}
	}
	cycles(16);
}

/* Takes a credit from the BCD counter byte at 'counter': true (the zero flag) when it was empty, which it leaves; with
   free play false, and nothing taken. 'counter' the BCD credit counter byte's address (the original's A2). */
bool bcd_counter_decrement(uint32_t counter)
{
	const uint8_t free = free_play;
	cycles((free != 0u) ? 22 : 20);
	if (free != 0u)
	{
		cycles(20);
		return false;
	}
	uint8_t count = mem_read8(counter);
	/* (ANDI #$EF to CCR before the SBCD: X clear) */
	const bool extend = false;
	const bool borrow = m68k_sbcd_cy(count, 1u, extend);
	count = m68k_sbcd(count, 1u, extend);
	cycles(borrow ? 48 : 46);
	if (borrow)
	{
		cycles(20);
		return true;
	}
	mem_write8(counter, count);
	cycles(8);
	cycles(20);
	return false;
}

/* The select cursor's place for the player's character (character_to_cursor_map_data by the sign-extended
   character). 'char_word' the player's sign-extended character, in its low word (the original's D0). 'cursor_cell'
   the cursor's place for the character, in its low byte (the original's D3). */
void character_to_cursor_map(ram_ptr<struct player> player, uint32_t &char_word, uint32_t &cursor_cell)
{
	const uint16_t character = (uint16_t)(int8_t)player->character;
	const uint8_t place = character_to_cursor_map_data[(int16_t)character];
	cycles(46);
	set_low_word(char_word, character);
	set_low_byte(cursor_cell, place);
}

/* Moves the select cursor right (bit 1) or left (bit 2) within its row (0-3, 4-9, 10-15), wrapping. 'pressed' the
   presses (1 right, 2 left) (the original's D6). 'cleared_word' cleared (the original's D1). 'cursor_cell' the
   cursor's place, moved (the original's D3). */
uint32_t linked_cursor_step_across(uint8_t pressed, uint32_t &cursor_cell)
{
	const uint32_t cleared_word = 0u;
	uint8_t place = (uint8_t)cursor_cell;

	cycles((pressed & 1u) != 0u ? 24 : 22);
	if ((pressed & 1u) != 0u)
	{
		cycles(place == 3u ? 18 : 16);
		if (place == 3u)
		{
			const uint8_t wrapped = 0u;
			cycles(24);
			set_low_byte(cursor_cell, wrapped);
			return cleared_word;
		}
		cycles(place == 9u ? 18 : 16);
		if (place == 9u)
		{
			const uint8_t wrapped = 4u;
			cycles(24);
			set_low_byte(cursor_cell, wrapped);
			return cleared_word;
		}
		cycles(place == 0xFu ? 18 : 16);
		if (place == 0xFu)
		{
			const uint8_t wrapped = 0xAu;
			cycles(24);
			set_low_byte(cursor_cell, wrapped);
			return cleared_word;
		}
		place++;
		cycles(24);
		set_low_byte(cursor_cell, place);
		return cleared_word;
	}
	cycles((pressed & 2u) != 0u ? 20 : 18);
	if ((pressed & 2u) == 0u)
	{
		cycles(16);
		return cleared_word;
	}
	cycles(place == 0u ? 14 : 12);
	if (place == 0u)
	{
		const uint8_t wrapped = 3u;
		cycles(24);
		set_low_byte(cursor_cell, wrapped);
		return cleared_word;
	}
	cycles(place == 4u ? 18 : 16);
	if (place == 4u)
	{
		const uint8_t wrapped = 9u;
		cycles(24);
		set_low_byte(cursor_cell, wrapped);
		return cleared_word;
	}
	cycles(place == 0xAu ? 18 : 16);
	if (place == 0xAu)
	{
		const uint8_t wrapped = 0xFu;
		cycles(24);
		set_low_byte(cursor_cell, wrapped);
		return cleared_word;
	}
	place--;
	cycles(24);
	set_low_byte(cursor_cell, place);
	return cleared_word;
}

/* Moves the select cursor between the rows by the up (8) and down (4) presses: up from the middle row's inner
   places (5 to 8) by 5, from the bottom row by 6; down from the top row by 5, from the middle row by 6. The
   places 4 and 9 do not move up, the bottom row not down. 'place' the cursor's place (0-15) (the original's D3).
   'pressed' the presses (8 up, 4 down) (the original's D6). */
uint32_t linked_cursor_step_vertical(uint32_t place, uint8_t pressed)
{
	uint32_t cursor = place;
	cycles((pressed & 8u) != 0u ? 20 : 18);
	if ((pressed & 8u) != 0u)
	{
		cycles((uint8_t)cursor < 4u ? 18 : 16);
		if ((uint8_t)cursor >= 4u)
		{
			cycles((uint8_t)cursor == 9u ? 18 : 16);
			if ((uint8_t)cursor != 9u)
			{
				cycles((uint8_t)cursor == 4u ? 18 : 16);
				if ((uint8_t)cursor != 4u)
				{
					uint8_t step = 0xFAu;
					cycles((uint8_t)cursor >= 0xAu ? 26 : 24);
					if ((uint8_t)cursor < 0xAu)
					{
						step = 0xFBu;
						cycles(8);
					}
					set_low_byte(cursor, cursor + step);
					cycles(4);
				}
			}
		}
		cycles(16);
		return cursor;
	}
	cycles((pressed & 4u) != 0u ? 20 : 18);
	if ((pressed & 4u) == 0u)
	{
		cycles(16);
		return cursor;
	}
	cycles((uint8_t)cursor >= 0xAu ? 18 : 16);
	if ((uint8_t)cursor >= 0xAu)
	{
		cycles(16);
		return cursor;
	}
	uint8_t step = 5u;
	cycles((uint8_t)cursor < 4u ? 26 : 24);
	if ((uint8_t)cursor >= 4u)
	{
		step = 6u;
		cycles(8);
	}
	set_low_byte(cursor, cursor + step);
	cycles(20);
	return cursor;
}

/* Plays the sound 0x43, panned for player 1 and centred for player 2. 'sound_id' the sound's id (0x43) in its low
   word (the original's D1). */
void linked_select_sound(uint32_t sound_id, ram_ptr<struct player> player, uint32_t &sound_pan, uint32_t &third)
{
	set_low_word(sound_id, 0x43u);
	const uint8_t index = player->index;
	cycles((index == PLAYER_1) ? 46 : 44);
	if (index == PLAYER_1)
	{
		cycles(18);
		sound_req_pan_fixed(sound_id, sound_pan, third, player.address);
		cycles(36);
		return;
	}
	cycles(18);
	sound_req_centred(sound_id, sound_pan, third, player.address);
	cycles(36);
}

/* For each board's two slots (the boards' players in play at 0xFF8357 on, the slots' characters at 0xFF835B on),
   a slot whose player is not in play gets a random character no other slot has (its own first set to 0xFF).
   'rng_taps' the random generator's taps left (the original's D1). */
void linked_slot_choices_refresh(uint32_t &rng_taps)
{
	uint32_t in_play = 0xFFFF8357u;
	uint32_t slots = 0xFFFF835Bu;
	uint16_t count = 3u;
	cycles(24);
	uint16_t left = 0;
	do
	{
		const uint8_t bits_1 = mem_read8(in_play);
		cycles((bits_1 & 1u) != 0u ? 22 : 20);
		if ((bits_1 & 1u) == 0u)
		{
			uint32_t character = mem_read8(slots);
			mem_write8(slots, 0xFFu);
			cycles(42);
			linked_slot_choice_random(character, rng_taps);
			mem_write8(slots, character);
			cycles(12);
		}
		const uint8_t bits_2 = mem_read8(in_play);
		cycles((bits_2 & 2u) != 0u ? 22 : 20);
		if ((bits_2 & 2u) == 0u)
		{
			uint32_t character = mem_read8(slots + 1u);
			mem_write8(slots + 1u, 0xFFu);
			cycles(46);
			linked_slot_choice_random(character, rng_taps);
			mem_write8(slots + 1u, character);
			cycles(12);
		}
		slots += 2u;
		left = count - 1u;
		count = left;
		in_play++;
		cycles((left != 0xFFFFu) ? 26 : 30);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* Keeps the character if none of the eight slots at 0xFF835B has it; else draws random ones (0 to 15)
   until one is free. 'character' the character, redrawn until free (the original's D0). 'rng_taps' the random
   generator's taps left (the original's D1). */
void linked_slot_choice_random(uint32_t &character, uint32_t &rng_taps)
{
	bool zero = false;

	for (;;)
	{
		uint32_t slot = 0xFFFF835Bu;
		uint16_t count = 7u;
		cycles(16);
		for (;;)
		{
			const uint8_t taken = mem_read8(slot);
			slot++;
			cycles((character != taken) ? 18 : 16);
			if (character == taken)
				break;
			const uint16_t left = count - 1u;
			count = left;
			cycles((left != 0xFFFFu) ? 10 : 14);
			if (left != 0xFFFFu)
				continue;
			cycles(16);
			return;
		}
		cycles(18);
		character = rng(rng_taps, zero);
		character = character & 0xFu;
		cycles(18);
	}
}

/* After the match, step 0 (entry 0x0 of the table at 0x012DC8): the sound's channels; by game_step_c through
   the table 0x012DE2, the worker task 0x36 started, then its wait. 'spawn_arg' the gather's work word, the table's
   entry, then the task's argument (the original's D1). */
void linked_after_match_worker(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &last_ring)
{
	cycles(20);
	linked_round_winners_gather(spawn_arg, spawn_offset, last_ring);
	const uint16_t step = game_step_c;
	set_low_word(spawn_arg, linked_after_match_worker_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		spawn_offset = spawn_36_step_worker(spawn_arg, spawn_entry);
		return;
	case 2:
		linked_after_match_worker_wait(spawn_arg, spawn_offset, last_ring);
		return;
	default:
		invalid_jump(linked_after_match_worker_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* On to the next game_step_c; clears worker_done and starts the task 0x36 (argument 1, handed back).
   'spawn_arg' the task's argument, handed back (the original's D1). 'spawn_offset' the task table offset
   task_spawn_when_free leaves (the original's D2). 'spawn_entry' the task entry task_spawn_when_free leaves if it
   slept (the original's D3). */
uint32_t spawn_36_step_worker(uint32_t &spawn_arg, uint32_t &spawn_entry)
{
	uint32_t spawn_offset = 0;

	game_step_c += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	const uint16_t task_arg = 1u;
	cycles(58);
	task_spawn_when_free(task_entry, task_arg, spawn_offset, spawn_entry);
	set_low_word(spawn_arg, task_arg);
	return spawn_offset;
}

/* After the match, the worker's wait (entry 0x2 of the table at 0x012DE2): once worker_done is set, on to the
   versus screen (game_step_b 2) with the world reset, the setup filled and the ladder walked to the next stage;
   at the ladder's end (stage 0x20) on to the result instead. */
void linked_after_match_worker_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done != 0u)
	{
		game_step_b += 2u;
		game_step_c = 0u;
		cycles(50);
		world_reset(ignored, cleared_end);
		cycles(18);
		fill_setup76_bc(fill_tile, fill_attr);
		cycles(18);
		ladder_walk_and_stage();
		const uint16_t stage = stage_number;
		cycles((stage != 0x20u) ? 26 : 24);
		if (stage == 0x20u)
		{
			scene_substep += 2u;
			curr_gamestate = 0u;
			game_step_b = 0u;
			cycles(48);
		}
	}
	cycles(16);
}

/* The versus screen (after the match, step 2; entry 0x2 of the table at 0x012DC8), by game_step_c through the
   table 0x012E64: its set-up, 30 frames, the boards' sync, the slots and their palettes, the scores' transfer and
   the versus timer, the end; and each frame the object list 8, the hits and the sprites. 'step_word' the after-match
   step in its low word, handed on (the original's D0). 'work' the step's work word, left as the versus table's entry
   or what its step leaves (the original's D1). 'attributes' the sprite pass's attribute word (the original's D2).
   'tile_count' the sprite pass's tile count (the original's D3). 'scratch' the sprite pass's work word (the
   original's D4). 'queue_stack' the link ring's pointer, then the sprite pass's queue pointer (the original's A4). */
void linked_versus_screen(uint32_t step_word, uint32_t &work, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t jump_entry = work;

	const uint16_t step = game_step_c;
	/* (the word as the step leaves it: the step in its low word, handed on) */
	uint32_t step_index_word = step_word;
	set_low_word(step_index_word, step);
	set_low_word(jump_entry, linked_versus_screen_table[(int16_t)step_index_word / 2]);
	cycles(48);
	switch (step)
	{
	case 0:
		linked_versus_setup(step_index_word, jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case 2:
		linked_versus_wait(jump_entry, attributes, queue_stack);
		break;
	case 4:
		linked_versus_sync(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case 6:
		linked_versus_slots(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case 8:
		linked_versus_scores_xfer(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case 10:
		linked_versus_end(jump_entry, attributes, tile_count, scratch);
		break;
	default:
		invalid_jump(linked_versus_screen_table_ADDRESS + (int16_t)jump_entry);
	}
	cycles(20);
	overlay_announce_obj8(jump_entry, attributes, tile_count, scratch, queue_stack);
	cycles(20);
	strike_pass(jump_entry, attributes, tile_count, scratch, queue_stack);
	cycles(12);
	work = jump_entry;
	overlay_announce_sprite_pass(work, attributes, tile_count, scratch, queue_stack);
}

/* The versus screen's set-up (entry 0x0 of the table at 0x012E64): on to the next; resets the world, quiets the
   sound, 30 frames to wait, the cameras cleared, the tiles 0x1E and the linked palettes, the plane B for the
   slot, the winners' portraits, the stage objects' set 0x40, the scene's cue cleared, the sound 0x36, task 2.
   'step_word' the step in its low word, handed to the stage's tile load (the original's D0). 'work' cleared, the
   plane redraw's and portraits' word, then the sound's id and task's argument (the original's D1). 'sound_pan' the
   portraits' and the sound requests' second word (the original's D2). 'kept_third' the sound requests' and the
   portraits' third word (the original's D3). 'scratch' cleared, then what the portraits' blit leaves (the original's
   D4). 'cleared_end' the pointer the world reset, sound requests and stage objects leave (the original's A4). */
void linked_versus_setup(uint32_t step_word, uint32_t &work, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &cleared_end)
{
	work = 0; scratch = 0; uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0;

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
	stage_tiles_load(step_word);
	cycles(18);
	linked_palettes_load();
	cycles(20);
	palette_pair_brighten_load();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	cycles(18);
	work = plane_b_redraw_for_slot();
	cycles(20);
	versus_winner_portraits_blit(work, sound_pan, kept_third, scratch);
	stage_object_set = 0x40u;
	cycles(36);
	stage_objects_spawn(ignored_3, work, cleared_end);
	scene_cue = 0u;
	const uint16_t sound = 0x36u;
	cycles(42);
	sound_req_id(sound, work, sound_pan, kept_third, cleared_end);
	const uint16_t task_entry = 2u;
	set_low_word(work, 1u);
	cycles(26);
	task_spawn_when_free(task_entry, (uint16_t)work, sound_pan, kept_third);
}

/* The versus screen's wait (entry 0x2 of the table at 0x012E64): the sound's channels; after game_timer_b's
   frames, on to the next. 'pair_swap' what the winners' gather leaves (slot_pair_swap) in its low byte (the
   original's D1). 'last_winner' the gather's last winner byte in its low byte (the original's D2). */
void linked_versus_wait(uint32_t &pair_swap, uint32_t &last_winner, uint32_t &last_ring)
{
	cycles(18);
	linked_round_winners_gather(pair_swap, last_winner, last_ring);
	const uint16_t timer_was = game_timer_b;
	game_timer_b = timer_was - 1u;
	cycles((timer_was != 1u) ? 26 : 24);
	if (timer_was == 1u)
	{
		game_step_c += 2u;
		cycles(16);
	}
	cycles(16);
}

/* The versus screen's sync (entry 0x4 of the table at 0x012E64), by game_step_d: another board's steps through
   the table 0x012F18 (its round's winner sent, then the master's slot pair awaited), the master's through the
   table 0x01303C (the sound's channels awaited, the boards' answers). 'jump_entry' the sync table's entry, then the
   step's work word (the original's D1). 'last_ring' the link ring's pointer the sync steps keep (the original's A4). */
void linked_versus_sync(uint32_t &jump_entry, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	const uint8_t board = link_board_id;
	cycles((board == 0u) ? 22 : 24);
	if (board != 0u)
	{
		const uint16_t step = game_step_d;
		set_low_word(jump_entry, linked_versus_sync_table[(int16_t)step / 2]);
		cycles(40);
		switch (step)
		{
		case 0:
			linked_versus_board_send_winner();
			return;
		case 2:
			linked_versus_board_wait(jump_entry, kept_pan, kept_third, push_depth, last_ring);
			return;
		case 4:
			jump_entry = linked_versus_board_wait_pair(kept_pan, kept_third, push_depth, last_ring);
			return;
		default:
			invalid_jump(linked_versus_sync_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	const uint16_t step = game_step_d;
	set_low_word(jump_entry, linked_versus_sync_table_2[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		match_scene::linked_winner_keep_linked();
		return;
	case 2:
		linked_versus_master_channels(jump_entry, kept_pan, kept_third, push_depth, last_ring);
		return;
	case 4:
		jump_entry = linked_versus_master_wait(kept_pan, kept_third, push_depth, last_ring);
		return;
	case 6:
		last_ring = linked_versus_master_answers(last_ring);
		return;
	default:
		invalid_jump(linked_versus_sync_table_2_ADDRESS + (int16_t)jump_entry);
	}
}

/* Another board's sync, step 0 (entry 0x0 of the table at 0x012F18): on to the next, 0x1C frames to wait; sends
   the master its round_winner, and keeps it aside (round_winner_kept) with round_winner cleared. */
void linked_versus_board_send_winner(void)
{
	game_step_d += 2u;
	game_timer_c = 0x1Cu;
	link_tx_byte = round_winner;
	link_tx_full = 1u;
	round_winner_kept = round_winner;
	round_winner = 0u;
	cycles(120);
}

/* Another board's sync, step 2 (entry 0x2 of the table at 0x012F18): the master's slot pair on channel 1 starts
   the round at once; else after game_timer_c's frames, on to the next: the scene's cue 1, the two words' blocks
   of the graphics RAM set, no damage, both players' portraits' tiles, the palettes' rows merged, the players
   placed. 'count' the graphics RAM fill's and the palette merge's count (the original's D1). 'kept_pan' the portrait
   loads' and the sound request's second word (the original's D2). 'kept_third' a player's portrait, then the sound
   request's third word (the original's D3). 'push_depth' a player's character for the portrait load, kept when the
   round starts (the original's D4). */
void linked_versus_board_wait(uint32_t &count, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	const uint16_t entry_depth = (uint16_t)push_depth;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full != 0u) ? 22 : 20);
	if (full != 0u)
	{
		linked_round_start(count, kept_pan, kept_third, last_ring);
		set_low_word(push_depth, entry_depth);
		return;
	}
	const uint16_t timer_was = game_timer_c;
	game_timer_c = timer_was - 1u;
	cycles((timer_was != 1u) ? 26 : 24);
	if (timer_was != 1u)
	{
		cycles(16);
		return;
	}
	game_step_d += 2u;
	scene_cue = 1u;
	cycles(50);
	gfxram_900800_words_set_4000();
	cycles(18);
	count = gfxram_900a00_words_set_4000(count);
	linked_no_damage = 1u;
	uint8_t side = 0u;
	kept_third = players[PLAYER_1]->colour;
	push_depth = players[PLAYER_1]->character;
	cycles(68);
	player_colours_merge(side, kept_pan, kept_third, push_depth);
	side = 1u;
	kept_third = players[PLAYER_2]->colour;
	push_depth = players[PLAYER_2]->character;
	cycles(52);
	player_colours_merge(side, kept_pan, kept_third, push_depth);
	cycles(18);
	count = linked_palette_rows_merge(count);
	cycles(10);
	players_place_on_screen();
}

/* Another board's sync, step 4 (entry 0x4 of the table at 0x012F18): the players and the object list 4 until the
   master's slot pair on channel 1 starts the round. 'work' the players' and the round start's first work word (the
   original's D1). */
uint32_t linked_versus_board_wait_pair(uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	uint32_t work = 0;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 24);
	if (full == 0u)
	{
		cycles(20);
		work = player_step_driver(kept_pan, kept_third, push_depth, last_ring);
		cycles(12);
		overlay_announce_obj4(work, kept_pan, kept_third, last_ring);
		return work;
	}
	linked_round_start(work, kept_pan, kept_third, last_ring);
	return work;
}

/* Another board's round start: takes the master's slot pair (slot_pair_swap) from channel 1, answers 0xC0 plus its
   number (its number minus 0x40), on to the versus screen's next step; clears the players, round_winner back from
   round_winner_kept, the sound 0x34, sleeps 30 frames, damage back on, the tile block 0x1E and the brightened
   palettes; then the scores' transfer armed with both players' two scores. 'kept_id' the players' clear and the
   sound's first word, then what the palette load leaves (the original's D1). 'last_ring' the link ring's pointer the
   clear and the sound keep (the original's A4). */
void linked_round_start(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &last_ring)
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
	players_clear(kept_id, last_ring);
	round_winner = round_winner_kept;
	const uint16_t sound = 0x34u;
	cycles(46);
	sound_req_id(sound, kept_id, kept_pan, kept_third, last_ring);
	const uint16_t sleep_frames = 0x1Eu;
	cycles(22);
	task_sleep(sleep_frames);
	linked_no_damage = 0u;
	const uint32_t tile_block = 0x1Eu;
	cycles(42);
	gfxram::tile_block_copy((uint16_t)tile_block);
	cycles(20);
	palette_pair_brighten_load();
	cycles(20);
	kept_id = palette_pair_brighten_load_b();
	xfer_phase = 1u;
	xfer_length = 0x10u;
	xfer_step = 0u;
	xfer_records(0) = players[PLAYER_1]->score;
	xfer_record_1 = players[PLAYER_1]->score_b;
	xfer_record_2 = players[PLAYER_2]->score;
	xfer_record_3 = players[PLAYER_2]->score_b;
	cycles(168);
}

/* The master's sync, step 2 (entry 0x2 of the table at 0x01303C): on to the next; the sound's channels: all ready
   (0xF) starts the round at once; else the scene's cue 1, no damage, the two words' blocks of the graphics RAM
   set, both players' portraits' tiles, the palettes' rows merged, the players placed. 'count' the gather's word, the
   graphics RAM fill's and the palette merge's count (the original's D1). 'kept_pan' the gather's, portrait loads'
   and sound's second word (the original's D2). 'kept_third' a player's portrait, then the sound request's third word
   (the original's D3). 'push_depth' a player's character for the portrait load, kept when the round starts (the
   original's D4). */
void linked_versus_master_channels(uint32_t &count, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	const uint16_t entry_depth = (uint16_t)push_depth;

	game_step_d += 2u;
	cycles(34);
	linked_round_winners_gather(count, kept_pan, last_ring);
	const uint8_t ready = sound_channels_ready;
	cycles((ready == 0xFu) ? 26 : 24);
	if (ready == 0xFu)
	{
		linked_versus_master_round_start(count, kept_pan, kept_third, last_ring);
		set_low_word(push_depth, entry_depth);
		return;
	}
	scene_cue = 1u;
	linked_no_damage = 1u;
	cycles(50);
	gfxram_900800_words_set_4000();
	cycles(18);
	count = gfxram_900a00_words_set_4000(count);
	uint8_t side = 0u;
	kept_third = players[PLAYER_1]->colour;
	push_depth = players[PLAYER_1]->character;
	cycles(52);
	player_colours_merge(side, kept_pan, kept_third, push_depth);
	side = 1u;
	kept_third = players[PLAYER_2]->colour;
	push_depth = players[PLAYER_2]->character;
	cycles(52);
	player_colours_merge(side, kept_pan, kept_third, push_depth);
	cycles(18);
	count = linked_palette_rows_merge(count);
	cycles(10);
	players_place_on_screen();
}

/* The master's sync, step 4 (entry 0x4 of the table at 0x01303C): the sound's channels; the players and the
   object list 4 until all are ready (0xF), then the round's start. 'work' the players' and the round start's first
   work word (the original's D1). */
uint32_t linked_versus_master_wait(uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &last_ring)
{
	uint32_t work = 0;
	uint32_t ignored = 0;

	cycles(18);
	linked_round_winners_gather(ignored, kept_pan, last_ring);
	const uint8_t ready = sound_channels_ready;
	cycles((ready != 0xFu) ? 26 : 24);
	if (ready != 0xFu)
	{
		cycles(20);
		work = player_step_driver(kept_pan, kept_third, push_depth, last_ring);
		cycles(12);
		overlay_announce_obj4(work, kept_pan, kept_third, last_ring);
		return work;
	}
	linked_versus_master_round_start(work, kept_pan, kept_third, last_ring);
	return work;
}

/* A copy of versus_next_round_start (the same C, at its own addresses), reached from 2 functions of
   game_linked_scene only: the master's round start. On to the next step; clears the players, round_winner back
   from round_winner_kept, sleeps 30 frames, damage back on, posts the slot pair with the winner's bits, the tile
   block 0x1E, the brightened palettes and the sound 0x34. 'kept_id' the players' clear's word, then what the palette
   load leaves (the sound's first word) (the original's D1). 'last_ring' the link ring's pointer the clear and the
   sound keep (the original's A4). */
void linked_versus_master_round_start(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &last_ring)
{
	game_step_d += 2u;
	cycles(34);
	players_clear(kept_id, last_ring);
	round_winner = round_winner_kept;
	const uint16_t sleep_frames = 0x1Eu;
	cycles(42);
	task_sleep(sleep_frames);
	linked_no_damage = 0u;
	game_timer_d = 0u;
	const uint8_t pair = slot_pair_swap | round_winner;
	slot_pair_swap = pair;
	cycles(86);
	net_link_post(pair);
	const uint32_t tile_block = 0x1Eu;
	cycles(26);
	gfxram::tile_block_copy((uint16_t)tile_block);
	cycles(20);
	palette_pair_brighten_load();
	cycles(20);
	kept_id = palette_pair_brighten_load_b();
	const uint16_t sound = 0x34u;
	cycles(18);
	sound_req_id(sound, kept_id, kept_pan, kept_third, last_ring);
}

/* The master's sync, step 6 (entry 0x6 of the table at 0x01303C): waits for the boards' answers 0xC1, 0xC2 and
   0xC3 on channels 2 to 4 (marked in game_timer_d's bits 0x100, 0x200, 0x400); with all three, on to the versus
   screen's next step, with the scores' transfer armed with both players' two scores. 'last_ring' the link ring's
   pointer the pump keeps (the original's A4). */
uint32_t linked_versus_master_answers(uint32_t last_ring)
{
	uint32_t ring = last_ring;

	cycles(18);
	channel_pump(ring);
	uint8_t answer = 0;
	const uint8_t answered_1 = (uint8_t)(game_timer_d >> 8u);
	cycles((answered_1 & 1u) != 0u ? 26 : 24);
	if ((answered_1 & 1u) == 0u)
	{
		const uint8_t full = link_ch2_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			answer = link_ch2_byte;
			link_ch2_full = 0u;
			cycles((answer != 0xC1u) ? 46 : 44);
			if (answer == 0xC1u)
			{
				game_timer_d |= 0x100u;
				cycles(20);
			}
		}
	}
	const uint8_t answered_2 = (uint8_t)(game_timer_d >> 8u);
	cycles((answered_2 & 2u) != 0u ? 26 : 24);
	if ((answered_2 & 2u) == 0u)
	{
		const uint8_t full = link_ch3_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			answer = link_ch3_byte;
			link_ch3_full = 0u;
			cycles((answer != 0xC2u) ? 46 : 44);
			if (answer == 0xC2u)
			{
				game_timer_d |= 0x200u;
				cycles(20);
			}
		}
	}
	const uint8_t answered_3 = (uint8_t)(game_timer_d >> 8u);
	cycles((answered_3 & 4u) != 0u ? 26 : 24);
	if ((answered_3 & 4u) == 0u)
	{
		const uint8_t full = link_ch4_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			answer = link_ch4_byte;
			link_ch4_full = 0u;
			cycles((answer != 0xC3u) ? 46 : 44);
			if (answer == 0xC3u)
			{
				game_timer_d |= 0x400u;
				cycles(20);
			}
		}
	}
	const uint8_t answered = (uint8_t)(game_timer_d >> 8u);
	cycles((answered != 7u) ? 26 : 24);
	if (answered == 7u)
	{
		game_step_c += 2u;
		game_step_d = 0u;
		game_timer_d = 0u;
		xfer_phase = 1u;
		xfer_length = 0x10u;
		xfer_step = 0u;
		xfer_records(0) = players[PLAYER_1]->score;
		xfer_record_1 = players[PLAYER_1]->score_b;
		xfer_record_2 = players[PLAYER_2]->score;
		xfer_record_3 = players[PLAYER_2]->score_b;
		cycles(200);
	}
	cycles(16);
	return ring;
}

/* The versus screen's slots (entry 0x6 of the table at 0x012E64): on to the next; the slots assigned, the two
   words' blocks of the graphics RAM set, the scene's cue 2, the versus timer 0x95A; the palettes' rows of the
   board's two slots' new places (slot_permutation); then for each human side whose slot moved (slot_moved_mask)
   its block ORed with 0xF000. 'work' the slots' assignment's word, the fill's count, then the board's slot index
   (the original's D1). 'moved_mask' slot_moved_mask in its low byte, handed back (the original's D2). 'kept_third'
   the slots' assignment's third word (the original's D3). 'scratch' the slots' assignment's fourth word (the
   original's D4). 'last_ring' the link ring's pointer the assignment keeps (the original's A4). */
void linked_versus_slots(uint32_t &work, uint32_t &moved_mask, uint32_t &kept_third, uint32_t &scratch, uint32_t &last_ring)
{
	game_step_c += 2u;
	game_step_d = 0u;
	linked_portraits_drawn = 0u;
	cycles(66);
	linked_slots_assign(work, moved_mask, kept_third, scratch, last_ring);
	cycles(18);
	gfxram_900800_words_set_4000();
	cycles(18);
	work = gfxram_900a00_words_set_4000(work);
	scene_cue = 2u;
	game_timer_b = 0x95Au;
	versus_timer_expired = 0u;
	uint32_t moved_bits = link_board_id;
	moved_bits = (uint8_t)(moved_bits * 2u);
	const uint8_t place_1 = slot_permutation(moved_bits);
	set_low_byte(work, slot_permutation(1 + moved_bits));
	cycles(124);
	moved_bits = palette_rows_pair_load(place_1, (uint8_t)work, moved_bits);
	set_low_byte(work, link_board_id);
	set_low_byte(work, work * 2u);
	set_low_byte(moved_bits, slot_moved_mask);
	const uint32_t slot_bit = shl32(1u, (int)(work & 0x1Fu));
	cycles((moved_bits & slot_bit) == 0u ? 48 : 46);
	if ((moved_bits & slot_bit) != 0u)
	{
		const uint8_t in_play = players_in_play;
		cycles((in_play & 1u) == 0u ? 26 : 24);
		if ((in_play & 1u) != 0u)
		{
			cycles(18);
			work = gfxram_900800_words_or_f000(work);
		}
	}
	/* (a quirk of the original: player 2's test reads work's bit again, player 1's slot, or bit 31 once
	   gfxram_900800_words_or_f000 has left 0xFFFF in work) */
	const uint32_t slot_bit_2 = shl32(1u, (int)(work & 0x1Fu));
	cycles((moved_bits & slot_bit_2) == 0u ? 16 : 14);
	if ((moved_bits & slot_bit_2) != 0u)
	{
		const uint8_t in_play = players_in_play;
		cycles((in_play & 2u) == 0u ? 26 : 24);
		if ((in_play & 2u) != 0u)
		{
			cycles(10);
			work = gfxram_900a00_words_or_f000(work);
			moved_mask = moved_bits;
			return;
		}
	}
	cycles(16);
	moved_mask = moved_bits;
}

/* The versus screen's transfer (entry 0x8 of the table at 0x012E64): steps the scores' transfer (the master
   stores each pass's scores); the versus timer; the moved slots' portraits while it runs or the transfer goes on;
   then on to the next: the scene's cue 3, 0x78 frames, the versus portraits, both blocks ORed with 0xF000. 'count'
   the transfer step's count, then the portraits' and fills' work word (the original's D1). 'panel_word' the
   portraits' panel clear's second word (the original's D2). 'panel_third' the portraits' panel clear's third word
   (the original's D3). 'panel_scratch' the portraits' panel clear's fourth word (the original's D4). 'last_ring' the
   link ring's pointer the transfer step keeps (the original's A4). */
void linked_versus_scores_xfer(uint32_t &count, uint32_t &panel_word, uint32_t &panel_third, uint32_t &panel_scratch, uint32_t &last_ring)
{
	cycles(18);
	linked_scores_xfer_step(count, last_ring);
	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board == 0u)
	{
		const uint8_t phase = xfer_phase;
		cycles((int8_t)phase >= 0 ? 22 : 20);
		if ((int8_t)phase < 0)
		{
			xfer_phase = 1u;
			cycles(34);
			count = linked_scores_store();
		}
	}
	cycles(18);
	const bool expired = versus_timer_tick();
	cycles((!expired) ? 10 : 8);
	if (!expired)
		linked_portraits_draw_moved(count, panel_word, panel_third, panel_scratch);
	else
	{
		const uint8_t phase = xfer_phase;
		cycles((phase != 0u) ? 22 : 20);
		if (phase != 0u)
			linked_portraits_draw_moved(count, panel_word, panel_third, panel_scratch);
		else
		{
			game_step_c += 2u;
			scene_cue = 3u;
			game_timer_b = 0x78u;
			cycles(68);
			versus_portraits_blit(count, panel_word, panel_third, panel_scratch);
			cycles(18);
			count = gfxram_900800_words_or_f000(count);
			cycles(10);
			count = gfxram_900a00_words_or_f000(count);
		}
	}
}

/* Once, at the versus timer's step 7 (game_timer_b's high byte), draws the main tiles of each human player whose
   slot moved (slot_moved_mask's bit of the board's slot 2b or 2b + 1). 'moved_mask' slot_moved_mask in its low byte,
   then the tile draw's y (the original's D1). 'panel_word' the panel clear's second word (the original's D2).
   'panel_third' the panel clear's third word (the original's D3). 'panel_scratch' the panel clear's fourth word (the
   original's D4). */
void linked_portraits_draw_moved(uint32_t &moved_mask, uint32_t &panel_word, uint32_t &panel_third, uint32_t &panel_scratch)
{
	const uint8_t drawn = linked_portraits_drawn;
	cycles((drawn != 0u) ? 22 : 20);
	if (drawn == 0u)
	{
		const uint8_t timer_step = (uint8_t)(game_timer_b >> 8u);
		cycles((timer_step != 7u) ? 26 : 24);
		if (timer_step == 7u)
		{
			linked_portraits_drawn = 1u;
			uint8_t slot_side = (uint8_t)(link_board_id * 2u);
			set_low_byte(moved_mask, slot_moved_mask);
			const uint8_t human_1 = players[PLAYER_1]->human_controlled;
			cycles((human_1 == 0u) ? 66 : 64);
			if (human_1 != 0u)
			{
				const uint32_t slot_bit = shl32(1u, (int)(slot_side & 0x1Fu));
				cycles((moved_mask & slot_bit) == 0u ? 16 : 14);
				if ((moved_mask & slot_bit) != 0u)
				{
					slot_side = 0u;
					cycles(24);
					main_tiles_draw_at_side(slot_side, moved_mask, panel_word, panel_third, panel_scratch);
				}
			}
			slot_side = (uint8_t)(link_board_id * 2u + 1u);
			set_low_byte(moved_mask, slot_moved_mask);
			const uint8_t human_2 = players[PLAYER_2]->human_controlled;
			cycles((human_2 == 0u) ? 54 : 52);
			if (human_2 != 0u)
			{
				const uint32_t slot_bit = shl32(1u, (int)(slot_side & 0x1Fu));
				cycles((moved_mask & slot_bit) == 0u ? 16 : 14);
				if ((moved_mask & slot_bit) != 0u)
				{
					slot_side = 1u;
					cycles(24);
					main_tiles_draw_at_side(slot_side, moved_mask, panel_word, panel_third, panel_scratch);
				}
			}
		}
	}
	cycles(16);
}

/* The versus screen's end (entry 0xA of the table at 0x012E64): the moved slots' portraits while game_timer_b
   runs down; then on to the next round (after the match, step 4), slot_round_8 counted. 'moved_mask' the moved
   portraits' draw's first word (the original's D1). 'panel_word' the panel clear's second word (the original's D2).
   'panel_third' the panel clear's third word (the original's D3). 'panel_scratch' the panel clear's fourth word (the
   original's D4). */
void linked_versus_end(uint32_t &moved_mask, uint32_t &panel_word, uint32_t &panel_third, uint32_t &panel_scratch)
{
	const uint16_t timer_was = game_timer_b;
	game_timer_b = timer_was - 1u;
	cycles((timer_was != 1u) ? 26 : 24);
	if (timer_was != 1u)
	{
		linked_portraits_draw_moved(moved_mask, panel_word, panel_third, panel_scratch);
		return;
	}
	game_step_b += 2u;
	game_step_c = 0u;
	slot_round_8++;
	cycles(64);
}

/* After the match, step 4 (entry 0x4 of the table at 0x012DC8): by game_step_c through the table 0x0132E4, the
   worker task 0x36 started, then its wait. 'spawn_arg' the table's entry, then the worker task's argument (the
   original's D1). */
void linked_next_fight_worker(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(spawn_arg, linked_next_fight_worker_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		spawn_offset = linked_next_fight_spawn_worker(spawn_arg, spawn_entry);
		return;
	case 2:
		linked_next_fight_worker_wait(spawn_arg, spawn_offset, cleared_end);
		return;
	default:
		invalid_jump(linked_next_fight_worker_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* A copy of spawn_36_step_worker (the same C, at its own addresses), reached from
   linked_next_fight_worker only. 'spawn_arg' the task's argument, handed back (the original's D1). 'spawn_offset'
   the task table offset task_spawn_when_free leaves (the original's D2). 'spawn_entry' the task entry
   task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t linked_next_fight_spawn_worker(uint32_t &spawn_arg, uint32_t &spawn_entry)
{
	uint32_t spawn_offset = 0;

	game_step_c += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	const uint16_t task_arg = 1u;
	cycles(58);
	task_spawn_when_free(task_entry, task_arg, spawn_offset, spawn_entry);
	set_low_word(spawn_arg, task_arg);
	return spawn_offset;
}

/* After the match, step 4's wait (entry 0x2 of the table at 0x0132E4): once worker_done is set, the fight again
   from its step 0, with the world reset, the setup filled, and the slots and scores the link sent taken. */
void linked_next_fight_worker_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	cycles(66);
	world_reset(ignored, cleared_end);
	cycles(18);
	fill_setup750_a(fill_tile, fill_attr);
	cycles(18);
	linked_slots_take();
	cycles(10);
	linked_scores_take();
}

/* After the match, step 6 (entry 0x6 of the table at 0x012DC8): by game_step_c through the table 0x01332C, the
   worker task 0x36 started, then its wait. 'spawn_arg' the table's entry, then the worker task's argument (the
   original's D1). */
void linked_after_match_end_worker(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &cleared_end)
{
	const uint16_t step = game_step_c;
	set_low_word(spawn_arg, linked_after_match_end_worker_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case 0:
		spawn_offset = linked_after_match_end_spawn_worker(spawn_arg, spawn_entry);
		return;
	case 2:
		linked_after_match_end_worker_wait(spawn_arg, spawn_offset, cleared_end);
		return;
	default:
		invalid_jump(linked_after_match_end_worker_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* A copy of spawn_36_step_worker (the same C, at its own addresses), reached from
   linked_after_match_end_worker only. 'spawn_arg' the task's argument, handed back (the original's D1).
   'spawn_offset' the task table offset task_spawn_when_free leaves (the original's D2). 'spawn_entry' the task entry
   task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t linked_after_match_end_spawn_worker(uint32_t &spawn_arg, uint32_t &spawn_entry)
{
	uint32_t spawn_offset = 0;

	game_step_c += 2u;
	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	const uint16_t task_arg = 1u;
	cycles(58);
	task_spawn_when_free(task_entry, task_arg, spawn_offset, spawn_entry);
	set_low_word(spawn_arg, task_arg);
	return spawn_offset;
}

/* After the match, step 6's wait (entry 0x2 of the table at 0x01332C): once worker_done is set, on to the result,
   with the world reset and the setup filled. */
void linked_after_match_end_worker_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	const uint16_t done = worker_done;
	cycles((done == 0u) ? 22 : 20);
	if (done == 0u)
	{
		cycles(16);
		return;
	}
	scene_substep += 2u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	cycles(82);
	world_reset(ignored, cleared_end);
	cycles(10);
	fill_setup750_a(fill_tile, fill_attr);
}

/* Takes the slots as the last assignment left them (their characters from slot_dest_a on, their portraits from
   slot_dest_b on, the boards' players in play from slot_pair_bits_out on), and this board's two slots: its
   players in play, characters and portraits; a player in play is human, one out of play a CPU (a former human,
   its session cleared). */
void linked_slots_take(void)
{
	slot_source_a(0) = (slot_source_a(0) & 0xFFFFFFu) | (((uint8_t)(slot_dest_a(0) >> 24u) & 0xFFu) << 24u);
	linked_characters(0) = linked_characters_saved(0);
	linked_characters(1) = linked_characters_saved(1);
	linked_characters(2) = linked_characters_saved(2);
	slot_source_4 = slot_dest_4;
	slot_source_5 = slot_dest_5;
	slot_source_6 = slot_dest_6;
	slot_source_7 = slot_dest_7;
	slot_source_b(0) = (slot_source_b(0) & 0xFFFFFFu) | (((uint8_t)(slot_dest_b(0) >> 24u) & 0xFFu) << 24u);
	linked_portraits(0) = linked_portraits_saved(0);
	linked_portraits(1) = linked_portraits_saved(1);
	linked_portraits(2) = linked_portraits_saved(2);
	slot_source_b_4 = slot_dest_b_4;
	slot_source_b_5 = slot_dest_b_5;
	slot_source_b_6 = slot_dest_b_6;
	slot_source_b_7 = slot_dest_b_7;
	slot_pair_bits(0) = (slot_pair_bits(0) & 0xFFFFFFu) | (((uint8_t)(slot_pair_bits_out(0) >> 24u) & 0xFFu) << 24u);
	linked_settings(0) = linked_settings_saved(0);
	linked_settings(1) = linked_settings_saved(1);
	linked_settings(2) = linked_settings_saved(2);
	const uint16_t board = link_board_id;
	players_in_play = RAM8(slot_pair_bits_ADDRESS + board);
	const uint16_t slot = (uint8_t)(board * 2u);
	players[PLAYER_1]->character = RAM8(slot_source_a_ADDRESS + slot);
	players[PLAYER_2]->character = linked_characters(slot);
	players[PLAYER_1]->colour = RAM8(slot_source_b_ADDRESS + slot);
	players[PLAYER_2]->colour = linked_portraits(slot);
	players[PLAYER_1]->human_controlled = 1u;
	players[PLAYER_1]->formerly_human = 0u;
	players[PLAYER_1]->session_arm = 2u;
	const uint8_t in_play_1 = players_in_play;
	cycles((in_play_1 & 1u) != 0u ? 628 : 626);
	if ((in_play_1 & 1u) == 0u)
	{
		players[PLAYER_1]->human_controlled = 0u;
		players[PLAYER_1]->formerly_human = 1u;
		players[PLAYER_1]->session_arm = 0u;
		players[PLAYER_1]->session_step = 0u;
		players[PLAYER_1]->session_word = 0u;
		cycles(56);
	}
	players[PLAYER_2]->human_controlled = 1u;
	players[PLAYER_2]->formerly_human = 0u;
	players[PLAYER_2]->session_arm = 2u;
	const uint8_t in_play_2 = players_in_play;
	cycles((in_play_2 & 2u) != 0u ? 74 : 72);
	if ((in_play_2 & 2u) == 0u)
	{
		players[PLAYER_2]->human_controlled = 0u;
		players[PLAYER_2]->formerly_human = 1u;
		players[PLAYER_2]->session_arm = 0u;
		players[PLAYER_2]->session_step = 0u;
		players[PLAYER_2]->session_word = 0u;
		cycles(56);
	}
	cycles(16);
}

/* Takes both players' score and score_b from this board's record of the scores received (0xFF206C, 0x20 bytes a
   board). */
void linked_scores_take(void)
{
	const uint16_t record = (uint16_t)((uint32_t)link_board_id << 5);
	players[PLAYER_1]->score = RAM32(xfer_in_score_p1_ADDRESS + record);
	players[PLAYER_1]->score_b = RAM32(xfer_in_score_b_p1_ADDRESS + record);
	players[PLAYER_2]->score = RAM32(xfer_in_score_p2_ADDRESS + record);
	players[PLAYER_2]->score_b = RAM32(xfer_in_score_b_p2_ADDRESS + record);
	cycles(176);
}

/* Counts the versus timer down (game_timer_b: its low byte 0x5A frames a step, its high byte the steps): true
   (the zero flag) once it has run out, or when versus_timer_expired is already set; versus_timer_expired and the
   timer's clearing follow. */
bool versus_timer_tick(void)
{
	const uint8_t expired = versus_timer_expired;
	cycles((expired != 0u) ? 22 : 20);
	if (expired != 0u)
	{
		versus_timer_expired = 1u;
		game_timer_b = 0u;
		cycles(56);
		return true;
	}
	const uint8_t frames_was = (uint8_t)game_timer_b;
	game_timer_b = (game_timer_b & 0xFF00u) | (frames_was - 1u & 0xFFu);
	cycles((frames_was != 1u) ? 26 : 24);
	if (frames_was == 1u)
	{
		game_timer_b = (game_timer_b & 0xFF00u) | 0x5Au;
		const uint8_t steps_was = (uint8_t)(game_timer_b >> 8u);
		game_timer_b = (game_timer_b & 0xFFu) | ((steps_was - 1u & 0xFFu) << 8u);
		cycles((steps_was == 0u) ? 42 : 40);
		if (steps_was == 0u)
		{
			versus_timer_expired = 1u;
			game_timer_b = 0u;
			cycles(56);
			return true;
		}
	}
	versus_timer_expired = 0u;
	cycles(36);
	return false;
}

/* The scores' transfer over the link, by xfer_step. Another board, through the table 0x013626: waits for the
   master's 0xF3, sends its xfer_length bytes of records (xfer_records), then receives the four boards' records
   into 0xFF206C (0x20 bytes a board). The master, through the table 0x0134DA: posts 0xF3, gathers the three other
   boards' bytes (into 0xFF200C, 0xFF202C, 0xFF204C; xfer_phase 0xFF when all are in, for its caller to gather
   them all at 0xFF206C), then relays the four records to every board. xfer_phase 0 when done. 'count' the transfer
   table's entry or what its step hands back, in its low word (the original's D1). 'last_ring' the link ring's
   pointer the transfer steps keep (the original's A4). */
void linked_scores_xfer_step(uint32_t &count, uint32_t &last_ring)
{
	uint32_t jump_entry = 0;

	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 26 : 28);
	if (board != 0u)
	{
		const uint8_t step = xfer_step;
		jump_entry = linked_scores_xfer_step_xfer_step_table[step / 2u];
		cycles(40);
		switch (step)
		{
		case 0:
			last_ring = linked_scores_xfer_wait_hello(last_ring);
			break;
		case 2:
			linked_scores_xfer_send();
			break;
		case 4:
			linked_scores_xfer_receive(jump_entry, last_ring);
			break;
		case 6:
			linked_scores_xfer_done();
			break;
		default:
			invalid_jump(linked_scores_xfer_step_xfer_step_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	else
	{
		const uint8_t step = xfer_step;
		jump_entry = linked_scores_xfer_step_table[step / 2u];
		cycles(40);
		switch (step)
		{
		case 0:
			linked_scores_xfer_master_hello();
			break;
		case 2:
			linked_scores_xfer_master_receive(jump_entry, last_ring);
			break;
		case 4:
			jump_entry = linked_scores_xfer_master_relay(jump_entry);
			break;
		case 6:
			linked_scores_xfer_master_done();
			break;
		default:
			invalid_jump(linked_scores_xfer_step_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	set_low_word(count, jump_entry);
}

/* The master's transfer, step 0 (entry 0x0 of the table at 0x0134DA): on to the next; its counters cleared, and
   posts 0xF3. */
void linked_scores_xfer_master_hello(void)
{
	xfer_step += 2u;
	AT16(xfer_channels_in, -1) = 0u;
	xfer_send_index = 0u;
	xfer_index = 0u;
	xfer_relay_offset = 0u;
	xfer_index_ch4 = 0u;
	const uint8_t hello = 0xF3u;
	cycles(114);
	net_link_post(hello);
}

/* The master's transfer, step 2 (entry 0x2 of the table at 0x0134DA): takes a byte from each of channels 2 to 4
   into board 1's, 2's and 3's buffers (0xFF200C, 0xFF202C, 0xFF204C; their counts xfer_index, xfer_relay_offset
   and xfer_index_ch4), marking a board done in xfer_channels_in at xfer_length bytes; with all three, on to the
   next, xfer_phase 0xFF and the counts cleared. 'last_count' the byte count to start from, handed back as the last
   count (the original's D1). */
void linked_scores_xfer_master_receive(uint32_t &last_count, uint32_t &last_ring)
{
	uint16_t index = (uint16_t)last_count;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t done_1 = xfer_channels_in;
	cycles((done_1 & 1u) != 0u ? 26 : 24);
	if ((done_1 & 1u) == 0u)
	{
		const uint8_t full = link_ch2_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			index = xfer_index;
			const uint8_t received = link_ch2_byte;
			link_ch2_full = 0u;
			xfer_in_0((uint32_t)(int16_t)index) = received;
			index++;
			xfer_index = index;
			const uint16_t length = xfer_length;
			cycles((index != length) ? 100 : 98);
			if (index == length)
			{
				xfer_channels_in |= 1u;
				cycles(20);
			}
		}
	}
	const uint8_t done_2 = xfer_channels_in;
	cycles((done_2 & 2u) != 0u ? 26 : 24);
	if ((done_2 & 2u) == 0u)
	{
		const uint8_t full = link_ch3_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			index = xfer_relay_offset;
			const uint8_t received = link_ch3_byte;
			link_ch3_full = 0u;
			xfer_in_1((uint32_t)(int16_t)index) = received;
			index++;
			xfer_relay_offset = index;
			const uint16_t length = xfer_length;
			cycles((index != length) ? 100 : 98);
			if (index == length)
			{
				xfer_channels_in |= 2u;
				cycles(20);
			}
		}
	}
	const uint8_t done_3 = xfer_channels_in;
	cycles((done_3 & 4u) != 0u ? 26 : 24);
	if ((done_3 & 4u) == 0u)
	{
		const uint8_t full = link_ch4_full;
		cycles((full == 0u) ? 22 : 20);
		if (full != 0u)
		{
			index = xfer_index_ch4;
			const uint8_t received = link_ch4_byte;
			link_ch4_full = 0u;
			xfer_in_2((uint32_t)(int16_t)index) = received;
			index++;
			xfer_index_ch4 = index;
			const uint16_t length = xfer_length;
			cycles((index != length) ? 100 : 98);
			if (index == length)
			{
				xfer_channels_in |= 4u;
				cycles(20);
			}
		}
	}
	const uint8_t done = xfer_channels_in;
	cycles((done != 7u) ? 26 : 24);
	if (done == 7u)
	{
		xfer_step += 2u;
		xfer_phase = 0xFFu;
		AT16(xfer_channels_in, -1) = 0u;
		xfer_index = 0u;
		xfer_relay_offset = 0u;
		xfer_index_ch4 = 0u;
		cycles(96);
	}
	cycles(16);
	set_low_word(last_count, index);
}

/* The master's transfer, step 4 (entry 0x4 of the table at 0x0134DA): when the three out mailboxes are free,
   posts the next byte of the records at 0xFF206C (xfer_relay_offset the record's, xfer_index the byte's); at
   xfer_length bytes the next record (0x20 on); after the fourth, on to the next with xfer_phase 0. 'post_index' the
   caller's word, handed back as xfer_index after a post (the original's D1). */
uint32_t linked_scores_xfer_master_relay(uint32_t post_index)
{
	const uint8_t busy = link_tx_1_full + link_tx_2_full + link_tx_3_full;
	cycles((busy != 0u) ? 46 : 44);
	if (busy == 0u)
	{
		uint32_t at = xfer_index;
		at = (uint16_t)(at + xfer_relay_offset);
		const uint8_t post = RAM8(xfer_in_score_p1_ADDRESS + (uint32_t)(int16_t)at);
		at = (uint16_t)(at + 1u);
		at = (uint16_t)(at - xfer_relay_offset);
		xfer_index = at;
		cycles(92);
		net_link_post(post);
		post_index = xfer_index;
		const uint16_t length = xfer_length;
		cycles((post_index != length) ? 34 : 32);
		if (post_index == length)
		{
			xfer_index = 0u;
			xfer_relay_offset += 0x20u;
			const uint16_t offset = xfer_relay_offset;
			cycles((offset == 0x80u) ? 62 : 60);
			if (offset == 0x80u)
			{
				xfer_step += 2u;
				xfer_phase = 0u;
				cycles(32);
				linked_scores_xfer_master_done();
				return post_index;
			}
		}
	}
	cycles(16);
	return post_index;
}

/* The master's transfer, step 6 (entry 0x6 of the table at 0x0134DA): done; nothing more. */
void linked_scores_xfer_master_done(void)
{
	cycles(16);
}

/* Another board's transfer, step 0 (entry 0x0 of the table at 0x013626): waits for the master's 0xF3 on channel
   1; then on to the next, to send from the first byte. */
uint32_t linked_scores_xfer_wait_hello(uint32_t cleared_end)
{
	uint32_t ring = cleared_end;

	cycles(18);
	channel_pump(ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t posted = link_ch1_byte;
		cycles((posted != 0xF3u) ? 42 : 40);
		if (posted == 0xF3u)
		{
			xfer_step += 2u;
			xfer_send_index = 0u;
			cycles(32);
		}
	}
	cycles(16);
	return ring;
}

/* Another board's transfer, step 2 (entry 0x2 of the table at 0x013626): when the link's out byte is free, sends
   the next byte of its records (xfer_records); at xfer_length bytes, on to the next, xfer_phase 0xFF. */
void linked_scores_xfer_send(void)
{
	const uint8_t tx_full = link_tx_full;
	cycles((tx_full != 0u) ? 22 : 20);
	if (tx_full == 0u)
	{
		uint16_t index = xfer_send_index;
		link_tx_byte = RAM8(xfer_records_ADDRESS + (uint32_t)(int16_t)index);
		link_tx_full = 1u;
		index++;
		xfer_send_index = index;
		const uint16_t length = xfer_length;
		cycles((index != length) ? 100 : 98);
		if (index == length)
		{
			xfer_step += 2u;
			xfer_send_index = 0u;
			xfer_index = 0u;
			xfer_phase = 0xFFu;
			cycles(64);
		}
	}
	cycles(16);
}

/* Another board's transfer, step 4 (entry 0x4 of the table at 0x013626): takes the master's bytes from channel 1
   into the records at 0xFF206C (xfer_index the record's offset, xfer_send_index the byte's); at xfer_length bytes
   the next record (0x20 on); after the fourth, on to the next with xfer_phase 0. 'last_byte' the last byte received, handed back in its low byte (the original's D1). */
void linked_scores_xfer_receive(uint32_t &last_byte, uint32_t &last_ring)
{
	uint8_t received = (uint8_t)last_byte;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t full = link_ch1_full;
	cycles((full == 0u) ? 22 : 20);
	if (full != 0u)
	{
		uint16_t at = xfer_send_index;
		received = link_ch1_byte;
		link_ch1_full = 0u;
		at += xfer_index;
		RAM8(xfer_in_score_p1_ADDRESS + (uint32_t)(int16_t)at) = received;
		at = (uint16_t)(at - xfer_index + 1u);
		xfer_send_index = at;
		const uint16_t length = xfer_length;
		cycles((at != length) ? 124 : 122);
		if (at == length)
		{
			xfer_send_index = 0u;
			xfer_index += 0x20u;
			const uint16_t offset = xfer_index;
			cycles((offset == 0x80u) ? 62 : 60);
			if (offset == 0x80u)
			{
				xfer_step += 2u;
				xfer_phase = 0u;
				cycles(32);
				linked_scores_xfer_done();
				set_low_byte(last_byte, received);
				return;
			}
		}
	}
	cycles(16);
	set_low_byte(last_byte, received);
}

/* Another board's transfer, step 6 (entry 0x6 of the table at 0x013626): done; nothing more. */
void linked_scores_xfer_done(void)
{
	cycles(16);
}

/* The master's store of the versus screen's scores: the eight slots' two scores (8 bytes each, two slots a board
   from 0xFF1FEC with 0x10 bytes between boards) put at each slot's new place (slot_permutation) in the records at
   0xFF206C (0x20 bytes a board, 8 a player). Hands back the last place's player offset (0 or 8). */
uint32_t linked_scores_store(void)
{
	uint32_t source = 0xFFFF1FECu;
	const uint32_t records = 0xFFFF206Cu;
	uint32_t permutation = 0xFFFF8365u;
	uint32_t player_offset = 0u;
	uint16_t count = 7u;
	cycles(40);
	uint16_t left = 0;
	do
	{
		const uint8_t place = mem_read8(permutation);
		player_offset = place;
		player_offset = player_offset & 1u;
		player_offset = (uint16_t)(player_offset << 3);
		const uint32_t dest = records + (uint16_t)(((place & 0xFEu) << 4) + player_offset);
		const uint32_t from_1 = source;
		source += 4u;
		mem_write32(dest, mem_read32(from_1));
		const uint32_t from_2 = source;
		source += 4u;
		mem_write32(dest + 4u, mem_read32(from_2));
		permutation++;
		cycles((count & 1u) != 0u ? 130 : 128);
		if ((count & 1u) == 0u)
		{
			source += 0x10u;
			cycles(16);
		}
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 10 : 14);
	} while (left != 0xFFFFu);
	cycles(16);
	return player_offset;
}

/* Assigns the eight slots their places for the next round (linked_slot_pairs_from_round): for each slot i, its
   character and portrait go to its place p in slot_dest_a and slot_dest_b, its player's in-play bit to the
   place's board's byte at 0xFF836D (slot_pair_bits_out; bit 0 for an even place, 1 for an odd one), and a slot
   whose place is not its own is marked in slot_moved_mask. Then slot_pair_side and the match count by the pair's
   swap: with slot_pair_swap's bit 0 clear, side 0 restarts the match count and side 1 is cleared; with it set, a
   set side is cleared and the match count restarts. The parameters are handed back as the loop leaves them.
   'in_play_bit' the last place, then each slot's in-play bit (the original's D1). 'last_portrait' the last slot's
   portrait, handed back in its low byte (the original's D2). 'next_bit' the slot bit past the last slot, handed back
   (the original's D3). 'slots_done' the slot count past the last slot, handed back (the original's D4).
   'characters_end' the characters' pointer past the last slot, handed back (the original's A4). */
void linked_slots_assign(uint32_t &in_play_bit, uint32_t &last_portrait, uint32_t &next_bit, uint32_t &slots_done, uint32_t &characters_end)
{
	uint8_t portrait = 0;

	cycles(18);
	in_play_bit = linked_slot_pairs_from_round(in_play_bit);
	slot_moved_mask = 0u;
	slot_pair_bits_out(0) &= 0xFFFFFFu;
	linked_settings_saved(0) = 0u;
	linked_settings_saved(1) = 0u;
	linked_settings_saved(2) = 0u;
	uint32_t places = 0xFFFF8365u;
	const uint32_t in_play_out = 0xFFFF836Du;
	uint32_t in_play = 0xFFFF8357u;
	uint32_t characters = 0xFFFF835Bu;
	/* (the portraits' pointer: the original exchanges it with a second one and back around each slot, which steps
	   it one byte a slot) */
	uint32_t other_portraits = 0xFFFF837Au;
	uint32_t portraits = 0xFFFF8382u;
	uint16_t place = 0u;
	uint32_t slot_bit = 1u;
	uint32_t slot = 0u;
	uint16_t count = 3u;
	cycles(156);
	uint16_t left = 0;
	do
	{
		place = mem_read8(places);
		set_low_byte(in_play_bit, mem_read8(in_play));
		in_play_bit = in_play_bit & ~0xFEu;
		places++;
		cycles((place & 1u) == 0u ? 44 : 42);
		if ((place & 1u) != 0u)
		{
			set_low_byte(in_play_bit, in_play_bit << 1);
			cycles(8);
		}
		RAM8(slot_dest_a_ADDRESS + place) = mem_read8(characters);
		portrait = mem_read8(portraits);
		uint32_t swap = other_portraits;
		other_portraits = portraits + 1u;
		portraits = swap;
		RAM8(slot_dest_b_ADDRESS + place) = portrait;
		swap = other_portraits;
		other_portraits = portraits;
		portraits = swap;
		characters++;
		cycles((place == slot) ? 70 : 68);
		if (place != slot)
		{
			slot_moved_mask |= slot_bit;
			cycles(16);
		}
		slot_bit = (uint8_t)(slot_bit << 1);
		slot = (uint8_t)(slot + 1u);
		place = place >> 1;
		const uint32_t board_bits = in_play_out + place;
		mem_write8(board_bits, mem_read8(board_bits) | in_play_bit);
		place = mem_read8(places);
		set_low_byte(in_play_bit, mem_read8(in_play));
		in_play_bit = in_play_bit & ~0xFDu;
		places++;
		in_play++;
		cycles((place & 1u) != 0u ? 82 : 80);
		if ((place & 1u) == 0u)
		{
			set_low_byte(in_play_bit, (uint8_t)in_play_bit >> 1);
			cycles(8);
		}
		RAM8(slot_dest_a_ADDRESS + place) = mem_read8(characters);
		portrait = mem_read8(portraits);
		swap = other_portraits;
		other_portraits = portraits + 1u;
		portraits = swap;
		RAM8(slot_dest_b_ADDRESS + place) = portrait;
		swap = other_portraits;
		other_portraits = portraits;
		portraits = swap;
		characters++;
		cycles((place == slot) ? 70 : 68);
		if (place != slot)
		{
			slot_moved_mask |= slot_bit;
			cycles(16);
		}
		slot_bit = (uint8_t)(slot_bit << 1);
		slot = (uint8_t)(slot + 1u);
		place = place >> 1;
		const uint32_t board_bits_2 = in_play_out + place;
		mem_write8(board_bits_2, mem_read8(board_bits_2) | in_play_bit);
		left = count - 1u;
		count = left;
		cycles((left != 0xFFFFu) ? 48 : 52);
	} while (left != 0xFFFFu);
	const uint8_t swap_bits = (uint8_t)(slot_pair_swap & 0x11u);
	cycles((swap_bits & 1u) == 0u ? 40 : 38);
	if ((swap_bits & 1u) == 0u)
	{
		const uint8_t side = slot_pair_side;
		cycles((side == 0u) ? 22 : 20);
		if (side == 0u)
		{
			linked_match_count = 0u;
			cycles(16);
			cycles(16);
		}
		else
		{
			slot_pair_side = 0u;
			cycles(32);
		}
	}
	else
	{
		const uint8_t side = slot_pair_side;
		cycles((side == 0u) ? 22 : 20);
		if (side == 0u)
			cycles(16);
		else
		{
			slot_pair_side = 0u;
			cycles(16);
			linked_match_count = 0u;
			cycles(16);
			cycles(16);
		}
	}
	set_low_byte(last_portrait, portrait);
	next_bit = slot_bit;
	slots_done = slot;
	characters_end = characters;
}

/* Sets the eight slots' places at 0xFF8365 from the round's row of the table at 0x013826 (8 bytes a round,
   slot_round_8), each pair swapped unless its two bits of slot_pair_swap are 1. Hands back the last place. */
uint32_t linked_slot_pairs_from_round(uint32_t kept_id)
{
	uint32_t second_place = kept_id;
	uint32_t first_place = slot_round_8;
	first_place = (uint16_t)(first_place << 3);
	uint32_t row = 0x13826u + first_place;
	uint32_t places = 0xFFFF8365u;
	uint8_t swap_bits = slot_pair_swap;
	uint16_t count = 3u;
	cycles(76);
	uint16_t left = 0;
	do
	{
		set_low_byte(first_place, DATA8(row));
		row++;
		set_low_byte(second_place, DATA8(row));
		const uint8_t pair_bits = swap_bits & 3u;
		row++;
		cycles((pair_bits == 1u) ? 46 : 44);
		if (pair_bits != 1u)
		{
			const uint32_t first = first_place;
			first_place = second_place;
			second_place = first;
			cycles(6);
		}
		swap_bits = swap_bits >> 2;
		mem_write8(places, first_place);
		places++;
		mem_write8(places, second_place);
		left = count - 1u;
		count = left;
		places++;
		cycles((left != 0xFFFFu) ? 36 : 40);
	} while (left != 0xFFFFu);
	cycles(16);
	return second_place;
}

/* Redraws the plane B at the board's place (x 0x40 plus 0x200 a board) and the round's winner's (y 0x400 plus
   0x100 a winner bit); the redraw's scratch word, as the redraw leaves it, is handed back. */
uint32_t plane_b_redraw_for_slot(void)
{
	uint32_t redraw_scratch = 0, ignored_2 = 0, ignored_3 = 0;

	const uint32_t camera = 0xFFFF8F4Eu;
	stage_cam_x1 = ((uint32_t)link_board_id << 8) * 2u + 0x40u;
	stage_cam_y1 = ((round_winner & 3u) << 8) + 0x400u;
	cycles(144);
	plane_b_redraw(pointer_to(camera), redraw_scratch, ignored_2, ignored_3);
	return redraw_scratch;
}

/* The master's gathering of the other boards' round winners, until all three are in (sound_channels_ready 0xE
   from them): pumps the channel, and each byte on channels 2 to 4 marks its board in sound_channels_ready (bits
   2, 4, 8) and goes into slot_pair_swap (shifted to bits 2-3, 4-5, 6-7). 'pair_swap' slot_pair_swap with the winners merged, handed back in its low byte (the original's D1). 'last_winner'
   the last winner's byte shifted into place, handed back in its low byte (the original's D2). */
void linked_round_winners_gather(uint32_t &pair_swap, uint32_t &last_winner, uint32_t &last_ring)
{
	uint8_t swap_bits = (uint8_t)pair_swap;
	uint8_t winner_bits = (uint8_t)last_winner;

	const uint8_t board = link_board_id;
	cycles((board != 0u) ? 22 : 20);
	if (board == 0u)
	{
		const uint8_t ready_was = sound_channels_ready;
		cycles((ready_was == 0xEu) ? 26 : 24);
		if (ready_was != 0xEu)
		{
			cycles(18);
			channel_pump(last_ring);
			uint8_t ready = sound_channels_ready;
			swap_bits = slot_pair_swap;
			const uint8_t full_2 = link_ch2_full;
			cycles((full_2 == 0u) ? 46 : 44);
			if (full_2 != 0u)
			{
				winner_bits = link_ch2_byte;
				link_ch2_full = 0u;
				winner_bits = (uint8_t)((uint32_t)winner_bits << 2);
				swap_bits |= winner_bits;
				ready |= 2u;
				cycles(50);
			}
			const uint8_t full_3 = link_ch3_full;
			cycles((full_3 == 0u) ? 22 : 20);
			if (full_3 != 0u)
			{
				winner_bits = link_ch3_byte;
				link_ch3_full = 0u;
				winner_bits = (uint8_t)((uint32_t)winner_bits << 4);
				swap_bits |= winner_bits;
				ready |= 4u;
				cycles(54);
			}
			const uint8_t full_4 = link_ch4_full;
			cycles((full_4 == 0u) ? 22 : 20);
			if (full_4 != 0u)
			{
				winner_bits = link_ch4_byte;
				link_ch4_full = 0u;
				winner_bits = (uint8_t)((uint32_t)winner_bits << 6);
				swap_bits |= winner_bits;
				ready |= 8u;
				cycles(58);
			}
			sound_channels_ready = ready;
			slot_pair_swap = swap_bits;
			cycles(24);
		}
	}
	cycles(16);
	set_low_byte(pair_swap, swap_bits);
	set_low_byte(last_winner, winner_bits);
}

/* Sets the top nibble of each word of the 32 longs of the graphics RAM at 0x900800 to 4 (keeping the rest). */
void gfxram_900800_words_set_4000(void)
{
	uint32_t at = 0x900800u;
	cycles(22);
	uint16_t count = 0x1Fu;
	cycles(8);
	uint16_t left = 0;
	do
	{
		io_write32(at, (io_read32(at) & 0xFFF0FFFu) | 0x40004000u);
		left = count - 1u;
		count = left;
		at += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* Sets the top nibble of each word of the 32 longs of the graphics RAM at 0x900A00 to 4 (keeping the rest); the
   count's register is handed back (its low word 0xFFFF). */
uint32_t gfxram_900a00_words_set_4000(uint32_t count)
{
	uint32_t at = 0x900A00u;
	cycles(22);
	set_low_word(count, 0x1Fu);
	cycles(8);
	uint16_t left = 0;
	do
	{
		io_write32(at, (io_read32(at) & 0xFFF0FFFu) | 0x40004000u);
		left = count - 1u;
		set_low_word(count, left);
		at += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* ORs 0xF000F000 into the 32 longs of the graphics RAM at 0x900800; the count's register is handed back (its low
   word 0xFFFF). */
uint32_t gfxram_900800_words_or_f000(uint32_t count)
{
	uint32_t at = 0x900800u;
	cycles(22);
	set_low_word(count, 0x1Fu);
	cycles(8);
	uint16_t left = 0;
	do
	{
		io_write32(at, io_read32(at) | 0xF000F000u);
		left = count - 1u;
		set_low_word(count, left);
		at += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* ORs 0xF000F000 into the 32 longs of the graphics RAM at 0x900A00; the count's register is handed back (its low
   word 0xFFFF). */
uint32_t gfxram_900a00_words_or_f000(uint32_t count)
{
	uint32_t at = 0x900A00u;
	cycles(22);
	set_low_word(count, 0x1Fu);
	cycles(8);
	uint16_t left = 0;
	do
	{
		io_write32(at, io_read32(at) | 0xF000F000u);
		left = count - 1u;
		set_low_word(count, left);
		at += 4u;
		cycles((left != 0xFFFFu) ? 66 : 70);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Copies the palette block at 0x0D3E3C (23 rows of eight longs) into the graphics RAM at 0x900000. */
void linked_palettes_load(void)
{
	uint32_t source = credits_palette_pages_apply_from_table_data_ADDRESS;
	uint32_t dest = 0x900000u;
	uint16_t count = 0x16u;
	cycles(32);
	uint16_t left = 0;
	do
	{
		uint32_t at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		source += 4u;
		at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		source += 4u;
		at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		source += 4u;
		at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		source += 4u;
		at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		source += 4u;
		at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		source += 4u;
		at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		source += 4u;
		at = dest;
		dest += 4u;
		io_write32(at, DATA32(source));
		left = count - 1u;
		count = left;
		source += 4u;
		cycles((left != 0xFFFFu) ? 170 : 174);
	} while (left != 0xFFFFu);
	cycles(16);
}

/* Merges the eight palette longs at 0x01396C into the graphics RAM at 0x900220 (keeping each word's top nibble,
   the brightness); the count's register is handed back (its low word 0xFFFF). */
uint32_t linked_palette_rows_merge(uint32_t count)
{
	uint32_t dest = 0x900220u;
	uint32_t source = game_linked_linked_palette_rows_merge_data_ADDRESS;
	set_low_word(count, 7u);
	cycles(28);
	uint16_t left = 0;
	do
	{
		const uint32_t merged = (io_read32(dest) & ~0xFFF0FFFu) | DATA32(source);
		const uint32_t at = dest;
		dest += 4u;
		io_write32(at, merged);
		left = count - 1u;
		set_low_word(count, left);
		source += 4u;
		cycles((left != 0xFFFFu) ? 64 : 68);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Slot 4's game task for a linked start with flag363 set: as game_task_linked (the same C, with its own
   handshake, scene step through the table 0x013A72, and frame sleep). 'first_arg' the task's first argument word,
   carried through the frames (the original's D1). 'second_arg' the task's second argument word, carried through the
   frames (the original's D2). 'third_arg' the task's third argument word, carried through the frames (the original's
   D3). 'fourth_arg' the task's fourth argument word, carried through the frames (the original's D4). */
void game_task_linked_b(uint32_t first_arg, uint32_t second_arg, uint32_t third_arg, uint32_t fourth_arg)
{
	uint32_t carried_word = first_arg;
	uint32_t carried_pan = second_arg;
	uint32_t carried_third = third_arg;
	uint32_t carried_scratch = fourth_arg;
	const uint8_t addon = addon_present;
	cycles((addon == 0u) ? 22 : 20);
	if (addon != 0u)
	{
		const uint32_t session_step = 1u;
		cycles(24);
		addon_counters_producer(session_step, carried_word, carried_pan, carried_third, carried_scratch);
	}
	uint32_t link_ring = 0;
	const uint16_t request = 1u;
	cycles(22);
	spawn_request_c00_wait_busy(request, carried_word, carried_pan, link_ring);
	cycles(18);
	link_ring = game_linked_b_handshake((uint16_t)carried_word, (uint16_t)carried_pan, link_ring);
	/* (what input_facing_mirror leaves: the scene step reads its upper half) */
	uint32_t p2_pair = 0;
	for (;;)
	{
		frame_number++;
		frame_heartbeat = 0xFFu;
		cycles(50);
		input_distribute();
		cycles(18);
		input_facing_mirror(p2_pair, carried_word);
		cycles(18);
		game_linked_b_scene_step(p2_pair, carried_word, carried_pan, carried_third, carried_scratch, link_ring);
		cycles(18);
		scroll1_column_restore(carried_word, carried_pan);
		const uint8_t panel_flags = (uint8_t)(panel_state >> 24u);
		cycles((panel_flags & 0x40u) != 0u ? 26 : 24);
		if ((panel_flags & 0x40u) != 0u)
			break;
		const uint8_t debug = debug_mode;
		cycles((debug == 0u) ? 22 : 20);
		if (debug != 0u)
		{
			const uint8_t switches = debug_switches_a;
			cycles((switches & 0x80u) == 0u ? 26 : 24);
			if ((switches & 0x80u) == 0u)
				break;
		}
		const uint8_t scene_request = link_scene_request;
		cycles((scene_request != 0u) ? 22 : 20);
		if (scene_request != 0u)
		{
			uint32_t task_leftover = 0, new_task = 0;
			cycles(10);
			scene_bringup((uint16_t)carried_word, (uint16_t)carried_pan, task_leftover, new_task);
			return;
		}
		const uint8_t exit_pending = scene_exit_pending;
		cycles((exit_pending != 0u) ? 22 : 20);
		if (exit_pending != 0u)
			break;
		cycles(18);
		game_task_linked_b_match_frame_sleep();
		cycles(10);
	}
	cycles(10);
	scene_exit_start_task_e0((uint16_t)carried_pan, carried_word, link_ring);
}
