/**
 *    Name:        system/scene_bringup.cpp
 *    Description: the object RAM's copy request and bank flip, a scene's bring-up and exits, the session's
 *                 frame sleep, and the spawn requests (the deferred-spawn ring the kernel's housekeeping task
 *                 reads) with the waits for them
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A spawn request is two words in the ring at 0xFF80AA (spawn_request_ring): the task's entry word (its
 *    task_entry_table offset in the high byte, its first argument in the low byte) and its second argument.
 */
#include "game.h"

/* Sleeps a frame at a time while spawn_busy is set (the spawned task clears it when it is done). The
   wait of spawn_request_c00_gfx_mode0, spawn_request_and_wait and spawn_request_c00_wait_busy, which the
   original has three times. */
static void sleep_while_spawn_busy(void)
{
	uint8_t busy = 0;

	do
	{
		const uint16_t sleep_frames = 1u;
		cycles(26);
		task_sleep(sleep_frames);
		busy = spawn_busy;
		cycles((busy != 0u) ? 22 : 20);
	} while (busy != 0u);
}

/* Asks for the object RAM's copy (objram_copy_req) and flips its bank: the end of every drawer that
   writes into the object RAM's shadow (0x910000 + bank). */
void objram_copy_req_post(void)
{
	objram_copy_req = 1u;
	cycles(16);
	object_bank_flip();
}

/* Flips the object RAM's bank unless a flip is already pending, and marks the flip pending. */
void object_bank_flip(void)
{
	const uint8_t pending = objram_flip_pending;
	cycles((pending != 0u) ? 22 : 20);
	if (pending == 0u)
	{
		objram_bank ^= 1u;
		objram_flip_pending = 1u;
		cycles(36);
	}
	cycles(16);
}

/* A scene's bring-up: turns the scene service and the turbo mode off, creates the scene teardown task
   (scene_teardown_task) in slot 0 with 'arg0' and 'arg1', and ends the calling task. 'task_leftover' left as the
   task exit leaves it (the original's D0). 'task_entry' the teardown task's entry, as the task exit leaves it (the
   original's A0). 'new_task' left holding the created task (the original's A1). */
uint32_t scene_bringup(uint16_t arg0, uint16_t arg1, uint32_t &task_leftover, uint32_t &new_task)
{
	uint32_t task_entry = 0;
	scene_service_off = 0u;
	turbo_mode = 0u;
	const uint16_t task_offset = 0u;
	task_entry = scene_teardown_task_ADDRESS;
	cycles(70);
	new_task = task_create(task_offset, arg0, arg1, task_entry, new_task);
	cycles(10);
	task_exit(task_leftover, task_entry);
	return task_entry;
}

/* Resets the world, sets the scene service off, the scene exit pending and the flag at 0xFFE388, creates
   the test menu task (test_menu_task) in slot 7 (0xE0), kills the tasks of slots 3 and 5 (0x60, 0xA0)
   and ends by scene_state_reset_exit. 'zeroed' left zero by the reset (the original's D1). */
void scene_exit_start_task_e0(uint16_t arg1, uint32_t &zeroed, uint32_t &task_blocks)
{
	uint32_t task_leftover = 0;
	uint32_t ignored = 0, ignored_3 = 0;

	cycles(18);
	world_reset(zeroed, task_blocks);
	scene_service_off = 1u;
	scene_exit_pending = 1u;
	unread_e388 = 1u;
	uint16_t task_offset = 0xE0u;
	const uint32_t entry = test_menu_task_ADDRESS;
	cycles(86);
	task_create(task_offset, (uint16_t)zeroed, arg1, entry, 0u);
	task_offset = 0x60u;
	cycles(26);
	task_blocks = task_kill(task_offset, zeroed);
	task_offset = 0xA0u;
	cycles(26);
	task_blocks = task_kill(task_offset, zeroed);
	cycles(10);
	zeroed = scene_state_reset_exit(task_leftover, task_blocks);
}

/* Clears the scene's and the game's steps, timers and state, empties the spawn ring, kills the dynamic
   tasks and ends the calling task. 'task_leftover' left as the task exit leaves it (the original's D0).
   'queue_reset' left with what the spawn queue reset returns (the original's D1). 'task_blocks' task block pointer,
   left as the dynamic task kill leaves it (the original's A4). */
uint32_t scene_state_reset_exit(uint32_t &task_leftover, uint32_t &task_blocks)
{
	uint32_t queue_reset = 0;
	uint32_t ignored = 0;

	scene_step = 0u;
	scene_substep = 0u;
	scene_timer_b = 0u;
	scene_timer = 0u;
	curr_gamestate = 0u;
	curr_gamestate_timer = 0u;
	game_step_b = 0u;
	game_timer_b = 0u;
	game_step_c = 0u;
	game_timer_c = 0u;
	game_step_d = 0u;
	game_timer_d = 0u;
	cycles(166);
	queue_reset = spawn_queue_reset();
	cycles(18);
	task_blocks = task_kill_dynamic(task_blocks);
	cycles(10);
	task_exit(task_leftover, ignored);
	return queue_reset;
}

/* Sleeps a frame, or ten in the debug mode with debug switch A's bit 0 set (a slow motion). */
void session_sleep_tick(void)
{
	const uint8_t debug = debug_mode;
	cycles((debug == 0u) ? 22 : 20);
	if (debug != 0u)
	{
		const uint8_t switches = debug_switches_a;
		cycles((switches & 1u) != 0u ? 26 : 24);
		if ((switches & 1u) != 0u)
		{
			const uint16_t sleep_frames = 0xAu;
			cycles(18);
			task_sleep(sleep_frames);
			return;
		}
	}
	const uint16_t sleep_frames = 1u;
	cycles(18);
	task_sleep(sleep_frames);
}

/* Requests the task 0xC00 (task_entry_table offset 0xC, arguments 0 and 3), sleeps until it is done
   (spawn_busy), then sets gfx_base_mode to 0. D1 and D2 as the original leaves D1 and D2. 'posted_arg' the posted
   task argument in its low word (the original's D1). 'new_cursor' the spawn ring's new write cursor in its low word
   (the original's D2). 'ring' the spawn request ring (the original's A4). */
void spawn_request_c00_gfx_mode0(uint32_t &posted_arg, uint32_t &new_cursor, uint32_t &ring)
{
	new_cursor = 0;

	spawn_busy = 1u;
	const uint16_t task_entry = 0xC00u;
	const uint16_t task_arg = 3u;
	cycles(50);
	spawn_request_post(task_entry, task_arg, new_cursor, ring);
	sleep_while_spawn_busy();
	gfx_base_mode = 0u;
	cycles(32);
	set_low_word(posted_arg, task_arg);
}

/* Requests the task 0xC1C (task_entry_table offset 0xC, arguments 0x1C and 3) and sleeps until it is
   done (spawn_busy). D1 and D2 as the original leaves D1 and D2. 'posted_arg' the posted task argument in its low
   word (the original's D1). 'new_cursor' the spawn ring's new write cursor in its low word (the original's D2).
   'ring' the spawn request ring (the original's A4). */
void spawn_request_and_wait(uint32_t &posted_arg, uint32_t &new_cursor, uint32_t &ring)
{
	new_cursor = 0;

	spawn_busy = 1u;
	const uint16_t task_entry = 0xC1Cu;
	const uint16_t task_arg = 3u;
	cycles(50);
	spawn_request_post(task_entry, task_arg, new_cursor, ring);
	sleep_while_spawn_busy();
	cycles(16);
	set_low_word(posted_arg, task_arg);
}

/* Requests the task 0x36 (task_entry_table offset 0, arguments 0x36 and 3) and sleeps until the worker
   says it is done (worker_done). D2 as the original leaves D2. 'new_cursor' the spawn ring's new write cursor in its
   low word (the original's D2). 'ring' the spawn request ring (the original's A4). */
void spawn_request_36_wait(uint32_t &new_cursor, uint32_t &ring)
{
	new_cursor = 0;
	uint16_t done = 0;

	worker_done = 0u;
	const uint16_t task_entry = 0x36u;
	const uint16_t task_arg = 3u;
	cycles(50);
	spawn_request_post(task_entry, task_arg, new_cursor, ring);
	do
	{
		const uint16_t sleep_frames = 1u;
		cycles(26);
		task_sleep(sleep_frames);
		done = worker_done;
		cycles((done == 0u) ? 22 : 20);
	} while (done == 0u);
	cycles(16);
}

/* Requests the task 0xC00 (task_entry_table offset 0xC, arguments 0 and 'task_arg'), sleeps until it is
   done (spawn_busy), then sets gfx_base_mode to 0. D1 and D2 as the original leaves D1 and D2. 'posted_arg' the
   posted task argument in its low word (the original's D1). 'new_cursor' the spawn ring's new write cursor in its
   low word (the original's D2). 'ring' the spawn request ring (the original's A4). */
void spawn_request_c00_wait_busy(uint16_t task_arg, uint32_t &posted_arg, uint32_t &new_cursor, uint32_t &ring)
{
	new_cursor = 0;

	spawn_busy = 1u;
	const uint16_t task_entry = 0xC00u;
	cycles(46);
	spawn_request_post(task_entry, task_arg, new_cursor, ring);
	cycles(10);
	sleep_while_spawn_busy();
	gfx_base_mode = 0u;
	cycles(32);
	set_low_word(posted_arg, task_arg);
}

/* Empties the spawn ring as kernel_init leaves it: both cursors 0 and its 64 longwords at 0xFF80AA
   0xFFFFFFFF (none). Returns 0xFFFFFFFF (D1). */
uint32_t spawn_queue_reset(void)
{
	const uint32_t none = 0xFFFFFFFFu;
	uint16_t remaining = 0;

	spawn_write_cursor = 0u;
	spawn_read_cursor = 0u;
	uint32_t at = 0xFFFF80AAu;
	uint16_t count = 0x1Fu;
	cycles(48);
	do
	{
		mem_write32(at, none);
		at += 4u;
		mem_write32(at, none);
		remaining = count - 1u;
		count = remaining;
		at += 4u;
		cycles((remaining != 0xFFFFu) ? 34 : 38);
	} while (remaining != 0xFFFFu);
	cycles(16);
	return none;
}

/* Posts a deferred spawn into the ring (spawn_request_ring) at its write cursor: the entry word and the
   argument; the cursor moves on (wrapping at 0x100). p_d2's low word the new cursor; p_a4 the ring. 'new_cursor' the
   ring's new write cursor, in its low word (the original's D2). 'ring_base' the spawn request ring (the original's
   A4). */
void spawn_request_post(uint16_t task_entry, uint16_t task_arg, uint32_t &new_cursor, uint32_t &ring_base)
{
	ring_base = 0xFFFF80AAu;
	uint16_t cursor = spawn_write_cursor;
	AT16(spawn_request_ring((uint32_t)(int16_t)cursor), -1) = task_entry;
	AT16(spawn_request_ring(2 + (uint32_t)(int16_t)cursor), -1) = task_arg;
	cursor = (cursor + 4u) & 0xFCu;
	spawn_write_cursor = cursor;
	cycles(88);
	set_low_word(new_cursor, cursor);
}
