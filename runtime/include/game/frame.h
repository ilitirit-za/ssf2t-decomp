/**
 *    Name:        frame.h
 *    Description: where the 68000 program waits for the next frame, which frame timing runs to, and what it
 *                 waits for of the Z80 as it starts
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    The program's main loop is its task scheduler (0x00022C): it scans
 *    the 16 task control blocks at FF0000, 32 bytes each, and runs one whose state (the block's first byte)
 *    is 4 or more (runnable, resumable, a fresh start); below 4 a task is free, sleeping or blocked, and only
 *    a sleep tick wakes it: the VBLANK interrupt's (frame_service), or the kernel's own service task's.
 *
 *    The service task (block 6, kernel_service_task 0x000DE2) never sleeps: it yields, so it is runnable on
 *    every pass. Each turn it may run an extra sleep tick (when the game's speed setting asks: 0x0E9936
 *    counts the scheduler's passes against the setting, the Turbo speeds), and drains at most one deferred
 *    spawn request from the ring at FF80AA (read cursor FF8020; a negative entry is empty) when the
 *    scheduler is not rescanning (FF020E) and a block is free (the count at FF020C).
 *
 *    So the program has nothing to do until the next frame when the scheduler comes back to the top of its
 *    pass (after it clears its rescan flag) with no task runnable but the service task, and the service task has no request it can drain. The
 *    Turbo speeds' extra ticks hang on how many passes the 68000 makes in a frame, its spare time: frame
 *    timing makes one pass of them a frame, which matches the board at the normal speed only. And this set
 *    plays at TURBO 1 unless the operator says otherwise: over tests/controls/coin_start.txt the board's pace
 *    makes 154860 passes and 115 extra ticks, frame timing 2601 and 3. Cycle timing
 *    (game/program.h) keeps the 68000's time instead, from the cycles the C says its instructions take: the
 *    board's next line comes at the frame wait once the program's clock has reached it, so the program makes
 *    its spare passes as the board's does, and the Turbo speeds play as on the board.
 *
 *    As it starts (0x000568) the program lets the Z80 go and waits for its sound program to write 0x77 to the
 *    last byte of the RAM they share (619FFF, the Z80's CFFF).
 */
#ifndef GAME_FRAME_H
#define GAME_FRAME_H

#include "cps2/machine.h"

#include <stdbool.h>
#include <stdint.h>

/* the top of the scheduler's pass, past its clear of the rescan flag (00022C "clr.b -$7df2(A5)"): MAME's core takes
   an interrupt the board raises there after that instruction, whose handler sets the flag again (frame_service
   001D26), and the C takes it where its frame wait is */
#define GAME_FRAME_WAIT       0x000230u
#define GAME_TASKS            0xFF0000u
#define GAME_TASK_COUNT       16
#define GAME_TASK_SIZE        0x20u
#define GAME_TASK_RUNNABLE    4            /* the least state the scheduler runs */
#define GAME_SERVICE_TASK     6            /* the kernel's service task's block */
#define GAME_RESCAN           0xFF020Eu
#define GAME_FREE_TASKS       0xFF020Cu
#define GAME_SPAWN_RING       0xFF80AAu
#define GAME_SPAWN_READ       0xFF8020u

/* Whether the main loop, at GAME_FRAME_WAIT, finds nothing to do until the next frame: no task runnable but
   the service task, which has no spawn request to drain */
static inline bool game_frame_idle(void)
{
	uint32_t task, cursor;

	for (task = 0; task < GAME_TASK_COUNT; task++)
		if (task != GAME_SERVICE_TASK
			&& *cps2_work_ram_byte(GAME_TASKS + task * GAME_TASK_SIZE) >= GAME_TASK_RUNNABLE)
			return false;
	if (*cps2_work_ram_byte(GAME_RESCAN) != 0)
		return true;
	if (*(const uint16_t *)cps2_work_ram_at(GAME_FREE_TASKS, 2u) == 0)
		return true;
	cursor = *(const uint16_t *)cps2_work_ram_at(GAME_SPAWN_READ, 2u);
	/* (the request's high byte: its sign) */
	return (*cps2_work_ram_byte(GAME_SPAWN_RING + (uint32_t)(int16_t)cursor) & 0x80u) != 0;
}

/* The Z80's sound program's answer as it starts: it writes this byte at this address of its own */
#define GAME_SOUND_READY_ADDRESS 0xCFFFu
#define GAME_SOUND_READY_VALUE   0x77u

/* What only the 68000 keeps in the work RAM, which the decompiled program does not (its kernel's switches are the
   board's: runtime/src/kernel.cpp), left out of the state the two compare: each task control block's saved status
   register, PC and user stack pointer (bytes 2-11); kern_saved_ssp (FF0200); the tasks' stacks (tcb_stack_table
   000BA2: 128 bytes each below FF0290 + 0x80 n, FF0210-FF0A0F); sound_req_save (FF0A66-FF0A79), five registers
   the sound requests keep in a global as their callee-saved scratch; and the supervisor's stack, from FFFFFF down
   (kernel_init's "lea $0000.w, A7" at 0000C0) */
static const uint32_t GAME_STATE_SKIPS[][2] = {
	{ 0xFF0002u, 0xFF000Cu }, { 0xFF0022u, 0xFF002Cu }, { 0xFF0042u, 0xFF004Cu }, { 0xFF0062u, 0xFF006Cu },
	{ 0xFF0082u, 0xFF008Cu }, { 0xFF00A2u, 0xFF00ACu }, { 0xFF00C2u, 0xFF00CCu }, { 0xFF00E2u, 0xFF00ECu },
	{ 0xFF0102u, 0xFF010Cu }, { 0xFF0122u, 0xFF012Cu }, { 0xFF0142u, 0xFF014Cu }, { 0xFF0162u, 0xFF016Cu },
	{ 0xFF0182u, 0xFF018Cu }, { 0xFF01A2u, 0xFF01ACu }, { 0xFF01C2u, 0xFF01CCu }, { 0xFF01E2u, 0xFF01ECu },
	{ 0xFF0200u, 0xFF0204u },
	{ 0xFF0210u, 0xFF0A10u },
	{ 0xFF0A66u, 0xFF0A7Au },
	{ 0xFFFF00u, 0x1000000u },
};
#define GAME_STATE_SKIP_COUNT ((uint32_t)(sizeof(GAME_STATE_SKIPS) / sizeof(GAME_STATE_SKIPS[0])))

/* The sound request ring's bytes nothing reads (cps2_state_hash_unread), entry by entry. An entry is 16 bytes, D1, D2
   and D3 of the request (sound_req_ring_put 0x007A84) and four never written; sound_ring_drain (0x0079D2) sends bytes
   0-3 and 5-11 to the sound board's shared RAM, where its run_command reads them as a command: bytes 2-3 the code
   (C000-C001), 0-1 a value (C003-C004) only for a control command (code FFxx), 5-7 and 10-11 the pan (C006-C008,
   C009-C00A) and 8-9 its return step (C00B-C00C) only for a sound whose pan move (byte 5's low three bits) is 5 or 6
   (track_pan_starts 0x02AD and adpcm_pan_starts 0x05F5: entries 0x0397/0x03C8 and 0x06DF/0x0710). So byte 4 and
   12-15 are never read, 0-1 of a sound and 5-11 of a control command are not. The requests leave whatever their
   callers had in D1's high word for a sound: the decompiled program (unread sound_req_post d1 high) need not keep it */
#define GAME_SOUND_RING      0xFF0A7Eu
#define GAME_SOUND_RING_SIZE 0x1000u

static inline bool game_state_unread(uint32_t address)
{
	const uint32_t offset = address - GAME_SOUND_RING, place = offset & 0xFu, entry = address - place;
	bool control;

	if (offset >= GAME_SOUND_RING_SIZE)
		return false;
	control = *cps2_work_ram_byte(entry + 2u) == 0xFFu;
	switch (place)
	{
	case 0: case 1:
		return !control;
	case 4: case 12: case 13: case 14: case 15:
		return true;
	case 5: case 6:
		return control;
	default:
		break;
	}
	{
		/* (the pan move: 0 reads the pan alone, 1 its step too, 2-7 its swing too, 5 and 6 the return step too) */
		const uint8_t move = *cps2_work_ram_byte(entry + 5u) & 7u;

		switch (place)
		{
		case 7:
			return control || move < 2u;
		case 8: case 9:
			return control || (move != 5u && move != 6u);
		case 10: case 11:
			return control || move < 1u;
		default:
			return false;
		}
	}
}

#endif
