/**
 *    Name:        system/tasks.cpp
 *    Description: the kernel's task services (the TRAP entries and their service routines): create, exit, kill,
 *                 sleep, yield, block, wake, spawn, restart; the kernel's housekeeping task (slot 6), which counts
 *                 the sleepers down and spawns the queued tasks; the coin outputs
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    A task is named by its control block's offset from 0xFF0000 (slot * 0x20). The 68000's view of a control
 *    block: the state byte at +0 (enum task_state), the sleep count at +1 (so the word at +0 is
 *    state << 8 | count), the entry PC at +4, arg0 at +0x10 and arg1 at +0x12 (struct task lists the same
 *    fields from the other end). Slots 8-15 are the dynamic ones, handed out from the free stack at
 *    free_tcb_sp.
 *
 *    Each TRAP entry charges the trap's cycles and calls its service under an always-true test (the
 *    original's `trap`); where the service never returns (kernel_end), the second call after it is the
 *    fall-through the decompiler wrote, never reached.
 */
#include "game.h"

/* The 68000's word at a control block's +0: a fresh task to be started (state TASK_TO_START, sleep count 0). */
static constexpr uint16_t TASK_STATE_WORD_TO_START = TASK_TO_START << 8;

/* TRAP: creates the task in the slot at 'task_offset' (see task_create_svc). Returns A1 as the service
   leaves it (0xFFFF0000). 'task_blocks' the caller's A1, returned as the task blocks' base (the original's A1). */
uint32_t task_create(uint16_t task_offset, uint16_t arg0, uint16_t arg1, uint32_t entry, uint32_t task_blocks)
{
	cycles(34);
	if (1u)
		task_blocks = task_create_svc(task_offset, arg0, arg1, entry);
	cycles(16);
	return task_blocks;
}

/* Creates a task in the slot at 'task_offset' if the slot is free: state TASK_TO_START with a sleep count
   of 0, its entry PC and its two arguments; then returns from the trap. */
uint32_t task_create_svc(uint16_t task_offset, uint16_t arg0, uint16_t arg1, uint32_t entry)
{
	const uint32_t blocks = 0xFFFF0000u;
	const uint8_t state = TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->state;
	cycles((state != TASK_FREE) ? 32 : 30);
	if (state == TASK_FREE)
	{
		mem_write16(blocks + (int16_t)task_offset, TASK_STATE_WORD_TO_START);
		mem_write32(blocks + 4u + (int16_t)task_offset, entry);
		mem_write16(blocks + 0x10u + (int16_t)task_offset, arg0);
		mem_write16(blocks + 0x12u + (int16_t)task_offset, arg1);
		cycles(64);
	}
	return_from_exception();
	cycles(20);
	return blocks;
}

/* TRAP: the running task ends (see task_exit_svc). 'cleared_word' a word the exit clears (the original's D0).
   'ended_task' the ended task's control block (the original's A0). */
void task_exit(uint32_t &cleared_word, uint32_t &ended_task)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(34);
	if (1u)
		{ uint32_t scratch = 0; task_exit_svc(ignored, ignored_2); }
	task_exit_svc(cleared_word, ended_task);
}

/* The running task ends: its arguments and scratch (+0x10..+0x1F) are zeroed and its state set to
   TASK_FREE, and the kernel takes the CPU back for good (kernel_end does not return). 'cleared_word' a word the exit
   clears (the original's D0). 'spare_pointer' a pointer the exit leaves untouched (the original's A0). */
void task_exit_svc(uint32_t &cleared_word, ram_ref<struct task> p_task)
{
	cycles(8);
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	cleared_word = 0u;
	task->arg0 = 0u;
	task->arg1 = 0u;
	task->scratch_14 = 0u;
	task->scratch_15 = 0u;
	task->tag = 0u;
	task->scratch_17 = 0u;
	task->scratch_18 = 0u;
	AT32(task->scratch_1c, -3) = 0u;
	task->state = TASK_FREE;
	cycles(100);
	kernel_end();
	p_task = task;
}

/* TRAP: kills the task in the slot at 'task_offset' (see task_kill_svc). 'zeroed' zeroed when a task was killed (the
   original's D1). 'task_blocks' the control blocks' base (the original's A4). */
uint32_t task_kill(uint16_t task_offset, uint32_t &zeroed)
{
	uint32_t task_blocks = 0;
	cycles(34);
	if (1u)
		task_blocks = task_kill_svc(task_offset, zeroed);
	cycles(16);
	return task_blocks;
}

/* Kills the task in the slot at 'task_offset' if there is one: its arguments and scratch (+0x10..+0x1F)
   are zeroed and its state set to TASK_FREE (D1 zeroed with them); then returns from the trap. A4 the
   control blocks' base (0xFFFF0000). 'zeroed' zeroed when a task was killed (the original's D1). 'task_blocks' the
   control blocks' base (the original's A4). */
uint32_t task_kill_svc(uint16_t task_offset, uint32_t &zeroed)
{
	uint32_t task_blocks = 0;
	const uint32_t blocks = 0xFFFF0000u;
	const uint8_t state = TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->state;
	cycles((state == TASK_FREE) ? 32 : 30);
	if (state != TASK_FREE)
	{
		zeroed = 0u;
		mem_write32(blocks + 0x10u + (int16_t)task_offset, 0u);
		mem_write32(blocks + 0x14u + (int16_t)task_offset, 0u);
		mem_write32(blocks + 0x18u + (int16_t)task_offset, 0u);
		mem_write32(blocks + 0x1Cu + (int16_t)task_offset, 0u);
		mem_write8(blocks + (int16_t)task_offset, TASK_FREE);
		cycles(94);
	}
	return_from_exception();
	cycles(20);
	task_blocks = blocks;
	return task_blocks;
}

/* TRAP: the running task sleeps (see task_sleep_svc). */
void task_sleep(uint16_t sleep_frames)
{
	cycles(162);
	if (1u)
		task_sleep_svc(sleep_frames);
	cycles(148);
}

/* The running task sleeps 'sleep_frames' frames (state TASK_SLEEPING with that count), or, for 0, blocks
   with no timeout (TASK_BLOCKED) until something wakes it; the kernel takes the CPU back until then. */
void task_sleep_svc(uint16_t sleep_frames)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	uint16_t state_word = TASK_SLEEPING << 8;
	cycles((uint8_t)sleep_frames != 0u ? 38 : 36);
	if ((uint8_t)sleep_frames == 0u)
	{
		state_word = TASK_BLOCKED << 8;
		cycles(8);
	}
	const uint32_t state_halfword = sleep_frames | state_word;
	task->state = (uint8_t)(state_halfword >> 8u);
	task->sleep_count = (uint8_t)state_halfword;
	cycles(16);
	kernel_leave();
}

/* TRAP: the running task gives the CPU back (see task_yield_svc). */
void task_yield(void)
{
	cycles(34);
	if (1u)
		task_yield_svc();
	cycles(16);
}

/* The running task is set TASK_RUNNABLE and gives the CPU back, so that it is dispatched again on the
   scheduler's next pass, not this one. */
void task_yield_svc(void)
{
	TASK(curr_tcb)->state = TASK_RUNNABLE;
	cycles(32);
	kernel_leave();
}

/* TRAP: blocks the task in the slot at 'task_offset' (see task_block_svc). */
void task_block(uint16_t task_offset)
{
	cycles(162);
	if (1u)
		task_block_svc(task_offset);
	cycles(148);
}

/* Blocks the task in the slot at 'task_offset' (TASK_BLOCKED, sleep count 0); then returns from the trap. */
void task_block_svc(uint16_t task_offset)
{
	TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->state = TASK_BLOCKED;
	TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->sleep_count = 0u;
	return_from_exception();
	cycles(64);
}

/* The trap 6 handler: wakes a task (TASK_RUNNABLE, its sleep count the wake argument in D1), then returns
   from the exception. The original takes the task's offset in D0 and the count in D1, which the
   decompiled handler, called from the trap table with no registers, has as 0: it wakes slot 0 with a count
   of 0. */
void task_wake_svc(void)
{
	const uint8_t sleep_count = 0;
	const uint16_t task_offset = 0;

	tasks_state(task_offset) = TASK_RUNNABLE;
	tasks_sleep_count(task_offset) = sleep_count;
	return_from_exception();
	cycles(60);
}

/* TRAP: spawns a task in a free dynamic slot (see task_spawn_svc). */
void task_spawn(uint16_t arg0, uint16_t arg1, uint32_t entry)
{
	cycles(34);
	if (1u)
		task_spawn_svc(arg0, arg1, entry);
	cycles(16);
}

/* Spawns a task if a dynamic slot is free: pops a control block off the free stack (free_tcb_sp, one less
   in free_tcb_count) and writes it TASK_TO_START with its entry PC and its two arguments; then returns from
   the trap. */
void task_spawn_svc(uint16_t arg0, uint16_t arg1, uint32_t entry)
{
	const uint16_t free_count = free_tcb_count;
	cycles((free_count == 0u) ? 22 : 20);
	if (free_count != 0u)
	{
		const uint32_t free_stack = free_tcb_sp;
		const uint32_t block = mem_read32(free_stack);
		free_tcb_sp = free_stack + 4u;
		free_tcb_count--;
		mem_write16(block, TASK_STATE_WORD_TO_START);
		mem_write32(block + 4u, entry);
		mem_write16(block + 0x10u, arg0);
		mem_write16(block + 0x12u, arg1);
		cycles(116);
	}
	return_from_exception();
	cycles(20);
}

/* TRAP: if a tag is requested in kill_tag_request, kills the dynamic task with that tag (see
   task_kill_tagged_svc). D1's low byte the tag; A4 the last control block the service looked at. 'killed_tag' the
   requested tag in its low byte (the original's D1). 'last_block' the last control block the service looked at (the
   original's A4). */
void task_kill_tagged(uint32_t &killed_tag, uint32_t &last_block)
{
	const uint8_t requested = kill_tag_request;
	const uint8_t tag = requested;
	cycles((requested == 0u) ? 22 : 20);
	if (requested != 0u)
	{
		cycles(34);
		if (1u)
			last_block = address_of(task_kill_tagged_svc(tag));
	}
	cycles(16);
	set_low_byte(killed_tag, tag);
}

/* Clears kill_tag_request, then looks through the dynamic slots (8-15) for a live task whose tag is 'tag':
   the first found is killed (arguments and scratch zeroed, TASK_FREE) and its control block pushed back on
   the free stack. Returns from the trap; returns the block it stopped at (one past slot 15 when none was
   found). */
ram_ptr<struct task> task_kill_tagged_svc(uint8_t tag)
{
	kill_tag_request = 0u;
	ram_ptr<struct task> task = pointer_to(0xFFFF0100u);
	uint16_t count = 7u;
	cycles(32);
	for (;;)
	{
		const uint8_t state = task->state;
		cycles((state != TASK_FREE) ? 22 : 20);
		if (state != TASK_FREE)
		{
			const uint8_t task_tag = task->tag;
			cycles((uint8_t)tag != task_tag ? 22 : 20);
			if ((uint8_t)tag == task_tag)
				break;
		}
		const uint16_t remaining = count - 1u;
		count = remaining;
		task = task + 1;
		cycles((remaining != 0xFFFFu) ? 18 : 22);
		if (remaining == 0xFFFFu)
		{
			return_from_exception();
			cycles(20);
			return task;
		}
	}
	task->arg0 = 0u;
	task->arg1 = 0u;
	task->scratch_14 = 0u;
	task->scratch_15 = 0u;
	task->tag = 0u;
	task->scratch_17 = 0u;
	task->scratch_18 = 0u;
	AT32(task->scratch_1c, -3) = 0u;
	task->state = TASK_FREE;
	const uint32_t free_stack = free_tcb_sp - 4u;
	mem_write16(free_stack + 2u, address_of(task));
	mem_write16(free_stack, address_of(task) >> 16);
	free_tcb_sp = free_stack;
	free_tcb_count++;
	return_from_exception();
	cycles(164);
	return task;
}

/* TRAP: the running dynamic task ends and frees its slot (see task_exit_free_svc). */
void task_exit_free(void)
{
	cycles(34);
	if (1u)
		task_exit_free_svc();
	task_exit_free_svc();
}

/* task_exit_svc's end of the running task (arguments and scratch zeroed, TASK_FREE), and its control block
   pushed back on the free stack (one more in free_tcb_count); the kernel takes the CPU back for good. */
void task_exit_free_svc(void)
{
	cycles(8);
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->arg0 = 0u;
	task->arg1 = 0u;
	task->scratch_14 = 0u;
	task->scratch_15 = 0u;
	task->tag = 0u;
	task->scratch_17 = 0u;
	task->scratch_18 = 0u;
	AT32(task->scratch_1c, -3) = 0u;
	task->state = TASK_FREE;
	const uint32_t free_stack = free_tcb_sp - 4u;
	mem_write16(free_stack + 2u, address_of(task));
	mem_write16(free_stack, address_of(task) >> 16);
	free_tcb_sp = free_stack;
	free_tcb_count++;
	cycles(160);
	kernel_end();
}

/* TRAP: creates the task in the slot at 'task_offset' whether or not it is free (see
   task_create_force_svc). */
void task_create_force(uint16_t task_offset, uint16_t arg0, uint16_t arg1, uint32_t saved_pc)
{
	cycles(34);
	if (1u)
		task_create_force_svc(task_offset, arg0, arg1, saved_pc);
	cycles(16);
}

/* task_create_svc without its test of the slot: overwrites a live task's control block too (TASK_TO_START,
   sleep count 0, entry PC, arguments); then returns from the trap. */
void task_create_force_svc(uint16_t task_offset, uint16_t arg0, uint16_t arg1, uint32_t saved_pc)
{
	TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->state = TASK_TO_START;
	TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->sleep_count = 0u;
	TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->saved_pc = saved_pc;
	TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->arg0 = arg0;
	TASK(TASK_ADDRESS(0) + (int16_t)task_offset)->arg1 = arg1;
	return_from_exception();
	cycles(92);
}

/* TRAP: kills every dynamic task (see task_kill_dynamic_svc). Returns A4 as the service leaves it. 'task_cursor' one
   past the last dynamic task's control block (the original's A4). */
uint32_t task_kill_dynamic(uint32_t task_cursor)
{
	cycles(34);
	if (1u)
		task_cursor = address_of(task_kill_dynamic_svc());
	cycles(16);
	return task_cursor;
}

/* Kills every live task of the dynamic slots (8-15): arguments and scratch zeroed, TASK_FREE, and each
   control block pushed back on the free stack. Returns from the trap; returns one past slot 15. */
ram_ptr<struct task> task_kill_dynamic_svc(void)
{
	ram_ptr<struct task> task = pointer_to(0xFFFF0100u);
	uint16_t count = 7u;
	uint16_t remaining = 0;
	cycles(16);
	do
	{
		const uint8_t state = task->state;
		cycles((state == TASK_FREE) ? 22 : 20);
		if (state != TASK_FREE)
		{
			task->arg0 = 0u;
			task->arg1 = 0u;
			task->scratch_14 = 0u;
			task->scratch_15 = 0u;
			task->tag = 0u;
			task->scratch_17 = 0u;
			task->scratch_18 = 0u;
			AT32(task->scratch_1c, -3) = 0u;
			task->state = TASK_FREE;
			const uint32_t free_stack = free_tcb_sp - 4u;
			mem_write16(free_stack + 2u, address_of(task));
			mem_write16(free_stack, address_of(task) >> 16);
			free_tcb_sp = free_stack;
			free_tcb_count++;
			cycles(144);
		}
		remaining = count - 1u;
		count = remaining;
		task = task + 1;
		cycles((remaining != 0xFFFFu) ? 18 : 22);
	} while (remaining != 0xFFFFu);
	return_from_exception();
	cycles(20);
	return task;
}

/* TRAP: sets the interrupt priority level the caller returns to (see task_set_ipl_svc). 'level' the interrupt
   priority level (the original's D0). */
void task_set_ipl(uint32_t level)
{
	cycles(34);
	if (1u)
		task_set_ipl_svc(level);
	cycles(16);
}

/* Edits the SR stacked by the trap, so that the new interrupt level takes effect on the return into the
   caller and is not recorded in its control block (the kernel's kernel_set_ipl does it). 'level' the interrupt
   priority level (the original's D0). */
void task_set_ipl_svc(uint32_t level)
{
	kernel_set_ipl(level);
}

/* TRAP: the running task starts again at 'saved_pc' (see task_restart_svc). */
void task_restart(uint32_t saved_pc)
{
	cycles(34);
	if (1u)
		task_restart_svc(saved_pc);
	task_restart_svc(saved_pc);
}

/* Rewrites the running task's control block to TASK_TO_START (sleep count 0) with its entry PC
   'saved_pc', and the kernel takes the CPU back for good: the next dispatch starts the task afresh, on a
   rewound stack at IPL 0 in user mode. */
void task_restart_svc(uint32_t saved_pc)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	task->state = TASK_TO_START;
	task->sleep_count = 0u;
	task->saved_pc = saved_pc;
	cycles(48);
	kernel_end();
}

/* TRAP: the end of the power-on: the kernel starts the main task. 'sched_result' what the scheduler hands back (the
   original's A0). 'leftover' an untouched leftover handed to task_create (the original's A1). */
uint32_t boot_to_main(uint16_t arg0, uint16_t arg1)
{
	uint32_t leftover = 0;
	uint32_t sched_result = 0;
	kernel_boot_to_main();
	sched_result = kernel_init(arg0, arg1);
	return sched_result;
}

/* Clears bits 2 and 3 of the coin outputs. */
void coin_outputs_clear_c(void)
{
	coin_outputs &= ~0xCu;
	cycles(48);
}

/* Sets the coin outputs from the credits: the 0xC pattern for a side without a credit in the free-play
   and two-credit modes, and in the per-credit mode the 4 and 8 bits cleared for the sides that have
   paid. */
void coin_outputs_update(void)
{
	const uint8_t linked = net_link_active;
	cycles((linked != 0u) ? 22 : 20);
	if (linked == 0u)
	{
		const uint8_t credit_count = credits;
		cycles((credit_count >= 9u) ? 26 : 24);
		if (credit_count >= 9u)
		{
			coin_outputs_clear_c();
			return;
		}
		coin_outputs |= 0xCu;
		cycles(48);
		return;
	}
	const uint8_t separate = separate_credits;
	cycles((separate != 0u) ? 22 : 20);
	if (separate == 0u)
	{
		const uint8_t credit_count = credits;
		cycles((credit_count >= 2u) ? 26 : 24);
		if (credit_count >= 2u)
		{
			coin_outputs_clear_c();
			return;
		}
		cycles(10);
		coin_outputs |= 0xCu;
		cycles(48);
		return;
	}
	uint8_t outputs = coin_outputs | 0xCu;
	const uint8_t credit_count = credits;
	cycles((credit_count == 0u) ? 42 : 40);
	if (credit_count != 0u)
	{
		outputs &= ~4u;
		cycles(8);
	}
	const uint8_t passes = coin_pass_count;
	cycles((passes == 0u) ? 22 : 20);
	if (passes != 0u)
	{
		outputs &= ~8u;
		cycles(8);
	}
	coin_outputs = outputs;
	cycles(28);
}

/* Slot 6, the kernel's own housekeeping task, once per pass of the scheduler: on a frame's tick (every
   pass in turbo mode or with the debug switch C's bit 0, else when frame_tick_poll says a frame has come)
   counts the sleeping tasks down (those whose scratch byte +0x1F is 0), waking each whose count runs
   out; then yields, and after that, unless a rescan is asked for, spawns the next request of the spawn
   ring (a long: the task_entry_table offset in the high word's high byte, the first argument in its low
   byte, the second argument in the low word; negative for none) if a dynamic slot is free. */
void kernel_service_task(void)
{
	bool tick = false;

	for (;;)
	{
		sleep_tick_ran = 0u;
		const uint8_t turbo_on = turbo_mode;
		cycles((turbo_on != 0u) ? 38 : 36);
		if (turbo_on != 0u)
			tick = true;
		else
		{
			const uint8_t debug = debug_mode;
			cycles((debug == 0u) ? 22 : 20);
			if (debug != 0u)
			{
				const uint8_t switches = debug_switches_c;
				cycles((switches & 1u) != 0u ? 26 : 24);
				tick = (switches & 1u) != 0u;
			}
			if (!tick)
			{
				cycles(20);
				const bool frame_came = frame_tick_poll();
				cycles((!frame_came) ? 10 : 8);
				tick = frame_came;
			}
		}
		if (tick)
		{
			tick = false;
			sleep_tick_ran = 1u;
			ram_ptr<struct task> task = pointer_to(0xFFFF0000u);
			uint16_t count = 0xFu;
			uint16_t remaining = 0;
			cycles(32);
			do
			{
				const uint8_t scratch_1f = task->scratch_1f;
				cycles((scratch_1f != 0u) ? 22 : 20);
				if (scratch_1f == 0u)
				{
					const uint8_t state = task->state;
					cycles((state != TASK_SLEEPING) ? 26 : 24);
					if (state == TASK_SLEEPING)
					{
						const uint8_t sleep_count = task->sleep_count;
						task->sleep_count = sleep_count - 1u;
						cycles((sleep_count != 1u) ? 26 : 24);
						if (sleep_count == 1u)
						{
							task->state = TASK_RUNNABLE;
							cycles(16);
						}
					}
				}
				remaining = count - 1u;
				count = remaining;
				task = task + 1;
				cycles((remaining != 0xFFFFu) ? 18 : 22);
			} while (remaining != 0xFFFFu);
		}
		cycles(18);
		task_yield();
		const uint8_t rescan = rescan_flag;
		cycles((rescan != 0u) ? 22 : 20);
		if (rescan == 0u)
		{
			const uint16_t free_count = free_tcb_count;
			cycles((free_count == 0u) ? 22 : 20);
			if (free_count != 0u)
			{
				const uint16_t cursor = spawn_read_cursor;
				const uint32_t request = AT32(spawn_request_ring((uint32_t)(int16_t)cursor), -3);
				uint32_t request_bits = request;
				cycles((int32_t)request >= 0 ? 48 : 50);
				if ((int32_t)request >= 0)
				{
					AT32(spawn_request_ring((uint32_t)(int16_t)cursor), -3) = 0xFFFFFFFFu;
					spawn_read_cursor = (cursor + 4u) & 0xFCu;
					const uint16_t arg1 = (uint16_t)request_bits;
					request_bits = (request_bits << 16) | (request_bits >> 16);
					const uint16_t table_offset = (uint16_t)request_bits >> 8;
					request_bits = request_bits & 0xFFu;
					const uint32_t entry = PROGRAM32(task_entry_table_ADDRESS + table_offset);
					cycles(128);
					task_spawn((uint16_t)request_bits, arg1, entry);
					continue;
				}
			}
		}
		cycles(10);
	}
}

/* Sleeps a frame at a time until a dynamic slot is free, then spawns the task whose task_entry_table
   offset is 'task_entry's high byte, with its low byte and 'task_arg' for its arguments. D2 the
   table offset, D3 'task_entry' as it came, if the task slept (D2 and D3 as the original leaves them).
   'entry_offset' the task table offset in its low word (the original's D2). 'kept_entry' the task entry as it came,
   if the task slept (the original's D3). */
void task_spawn_when_free(uint16_t task_entry, uint16_t task_arg, uint32_t &entry_offset, uint32_t &kept_entry)
{
	uint16_t saved_entry = (uint16_t)kept_entry;

	for (;;)
	{
		const uint16_t free_count = free_tcb_count;
		cycles((free_count == 0u) ? 22 : 20);
		if (free_count != 0u)
			break;
		saved_entry = (uint16_t)task_entry;
		const uint16_t sleep_frames = 1u;
		cycles(26);
		task_sleep(sleep_frames);
		task_entry = (uint16_t)saved_entry;
		cycles(14);
	}
	const uint16_t table_offset = task_entry >> 8;
	task_entry &= 0xFFu;
	const uint32_t entry = PROGRAM32(task_entry_table_ADDRESS + table_offset);
	cycles(62);
	task_spawn(task_entry, task_arg, entry);
	set_low_word(entry_offset, table_offset);
	set_low_word(kept_entry, saved_entry);
}
