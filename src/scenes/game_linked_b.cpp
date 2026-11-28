/**
 *    Name:        scenes/game_linked_b.cpp
 *    Description: the other linked game task (the cabinets joined by the link board): its handshake, its
 *                 select screen and the exchange of the choices over the link (board 0, the master, and the
 *                 others), its matches, the screen after each match with the scores' transfer, and its end
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand. The gate's scripts never reach the
 *    linked game: this file has only the changes whose exactness the code itself shows (names, comments,
 *    switches on the jump tables' indexes, partial-register merges, locals declared where set), none to its
 *    control flow.
 */
#include "game.h"

namespace {

/* scene_step in the other linked game task. */
enum : uint16_t { SCENE_SETUP = 0, SCENE_RUN = 2 };

/* scene_substep in SCENE_RUN. */
enum : uint16_t { RUN_SELECT = 0, RUN_MATCH = 2, RUN_END = 4, RUN_LEAVE = 6 };

/* curr_gamestate in RUN_SELECT; game_step_b in its SELECT_SETUP and SELECT_EXCHANGE. */
enum : uint16_t { SELECT_SETUP = 0, SELECT_RUN = 2, SELECT_FINISH = 4, SELECT_EXCHANGE = 6 };
enum : uint16_t { SETUP_SCREEN = 0, SETUP_DEFAULTS = 2, SETUP_START = 4 };
enum : uint16_t { EXCHANGE_START = 0, EXCHANGE_RUN = 2 };

/* game_step_c in EXCHANGE_RUN: the master's (link_board_id 0) parts and the other boards'. */
enum : uint16_t
{
	MASTER_SEND_HELLO = 0, MASTER_TAKE_SETTINGS = 2, MASTER_SEND_BACKGROUND = 4, MASTER_TAKE_CHARACTERS = 6,
	MASTER_SEND_CHARACTERS = 8, MASTER_FINISH = 0xA
};
enum : uint16_t
{
	SLAVE_WAIT_HELLO = 0, SLAVE_TAKE_SETTINGS = 2, SLAVE_TAKE_BACKGROUND = 4, SLAVE_TAKE_CHARACTERS = 6,
	SLAVE_TAKE_CHARACTERS_2 = 8, SLAVE_FINISH = 0xA
};

/* linked_select_state: the other boards' states of the select's exchange, and the master's. */
enum : uint16_t { SELECT_ANSWER = 0, SELECT_CONFIRM_WAIT = 2 };
enum : uint16_t { SELECT_POLL = 0, SELECT_GATHER = 2, SELECT_CONFIRM = 4 };

/* curr_gamestate in RUN_MATCH. */
enum : uint16_t
{
	MATCH_RESET = 0, MATCH_START = 2, MATCH_INTRO = 4, MATCH_STAGE_INTRO = 6, MATCH_ROUND_START = 8,
	MATCH_FIGHT = 0xA, MATCH_ROUND_END = 0xC, MATCH_ROUND_ADVANCE = 0xE, MATCH_ROUND_RESULT = 0x10,
	MATCH_OVER = 0x12
};

/* game_step_b in MATCH_STAGE_INTRO, MATCH_ROUND_RESULT and MATCH_OVER. */
enum : uint16_t
{
	INTRO_SETUP = 0, INTRO_GRAPHICS = 2, INTRO_TIMER_AND_OBJECTS = 4, INTRO_WAIT_CAMERA = 6,
	INTRO_SETTLE_CAMERA = 8
};
enum : uint16_t { RESULT_SPAWN = 0, RESULT_RESET = 2 };
enum : uint16_t { OVER_LADDER = 0, OVER_SCREEN = 2, OVER_NEXT = 4, OVER_END = 6 };

/* game_step_c in OVER_LADDER, OVER_NEXT and OVER_END, and in OVER_SCREEN. */
enum : uint16_t { WORKER_SPAWN = 0, WORKER_WAIT = 2 };
enum : uint16_t
{
	SCREEN_SETUP = 0, SCREEN_SEND_WINNER = 2, SCREEN_COUNTS = 4, SCREEN_COUNTS_WAIT = 6, SCREEN_SLOTS = 8,
	SCREEN_SCORES = 0xA, SCREEN_HOLD = 0xC
};

/* xfer_step: the scores' transfer, the other boards' steps and the master's. */
enum : uint16_t { XFER_WAIT_HELLO = 0, XFER_SEND = 2, XFER_RECEIVE = 4, XFER_DONE = 6 };
enum : uint16_t { MASTER_XFER_HELLO = 0, MASTER_XFER_RECEIVE = 2, MASTER_XFER_RELAY = 4, MASTER_XFER_DONE = 6 };

}    /* namespace */

/* A copy of match_frame_sleep (the same C, at its own addresses), reached from game_task_linked_b only. */
void game_task_linked_b_match_frame_sleep(void)
{
	uint16_t sleep_frames = 0;
	ram_ptr<struct task> task;

	const uint8_t t1 = debug_mode;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		const uint8_t t2 = debug_switches_a;
		cycles((t2 & 1u) == 0u ? 26 : 24);
		if ((t2 & 1u) != 0u)
		{
			sleep_frames = 0xAu;
			cycles(18);
			task_sleep(sleep_frames);
			return;
		}
	}
	const uint8_t t3 = frame_heartbeat;
	cycles((t3 == 0u) ? 22 : 20);
	if (t3 == 0u)
	{
		task = pointer_to(curr_tcb);
		task->scratch_1c++;
		const uint8_t scratch_1c = task->scratch_1c;
		cycles((scratch_1c == 4u) ? 58 : 56);
		if (scratch_1c == 4u)
		{
			task->scratch_1c = 0u;
			sleep_frames = 1u;
			cycles(30);
			task_sleep(sleep_frames);
			return;
		}
		cycles(16);
		return;
	}
	task = pointer_to(curr_tcb);
	cycles(16);
	task->scratch_1c = 0u;
	sleep_frames = 1u;
	cycles(30);
	task_sleep(sleep_frames);
}

/* The other linked game's handshake: as game_linked_handshake, without the master's command waits. 'wanted' the slot
   each wait takes in its low byte (the original's D1). 'link_ring' the link ring's pointer the waits keep and hand
   back (the original's A4). */
uint32_t game_linked_b_handshake(uint16_t wanted, uint16_t arg1, uint32_t link_ring)
{
	uint32_t ring = link_ring;
	uint32_t ignored = 0;

	const uint8_t t1 = link_board_id;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		set_low_byte(wanted, 2u);
		cycles(26);
		net_slot_drain_wait_4(wanted, arg1, ignored, ring);
		link_tx_byte = link_board_id + 0x10u;
		link_tx_full = 1u;
		set_low_byte(wanted, 3u);
		cycles(66);
		net_slot_drain_wait_4(wanted, arg1, ignored, ring);
		return ring;
	}
	const uint8_t command = 2u;
	cycles(26);
	net_link_post(command);
	set_low_byte(wanted, 0x11u);
	cycles(26);
	net_slot_drain_wait_1(wanted, arg1, ignored, ring);
	const uint32_t ready = 3u;
	cycles(18);
	net_link_post_and_wait(ready);
	return ring;
}

/* The other linked game task's frame: its scene by scene_step (the table 0x013A72). 'mirror_word' what
   input_facing_mirror left, whose upper half the jump keeps (the original's D0). */
void game_linked_b_scene_step(uint32_t mirror_word, uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &kept_third, uint32_t &sort_passes, uint32_t &kept_pointer)
{
	const uint16_t step = scene_step;
	uint32_t jump = mirror_word;
	set_low_word(jump, game_linked_b_scene_step_table[(int16_t)step / 2]);

	cycles(40);
	switch (step)
	{
	case SCENE_SETUP:
		game_linked_b_scene_setup(fill_tile, fill_attr, kept_third, kept_pointer);
		return;
	case SCENE_RUN:
		game_linked_b_scene_run(jump, fill_tile, fill_attr, kept_third, sort_passes, kept_pointer);
		return;
	default:
		invalid_jump(game_linked_b_scene_step_table_ADDRESS + (int16_t)jump);
	}
}

/* SCENE_SETUP: steps on to SCENE_RUN, sends the sound command and resets the world, the match's work and the
   difficulty. 'fill_tile' the setup fill's tile word, first the sound command's id (the original's D1). 'fill_attr'
   the setup fill's attribute word, first the sound command's pan (the original's D2). */
void game_linked_b_scene_setup(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &kept_third, uint32_t &kept_pointer)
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

/* SCENE_RUN: its part by scene_substep (the table 0x013A96): the select screen with the exchange of the
   choices, the matches, the linked game's end (the linked game's own code) and the way back to the attract.
   'step_word' the scene step's jump word, whose upper half is kept (the original's D0). 'carried_word' the task's
   first word carried through the frames (the original's D1). 'carried_pan' the second word carried through the
   frames, as a sound pan (the original's D2). 'carried_pointer' the pointer carried through the frames (the
   original's A4). */
void game_linked_b_scene_run(uint32_t step_word, uint32_t &carried_word, uint32_t &carried_pan, uint32_t &third, uint32_t &sort_passes, uint32_t &carried_pointer)
{
	const uint16_t substep = scene_substep;
	uint32_t jump = step_word;
	set_low_word(jump, game_linked_b_scene_run_table[(int16_t)substep / 2]);

	cycles(40);
	switch (substep)
	{
	case RUN_SELECT:
		game_linked_b_select(jump, carried_word, carried_pan, third, sort_passes, carried_pointer);
		return;
	case RUN_MATCH:
		game_linked_b_match(jump, carried_word, carried_pan, third, sort_passes, carried_pointer);
		return;
	case RUN_END:
		game_linked_b_end(jump, carried_word, carried_pan, third, sort_passes, carried_pointer);
		return;
	case RUN_LEAVE:
		carried_pointer = game_linked_b_leave((uint16_t)carried_pan, carried_word);
		return;
	default:
		invalid_jump(game_linked_b_scene_run_table_ADDRESS + (int16_t)jump);
	}
}

/* RUN_SELECT: its gamestate by curr_gamestate (the table 0x013CCE): the select screen set up and run, its end
   and the exchange of the choices over the link. 'step_word' the scene run's jump word, whose upper half is kept
   (the original's D0). 'jump_entry' the scene's carried word, left with the gamestate table's entry in its low word
   (the original's D1). 'carried_pan' the second word carried through the frames, as a sound pan (the original's D2).
   'carried_third' the third word carried through the frames (the original's D3). 'carried_pointer' the pointer
   carried through the frames (the original's A4). */
void game_linked_b_select(uint32_t step_word, uint32_t &jump_entry, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &scratch, uint32_t &carried_pointer)
{
	cycles(12);
	uint32_t state_word = step_word;
	set_low_word(state_word, curr_gamestate);
	set_low_word(jump_entry, game_linked_b_select_table[(int16_t)state_word / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)state_word)
	{
	case SELECT_SETUP:
		game_linked_b_select_setup(state_word, jump_entry, carried_pan, carried_third, scratch, carried_pointer);
		return;
	case SELECT_RUN:
		game_linked_b_select_run(jump_entry, carried_pan, carried_third, scratch, carried_pointer);
		return;
	case SELECT_FINISH:
		jump_entry = game_linked_b_select_finish(carried_pan, carried_third, scratch, carried_pointer);
		return;
	case SELECT_EXCHANGE:
		game_linked_b_select_exchange(jump_entry, carried_pan, carried_pointer);
		return;
	default:
		invalid_jump(game_linked_b_select_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* RUN_MATCH: its gamestate by curr_gamestate (the table 0x013AB0), as the game task's match: the reset, the
   intro screens (match_scene's), the stage intro, the round's opening, the fight, the round's end and result,
   and the screen after the match. 'step_word' the scene run's jump word, whose upper half is kept (the original's
   D0). 'jump_entry' the scene's carried word, left with the gamestate table's entry in its low word (the original's
   D1). 'carried_pan' the second word carried through the frames, as a sound pan (the original's D2). 'carried_third'
   the third word carried through the frames (the original's D3). 'carried_scratch' the scratch word carried through
   the frames (the original's D4). 'carried_pointer' the pointer carried through the frames (the original's A4). */
void game_linked_b_match(uint32_t step_word, uint32_t &jump_entry, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &carried_pointer)
{
	uint32_t state_word = step_word;
	set_low_word(state_word, curr_gamestate);
	set_low_word(jump_entry, game_linked_b_match_table[(int16_t)state_word / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)state_word)
	{
	case MATCH_RESET:
		jump_entry = game_linked_b_scene_match_state_reset_next_gamestate(carried_pan);
		return;
	case MATCH_START:
		game_linked_b_match_start(state_word, jump_entry, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case MATCH_INTRO:
		game_linked_b_match_intro(state_word, jump_entry, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case MATCH_STAGE_INTRO:
		game_linked_b_match_stage_intro(jump_entry, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case MATCH_ROUND_START:
		game_linked_b_match_round_start(jump_entry, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case MATCH_FIGHT:
		game_linked_b_match_fight(jump_entry, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case MATCH_ROUND_END:
		game_linked_b_match_round_end(jump_entry, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	case MATCH_ROUND_ADVANCE:
		game_linked_b_match_round_advance();
		return;
	case MATCH_ROUND_RESULT:
		game_linked_b_match_round_result(jump_entry, carried_pan, carried_third, carried_pointer);
		return;
	case MATCH_OVER:
		game_linked_b_match_over(state_word, jump_entry, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	default:
		invalid_jump(game_linked_b_match_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* A copy of match_state_reset_next_gamestate (the same C, at its own addresses), reached from
   game_linked_b_match only. 'side_bits' player 2's side bits the match reset leaves (the original's D1). 'committed'
   the stage's committed character the match reset leaves (the original's D2). */
uint32_t game_linked_b_scene_match_state_reset_next_gamestate(uint32_t &committed)
{
	curr_gamestate += 2u;
	cycles(26);
	const uint32_t side_bits = match_state_reset(committed);
	return side_bits;
}

/* MATCH_START: on, and MATCH_INTRO's step at once. 'state_word' the match's state in its low word, handed on (the
   original's D0). 'jump_entry' the match table's entry, then the intro step's work word (the original's D1).
   'scratch' work word handed on to the intro (the original's D4). 'link_ring' the pointer the intro's steps keep
   (the original's A4). */
void game_linked_b_match_start(uint32_t state_word, uint32_t &jump_entry, uint32_t &fill_second, uint32_t &kept_third, uint32_t &scratch, uint32_t &link_ring)
{
	curr_gamestate += 2u;
	cycles(16);
	game_linked_b_match_intro(state_word, jump_entry, fill_second, kept_third, scratch, link_ring);
}

/* MATCH_INTRO: its step by game_step_b (the linked game's table 0x0111F6's steps, match_scene's code). 'state_word'
   the match's state in its low word, handed on (the original's D0). 'jump_entry' the intro table's entry, then the
   match step's work word (the original's D1). 'scratch' work word handed on to the match scene's steps (the
   original's D4). 'link_ring' the pointer the match scene's steps keep (the original's A4). */
void game_linked_b_match_intro(uint32_t state_word, uint32_t &jump_entry, uint32_t &fill_second, uint32_t &kept_third, uint32_t &scratch, uint32_t &link_ring)
{
	cycles(12);
	uint32_t step_word = state_word;
	set_low_word(step_word, game_step_b);
	set_low_word(jump_entry, linked_fight_round_setup_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)step_word)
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

/* MATCH_STAGE_INTRO: its step by game_step_b (the table 0x013AE2): the stage set up, its graphics, the round
   timer and the objects, the camera's wait and settling. 'jump_entry' the stage table's entry, then the stage step's
   work word (the original's D1). 'kept_pointer' the pointer the stage steps keep (the last spawned object at the
   timer's step) (the original's A4). */
void game_linked_b_match_stage_intro(uint32_t &jump_entry, uint32_t &copy_count_2, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;

	set_low_word(jump_entry, game_linked_b_match_stage_intro_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case INTRO_SETUP:
		game_linked_b_stage_intro_setup(jump_entry, copy_count_2, kept_pointer);
		return;
	case INTRO_GRAPHICS:
		game_linked_b_stage_intro_graphics(jump_entry, copy_count_2);
		return;
	case INTRO_TIMER_AND_OBJECTS:
		kept_pointer = game_linked_b_stage_intro_timer_and_objects(pointer_to(kept_pointer));
		return;
	case INTRO_WAIT_CAMERA:
		game_linked_b_stage_intro_wait_camera(jump_entry, copy_count_2, attr_word, left_body_offset, kept_pointer);
		return;
	case INTRO_SETTLE_CAMERA:
		game_linked_b_stage_intro_settle_camera(jump_entry, copy_count_2, attr_word, left_body_offset, kept_pointer);
		return;
	default:
		invalid_jump(game_linked_b_match_stage_intro_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* A copy of match_scene::fight_load_reset (the same C, at its own addresses). 'work' work word the
   world reset and the difficulty set-up leave (the original's D1). 'strength_level' what set_strength_level leaves
   (the original's D2). */
void game_linked_b_stage_intro_setup(uint32_t &work, uint32_t &strength_level, uint32_t &cleared_end)
{
	game_step_b += 2u;
	cycles(34);
	world_reset(work, cleared_end);
	cycles(10);
	work = match_setup_difficulty_camera(strength_level);
}

/* A copy of match_scene::demo_fight_load_gfx (the same C, at its own addresses). 'copy_count' the
   portrait copy's count left (the original's D1). 'copy_count_2' the portrait copy's inner count left (the
   original's D2). */
void game_linked_b_stage_intro_graphics(uint32_t &copy_count, uint32_t &copy_count_2)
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

/* INTRO_TIMER_AND_OBJECTS: the round timer at 99 (0x28 frames a count), the objects 0x88 and 0x89; hands back
   the object's address. */
uint32_t game_linked_b_stage_intro_timer_and_objects(ram_ptr<struct object> object)
{
	game_step_b += 2u;
	round_timer = 0x99u;
	round_timer_div = 0x28u;
	cycles(52);
	object = object_methods(object).spawn_glide_88_pair();
	cycles(12);
	return object_methods(object).spawn_ending_intro_89();
}

/* A copy of match_scene::linked_demo_fight_load_hud (the same C, at its own addresses). 'pool_object' the
   object pointer the score table and the stage's pool keep (the original's A4). */
void game_linked_b_stage_intro_wait_camera(uint32_t &timer_byte, uint32_t &started, uint32_t &attr_word, uint32_t &left_body_offset, uint32_t &pool_object)
{
	const uint8_t t1 = stage_camera_ready;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 == 0u)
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

/* INTRO_SETTLE_CAMERA: steps the camera until its x settles, then the match's gamestate on. 'column_work' scroll 1's
   column fill work word (the original's D1). 'left_edge' the camera follow's left edge (the original's D2).
   'kept_pointer' the pointer the layers' cameras keep (the original's A4). */
void game_linked_b_stage_intro_settle_camera(uint32_t &column_work, uint32_t &left_edge, uint32_t &right_edge, uint32_t &left_body_offset, uint32_t &kept_pointer)
{
	uint16_t prev_x = 0;
	uint16_t t1 = 0;

	do
	{
		game_timer_b = screen_x;
		cycles(40);
		overlay_announce_camera(column_work, left_edge, right_edge, left_body_offset, kept_pointer);
		prev_x = game_timer_b;
		t1 = screen_x;
		cycles((prev_x != t1) ? 34 : 32);
	} while (prev_x != t1);
	curr_gamestate += 2u;
	game_step_b = 0u;
	cycles(48);
}

/* MATCH_ROUND_START: the round's opening (game_round_open, the game task's). 'carried_word' the task's
   first word carried through the frames (the original's D1). 'carried_pan' the second word carried through the
   frames, as a sound pan (the original's D2). 'carried_third' the third word carried through the frames (the
   original's D3). 'carried_scratch' the scratch word carried through the frames (the original's D4).
   'carried_pointer' the pointer carried through the frames (the original's A4). */
void game_linked_b_match_round_start(uint32_t &carried_word, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &carried_pointer)
{
	cycles(12);
	game_round_open(carried_word, carried_pan, carried_third, carried_scratch, carried_pointer);
}

/* MATCH_FIGHT: the other cabinet's counts taken (net_slot_receive_step), the round's result; with the round
   decided the gamestate on, the round counted and its win marks drawn; else the life bars and the fight's
   frame by the slowdown (as the game task's, with its own frame service). 'work' work word the round's result, life
   bars and frame passes leave (the original's D1). 'carried_pan' the second word carried through the frames, as a
   sound pan (the original's D2). 'carried_third' the third word carried through the frames (the original's D3).
   'carried_scratch' the scratch word carried through the frames (the original's D4). 'carried_pointer' the pointer
   carried through the frames (the original's A4). */
void game_linked_b_match_fight(uint32_t &work, uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &carried_pointer)
{
	uint32_t ignored = 0;

	cycles(20);
	carried_pointer = net_slot_receive_step(carried_pointer);
	cycles(20);
	resolve_round_result(work, carried_pan, carried_third);
	const uint8_t t1 = round_end_suppress;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		curr_gamestate += 2u;
		match_round++;
		cycles(52);
		round_win_marks_draw();
		cycles(20);
		life_bars_gate(ignored, carried_third);
		cycles(18);
		work = linked_b_frame_service_step(carried_pan, carried_third, carried_scratch, carried_pointer);
		cycles(12);
		overlay_announce_sprite_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	}
	cycles(20);
	life_bars_gate(work, carried_third);
	cycles(10);
	const uint8_t t2 = slowdown;
	cycles((t2 == 0u) ? 22 : 20);
	if (t2 == 0u)
	{
		cycles(18);
		work = linked_b_frame_service_step(carried_pan, carried_third, carried_scratch, carried_pointer);
		cycles(20);
		strike_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		cycles(12);
		overlay_announce_sprite_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
		return;
	}
	const uint8_t t3 = slowdown;
	slowdown = t3 - 1u;
	cycles((t3 != 1u) ? 26 : 24);
	if (t3 == 1u)
	{
		ko_effect_spawned = 0u;
		cycles(16);
	}
	const uint8_t t4 = frame_skip_count;
	frame_skip_count = t4 - 1u;
	cycles((t4 != 1u) ? 26 : 24);
	if (t4 != 1u)
	{
		const uint16_t t5 = stage_number;
		cycles((t5 != 0xCu) ? 26 : 24);
		if (t5 == 0xCu)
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
	work = linked_b_frame_service_step(carried_pan, carried_third, carried_scratch, carried_pointer);
	cycles(20);
	strike_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
	cycles(12);
	overlay_announce_sprite_pass(work, carried_pan, carried_third, carried_scratch, carried_pointer);
}

/* MATCH_ROUND_END: the other cabinet's counts, the life bars and the scene's step (frame_step_dispatch).
   'carried_pan' the second word carried through the frames, as a sound pan (the original's D2). 'carried_pointer'
   the pointer carried through the frames (the original's A4). */
void game_linked_b_match_round_end(uint32_t &count, uint32_t &carried_pan, uint32_t &count_2, uint32_t &scratch, uint32_t &carried_pointer)
{
	cycles(20);
	carried_pointer = net_slot_receive_step(carried_pointer);
	cycles(20);
	life_bars_gate(count, count_2);
	cycles(12);
	frame_step_dispatch(count, carried_pan, count_2, scratch, carried_pointer);
}

/* MATCH_ROUND_ADVANCE: but after the third round (match_round 3: on by two, past MATCH_ROUND_RESULT), the
   gamestate on and the round's winner sent over the link. */
void game_linked_b_match_round_advance(void)
{
	cycles(12);
	const uint16_t t1 = match_round;
	cycles((t1 != 3u) ? 26 : 24);
	if (t1 != 3u)
	{
		curr_gamestate += 2u;
		cycles(26);
		linked_b_round_winner_send();
		return;
	}
	curr_gamestate += 4u;
	cycles(32);
}

/* MATCH_ROUND_RESULT: its step by game_step_b (the table 0x013C12): the result task's spawn and the reset
   after it. 'spawn_arg' the result table's entry, then the task's argument or the sounds' first word (the original's
   D1). */
void game_linked_b_match_round_result(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &kept_pointer)
{
	const uint16_t step = game_step_b;

	set_low_word(spawn_arg, game_linked_b_match_round_result_table[(int16_t)step / 2]);
	cycles(40);
	switch (step)
	{
	case RESULT_SPAWN:
		spawn_offset = game_linked_b_round_result_spawn(spawn_arg, spawn_entry);
		return;
	case RESULT_RESET:
		game_linked_b_round_result_reset(spawn_arg, spawn_offset, spawn_entry, kept_pointer);
		return;
	default:
		invalid_jump(game_linked_b_match_round_result_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* RESULT_SPAWN: spawns the task 0xC1C (argument 4) once free, spawn_busy set for its end. 'spawn_arg' the task's
   argument, handed back (the original's D1). 'spawn_offset' the task table offset task_spawn_when_free leaves (the
   original's D2). 'spawn_entry' the task entry task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t game_linked_b_round_result_spawn(uint32_t &spawn_arg, uint32_t &spawn_entry)
{
	uint32_t spawn_offset = 0;

	game_step_b += 2u;
	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	const uint16_t task_arg = 4u;
	cycles(60);
	task_spawn_when_free(task_entry, task_arg, spawn_offset, spawn_entry);
	set_low_word(spawn_arg, task_arg);
	return spawn_offset;
}

/* RESULT_RESET: once the task has ended, the sounds 0xFF01 and 0xFF03, the round undecided, the setup at
   0x750 filled and back to MATCH_STAGE_INTRO with the world reset. 'sound_id' the sound requests' first word, then
   the world reset's (the original's D1). 'third' the sound requests' third word (the original's D3). */
void game_linked_b_round_result_reset(uint32_t &sound_id, uint32_t &fill_attr, uint32_t &third, uint32_t &kept_pointer)
{
	uint32_t ignored = 0;

	const uint8_t t1 = spawn_busy;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		cycles(16);
		return;
	}
	game_step_b += 2u;
	cycles(34);
	sound_req_ff01(sound_id, fill_attr, third, kept_pointer);
	cycles(18);
	sound_req_ff03(sound_id, fill_attr, third, kept_pointer);
	round_decided = 0u;
	cycles(34);
	fill_setup750_a(ignored, fill_attr);
	curr_gamestate = 6u;
	game_step_b = 0u;
	cycles(42);
	world_reset(sound_id, kept_pointer);
}

/* MATCH_OVER: its step by game_step_b (the table 0x014866): the ladder on (or the end after the last stage),
   the screen after the match (the winner, the counts, the slots and the scores over the link), and the next
   match or the end. 'state_word' the match's state in its low word, handed on (the original's D0). 'jump_entry' the
   match-over table's entry, then the step's work word (the original's D1). 'scratch' work word handed on to the
   screen after the match (the original's D4). */
void game_linked_b_match_over(uint32_t state_word, uint32_t &jump_entry, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &cleared_end)
{
	cycles(12);
	uint32_t step_word = state_word;
	set_low_word(step_word, game_step_b);
	set_low_word(jump_entry, game_linked_b_match_over_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)step_word)
	{
	case OVER_LADDER:
		game_linked_b_over_ladder(jump_entry, spawn_offset, spawn_entry, cleared_end);
		return;
	case OVER_SCREEN:
		game_linked_b_over_screen(step_word, jump_entry, spawn_offset, spawn_entry, scratch, cleared_end);
		return;
	case OVER_NEXT:
		game_linked_b_over_next(jump_entry, spawn_offset, spawn_entry, cleared_end);
		return;
	case OVER_END:
		game_linked_b_over_end(jump_entry, spawn_offset, spawn_entry, cleared_end);
		return;
	default:
		invalid_jump(game_linked_b_match_over_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* RUN_END: the linked game's end, by curr_gamestate (the table 0x01157A, the linked game's own code). 'step_word'
   the scene run's jump word, whose upper half is kept (the original's D0). 'jump_entry' the result table's entry,
   then the step's work word (the original's D1). */
void game_linked_b_end(uint32_t step_word, uint32_t &jump_entry, uint32_t &fill_attr, uint32_t &third, uint32_t &sort_passes, uint32_t &cleared_end)
{
	cycles(12);
	uint32_t state_word = step_word;
	set_low_word(state_word, curr_gamestate);
	set_low_word(jump_entry, linked_result_scene_table[(int16_t)state_word / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)state_word)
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

/* RUN_LEAVE: the joins opened, every step of the scenes cleared, the task 0x60 killed and the task 0x20
   created at match_scene::task_b; then this task's exit. 'created_arg' the created task's first argument (cleared by
   the kill) (the original's D1). 'task_blocks' the task control blocks' base the kill leaves (the original's A4). */
uint32_t game_linked_b_leave(uint16_t arg1, uint32_t &created_arg)
{
	uint32_t ignored = 0, ignored_3 = 0;

	joins_closed = 0u;
	scene_step = 0u;
	scene_substep = 0u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	uint16_t task_offset = 0x60u;
	cycles(102);
	const uint32_t task_blocks = task_kill(task_offset, created_arg);
	task_offset = 0x20u;
	const uint32_t entry = match_scene_task_b_ADDRESS;
	cycles(38);
	task_create(task_offset, (uint16_t)created_arg, arg1, entry, 0u);
	cycles(10);
	task_exit(ignored, ignored_3);
	return task_blocks;
}

/* The frame's service (as frame_service_step): the players' step, the shadows, the overlays' passes over the
   object classes 4, 6, 8 and 10, and the camera's. 'work' work word the round's result, life bars and frame passes
   leave (the original's D1). 'carried_pan' the second word carried through the frames, as a sound pan (the
   original's D2). 'carried_third' the third word carried through the frames (the original's D3). 'carried_scratch'
   the scratch word carried through the frames (the original's D4). 'carried_pointer' the pointer carried through the
   frames (the original's A4). */
uint32_t linked_b_frame_service_step(uint32_t &carried_pan, uint32_t &carried_third, uint32_t &carried_scratch, uint32_t &carried_pointer)
{
	cycles(20);
	uint32_t work = player_step_driver(carried_pan, carried_third, carried_scratch, carried_pointer);
	cycles(20);
	carried_pointer = shadows_first();
	cycles(20);
	overlay_announce_obj4(work, carried_pan, carried_third, carried_pointer);
	cycles(20);
	overlay_announce_obj6(work, carried_pan, carried_third, carried_scratch, carried_pointer);
	cycles(20);
	overlay_announce_obj8(work, carried_pan, carried_third, carried_scratch, carried_pointer);
	cycles(20);
	overlay_announce_obj10(work, carried_pan, carried_third);
	cycles(12);
	overlay_announce_camera(work, carried_pan, carried_third, carried_scratch, carried_pointer);
	return work;
}

/* SELECT_SETUP: its step by game_step_b (the table 0x013CE2): the screen, the default characters and the
   start; the coin lamps after each. 'state_word' the select's state in its low word, handed on (the original's D0).
   'work' the step's work word, left as the set-up table's entry or what its step leaves (the original's D1).
   'spawn_offset' work word the set-up's steps carry (the spawn's offset) (the original's D2). 'scratch' work word
   handed on to the screen's set-up (the original's D4). 'kept_pointer' the pointer the screen's set-up keeps (the
   original's A4). */
void game_linked_b_select_setup(uint32_t state_word, uint32_t &work, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &scratch, uint32_t &kept_pointer)
{
	uint32_t jump_entry = work;

	uint32_t step_word = state_word;
	set_low_word(step_word, game_step_b);
	set_low_word(jump_entry, game_linked_b_select_setup_table[(int16_t)step_word / 2]);
	cycles(40);
	switch ((uint32_t)(int16_t)step_word)
	{
	case SETUP_SCREEN:
		game_linked_b_select_screen_setup(step_word, jump_entry, spawn_offset, spawn_entry, scratch, kept_pointer);
		break;
	case SETUP_DEFAULTS:
		jump_entry = game_linked_b_select_defaults(jump_entry);
		break;
	case SETUP_START:
		game_linked_b_select_start(jump_entry, spawn_offset, spawn_entry);
		break;
	default:
		invalid_jump(game_linked_b_select_setup_table_ADDRESS + (int16_t)jump_entry);
	}
	work = jump_entry;
}

/* SETUP_SCREEN: the select screen: the world reset, the sound command, the confirm timers, a 30-frame
   countdown, the layers, the scene 0x1D's tiles and palettes, the back plane by the board's side, the
   select's timer (0x94E), sound 0x34, the stage objects 0x2E and the coin lamps. 'step_word' the step in its low
   word, handed to the stage's tile load (the original's D0). 'work' the redraw's, sound's and objects' work word,
   left as the coin price (the original's D1). 'kept_third' the sound requests' and the plane redraw's third word
   (the original's D3). 'columns_left' cleared, then the plane redraw's columns left (the original's D4).
   'cleared_end' the pointer the world reset, sound requests and stage objects leave (the original's A4). */
void game_linked_b_select_screen_setup(uint32_t step_word, uint32_t &work, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &columns_left, uint32_t &cleared_end)
{
	columns_left = 0; uint32_t ignored = 0, ignored_2 = 0;

	game_step_b += 2u;
	cycles(34);
	world_reset(ignored, cleared_end);
	cycles(18);
	sound_req_command(ignored, kept_pan, kept_third, cleared_end);
	players[0]->select_confirm_timer = 0u;
	players[1]->select_confirm_timer = 0u;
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
	linked_b_plane_b_redraw_by_side(work, kept_third, columns_left);
	curr_gamestate_timer = 0x94Eu;
	linked_select_ended = 1u;
	const uint16_t sound = 0x34u;
	cycles(58);
	sound_req_id(sound, work, kept_pan, kept_third, cleared_end);
	stage_object_set = 0x2Eu;
	cycles(36);
	stage_objects_spawn(ignored_2, work, cleared_end);
	work = game_linked_b_scene_coin_input_handle(work);
}

/* A copy of coin_input_handle (the same C, at its own addresses), reached from 4 functions of
   game_linked_b_scene only. */
uint32_t game_linked_b_scene_coin_input_handle(uint32_t spawn_arg)
{
	uint32_t needed = spawn_arg;
	uint8_t outputs = 0;

	const uint8_t t1 = separate_credits;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		outputs = coin_outputs | 0xCu;
		const uint8_t t2 = players_in_play;
		cycles((t2 == 3u) ? 46 : 44);
		if (t2 == 3u)
		{
			outputs &= ~0xCu;
			cycles(8);
			coin_outputs = outputs;
			cycles(28);
			return needed;
		}
		set_low_byte(needed, 2u);
		const uint8_t t3 = players_in_play;
		cycles((t3 == 0u) ? 30 : 28);
		if (t3 != 0u)
		{
			set_low_byte(needed, 1u);
			cycles(8);
		}
		const uint8_t t4 = credits;
		cycles((uint8_t)needed <= t4 ? 22 : 20);
		if ((uint8_t)needed <= t4)
		{
			coin_outputs = outputs;
			cycles(28);
			return needed;
		}
		outputs &= ~0xCu;
		cycles(8);
		coin_outputs = outputs;
		cycles(28);
		return needed;
	}
	outputs = coin_outputs & ~0xCu;
	const uint8_t t5 = credits;
	cycles((t5 != 0u) ? 42 : 40);
	if (t5 == 0u)
	{
		const uint8_t t6 = players_in_play;
		cycles((t6 & 1u) != 0u ? 26 : 24);
		if ((t6 & 1u) == 0u)
		{
			outputs |= 4u;
			cycles(8);
		}
	}
	const uint8_t t7 = coin_pass_count;
	cycles((t7 != 0u) ? 22 : 20);
	if (t7 == 0u)
	{
		const uint8_t t8 = players_in_play;
		cycles((t8 & 2u) != 0u ? 26 : 24);
		if ((t8 & 2u) == 0u)
		{
			outputs |= 8u;
			cycles(8);
		}
	}
	coin_outputs = outputs;
	cycles(28);
	return needed;
}

/* SETUP_DEFAULTS: each human player not yet locked starts on Ryu (player 1) or Ken (player 2); the portraits
   by the board (link_board_id * 2, + 1); the coin lamps. */
uint32_t game_linked_b_select_defaults(uint32_t spawn_arg)
{
	game_step_b += 2u;
	const uint8_t human_controlled = players[0]->human_controlled;
	cycles((human_controlled == 0u) ? 38 : 36);
	if (human_controlled != 0u)
	{
		const uint8_t select_locked = players[0]->select_locked;
		cycles((select_locked != 0u) ? 22 : 20);
		if (select_locked == 0u)
		{
			players[0]->character = CHAR_RYU;
			cycles(16);
		}
	}
	players[0]->colour = link_board_id * 2u;
	const uint8_t human_controlled_2 = players[1]->human_controlled;
	cycles((human_controlled_2 == 0u) ? 50 : 48);
	if (human_controlled_2 != 0u)
	{
		const uint8_t select_locked_2 = players[1]->select_locked;
		cycles((select_locked_2 != 0u) ? 22 : 20);
		if (select_locked_2 == 0u)
		{
			players[1]->character = CHAR_KEN;
			cycles(16);
		}
	}
	players[1]->colour = link_board_id * 2u + 1u;
	cycles(42);
	return game_linked_b_scene_coin_input_handle(spawn_arg);
}

/* SETUP_START: on to SELECT_RUN with the task 2 (argument 1) once free and the coin lamps. 'spawn_arg' the task's
   argument (1), then the price the coin outputs' handler leaves (the original's D1). 'spawn_offset' the task table
   offset task_spawn_when_free leaves (the original's D2). 'spawn_entry' the task entry task_spawn_when_free leaves
   if it slept (the original's D3). */
void game_linked_b_select_start(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry)
{
	spawn_arg = 0; spawn_offset = 0;

	curr_gamestate += 2u;
	game_step_b = 0u;
	const uint16_t task_entry = 2u;
	spawn_arg = 1u;
	cycles(66);
	task_spawn_when_free(task_entry, (uint16_t)spawn_arg, spawn_offset, spawn_entry);
	cycles(10);
	spawn_arg = game_linked_b_scene_coin_input_handle(spawn_arg);
}

/* SELECT_RUN: the select's exchange (linked_b_select_step) and its timer, the countdown; each human player's
   select step (sound 0x42 when its character changes), a computer's side locked at the time up; with both
   locked at the time up, on; then the class-8 objects, the sprites and the coin lamps. 'work' work word: the select
   steps' entry, the sound id and the locked flags (the original's D1). 'sound_pan' the sound requests' pan, carried
   through (the original's D2). 'third' third word handed to the select steps and sound requests (the original's D3).
   'scratch' scratch word handed to the select steps and passes (the original's D4). 'player_object' the player whose
   select step runs, then handed to the passes (the original's A4). */
void game_linked_b_select_run(uint32_t &work, uint32_t &sound_pan, uint32_t &third, uint32_t &scratch, uint32_t &player_object)
{
	uint32_t character = 0;

	cycles(18);
	linked_b_select_step(character, work, sound_pan, third, scratch, player_object);
	cycles(18);
	work = linked_b_select_timer_step(work);
	const uint8_t t1 = linked_select_countdown;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		linked_select_countdown--;
		cycles(16);
	}
	const uint8_t human_controlled = players[0]->human_controlled;
	cycles((human_controlled != 0u) ? 22 : 20);
	if (human_controlled != 0u)
	{
		linked_b_char_shown = players[0]->character;
		player_object = 0xFFFF844Eu;
		cycles(54);
		scratch = select(pointer_to(player_object)).linked_b_player_select_step(character, work, sound_pan, third);
		character = linked_b_char_shown;
		const uint8_t character_3 = players[0]->character;
		cycles((character == character_3) ? 34 : 32);
		if (character != character_3)
		{
			work = 0x42u;
			cycles(26);
			sound_req_pan_fixed(work, sound_pan, third, player_object);
		}
	}
	else
	{
		const uint8_t t2 = select_time_up;
		cycles((t2 == 0u) ? 22 : 20);
		if (t2 != 0u)
		{
			players[0]->select_locked = 1u;
			cycles(26);
		}
	}
	const uint8_t human_controlled_2 = players[1]->human_controlled;
	cycles((human_controlled_2 != 0u) ? 22 : 20);
	if (human_controlled_2 != 0u)
	{
		linked_b_char_shown = players[1]->character;
		player_object = 0xFFFF884Eu;
		cycles(54);
		scratch = select(pointer_to(player_object)).linked_b_player_select_step(character, work, sound_pan, third);
		const uint8_t character_2 = linked_b_char_shown;
		const uint8_t character_4 = players[1]->character;
		cycles((character_2 == character_4) ? 34 : 32);
		if (character_2 != character_4)
		{
			work = 0x42u;
			cycles(26);
			sound_req_centred(work, sound_pan, third, player_object);
		}
	}
	else
	{
		const uint8_t t3 = select_time_up;
		cycles((t3 == 0u) ? 22 : 20);
		if (t3 != 0u)
		{
			players[1]->select_locked = 1u;
			cycles(26);
		}
	}
	set_low_byte(work, players[1]->select_locked);
	const uint8_t t4 = players[0]->select_locked & work;
	cycles((t4 == 0u) ? 38 : 36);
	if (t4 != 0u)
	{
		const uint8_t t5 = select_time_up;
		cycles((t5 == 0u) ? 22 : 20);
		if (t5 != 0u)
		{
			curr_gamestate += 2u;
			cycles(16);
		}
	}
	cycles(20);
	overlay_announce_obj8(work, sound_pan, third, scratch, player_object);
	cycles(20);
	overlay_announce_sprite_pass(work, sound_pan, third, scratch, player_object);
	cycles(10);
	work = game_linked_b_scene_coin_input_handle(work);
}

/* SELECT_FINISH: on, the coin lamps cleared, a random character for each side not in play (taken by the
   computer, its session armed), the ladder built, the sprites, and SELECT_EXCHANGE's step at once. 'request_arg'
   cleared, then what the choices' exchange hands back (the original's D1). */
uint32_t game_linked_b_select_finish(uint32_t &ring_cursor, uint32_t &tile_count, uint32_t &scratch, uint32_t &spawn_ring)
{
	bool zero = false;
	uint32_t request_arg = 0;
	uint32_t ignored = 0;

	curr_gamestate += 2u;
	cycles(34);
	coin_outputs_clear_c();
	const uint8_t t1 = players_in_play;
	cycles((t1 & 1u) != 0u ? 26 : 24);
	if ((t1 & 1u) == 0u)
	{
		cycles(18);
		const uint32_t random = rng(ignored, zero);
		players[0]->character = random & 0xFu;
		players[0]->formerly_human = 1u;
		players[0]->session_arm = 2u;
		players[0]->session_hold = 2u;
		cycles(68);
	}
	const uint8_t t2 = players_in_play;
	cycles((t2 & 2u) != 0u ? 26 : 24);
	if ((t2 & 2u) == 0u)
	{
		cycles(18);
		const uint32_t random = rng(ignored, zero);
		players[1]->character = random & 0xFu;
		players[1]->formerly_human = 1u;
		players[1]->session_arm = 2u;
		players[1]->session_hold = 2u;
		cycles(68);
	}
	cycles(18);
	build_ladder(ignored, ring_cursor);
	cycles(20);
	sprite::pass_arm_latchable(ignored, ring_cursor, tile_count, scratch, spawn_ring);
	game_linked_b_select_exchange(request_arg, ring_cursor, spawn_ring);
	return request_arg;
}

/* SELECT_EXCHANGE: its step by game_step_b (the table 0x013FDE): the exchange's start and its run. 'request_arg' the
   exchange step's handed-back word in its low word (the original's D1). */
void game_linked_b_select_exchange(uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	uint32_t step_result = 0;

	const uint16_t step = game_step_b;
	const uint16_t jump = game_linked_b_select_exchange_table[(int16_t)step / 2];
	cycles(40);
	switch (step)
	{
	case EXCHANGE_START:
		game_linked_b_exchange_start(step_result, ring_cursor, spawn_ring);
		break;
	case EXCHANGE_RUN:
		game_linked_b_exchange(step_result, ring_cursor, spawn_ring);
		break;
	default:
		invalid_jump(game_linked_b_select_exchange_table_ADDRESS + (int16_t)jump);
	}
	set_low_word(request_arg, step_result);
}

/* EXCHANGE_START: on, the slot source's top byte cleared, the portraits taken by the three other slots (1, 2,
   3), and a spawn request waited for. 'request_arg' the request's argument (3), handed back (the original's D1).
   'ring_cursor' the spawn ring's write cursor left (the original's D2). 'spawn_ring' the spawn request ring (the
   original's A4). */
void game_linked_b_exchange_start(uint32_t &request_arg, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	request_arg = 0; ring_cursor = 0;

	game_step_b += 2u;
	slot_source_b(0) &= 0xFFFFFFu;
	linked_portraits(0) = 1u;
	linked_portraits(1) = 2u;
	linked_portraits(2) = 3u;
	cycles(90);
	spawn_request_and_wait(request_arg, ring_cursor, spawn_ring);
}

/* EXCHANGE_RUN: the exchange of the choices over the link by game_step_c: the other boards' parts (the table
   0x01415E) or the master's (link_board_id 0, the table 0x014016). 'result_word' the exchange table's entry or what
   its part hands back, in its low word (the original's D1). 'ring_cursor' the master's takes' work word (the spawn
   ring's cursor) (the original's D2). 'spawn_ring' the link ring's pointer the exchange parts keep (the original's
   A4). */
void game_linked_b_exchange(uint32_t &result_word, uint32_t &ring_cursor, uint32_t &spawn_ring)
{
	uint32_t jump_entry = 0;

	const uint8_t t1 = link_board_id;
	cycles((t1 != 0u) ? 22 : 24);
	if (t1 != 0u)
	{
		const uint16_t part = game_step_c;
		jump_entry = game_linked_b_exchange_table_2[(int16_t)part / 2];
		cycles(40);
		switch (part)
		{
		case SLAVE_WAIT_HELLO:
			spawn_ring = game_linked_b_slave_wait_hello(spawn_ring);
			break;
		case SLAVE_TAKE_SETTINGS:
			game_linked_b_slave_take_settings(jump_entry, spawn_ring);
			break;
		case SLAVE_TAKE_BACKGROUND:
			spawn_ring = game_linked_b_slave_take_background(spawn_ring);
			break;
		case SLAVE_TAKE_CHARACTERS:
			game_linked_b_slave_take_characters(jump_entry, spawn_ring);
			break;
		case SLAVE_TAKE_CHARACTERS_2:
			game_linked_b_slave_take_characters_2(jump_entry, spawn_ring);
			break;
		case SLAVE_FINISH:
			spawn_ring = game_linked_b_slave_finish(spawn_ring);
			break;
		default:
			invalid_jump(game_linked_b_exchange_table_2_ADDRESS + (int16_t)jump_entry);
		}
	}
	else
	{
		const uint16_t master_part = game_step_c;
		jump_entry = game_linked_b_exchange_table[(int16_t)master_part / 2];
		cycles(40);
		switch (master_part)
		{
		case MASTER_SEND_HELLO:
			game_linked_b_master_send_hello();
			break;
		case MASTER_TAKE_SETTINGS:
			game_linked_b_master_take_settings(jump_entry, ring_cursor, spawn_ring);
			break;
		case MASTER_SEND_BACKGROUND:
			game_linked_b_master_send_background();
			break;
		case MASTER_TAKE_CHARACTERS:
			game_linked_b_master_take_characters(jump_entry, ring_cursor, spawn_ring);
			break;
		case MASTER_SEND_CHARACTERS:
			game_linked_b_master_send_characters(master_part);
			break;
		case MASTER_FINISH:
			spawn_ring = game_linked_b_master_finish(spawn_ring);
			break;
		default:
			invalid_jump(game_linked_b_exchange_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	set_low_word(result_word, jump_entry);
}

/* MASTER_SEND_HELLO: on, players_in_play kept in game_timer_b's low byte with its high byte cleared, and 7
   posted. */
void game_linked_b_master_send_hello(void)
{
	game_step_c += 2u;
	game_timer_b &= 0xFFu;
	game_timer_b = (game_timer_b & 0xFF00u) | (players_in_play & 0xFFu);
	const uint8_t command = 7u;
	cycles(70);
	net_link_post(command);
}

/* MASTER_TAKE_SETTINGS: with the channels pumped, the other board's players on channel 2 (its two bits
   added by two to this board's, kept in game_timer_b); once something came, on with player 1's character in
   the slot source, player 2's as the first linked character, the slot pair bits (the low two of the players'
   bits) and the settings (the next two), and the players' bits posted. 'answers' the boards answered (or the
   settings) in its low byte, handed back (the original's D1). 'last_byte' the channel byte shifted into place,
   handed back in its low byte (the original's D2). */
void game_linked_b_master_take_settings(uint32_t &answers, uint32_t &last_byte, uint32_t &last_ring)
{
	uint8_t shifted = (uint8_t)last_byte;

	cycles(18);
	channel_pump(last_ring);
	uint32_t players_bits = (uint8_t)game_timer_b;
	uint8_t answered = (uint8_t)(game_timer_b >> 8u);
	const uint8_t t1 = link_ch2_full;
	cycles((t1 == 0u) ? 46 : 44);
	if (t1 != 0u)
	{
		shifted = link_ch2_byte;
		link_ch2_full = 0u;
		shifted = (uint8_t)((shifted & 3u) << 2);
		players_bits = players_bits | shifted;
		answered |= 1u;
		cycles(58);
	}
	cycles((answered == 0u) ? 14 : 16);
	if (answered == 0u)
	{
		game_timer_b = (game_timer_b & 0xFFu) | ((answered & 0xFFu) << 8u);
		game_timer_b = (game_timer_b & 0xFF00u) | (players_bits & 0xFFu);
		cycles(40);
		set_low_byte(answers, answered);
		set_low_byte(last_byte, shifted);
		return;
	}
	game_step_c += 2u;
	slot_source_a(0) = (slot_source_a(0) & 0xFFFFFFu) | ((players[0]->character & 0xFFu) << 24u);
	linked_characters(0) = players[1]->character;
	game_timer_b = 0u;
	slot_pair_bits(0) = (slot_pair_bits(0) & 0xFFFFFFu) | ((players_bits & 3u & 0xFFu) << 24u);
	answered = (players_bits & players_bits & 0xCu) >> 2;
	linked_settings(0) = answered;
	cycles(144);
	net_link_post_and_wait(players_bits);
	set_low_byte(answers, answered);
	set_low_byte(last_byte, shifted);
}

/* MASTER_SEND_BACKGROUND: on, and game_timer_d's low byte (the ladder's background) posted. */
void game_linked_b_master_send_background(void)
{
	game_step_c += 2u;
	const uint8_t background_byte = (uint8_t)game_timer_d;
	cycles(38);
	net_link_post(background_byte);
}

/* MASTER_TAKE_CHARACTERS: with the channels pumped, the other board's two characters on channel 2 (a nibble
   each); once they came, the random choices for the slots not taken, the players' characters and both posted
   on. 'character_byte' the channel byte, then its low nibble (a slot's character) (the original's D1). 'high_char'
   the high-nibble character, handed back in its low byte (the original's D2). */
void game_linked_b_master_take_characters(uint32_t &character_byte, uint32_t &high_char, uint32_t &last_ring)
{
	uint8_t high_nibble = (uint8_t)high_char;

	cycles(18);
	channel_pump(last_ring);
	uint32_t post_byte = (uint8_t)(game_timer_b >> 8u);
	const uint8_t t1 = link_ch2_full;
	cycles((t1 == 0u) ? 34 : 32);
	if (t1 != 0u)
	{
		link_ch2_full = 0u;
		set_low_byte(character_byte, link_ch2_byte);
		high_nibble = (uint8_t)character_byte;
		character_byte = character_byte & ~0xF0u;
		linked_characters(1) = character_byte;
		high_nibble = high_nibble >> 4;
		linked_characters(2) = high_nibble;
		post_byte = post_byte | 1u;
		cycles(86);
	}
	cycles((post_byte == 0u) ? 14 : 12);
	if (post_byte == 0u)
	{
		game_timer_b = (game_timer_b & 0xFFu) | ((post_byte & 0xFFu) << 8u);
		cycles(28);
		set_low_byte(high_char, high_nibble);
		return;
	}
	cycles(18);
	linked_b_slot_choices_refresh(character_byte);
	players[0]->character = (uint8_t)(slot_source_a(0) >> 24u);
	players[1]->character = linked_characters(0);
	game_step_c += 2u;
	post_byte = linked_characters(0);
	post_byte = (uint8_t)(post_byte << 4);
	post_byte = post_byte | (uint8_t)(slot_source_a(0) >> 24u);
	cycles(104);
	net_link_post_and_wait(post_byte);
	set_low_byte(high_char, high_nibble);
}

/* MASTER_SEND_CHARACTERS: on, and the other board's two characters posted back (a nibble each). 'post_word' the step
   word, its low byte replaced by the posted characters (the original's D0). */
void game_linked_b_master_send_characters(uint32_t post_word)
{
	game_step_c += 2u;
	set_low_byte(post_word, linked_characters(2));
	set_low_byte(post_word, post_word << 4);
	post_word = post_word | linked_characters(1);
	cycles(64);
	net_link_post_and_wait(post_word);
}

/* MASTER_FINISH: with the channels pumped, once channel 2 answers 1, on to RUN_MATCH with 8 posted. */
uint32_t game_linked_b_master_finish(uint32_t spawn_ring)
{
	uint32_t ring = spawn_ring;

	cycles(18);
	channel_pump(ring);
	uint16_t answered = (uint8_t)(game_timer_b >> 8u);
	const uint8_t t1 = link_ch2_full;
	cycles((t1 == 0u) ? 34 : 32);
	if (t1 != 0u)
	{
		link_ch2_full = 0u;
		const uint8_t t2 = link_ch2_byte;
		cycles((t2 != 1u) ? 42 : 40);
		if (t2 == 1u)
		{
			answered = answered | 1u;
			cycles(8);
		}
	}
	cycles((answered == 0u) ? 14 : 12);
	if (answered == 0u)
	{
		game_timer_b = (game_timer_b & 0xFFu) | ((answered & 0xFFu) << 8u);
		cycles(28);
		return ring;
	}
	scene_substep += 2u;
	curr_gamestate = 0u;
	game_step_b = 0u;
	game_step_c = 0u;
	const uint32_t to_fight = 8u;
	cycles(82);
	net_link_post_and_wait(to_fight);
	return ring;
}

/* SLAVE_WAIT_HELLO: with the channels pumped, once the master's 7 comes on channel 1, on with players_in_play
   sent. */
uint32_t game_linked_b_slave_wait_hello(uint32_t spawn_ring)
{
	uint32_t ring = spawn_ring;

	cycles(18);
	channel_pump(ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t t2 = link_ch1_byte;
		cycles((t2 != 7u) ? 42 : 40);
		if (t2 == 7u)
		{
			game_step_c += 2u;
			link_tx_byte = players_in_play;
			link_tx_full = 1u;
			cycles(52);
		}
	}
	cycles(16);
	return ring;
}

/* SLAVE_TAKE_SETTINGS: with the channels pumped, the master's byte on channel 1: the slot pair bits (its low
   two) and the settings (the next two); on. 'board_settings' the settings taken, handed back in its low byte (the
   original's D1). */
void game_linked_b_slave_take_settings(uint32_t &board_settings, uint32_t &last_ring)
{
	cycles(18);
	channel_pump(last_ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		cycles(16);
		return;
	}
	link_ch1_full = 0u;
	game_step_c += 2u;
	const uint8_t master_byte = link_ch1_byte;
	slot_pair_bits(0) = (slot_pair_bits(0) & 0xFFFFFFu) | ((master_byte & 3u & 0xFFu) << 24u);
	const uint8_t settings_bits = (master_byte & 0xCu) >> 2;
	linked_settings(0) = settings_bits;
	cycles(118);
	set_low_byte(board_settings, settings_bits);
}

/* SLAVE_TAKE_BACKGROUND: with the channels pumped, the master's byte on channel 1: the ladder's background
   (bits 0x9F); on with this board's two characters sent (a nibble each). */
uint32_t game_linked_b_slave_take_background(uint32_t spawn_ring)
{
	uint32_t ring = spawn_ring;

	cycles(18);
	channel_pump(ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		cycles(16);
		return ring;
	}
	game_step_c += 2u;
	link_ch1_full = 0u;
	const uint16_t background_byte = link_ch1_byte & 0x9Fu;
	cycles(70);
	ladder_background_set(background_byte);
	link_tx_byte = ((uint32_t)players[1]->character << 4) | players[0]->character;
	link_tx_full = 1u;
	cycles(82);
	return ring;
}

/* SLAVE_TAKE_CHARACTERS: with the channels pumped, the master's byte on channel 1: the slot source's
   character (low nibble) and the first linked character (high); on. 'high_slot' the first linked character, handed
   back in its low byte (the original's D1). */
void game_linked_b_slave_take_characters(uint32_t &high_slot, uint32_t &last_ring)
{
	uint8_t slot_one = (uint8_t)high_slot;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t master_byte = link_ch1_byte;
		slot_source_a(0) = (slot_source_a(0) & 0xFFFFFFu) | ((master_byte & 0xFu & 0xFFu) << 24u);
		slot_one = master_byte >> 4;
		linked_characters(0) = slot_one;
		game_step_c += 2u;
		cycles(94);
	}
	cycles(16);
	set_low_byte(high_slot, slot_one);
}

/* SLAVE_TAKE_CHARACTERS_2: with the channels pumped, the master's byte on channel 1: the two players'
   characters (a nibble each); on with the board's id sent. 'high_slot' player 2's character, handed back in its low
   byte (the original's D1). */
void game_linked_b_slave_take_characters_2(uint32_t &high_slot, uint32_t &last_ring)
{
	cycles(18);
	channel_pump(last_ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		cycles(16);
		return;
	}
	const uint8_t master_byte = link_ch1_byte;
	link_ch1_full = 0u;
	linked_characters(1) = master_byte & 0xFu;
	const uint8_t high_char = master_byte >> 4;
	linked_characters(2) = high_char;
	players[0]->character = linked_characters(1);
	players[1]->character = linked_characters(2);
	game_step_c += 2u;
	link_tx_byte = link_board_id;
	link_tx_full = 1u;
	cycles(186);
	set_low_byte(high_slot, high_char);
}

/* SLAVE_FINISH: with the channels pumped, once the master's 8 comes on channel 1, on to RUN_MATCH. */
uint32_t game_linked_b_slave_finish(uint32_t spawn_ring)
{
	uint32_t ring = spawn_ring;

	cycles(18);
	channel_pump(ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t t2 = link_ch1_byte;
		cycles((t2 != 8u) ? 42 : 40);
		if (t2 != 8u)
		{
			cycles(16);
			return ring;
		}
		scene_substep += 2u;
		curr_gamestate = 0u;
		game_step_b = 0u;
		game_step_c = 0u;
		cycles(80);
		return ring;
	}
	cycles(16);
	return ring;
}

/* As linked_plane_b_redraw_by_side, for the other linked game. 'redraw_scratch' the plane redraw's column scratch
   (the original's D1). 'redraw_run' the plane redraw's last run (the original's D3). 'columns_left' the plane
   redraw's columns left (the original's D4). */
void linked_b_plane_b_redraw_by_side(uint32_t &redraw_scratch, uint32_t &redraw_run, uint32_t &columns_left)
{
	redraw_run = 0; columns_left = 0;
	const uint32_t camera = 0xFFFF8F4Eu;
	stage_cam_x1 = ((uint32_t)link_board_id << 8) * 2u + 0x40u;
	stage_cam_y1 = ((uint32_t)players_in_play << 8) + 0x400u;
	cycles(140);
	plane_b_redraw(pointer_to(camera), redraw_scratch, redraw_run, columns_left);
}

/* As linked_select_step, for the other linked game. 'reply' the select state, or the answer another board's step
   hands back (the original's D0). 'jump_entry' the credits' work word, then the select-state table's entry (the
   original's D1). 'third' the credits and joins' third word (the plane redraw's run) (the original's D3). 'scratch'
   the joins' redraw columns left, handed back in its low word (the original's D4). 'link_ring' the link ring's
   pointer the steps keep (the original's A4). */
void linked_b_select_step(uint32_t &reply, uint32_t &jump_entry, uint32_t &sound_pan, uint32_t &third, uint32_t &scratch, uint32_t &link_ring)
{
	uint32_t join_scratch = scratch;

	const uint8_t t1 = link_board_id;
	cycles((t1 == 0u) ? 22 : 24);
	if (t1 != 0u)
	{
		cycles(18);
		linked_b_credit_join_step(jump_entry, sound_pan, third, join_scratch, link_ring);
		const uint8_t state = linked_select_state;
		set_low_word(jump_entry, linked_b_select_step_table[state / 2u]);
		cycles(44);
		switch (state)
		{
		case SELECT_ANSWER:
			reply = linked_b_select_answer(link_ring);
			set_low_word(scratch, join_scratch);
			return;
		case SELECT_CONFIRM_WAIT:
			reply = linked_b_select_confirm_wait(link_ring);
			set_low_word(scratch, join_scratch);
			return;
		default:
			invalid_jump(linked_b_select_step_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	cycles(18);
	linked_b_credit_join_step(jump_entry, sound_pan, third, join_scratch, link_ring);
	const uint8_t t2 = players[0]->select_locked & players[1]->select_locked;
	cycles((t2 == 0u) ? 34 : 32);
	if (t2 != 0u)
	{
		linked_select_ready_bits |= 1u;
		cycles(20);
	}
	reply = linked_select_state;
	set_low_word(jump_entry, linked_b_select_step_p_d0_table[reply / 2u]);
	cycles(44);
	switch (reply)
	{
	case SELECT_POLL:
		linked_b_select_poll();
		set_low_word(scratch, join_scratch);
		return;
	case SELECT_GATHER:
		reply = linked_b_select_gather(link_ring);
		set_low_word(scratch, join_scratch);
		return;
	case SELECT_CONFIRM:
		reply = linked_b_select_confirm(link_ring);
		set_low_word(scratch, join_scratch);
		return;
	default:
		invalid_jump(linked_b_select_step_p_d0_table_ADDRESS + (int16_t)jump_entry);
	}
}

/* SELECT_ANSWER (the other boards): with the channels pumped, the master's byte on channel 1: 0xFC ends the
   select (answered 0xFA with joins, else 0x11 and the time up); any other is the timer's count, answered with
   the join bits (0x10 with none, 0x12 with both players locked). 'reply' the master's byte, then the reply posted
   (the original's D0). 'link_ring' the link channel ring the pump read last (the original's A4). */
uint32_t linked_b_select_answer(uint32_t &link_ring)
{
	cycles(18);
	uint32_t reply = channel_pump(link_ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		cycles(16);
		return reply;
	}
	link_ch1_full = 0u;
	reply = link_ch1_byte;
	cycles((reply == 0xFCu) ? 46 : 44);
	if (reply == 0xFCu)
	{
		linked_select_state += 2u;
		curr_gamestate_timer &= 0xFFu;
		reply = 0xFAu;
		const uint8_t join_bits = linked_select_join_bits;
		linked_select_join_bits = 0u;
		cycles((join_bits != 0u) ? 82 : 80);
		if (join_bits == 0u)
		{
			reply = 0x11u;
			linked_select_time_up = 1u;
			cycles(24);
		}
		link_tx_byte = reply;
		link_tx_full = 1u;
		cycles(44);
		return reply;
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
	const uint8_t t2 = players[0]->select_locked & players[1]->select_locked;
	cycles((t2 == 0u) ? 34 : 32);
	if (t2 != 0u)
	{
		reply = 0x12u;
		cycles(8);
	}
	link_tx_byte = reply;
	link_tx_full = 1u;
	cycles(28);
	cycles(16);
	return reply;
}

/* SELECT_CONFIRM_WAIT (the other boards): with the channels pumped, the master's byte on channel 1: 0xFE is
   the select's time up; any other goes back to SELECT_ANSWER. 'pump_level' the interrupt level the pump leaves (the
   original's D0). 'link_ring' the link channel ring the pump read last (the original's A4). */
uint32_t linked_b_select_confirm_wait(uint32_t &link_ring)
{
	cycles(18);
	const uint32_t pump_level = channel_pump(link_ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		cycles(16);
		return pump_level;
	}
	link_ch1_full = 0u;
	const uint8_t t2 = link_ch1_byte;
	cycles((t2 != 0xFEu) ? 42 : 40);
	if (t2 != 0xFEu)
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

/* SELECT_POLL (the master): once the select's frame has ended, the answers cleared and the timer's count
   posted (SELECT_GATHER), or 0xFC at the time up (SELECT_CONFIRM). */
void linked_b_select_poll(void)
{
	const uint8_t t1 = linked_select_ended;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		cycles(16);
		return;
	}
	linked_select_ended = 0u;
	linked_select_nak_bits = 0u;
	linked_select_answer_bits = 0u;
	uint8_t command = (uint8_t)(curr_gamestate_timer >> 8u);
	const uint8_t t2 = linked_select_time_up;
	cycles((t2 == 0u) ? 82 : 80);
	if (t2 == 0u)
	{
		linked_select_state += 2u;
		cycles(26);
		net_link_post(command);
		return;
	}
	linked_select_state += 4u;
	command = 0xFCu;
	cycles(34);
	net_link_post(command);
}

/* SELECT_GATHER (the master): with the channels pumped, the other board's answer on channel 2 (0x12: ready,
   0x10: not, others: failed); with both boards ready, the time up and 0xFC posted (SELECT_CONFIRM); otherwise
   back to SELECT_POLL. 'command' the pump's level, then the byte posted on the link (the original's D0). 'link_ring'
   the link channel ring the pump read last (the original's A4). */
uint32_t linked_b_select_gather(uint32_t &link_ring)
{
	cycles(18);
	uint32_t command = channel_pump(link_ring);
	const uint8_t t1 = linked_select_answer_bits;
	cycles((t1 & 2u) != 0u ? 26 : 24);
	if ((t1 & 2u) == 0u)
	{
		const uint8_t t2 = link_ch2_full;
		cycles((t2 == 0u) ? 22 : 20);
		if (t2 != 0u)
		{
			link_ch2_full = 0u;
			linked_select_answer_bits |= 2u;
			const uint8_t t3 = link_ch2_byte;
			cycles((t3 != 0x12u) ? 62 : 60);
			if (t3 != 0x12u)
			{
				const uint8_t t4 = link_ch2_byte;
				cycles((t4 == 0x10u) ? 26 : 24);
				if (t4 != 0x10u)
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
	const uint8_t t5 = linked_select_answer_bits;
	cycles((t5 == 0u) ? 22 : 20);
	if (t5 != 0u)
	{
		const uint8_t t6 = linked_select_ready_bits;
		cycles((t6 != 3u) ? 26 : 24);
		if (t6 == 3u)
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

/* SELECT_CONFIRM (the master): with the channels pumped, the other board's answer on channel 2 (0x11 agrees);
   with no refusal the time up and 0xFE posted; else back to SELECT_POLL, failed, 0 posted. 'command' the pump's
   level, then the byte posted on the link (the original's D0). 'link_ring' the link channel ring the pump read last
   (the original's A4). */
uint32_t linked_b_select_confirm(uint32_t &link_ring)
{
	cycles(18);
	uint32_t command = channel_pump(link_ring);
	const uint8_t t1 = linked_select_answer_bits;
	cycles((t1 & 1u) != 0u ? 26 : 24);
	if ((t1 & 1u) == 0u)
	{
		const uint8_t t2 = link_ch2_full;
		cycles((t2 == 0u) ? 22 : 20);
		if (t2 != 0u)
		{
			link_ch2_full = 0u;
			const uint8_t t3 = link_ch2_byte;
			cycles((t3 == 0x11u) ? 42 : 40);
			if (t3 != 0x11u)
			{
				linked_select_nak_bits |= 1u;
				cycles(20);
			}
			linked_select_answer_bits |= 1u;
			cycles(20);
		}
	}
	const uint8_t t4 = linked_select_answer_bits;
	cycles((t4 == 0u) ? 22 : 20);
	if (t4 == 0u)
	{
		cycles(16);
		return command;
	}
	const uint8_t t5 = linked_select_nak_bits;
	cycles((t5 != 0u) ? 22 : 20);
	if (t5 == 0u)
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

/* As linked_select_timer_step, for the other linked game. 'step_ended' the caller's word, set to 1 at a step's end
   (the original's D1). */
uint32_t linked_b_select_timer_step(uint32_t step_ended)
{
	uint32_t ended = step_ended;
	bool zero = false, negative = false, overflow = false, carry = false, extend = false;
	uint8_t steps = 0;

	const uint8_t t1 = link_board_id;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		cycles(16);
		return ended;
	}
	const uint8_t t2 = linked_select_time_up;
	cycles((t2 != 0u) ? 22 : 20);
	if (t2 != 0u)
	{
		cycles(16);
		return ended;
	}
	const uint8_t t3 = (uint8_t)curr_gamestate_timer;
	curr_gamestate_timer = (curr_gamestate_timer & 0xFF00u) | (t3 - 1u & 0xFFu);
	cycles((t3 != 1u) ? 26 : 24);
	if (t3 != 1u)
	{
		cycles(16);
		return ended;
	}
	linked_select_ended = 1u;
	const uint8_t t4 = linked_select_failed;
	cycles((t4 == 0u) ? 38 : 36);
	if (t4 == 0u)
	{
		curr_gamestate_timer = (curr_gamestate_timer & 0xFF00u) | 0x4Eu;
		ended = 1u;
		steps = (uint8_t)(curr_gamestate_timer >> 8u);
		extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
		carry = m68k_sbcd_cy(steps, 1u, extend);
		steps = m68k_sbcd(steps, 1u, extend);
		cycles(carry ? 68 : 66);
		if (carry)
		{
			curr_gamestate_timer = 0u;
			linked_select_time_up = 1u;
			cycles(48);
			return ended;
		}
		curr_gamestate_timer = (curr_gamestate_timer & 0xFFu) | ((steps & 0xFFu) << 8u);
		cycles(12);
		cycles(16);
		return ended;
	}
	linked_select_failed = 0u;
	curr_gamestate_timer = 0x94Eu;
	cycles(42);
	cycles(16);
	return ended;
}

/* As linked_credit_join_step, for the other linked game. 'sound_id' the join sound's id, then the plane redraw's
   scratch (the original's D1). 'redraw_run' the sound's third word and the plane redraw's last run (the original's
   D3). 'columns_left' the plane redraw's columns left, handed back in its low word (the original's D4). */
void linked_b_credit_join_step(uint32_t &sound_id, uint32_t &sound_pan, uint32_t &redraw_run, uint32_t &columns_left, uint32_t &kept_pointer)
{
	uint32_t columns = 0;

	const uint8_t t1 = linked_select_time_up;
	cycles((t1 != 0u) ? 22 : 24);
	if (t1 == 0u)
	{
		uint8_t joined = 0u;
		const uint8_t t2 = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u) & 0x30u;
		const uint8_t pressed = t2;
		cycles((t2 == 0u) ? 50 : 52);
		if (t2 != 0u)
		{
			const uint32_t credits_1 = 0xFFFF82E9u;
			uint32_t credits_2 = 0xFFFF834Bu;
			const uint8_t t3 = separate_credits;
			cycles((t3 != 0u) ? 38 : 36);
			if (t3 == 0u)
			{
				credits_2 = 0xFFFF82E9u;
				cycles(8);
			}
			const uint8_t t4 = players_in_play;
			cycles((t4 & 1u) != 0u ? 26 : 24);
			if ((t4 & 1u) == 0u)
			{
				cycles((pressed & 0x10u) == 0u ? 20 : 18);
				if ((pressed & 0x10u) != 0u)
				{
					const uint32_t counter = credits_1;
					cycles(22);
					const bool zero = linked_b_credit_join_step_bcd_counter_decrement(counter);
					cycles(zero ? 10 : 8);
					if (!zero)
					{
						players_in_play |= 1u;
						players[0]->linked_slot = 0u;
						players[0]->character = CHAR_RYU;
						players[0]->colour = link_board_id * 2u;
						players[0]->human_controlled = 1u;
						players[0]->formerly_human = 0u;
						players[1]->session_arm = 2u;    /* (player 2's, as the original has it) */
						players[0]->session_hold = 2u;
						joined |= 1u;
						coin_outputs &= ~4u;
						cycles(184);
					}
				}
			}
			const uint8_t t5 = players_in_play;
			cycles((t5 & 2u) != 0u ? 26 : 24);
			if ((t5 & 2u) == 0u)
			{
				cycles((pressed & 0x20u) == 0u ? 20 : 18);
				if ((pressed & 0x20u) != 0u)
				{
					const uint32_t counter = credits_2;
					cycles(22);
					const bool zero = linked_b_credit_join_step_bcd_counter_decrement(counter);
					cycles(zero ? 10 : 8);
					if (!zero)
					{
						linked_join_frames = 4u;
						players_in_play |= 2u;
						players[1]->linked_slot = 0u;
						players[1]->character = CHAR_KEN;
						players[1]->colour = link_board_id * 2u + 1u;
						players[1]->human_controlled = 1u;
						players[1]->formerly_human = 0u;
						players[1]->session_arm = 4u;
						players[1]->session_hold = 2u;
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
			const uint8_t t6 = link_board_id;
			cycles((t6 != 0u) ? 38 : 36);
			if (t6 == 0u)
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
				linked_b_plane_b_redraw_by_side(sound_id, redraw_run, columns);
				set_low_word(columns_left, columns);
				return;
			}
			cycles((joined & 1u) == 0u ? 20 : 18);
			if ((joined & 1u) == 0u)
			{
				cycles(18);
				sound_req_centred(sound_id, sound_pan, redraw_run, kept_pointer);
				cycles(10);
				linked_b_plane_b_redraw_by_side(sound_id, redraw_run, columns);
				set_low_word(columns_left, columns);
				return;
			}
			cycles(18);
			sound_req_pan_fixed(sound_id, sound_pan, redraw_run, kept_pointer);
			cycles(10);
			linked_b_plane_b_redraw_by_side(sound_id, redraw_run, columns);
			set_low_word(columns_left, columns);
			return;
		}
	}
	cycles(16);
}

/* A copy of bcd_counter_decrement (the same C, at its own addresses), reached from
   linked_b_credit_join_step only. 'counter' the BCD credit count's address (the original's A2). */
bool linked_b_credit_join_step_bcd_counter_decrement(uint32_t counter)
{
	uint32_t counter_at = counter;
	bool zero = false, negative = false, overflow = false, carry = false, extend = false;

	const uint8_t t1 = free_play;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		zero = false;
		cycles(20);
		return zero;
	}
	uint8_t count = mem_read8(counter_at);
	extend = (((extend << 4) | (negative << 3) | (zero << 2) | (overflow << 1) | carry) & 0xEFu) >> 4;
	carry = m68k_sbcd_cy(count, 1u, extend);
	count = m68k_sbcd(count, 1u, extend);
	cycles(carry ? 48 : 46);
	if (carry)
	{
		zero = true;
		cycles(20);
		return zero;
	}
	mem_write8(counter_at, count);
	cycles(8);
	zero = false;
	cycles(20);
	return zero;
}

/* A copy of character_to_cursor_map (the same C, at its own addresses), reached from
   select_linked_b_cursor_move_step only. 'char_word' the player's sign-extended character (the original's D0).
   'cursor_cell' the cursor's place for the character (the original's D3). */
void linked_b_cursor_move_step_character_to_cursor_map(ram_ptr<struct player> player, uint32_t &char_word, uint32_t &cursor_cell)
{
	const uint16_t character = (uint16_t)(int8_t)player->character;
	const uint8_t place = linked_b_cursor_move_step_character_to_cursor_map_data[(int16_t)character];
	cycles(46);
	set_low_word(char_word, character);
	set_low_byte(cursor_cell, place);
}

/* As linked_cursor_step_across, for the other linked game. 'pressed' the presses (bit 1 right, bit 2 left) (the
   original's D6). 'cleared_word' cleared (the original's D1). 'cursor_cell' the cursor's place, moved (the
   original's D3). */
uint32_t linked_b_cursor_step_across(uint8_t pressed, uint32_t &cursor_cell)
{
	uint8_t place = (uint8_t)cursor_cell;

	const uint32_t cleared_word = 0u;
	cycles((pressed & 1u) != 0u ? 24 : 22);
	if ((pressed & 1u) != 0u)
	{
		cycles((uint8_t)place == 3u ? 18 : 16);
		if ((uint8_t)place == 3u)
		{
			const uint8_t wrapped = 0u;
			cycles(24);
			set_low_byte(cursor_cell, wrapped);
			return cleared_word;
		}
		cycles((uint8_t)place == 9u ? 18 : 16);
		if ((uint8_t)place == 9u)
		{
			const uint8_t wrapped = 4u;
			cycles(24);
			set_low_byte(cursor_cell, wrapped);
			return cleared_word;
		}
		cycles((uint8_t)place == 0xFu ? 18 : 16);
		if ((uint8_t)place == 0xFu)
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
	cycles((uint8_t)place == 0u ? 14 : 12);
	if ((uint8_t)place == 0u)
	{
		const uint8_t wrapped = 3u;
		cycles(24);
		set_low_byte(cursor_cell, wrapped);
		return cleared_word;
	}
	cycles((uint8_t)place == 4u ? 18 : 16);
	if ((uint8_t)place == 4u)
	{
		const uint8_t wrapped = 9u;
		cycles(24);
		set_low_byte(cursor_cell, wrapped);
		return cleared_word;
	}
	cycles((uint8_t)place == 0xAu ? 18 : 16);
	if ((uint8_t)place == 0xAu)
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

/* As linked_cursor_step_vertical, for the other linked game. 'place' the cursor's place (the original's D3).
   'pressed' the presses (8 up, 4 down) (the original's D6). */
uint32_t linked_b_cursor_step_vertical(uint32_t place, uint8_t pressed)
{
	uint32_t cursor_place = place;

	cycles((pressed & 8u) != 0u ? 20 : 18);
	if ((pressed & 8u) != 0u)
	{
		cycles((uint8_t)cursor_place < 4u ? 18 : 16);
		if ((uint8_t)cursor_place >= 4u)
		{
			cycles((uint8_t)cursor_place == 9u ? 18 : 16);
			if ((uint8_t)cursor_place != 9u)
			{
				cycles((uint8_t)cursor_place == 4u ? 18 : 16);
				if ((uint8_t)cursor_place != 4u)
				{
					uint8_t step = 0xFAu;
					cycles((uint8_t)cursor_place >= 0xAu ? 26 : 24);
					if ((uint8_t)cursor_place < 0xAu)
					{
						step = 0xFBu;
						cycles(8);
					}
					set_low_byte(cursor_place, cursor_place + step);
					cycles(4);
				}
			}
		}
		cycles(16);
		return cursor_place;
	}
	cycles((pressed & 4u) != 0u ? 20 : 18);
	if ((pressed & 4u) == 0u)
	{
		cycles(16);
		return cursor_place;
	}
	cycles((uint8_t)cursor_place >= 0xAu ? 18 : 16);
	if ((uint8_t)cursor_place >= 0xAu)
	{
		cycles(16);
		return cursor_place;
	}
	uint8_t step = 5u;
	cycles((uint8_t)cursor_place < 4u ? 26 : 24);
	if ((uint8_t)cursor_place >= 4u)
	{
		step = 6u;
		cycles(8);
	}
	set_low_byte(cursor_place, cursor_place + step);
	cycles(20);
	return cursor_place;
}

/* As linked_select_sound, for the other linked game. 'sound_id' the sound's id (0x43) in its low word (the
   original's D1). */
void linked_b_select_sound(uint32_t sound_id, ram_ptr<struct player> player, uint32_t &sound_pan, uint32_t &third)
{
	set_low_word(sound_id, 0x43u);
	const uint8_t index = player->index;
	cycles((index == 0u) ? 46 : 44);
	if (index == 0u)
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

/* As linked_slot_choices_refresh, for the other linked game. 'rng_taps' the random generator's taps left (the
   original's D1). */
void linked_b_slot_choices_refresh(uint32_t &rng_taps)
{
	uint16_t t3 = 0;

	uint32_t in_play = 0xFFFF8357u;
	uint32_t slots = 0xFFFF835Bu;
	uint16_t count = 1u;
	cycles(24);
	do
	{
		const uint8_t t1 = mem_read8(in_play);
		cycles((t1 & 1u) != 0u ? 22 : 20);
		if ((t1 & 1u) == 0u)
		{
			uint32_t character = mem_read8(slots);
			mem_write8(slots, 0xFFu);
			cycles(42);
			linked_b_slot_choice_random(character, rng_taps);
			mem_write8(slots, character);
			cycles(12);
		}
		const uint8_t t2 = mem_read8(in_play);
		cycles((t2 & 2u) != 0u ? 22 : 20);
		if ((t2 & 2u) == 0u)
		{
			uint32_t character = mem_read8(slots + 1u);
			mem_write8(slots + 1u, 0xFFu);
			cycles(46);
			linked_b_slot_choice_random(character, rng_taps);
			mem_write8(slots + 1u, character);
			cycles(12);
		}
		slots += 2u;
		t3 = count - 1u;
		count = t3;
		in_play++;
		cycles((t3 != 0xFFFFu) ? 26 : 30);
	} while (t3 != 0xFFFFu);
	cycles(16);
}

/* As linked_slot_choice_random, for the other linked game. 'character' the character, redrawn until free (the
   original's D0). 'rng_taps' the random generator's taps left (the original's D1). */
void linked_b_slot_choice_random(uint32_t &character, uint32_t &rng_taps)
{
	bool zero = false;

	for (;;)
	{
		uint32_t slot = 0xFFFF835Bu;
		uint16_t count = 3u;
		cycles(16);
		for (;;)
		{
			const uint8_t t1 = mem_read8(slot);
			slot++;
			cycles((character != t1) ? 18 : 16);
			if (character == t1)
				break;
			const uint16_t t2 = count - 1u;
			count = t2;
			cycles((t2 != 0xFFFFu) ? 10 : 14);
			if (t2 != 0xFFFFu)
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

/* Sends the round's winner over the link (the master's mailbox 0xFFE371, the others' 0xFFE37D) and
   counts it (0xFF8CC2 or 0xFF8CC4). */
void linked_b_round_winner_send(void)
{
	const uint8_t winner = round_winner;
	const uint8_t t1 = link_board_id;
	cycles((t1 == 0u) ? 34 : 32);
	if (t1 == 0u)
	{
		link_tx_1_byte = winner;
		link_tx_1_full = 1u;
		const uint32_t counters_at = 0xFFFF8CC2u;
		cycles(36);
		net_slot_counters_inc(winner, counters_at);
		return;
	}
	link_tx_byte = winner;
	link_tx_full = 1u;
	const uint32_t counters_at = 0xFFFF8CC4u;
	cycles(46);
	net_slot_counters_inc(winner, counters_at);
}

/* Counts a received slot's byte up and the one four on. 'winner' the round's winner byte (negative: none; bit 0
   clear the second counter) (the original's D0). 'counters' the counters' address (0xFF8CC2 or 0xFF8CC4) (the
   original's A0). */
void net_slot_counters_inc(uint8_t winner, uint32_t counters)
{
	uint32_t counter_at = counters;
	cycles((int8_t)winner < 0 ? 14 : 12);
	if ((int8_t)winner < 0)
	{
		cycles(16);
		return;
	}
	cycles((winner & 1u) != 0u ? 20 : 18);
	if ((winner & 1u) == 0u)
	{
		counter_at++;
		cycles(8);
	}
	mem_write8(counter_at, mem_read8(counter_at) + 1u);
	mem_write8(counter_at + 4u, mem_read8(counter_at + 4u) + 1u);
	cycles(32);
	cycles(16);
}

/* Drains the link board's 0xFFE377 slot once 0xFFE37E (or 0xFFE376 with no board in use) is set, handing
   it to 0xFF8CC2/0xFF8CC4 while 0xFF8D6B is under 3. */
uint32_t net_slot_receive_step(uint32_t cleared_end)
{
	uint32_t ring = cleared_end;

	const uint8_t t1 = linked_counts_taken;
	cycles((t1 == 3u) ? 26 : 24);
	if (t1 == 3u)
	{
		cycles(16);
		return ring;
	}
	const uint8_t t2 = link_board_id;
	cycles((t2 != 0u) ? 22 : 20);
	if (t2 != 0u)
	{
		cycles(18);
		channel_pump(ring);
		const uint8_t t3 = link_ch1_full;
		cycles((t3 == 0u) ? 22 : 20);
		if (t3 == 0u)
		{
			cycles(16);
			return ring;
		}
		const uint8_t winner = link_ch2_byte;
		link_ch1_full = 0u;
		linked_counts_taken++;
		const uint32_t counters_at = 0xFFFF8CC2u;
		cycles(74);
		net_slot_counters_inc(winner, counters_at);
		return ring;
	}
	cycles(18);
	channel_pump(ring);
	const uint8_t t4 = link_ch2_full;
	cycles((t4 == 0u) ? 22 : 20);
	if (t4 == 0u)
	{
		cycles(16);
		return ring;
	}
	const uint8_t winner = link_ch2_byte;
	link_ch2_full = 0u;
	linked_counts_taken++;
	const uint32_t counters_at = 0xFFFF8CC4u;
	cycles(62);
	net_slot_counters_inc(winner, counters_at);
	return ring;
}

/* OVER_LADDER: the other cabinet's counts, then by game_step_c (the table 0x014880) the worker's spawn and
   its wait. 'spawn_arg' the table's entry, then the worker task's argument (the original's D1). 'cleared_end' the
   pointer the slot receive step keeps (the original's A4). */
void game_linked_b_over_ladder(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &cleared_end)
{
	cycles(20);
	cleared_end = net_slot_receive_step(cleared_end);
	const uint16_t part = game_step_c;
	set_low_word(spawn_arg, game_linked_b_over_ladder_table[(int16_t)part / 2]);
	cycles(40);
	switch (part)
	{
	case WORKER_SPAWN:
		spawn_offset = game_linked_b_scene_spawn_36_step_worker(spawn_arg, spawn_entry);
		return;
	case WORKER_WAIT:
		game_linked_b_over_ladder_wait(spawn_arg, spawn_offset, cleared_end);
		return;
	default:
		invalid_jump(game_linked_b_over_ladder_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* A copy of spawn_36_step_worker (the same C, at its own addresses), reached from
   game_linked_b_over_ladder only. 'spawn_arg' the task's argument, handed back (the original's D1). 'spawn_offset'
   the task table offset task_spawn_when_free leaves (the original's D2). 'spawn_entry' the task entry
   task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t game_linked_b_scene_spawn_36_step_worker(uint32_t &spawn_arg, uint32_t &spawn_entry)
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

/* WORKER_WAIT in OVER_LADDER: once the worker has ended, on with the world reset, the setup at 0x76BC filled
   and the next stage by the ladder; after the last (stage 0x20) to RUN_END. */
void game_linked_b_over_ladder_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	const uint16_t t1 = worker_done;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		game_step_b += 2u;
		game_step_c = 0u;
		cycles(50);
		world_reset(ignored, cleared_end);
		cycles(18);
		fill_setup76_bc(fill_tile, fill_attr);
		cycles(18);
		ladder_walk_and_stage();
		const uint16_t t2 = stage_number;
		cycles((t2 != 0x20u) ? 26 : 24);
		if (t2 == 0x20u)
		{
			scene_substep += 2u;
			curr_gamestate = 0u;
			game_step_b = 0u;
			cycles(48);
		}
	}
	cycles(16);
}

/* OVER_SCREEN: its part by game_step_c (the table 0x0148E6); then the class-8 objects, the hit overlay and
   the sprites. 'step_word' the match-over step in its low word, handed on (the original's D0). 'work' the part's
   work word, left as the screen table's entry or what its part leaves (the original's D1). 'attributes' the sprite
   pass's attribute word (the original's D2). 'tile_count' the sprite pass's tile count (the original's D3).
   'scratch' the sprite pass's work word (the original's D4). 'queue_stack' the slot receive's pointer, then the
   sprite pass's queue pointer (the original's A4). */
void game_linked_b_over_screen(uint32_t step_word, uint32_t &work, uint32_t &attributes, uint32_t &tile_count, uint32_t &scratch, uint32_t &queue_stack)
{
	uint32_t jump_entry = work;

	uint32_t part_word = step_word;
	set_low_word(part_word, game_step_c);
	set_low_word(jump_entry, game_linked_b_over_screen_table[(int16_t)part_word / 2]);
	cycles(48);
	switch ((uint32_t)(int16_t)part_word)
	{
	case SCREEN_SETUP:
		game_linked_b_over_screen_setup(part_word, jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case SCREEN_SEND_WINNER:
		queue_stack = game_linked_b_over_screen_send_winner(queue_stack);
		break;
	case SCREEN_COUNTS:
		game_linked_b_over_screen_counts(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case SCREEN_COUNTS_WAIT:
		jump_entry = game_linked_b_over_screen_counts_wait(attributes, tile_count, scratch, queue_stack);
		break;
	case SCREEN_SLOTS:
		game_linked_b_over_screen_slots(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case SCREEN_SCORES:
		game_linked_b_over_screen_scores(jump_entry, attributes, tile_count, scratch, queue_stack);
		break;
	case SCREEN_HOLD:
		game_linked_b_over_screen_hold(jump_entry, attributes, tile_count, scratch);
		break;
	default:
		invalid_jump(game_linked_b_over_screen_table_ADDRESS + (int16_t)jump_entry);
	}
	cycles(20);
	overlay_announce_obj8(jump_entry, attributes, tile_count, scratch, queue_stack);
	cycles(20);
	strike_pass(jump_entry, attributes, tile_count, scratch, queue_stack);
	cycles(12);
	work = jump_entry;
	overlay_announce_sprite_pass(work, attributes, tile_count, scratch, queue_stack);
}

/* SCREEN_SETUP: the screen after the match: the world reset, the sound command, 30 frames on the timer, the
   layers, the scene 0x1E's tiles and palettes, the back plane for the slot, the winners' portraits, the stage
   objects 0x40, sound 0x36 and the task 2 (argument 1) once free. 'step_word' the step in its low word, handed to
   the stage's tile load (the original's D0). 'work' cleared, the plane redraw's and portraits' word, then the
   sound's id and task's argument (the original's D1). 'sound_pan' the portraits' and the sound requests' second word
   (the original's D2). 'kept_third' the sound requests' and the portraits' third word (the original's D3). 'scratch'
   cleared, then what the portraits' blit leaves (the original's D4). 'cleared_end' the pointer the world reset,
   sound requests and stage objects leave (the original's A4). */
void game_linked_b_over_screen_setup(uint32_t step_word, uint32_t &work, uint32_t &sound_pan, uint32_t &kept_third, uint32_t &scratch, uint32_t &cleared_end)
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
	cycles(20);
	linked_palettes_load();
	cycles(20);
	palette_pair_brighten_load();
	cycles(20);
	scroll_tiles_scene_layer_a(ignored);
	cycles(20);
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

/* SCREEN_SEND_WINNER: the other cabinet's counts; after the timer's frames, on with the round's winner sent.
   'cleared_end' the pointer the slot receive step keeps (the original's A4). */
uint32_t game_linked_b_over_screen_send_winner(uint32_t cleared_end)
{
	cycles(18);
	cleared_end = net_slot_receive_step(cleared_end);
	const uint16_t t1 = game_timer_b;
	game_timer_b = t1 - 1u;
	cycles((t1 != 1u) ? 26 : 24);
	if (t1 != 1u)
	{
		cycles(16);
		return cleared_end;
	}
	game_step_c += 2u;
	cycles(26);
	linked_b_round_winner_send();
	return cleared_end;
}

/* SCREEN_COUNTS: the other cabinet's counts; with all three taken the next round's start at once; otherwise
   on, the winner kept, the side pages cleared, the linked game's no-damage flag, both players' portraits and
   palettes, and the players placed. 'fill_count' the graphics RAM fill's and the palette merge's count (the
   original's D1). 'kept_third' a player's portrait, then the sound request's third word (the original's D3).
   'push_depth' the portrait loads' last character, handed back in its low word (the original's D4). 'cleared_end'
   the pointer the slot receive step keeps (the original's A4). */
void game_linked_b_over_screen_counts(uint32_t &fill_count, uint32_t &count, uint32_t &kept_third, uint32_t &push_depth, uint32_t &cleared_end)
{
	uint16_t depth_in = (uint16_t)push_depth;

	cycles(18);
	cleared_end = net_slot_receive_step(cleared_end);
	const uint8_t t1 = linked_counts_taken;
	cycles((t1 == 3u) ? 26 : 24);
	if (t1 == 3u)
	{
		linked_b_round_start(fill_count, count, kept_third, cleared_end);
		set_low_word(push_depth, depth_in);
		return;
	}
	game_step_c += 2u;
	scene_cue = 1u;
	round_winner_kept = round_winner;
	round_winner = 0u;
	cycles(88);
	gfxram_900800_words_set_4000();
	cycles(20);
	fill_count = gfxram_900a00_words_set_4000(fill_count);
	linked_no_damage = 1u;
	uint8_t side = 0u;
	kept_third = players[0]->colour;
	uint32_t portrait_char = players[0]->character;
	cycles(68);
	player_colours_merge(side, count, kept_third, portrait_char);
	side = 1u;
	kept_third = players[1]->colour;
	portrait_char = players[1]->character;
	cycles(52);
	player_colours_merge(side, count, kept_third, portrait_char);
	cycles(20);
	fill_count = linked_palette_rows_merge(fill_count);
	cycles(10);
	players_place_on_screen();
	set_low_word(push_depth, portrait_char);
}

/* SCREEN_COUNTS_WAIT: the other cabinet's counts; until all three are taken the players' step and the class-4
   objects, then the next round's start. 'work' the players' and the round start's first work word (the original's
   D1). 'cleared_end' the pointer the slot receive step keeps (the original's A4). */
uint32_t game_linked_b_over_screen_counts_wait(uint32_t &kept_pan, uint32_t &kept_third, uint32_t &push_depth, uint32_t &cleared_end)
{
	uint32_t work = 0;

	cycles(18);
	cleared_end = net_slot_receive_step(cleared_end);
	const uint8_t t1 = linked_counts_taken;
	cycles((t1 != 3u) ? 26 : 24);
	if (t1 != 3u)
	{
		cycles(20);
		work = player_step_driver(kept_pan, kept_third, push_depth, cleared_end);
		cycles(12);
		overlay_announce_obj4(work, kept_pan, kept_third, cleared_end);
		return work;
	}
	linked_b_round_start(work, kept_pan, kept_third, cleared_end);
	return work;
}

/* As linked_round_start, for the other linked game. 'kept_id' the players' clear and the sound's first word, then
   what the palette load leaves (the original's D1). 'cleared_end' the pointer the clear and the sound keep (the
   original's A4). */
void linked_b_round_start(uint32_t &kept_id, uint32_t &kept_pan, uint32_t &kept_third, uint32_t &cleared_end)
{
	game_step_c += 2u;
	game_timer_d = 0u;
	cycles(50);
	players_clear(kept_id, cleared_end);
	round_winner = round_winner_kept;
	const uint16_t sound_id = 0x34u;
	cycles(46);
	sound_req_id(sound_id, kept_id, kept_pan, kept_third, cleared_end);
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
	xfer_records(0) = players[0]->score;
	xfer_record_1 = players[0]->score_b;
	xfer_record_2 = players[1]->score;
	xfer_record_3 = players[1]->score_b;
	cycles(168);
}

/* SCREEN_SLOTS: on, the slots permuted for the next round, the side pages cleared, the VS timer (0x95A), this
   board's two slots' palettes, and the side pages lit for the slots that moved with a player in. 'work' cleared, the
   fill's count, then the board's slot index (the original's D1). 'moved_mask' slot_moved_mask in its low byte,
   handed back (the original's D2). */
void game_linked_b_over_screen_slots(uint32_t &work, uint32_t &moved_mask, uint32_t &moved_bit, uint32_t &slot_index, uint32_t &source_a)
{
	work = 0;

	game_step_c += 2u;
	game_step_d = 0u;
	linked_portraits_drawn = 0u;
	cycles(66);
	permute_select_slots_4(moved_bit, slot_index, source_a);
	cycles(20);
	gfxram_900800_words_set_4000();
	cycles(20);
	work = gfxram_900a00_words_set_4000(work);
	scene_cue = 2u;
	game_timer_b = 0x95Au;
	versus_timer_expired = 0u;
	uint32_t moved_bits = link_board_id;
	moved_bits = (uint8_t)(moved_bits * 2u);
	const uint8_t first_row = slot_permutation(moved_bits);
	set_low_byte(work, slot_permutation(1 + moved_bits));
	cycles(124);
	moved_bits = palette_rows_pair_load(first_row, (uint8_t)work, moved_bits);
	set_low_byte(work, link_board_id);
	set_low_byte(work, work * 2u);
	set_low_byte(moved_bits, slot_moved_mask);
	const uint32_t t1 = shl32(1u, (int)(work & 0x1Fu));
	cycles((moved_bits & t1) == 0u ? 48 : 46);
	if ((moved_bits & t1) != 0u)
	{
		const uint8_t t2 = players_in_play;
		cycles((t2 & 1u) == 0u ? 26 : 24);
		if ((t2 & 1u) != 0u)
		{
			cycles(20);
			work = gfxram_900800_words_or_f000(work);
		}
	}
	const uint32_t t3 = shl32(1u, (int)(work & 0x1Fu));
	cycles((moved_bits & t3) == 0u ? 16 : 14);
	if ((moved_bits & t3) != 0u)
	{
		const uint8_t t4 = players_in_play;
		cycles((t4 & 2u) == 0u ? 26 : 24);
		if ((t4 & 2u) != 0u)
		{
			cycles(12);
			work = gfxram_900a00_words_or_f000(work);
			moved_mask = moved_bits;
			return;
		}
	}
	cycles(16);
	moved_mask = moved_bits;
}

/* SCREEN_SCORES: the scores' transfer (the master stores them once received); the moved portraits until the
   VS timer runs out and the transfer is done, then on with 120 frames on the timer, the VS portraits and the
   side pages lit. 'count' the transfer step's count, then the portraits' and fills' work word (the original's D1).
   'panel_word' the portraits' panel clear's second word (the original's D2). 'panel_third' the portraits' panel
   clear's third word (the original's D3). 'panel_scratch' the portraits' panel clear's fourth word (the original's
   D4). 'last_ring' the link ring's pointer the transfer step keeps (the original's A4). */
void game_linked_b_over_screen_scores(uint32_t &count, uint32_t &panel_word, uint32_t &panel_third, uint32_t &panel_scratch, uint32_t &last_ring)
{
	cycles(18);
	linked_b_scores_xfer_step(count, last_ring);
	const uint8_t t1 = link_board_id;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		const uint8_t t2 = xfer_phase;
		cycles((int8_t)t2 >= 0 ? 22 : 20);
		if ((int8_t)t2 < 0)
		{
			xfer_phase = 1u;
			cycles(34);
			count = linked_b_scores_store();
		}
	}
	cycles(20);
	const bool zero = versus_timer_tick();
	cycles((!zero) ? 10 : 8);
	if (!zero)
		linked_b_portraits_draw_moved(count, panel_word, panel_third, panel_scratch);
	else
	{
		const uint8_t t3 = xfer_phase;
		cycles((t3 != 0u) ? 22 : 20);
		if (t3 != 0u)
			linked_b_portraits_draw_moved(count, panel_word, panel_third, panel_scratch);
		else
		{
			game_step_c += 2u;
			scene_cue = 3u;
			game_timer_b = 0x78u;
			cycles(68);
			versus_portraits_blit(count, panel_word, panel_third, panel_scratch);
			cycles(20);
			count = gfxram_900800_words_or_f000(count);
			cycles(12);
			count = gfxram_900a00_words_or_f000(count);
		}
	}
}

/* As linked_portraits_draw_moved, for the other linked game. 'moved_mask' slot_moved_mask in its low byte, then the
   tile draw's y (the original's D1). 'panel_word' the panel clear's second word (the original's D2). 'panel_third'
   the panel clear's third word (the original's D3). 'panel_scratch' the panel clear's fourth word (the original's
   D4). */
void linked_b_portraits_draw_moved(uint32_t &moved_mask, uint32_t &panel_word, uint32_t &panel_third, uint32_t &panel_scratch)
{
	const uint8_t t1 = linked_portraits_drawn;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		const uint8_t t2 = (uint8_t)(game_timer_b >> 8u);
		cycles((t2 != 7u) ? 26 : 24);
		if (t2 == 7u)
		{
			linked_portraits_drawn = 1u;
			uint8_t slot_side = (uint8_t)(link_board_id * 2u);
			set_low_byte(moved_mask, slot_moved_mask);
			const uint8_t human_controlled = players[0]->human_controlled;
			cycles((human_controlled == 0u) ? 66 : 64);
			if (human_controlled != 0u)
			{
				const uint32_t t3 = shl32(1u, (int)(slot_side & 0x1Fu));
				cycles((moved_mask & t3) == 0u ? 16 : 14);
				if ((moved_mask & t3) != 0u)
				{
					slot_side = 0u;
					cycles(24);
					main_tiles_draw_at_side(slot_side, moved_mask, panel_word, panel_third, panel_scratch);
				}
			}
			slot_side = (uint8_t)(link_board_id * 2u + 1u);
			set_low_byte(moved_mask, slot_moved_mask);
			const uint8_t human_controlled_2 = players[1]->human_controlled;
			cycles((human_controlled_2 == 0u) ? 54 : 52);
			if (human_controlled_2 != 0u)
			{
				const uint32_t t4 = shl32(1u, (int)(slot_side & 0x1Fu));
				cycles((moved_mask & t4) == 0u ? 16 : 14);
				if ((moved_mask & t4) != 0u)
				{
					slot_side = 1u;
					uint32_t draw_y = 0, draw_second = 0, draw_third = 0, draw_scratch = 0;
					cycles(16);
					main_tiles_draw_at_side(slot_side, draw_y, draw_second, draw_third, draw_scratch);
					set_low_word(moved_mask, draw_y);
					set_low_word(panel_word, draw_second);
					set_low_word(panel_third, draw_third);
					set_low_word(panel_scratch, draw_scratch);
					return;
				}
			}
		}
	}
	cycles(16);
}

/* SCREEN_HOLD: the moved portraits for the timer's frames, then on to OVER_NEXT with the slots' round
   counted. 'moved_mask' the moved portraits' draw's first word (the original's D1). 'panel_word' the panel clear's
   second word (the original's D2). 'panel_third' the panel clear's third word (the original's D3). 'panel_scratch'
   the panel clear's fourth word (the original's D4). */
void game_linked_b_over_screen_hold(uint32_t &moved_mask, uint32_t &panel_word, uint32_t &panel_third, uint32_t &panel_scratch)
{
	const uint16_t t1 = game_timer_b;
	game_timer_b = t1 - 1u;
	cycles((t1 != 1u) ? 26 : 24);
	if (t1 != 1u)
	{
		linked_b_portraits_draw_moved(moved_mask, panel_word, panel_third, panel_scratch);
		return;
	}
	game_step_b += 2u;
	game_step_c = 0u;
	slot_round_8++;
	cycles(64);
}

/* Copies the four slots' score records from 0xFF1FEC into each slot's place at 0xFF206C. */
uint32_t linked_b_scores_store(void)
{
	uint16_t t4 = 0;

	uint32_t source = 0xFFFF1FECu;
	const uint32_t store_base = 0xFFFF206Cu;
	uint32_t place_at = 0xFFFF8365u;
	uint32_t pair_offset = 0u;
	uint16_t count = 3u;
	cycles(40);
	do
	{
		const uint8_t slot = mem_read8(place_at);
		pair_offset = slot;
		pair_offset = pair_offset & 1u;
		pair_offset = (uint16_t)(pair_offset << 3);
		const uint32_t store_at = store_base + (uint16_t)(((slot & 0xFEu) << 4) + pair_offset);
		const uint32_t t1 = source;
		source += 4u;
		const uint32_t t2 = store_at;
		mem_write32(t2, mem_read32(t1));
		const uint32_t t3 = source;
		source += 4u;
		mem_write32(store_at + 4u, mem_read32(t3));
		place_at++;
		cycles((count & 1u) != 0u ? 130 : 128);
		if ((count & 1u) == 0u)
		{
			source += 0x10u;
			cycles(16);
		}
		t4 = count - 1u;
		count = t4;
		cycles((t4 != 0xFFFFu) ? 10 : 14);
	} while (t4 != 0xFFFFu);
	cycles(16);
	return pair_offset;
}

/* As linked_scores_xfer_step, for the other linked game. 'count' the transfer table's entry or what its step hands
   back, in its low word (the original's D1). 'last_ring' the link ring's pointer the transfer steps keep (the
   original's A4). */
void linked_b_scores_xfer_step(uint32_t &count, uint32_t &last_ring)
{
	uint32_t jump_entry = 0;

	const uint8_t t1 = link_board_id;
	cycles((t1 != 0u) ? 26 : 28);
	if (t1 != 0u)
	{
		const uint8_t step = xfer_step;
		jump_entry = linked_b_scores_xfer_step_xfer_step_table[step / 2u];
		cycles(40);
		switch (step)
		{
		case XFER_WAIT_HELLO:
			last_ring = linked_b_scores_xfer_wait_hello(last_ring);
			break;
		case XFER_SEND:
			linked_b_scores_xfer_send();
			break;
		case XFER_RECEIVE:
			linked_b_scores_xfer_receive(jump_entry, last_ring);
			break;
		case XFER_DONE:
			linked_b_scores_xfer_done();
			break;
		default:
			invalid_jump(linked_b_scores_xfer_step_xfer_step_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	else
	{
		const uint8_t step = xfer_step;
		jump_entry = linked_b_scores_xfer_step_table[step / 2u];
		cycles(40);
		switch (step)
		{
		case MASTER_XFER_HELLO:
			linked_b_scores_xfer_send_hello_b();
			break;
		case MASTER_XFER_RECEIVE:
			linked_b_scores_xfer_receive_b(jump_entry, last_ring);
			break;
		case MASTER_XFER_RELAY:
			jump_entry = linked_b_scores_xfer_relay_b(jump_entry);
			break;
		case MASTER_XFER_DONE:
			linked_b_scores_xfer_done_b();
			break;
		default:
			invalid_jump(linked_b_scores_xfer_step_table_ADDRESS + (int16_t)jump_entry);
		}
	}
	set_low_word(count, jump_entry);
}

/* MASTER_XFER_HELLO: on, the inbound channels and indexes cleared and 0xF3 posted. */
void linked_b_scores_xfer_send_hello_b(void)
{
	xfer_step += 2u;
	AT16(xfer_channels_in, -1) = 0u;
	xfer_send_index = 0u;
	xfer_index = 0u;
	const uint8_t command = 0xF3u;
	cycles(82);
	net_link_post(command);
}

/* MASTER_XFER_RECEIVE: with the channels pumped, the other board's record bytes on channel 2 until its
   length; then on to the relay. 'last_count' the byte count to start from, handed back as the last count (the
   original's D1). */
void linked_b_scores_xfer_receive_b(uint32_t &last_count, uint32_t &last_ring)
{
	uint16_t index = (uint16_t)last_count;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t t1 = link_ch2_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		index = xfer_index;
		const uint8_t record_byte = link_ch2_byte;
		link_ch2_full = 0u;
		xfer_in_0((uint32_t)(int16_t)index) = record_byte;
		index++;
		xfer_index = index;
		const uint16_t t2 = xfer_length;
		cycles((index != t2) ? 100 : 98);
		if (index == t2)
		{
			xfer_channels_in |= 1u;
			xfer_step += 2u;
			xfer_phase = 0xFFu;
			xfer_index = 0u;
			xfer_relay_offset = 0u;
			cycles(84);
		}
	}
	cycles(16);
	set_low_word(last_count, index);
}

/* MASTER_XFER_RELAY: while channel 1's mailbox is free, relays the received records a byte a frame, 0x20
   bytes for each of two slots; then done. 'post_index' the caller's word, handed back as xfer_index after a post
   (the original's D1). */
uint32_t linked_b_scores_xfer_relay_b(uint32_t post_index)
{
	uint32_t sent_index = post_index;

	const uint8_t t1 = link_tx_1_full;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		uint32_t at = xfer_index;
		at = (uint16_t)(at + xfer_relay_offset);
		const uint8_t record_byte = RAM8(xfer_in_score_p1_ADDRESS + (uint32_t)(int16_t)at);
		at = (uint16_t)(at + 1u);
		at = (uint16_t)(at - xfer_relay_offset);
		xfer_index = at;
		cycles(92);
		net_link_post(record_byte);
		sent_index = xfer_index;
		const uint16_t t2 = xfer_length;
		cycles((sent_index != t2) ? 34 : 32);
		if (sent_index == t2)
		{
			xfer_index = 0u;
			xfer_relay_offset += 0x20u;
			const uint16_t t3 = xfer_relay_offset;
			cycles((t3 == 0x40u) ? 62 : 60);
			if (t3 == 0x40u)
			{
				xfer_step += 2u;
				xfer_phase = 0u;
				cycles(32);
				linked_b_scores_xfer_done_b();
				return sent_index;
			}
		}
	}
	cycles(16);
	return sent_index;
}

/* MASTER_XFER_DONE: nothing more. */
void linked_b_scores_xfer_done_b(void)
{
	cycles(16);
}

/* XFER_WAIT_HELLO: with the channels pumped, once the master's 0xF3 comes on channel 1, on. */
uint32_t linked_b_scores_xfer_wait_hello(uint32_t cleared_end)
{
	uint32_t ring = cleared_end;

	cycles(18);
	channel_pump(ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		link_ch1_full = 0u;
		const uint8_t t2 = link_ch1_byte;
		cycles((t2 != 0xF3u) ? 42 : 40);
		if (t2 == 0xF3u)
		{
			xfer_step += 2u;
			xfer_send_index = 0u;
			cycles(32);
		}
	}
	cycles(16);
	return ring;
}

/* XFER_SEND: while the mailbox is free, sends this board's score records a byte a frame until their length;
   then on. */
void linked_b_scores_xfer_send(void)
{
	const uint8_t t1 = link_tx_full;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		uint16_t send_index = xfer_send_index;
		link_tx_byte = RAM8(xfer_records_ADDRESS + (uint32_t)(int16_t)send_index);
		link_tx_full = 1u;
		send_index++;
		xfer_send_index = send_index;
		const uint16_t t2 = xfer_length;
		cycles((send_index != t2) ? 100 : 98);
		if (send_index == t2)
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

/* XFER_RECEIVE: with the channels pumped, the master's relayed bytes on channel 1, 0x20 for each of two
   slots; then done. 'last_byte' the last byte received, handed back in its low byte (the original's D1). */
void linked_b_scores_xfer_receive(uint32_t &last_byte, uint32_t &last_ring)
{
	uint8_t received = (uint8_t)last_byte;

	cycles(18);
	channel_pump(last_ring);
	const uint8_t t1 = link_ch1_full;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		uint16_t at = xfer_send_index;
		received = link_ch1_byte;
		link_ch1_full = 0u;
		at += xfer_index;
		RAM8(xfer_in_score_p1_ADDRESS + (uint32_t)(int16_t)at) = received;
		at = (uint16_t)(at - xfer_index + 1u);
		xfer_send_index = at;
		const uint16_t t2 = xfer_length;
		cycles((at != t2) ? 124 : 122);
		if (at == t2)
		{
			xfer_send_index = 0u;
			xfer_index += 0x20u;
			const uint16_t t3 = xfer_index;
			cycles((t3 == 0x40u) ? 62 : 60);
			if (t3 == 0x40u)
			{
				xfer_step += 2u;
				xfer_phase = 0u;
				cycles(32);
				linked_b_scores_xfer_done();
				set_low_byte(last_byte, received);
				return;
			}
		}
	}
	cycles(16);
	set_low_byte(last_byte, received);
}

/* XFER_DONE: nothing more. */
void linked_b_scores_xfer_done(void)
{
	cycles(16);
}

/* OVER_NEXT: by game_step_c (the table 0x014D62) the worker's spawn and its wait. 'spawn_arg' the table's entry,
   then the worker task's argument (the original's D1). */
void game_linked_b_over_next(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &cleared_end)
{
	const uint16_t part = game_step_c;
	set_low_word(spawn_arg, game_linked_b_over_next_table[(int16_t)part / 2]);
	cycles(40);
	switch (part)
	{
	case WORKER_SPAWN:
		spawn_offset = game_linked_b_scene_spawn_36_step_worker_b(spawn_arg, spawn_entry);
		return;
	case WORKER_WAIT:
		game_linked_b_over_next_wait(spawn_arg, spawn_offset, cleared_end);
		return;
	default:
		invalid_jump(game_linked_b_over_next_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* A copy of spawn_36_step_worker (the same C, at its own addresses), reached from
   game_linked_b_over_next only. 'spawn_arg' the task's argument, handed back (the original's D1). 'spawn_offset' the
   task table offset task_spawn_when_free leaves (the original's D2). 'spawn_entry' the task entry
   task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t game_linked_b_scene_spawn_36_step_worker_b(uint32_t &spawn_arg, uint32_t &spawn_entry)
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

/* WORKER_WAIT in OVER_NEXT: once the worker has ended, the next match (MATCH_RESET) with the world reset, the
   setup at 0x750 filled and the slots' and scores' choices taken. */
void game_linked_b_over_next_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	const uint16_t t1 = worker_done;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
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
	cycles(20);
	linked_slots_take();
	cycles(12);
	linked_scores_take();
}

/* OVER_END: by game_step_c (the table 0x014DAE) the worker's spawn and its wait. 'spawn_arg' the table's entry, then
   the worker task's argument (the original's D1). */
void game_linked_b_over_end(uint32_t &spawn_arg, uint32_t &spawn_offset, uint32_t &spawn_entry, uint32_t &cleared_end)
{
	const uint16_t part = game_step_c;
	set_low_word(spawn_arg, game_linked_b_over_end_table[(int16_t)part / 2]);
	cycles(40);
	switch (part)
	{
	case WORKER_SPAWN:
		spawn_offset = game_linked_b_scene_spawn_36_step_worker_c(spawn_arg, spawn_entry);
		return;
	case WORKER_WAIT:
		game_linked_b_over_end_wait(spawn_arg, spawn_offset, cleared_end);
		return;
	default:
		invalid_jump(game_linked_b_over_end_table_ADDRESS + (int16_t)spawn_arg);
	}
}

/* A copy of spawn_36_step_worker (the same C, at its own addresses), reached from
   game_linked_b_over_end only. 'spawn_arg' the task's argument, handed back (the original's D1). 'spawn_offset' the
   task table offset task_spawn_when_free leaves (the original's D2). 'spawn_entry' the task entry
   task_spawn_when_free leaves if it slept (the original's D3). */
uint32_t game_linked_b_scene_spawn_36_step_worker_c(uint32_t &spawn_arg, uint32_t &spawn_entry)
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

/* WORKER_WAIT in OVER_END: once the worker has ended, on to RUN_END with the world reset and the setup at
   0x750 filled. */
void game_linked_b_over_end_wait(uint32_t &fill_tile, uint32_t &fill_attr, uint32_t &cleared_end)
{
	uint32_t ignored = 0;

	const uint16_t t1 = worker_done;
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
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

/* Re-seats four parallel per-slot byte arrays through a 4-entry permutation vector. 'moved_bit' the slot's bit for
   slot_moved_mask (the original's D3). 'slot_index' the slot's own index (the original's D4). 'source_a' the slots'
   characters being moved (the original's A4). */
void permute_select_slots_4(uint32_t &moved_bit, uint32_t &slot_index, uint32_t &source_a)
{
	source_a = 0; moved_bit = 0; slot_index = 0;
	uint16_t t7 = 0;

	cycles(18);
	slot_permutation_load();
	slot_moved_mask = 0u;
	slot_pair_bits_out(0) &= 0xFFFFFFu;
	linked_settings_saved(0) = 0u;
	uint32_t places = 0xFFFF8365u;
	const uint32_t bits_out = 0xFFFF836Du;
	uint32_t in_play = 0xFFFF8357u;
	source_a = 0xFFFF835Bu;
	uint32_t spare_array = 0xFFFF837Au;
	uint32_t source_b = 0xFFFF8382u;
	uint16_t dest_place = 0u;
	moved_bit = 1u;
	slot_index = 0u;
	uint16_t count = 1u;
	cycles(124);
	do
	{
		dest_place = mem_read8(places);
		uint8_t play_bit = mem_read8(in_play) & 1u;
		places++;
		cycles((dest_place & 1u) == 0u ? 44 : 42);
		if ((dest_place & 1u) != 0u)
		{
			play_bit = (uint8_t)((uint32_t)play_bit << 1);
			cycles(8);
		}
		RAM8(slot_dest_a_ADDRESS + dest_place) = mem_read8(source_a);
		uint8_t slot_byte = mem_read8(source_b);
		const uint32_t t1 = spare_array;
		spare_array = source_b + 1u;
		source_b = t1;
		RAM8(slot_dest_b_ADDRESS + dest_place) = slot_byte;
		const uint32_t t2 = spare_array;
		spare_array = source_b;
		source_b = t2;
		source_a++;
		cycles((dest_place == slot_index) ? 70 : 68);
		if (dest_place != slot_index)
		{
			slot_moved_mask |= moved_bit;
			cycles(16);
		}
		moved_bit = (uint8_t)(moved_bit << 1);
		slot_index = (uint8_t)(slot_index + 1u);
		dest_place = dest_place >> 1;
		const uint32_t t3 = bits_out + dest_place;
		mem_write8(t3, mem_read8(t3) | play_bit);
		dest_place = mem_read8(places);
		play_bit = mem_read8(in_play) & 2u;
		places++;
		in_play++;
		cycles((dest_place & 1u) != 0u ? 82 : 80);
		if ((dest_place & 1u) == 0u)
		{
			play_bit = play_bit >> 1;
			cycles(8);
		}
		RAM8(slot_dest_a_ADDRESS + dest_place) = mem_read8(source_a);
		slot_byte = mem_read8(source_b);
		const uint32_t t4 = spare_array;
		spare_array = source_b + 1u;
		source_b = t4;
		RAM8(slot_dest_b_ADDRESS + dest_place) = slot_byte;
		const uint32_t t5 = spare_array;
		spare_array = source_b;
		source_b = t5;
		source_a++;
		cycles((dest_place == slot_index) ? 70 : 68);
		if (dest_place != slot_index)
		{
			slot_moved_mask |= moved_bit;
			cycles(16);
		}
		moved_bit = (uint8_t)(moved_bit << 1);
		slot_index = (uint8_t)(slot_index + 1u);
		dest_place = dest_place >> 1;
		const uint32_t t6 = bits_out + dest_place;
		mem_write8(t6, mem_read8(t6) | play_bit);
		t7 = count - 1u;
		count = t7;
		cycles((t7 != 0xFFFFu) ? 48 : 52);
	} while (t7 != 0xFFFFu);
	cycles(16);
}

/* Loads the four slot permutation bytes for the round (0x014EA6). */
void slot_permutation_load(void)
{
	uint32_t source = 0x14EA6u + (uint16_t)((uint32_t)slot_round_4 << 2);
	slot_permutation(0) = DATA8(source);
	source++;
	slot_permutation(1) = DATA8(source);
	source++;
	slot_permutation(2) = DATA8(source);
	slot_permutation(3) = DATA8(source + 1u);
	cycles(118);
}
