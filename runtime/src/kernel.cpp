/**
 *    Name:        kernel.c
 *    Description: the switches of the program's kernel between its tasks, which the board makes for the decompiled
 *                 C (the profile's BOARD_CODE): a host task for each task control block
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    The program's kernel (the scheduler 00022C, its resume arms 00029A-0002C5 and its traps)
 *    runs each task on a stack of its own: the scheduler dispatches one by switching to its stack and returning into
 *    it with RTE, and a task gives the CPU back with a trap that keeps its stack pointer and its PC in its control
 *    block and goes back to the scheduler's (sched_return 000290). The C has no stacks of the 68000's: the board keeps
 *    each task's C on a host task of its own (host/tasks.h) and switches between them where the original switches
 *    stacks.
 *
 *    A control block is 32 bytes of the work RAM from FF0000, 16 of them: its state (0 free, 1 sleeping, 2 blocked,
 *    4 runnable, 8 running, 12 to be started) and, from its byte 4, its entry. kernel_dispatch takes the state as the
 *    scheduler's table does (sched_state_table 000284): 4 and 8 resume the task where it gave the CPU back, 12 starts
 *    it afresh at its entry, in user mode with the interrupts on; 4 and 12 become 8. The task runs until it gives the
 *    CPU back: kernel_leave (sleep, yield) goes on when the task is dispatched again; kernel_end (exit, restart) never
 *    does, and the host task is let go once the scheduler runs again.
 *
 *    What the original keeps of a task that the C has no use for, its stack pointer and the PC and status register
 *    its trap's frame holds (the control block's bytes 2-11), and the scheduler's own stack pointer (FF0200) are not
 *    written: the C does not read them, and the comparisons with the reference leave them out (game/frame.h).
 */
#include "game/support.h"

#include "cps2/machine.h"
#include "host/tasks.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TASKS          0xFF0000u
#define TASK_COUNT     16
#define TASK_SIZE      0x20u
#define CURRENT_TASK   0xFF0204u    /* kern_curr_tcb */

/* the status register's system byte, the runtime's (game_program.c) */
uint32_t program_status(void);
void program_set_status(uint32_t value);
/* the code at an address, which the board runs (game_program.c) */
void (*program_code_at(uint32_t address))(void);

typedef struct
{
	host_task *host;
	uint32_t status;    /* the status register the task gave the CPU back with */
} task;

static task tasks[TASK_COUNT];
static host_task *scheduler;
static int running = -1;            /* the task the scheduler dispatched, -1 none */
static host_task *ended;            /* a host task to let go once the scheduler runs again */
static uint32_t starting;           /* the entry of the task being started */

static void start_task(void)
{
	void (*entry)(void) = program_code_at(starting);

	/* (the interrupts the scheduler's mask held back come in as the task's status register lets them, before its
	   first instruction: sched_start's "move #$0, SR") */
	take_interrupts();
	entry();
	fprintf(stderr, "68000 stopped: the task started at %06X came to its end (frame %llu)\n", (unsigned)starting,
		(unsigned long long)cps2_board.frame);
	exit(3);
}

/* back to the scheduler, from the running task */
static void back_to_scheduler(void)
{
	tasks[running].status = program_status();
	host_task_switch(scheduler);
}

/* The 68000's time of the kernel's code the board does in place of (game/program.h, m68000/timing.py's cycles of
   each instruction): the dispatch (0x00026C-0x000282) and its arm by the task's state, a fresh start (0x0002B0) or a
   resume (0x00029A, with the state set; 0x0002A0); a task's leave (0x0009F2 or 0x000A12) or end (0x0009A4...) and the
   scheduler's return from it (0x000290-0x000298, to 0x00024C); trap 12's mask (0x000B70) and trap 14 (0x000B94) */
#define DISPATCH_CYCLES      98u
#define RESUME_SET_CYCLES    96u
#define RESUME_CYCLES        80u
#define START_CYCLES         76u
#define BACK_CYCLES          52u
#define LEAVE_CYCLES         (70u + BACK_CYCLES)
#define END_CYCLES           (10u + BACK_CYCLES)
#define SET_IPL_CYCLES       48u    /* (2 more with the mask going to 6: the branch taken) */
#define BOOT_TO_MAIN_CYCLES  56u

void kernel_dispatch(uint32_t tcb)
{
	const uint32_t index = ((tcb & 0xFFFFFFu) - TASKS) / TASK_SIZE;
	uint8_t *state = cps2_work_ram_byte(tcb & 0xFFFFFFu);
	const uint32_t scheduler_status = program_status();

	if ((tcb & 0xFFFFFFu) < TASKS || index >= TASK_COUNT || (tcb & 0x1Fu))
	{
		fprintf(stderr, "68000 stopped: a dispatch of no task control block, %06X (frame %llu)\n", (unsigned)tcb,
			(unsigned long long)cps2_board.frame);
		exit(3);
	}
	if (!scheduler)
		scheduler = host_task_current();
	*(uint32_t *)cps2_work_ram_at(CURRENT_TASK, 4u) = tcb;
	program_cycles += DISPATCH_CYCLES + (*state == 4 ? RESUME_SET_CYCLES : *state == 8 ? RESUME_CYCLES : START_CYCLES);
	switch (*state)
	{
	case 4:
		*state = 8;
		/* fall through */
	case 8:
		if (!tasks[index].host)
		{
			fprintf(stderr, "68000 stopped: a resume of a task that never started (block %u, frame %llu)\n",
				(unsigned)index, (unsigned long long)cps2_board.frame);
			exit(3);
		}
		program_set_status(tasks[index].status);
		break;
	case 12:
		*state = 8;
		if (tasks[index].host)
		{
			/* (a task restarted at a new entry: its old host task is set aside where it ended) */
			if (tasks[index].host != ended)
				host_task_destroy(tasks[index].host);
		}
		starting = *(const uint32_t *)cps2_work_ram_at(tcb + 4u, 4u) & 0xFFFFFFu;
		tasks[index].host = host_task_create(start_task);
		program_set_status(0u);    /* user mode, the interrupts on (sched_start 0002C0 "move #$0, SR") */
		break;
	default:
		fprintf(stderr, "68000 stopped: a dispatch of a task in state %u (frame %llu)\n", (unsigned)*state,
			(unsigned long long)cps2_board.frame);
		exit(3);
	}
	running = (int)index;
	host_task_switch(tasks[index].host);
	running = -1;
	program_set_status(scheduler_status);
	if (ended)
	{
		host_task_destroy(ended);
		ended = NULL;
	}
}

void kernel_leave(void)
{
	const int index = running;

	if (index < 0)
	{
		fprintf(stderr, "68000 stopped: a task gave the CPU back with no task running (frame %llu)\n",
			(unsigned long long)cps2_board.frame);
		exit(3);
	}
	program_cycles += LEAVE_CYCLES;
	back_to_scheduler();
	/* (dispatched again: kernel_dispatch put its status register back, with the RTE that lets in what the
	   scheduler's mask held back) */
	take_interrupts();
}

void kernel_end(void)
{
	const int index = running;

	if (index < 0)
	{
		fprintf(stderr, "68000 stopped: a task ended with no task running (frame %llu)\n",
			(unsigned long long)cps2_board.frame);
		exit(3);
	}
	program_cycles += END_CYCLES;
	ended = tasks[index].host;
	tasks[index].host = NULL;
	host_task_switch(scheduler);
	fprintf(stderr, "68000 stopped: an ended task went on (frame %llu)\n", (unsigned long long)cps2_board.frame);
	exit(3);
}

void kernel_set_ipl(uint32_t d0)
{
	/* trap 12 (000B70): the mask of the status register its caller goes back with, 6 or 0 */
	const uint32_t status = program_status();

	program_cycles += SET_IPL_CYCLES + ((d0 & 0xFFu) ? 2u : 0u);
	program_set_status((status & ~0x0700u) | ((d0 & 0xFFu) ? 0x0600u : 0u));
	take_interrupts();    /* (the RTE: a mask that goes down lets in what waits) */
}

void kernel_boot_to_main(void)
{
	/* trap 14 (000B94): on to kernel_init in supervisor mode, the mask at 6 */
	program_cycles += BOOT_TO_MAIN_CYCLES;
	program_set_status(0x2600u);
}

void kernel_reset(void)
{
	/* (the board's reset: every task's host task let go, as the program starts again with none; called from the
	   port's task, so none of them is running) */
	for (int index = 0; index < TASK_COUNT; index++)
	{
		if (tasks[index].host != ended)
			host_task_destroy(tasks[index].host);
		tasks[index].host = NULL;
		tasks[index].status = 0u;
	}
	host_task_destroy(ended);
	ended = NULL;
	scheduler = NULL;
	running = -1;
	starting = 0u;
}

/* (game/state.h) the kernel's own: which host task each block runs on, the scheduler's, the one running and ending */
extern "C" size_t kernel_state_save(void *into, size_t room)
{
	unsigned char *out = (unsigned char *)into;
	const size_t size = sizeof(tasks) + sizeof(scheduler) + sizeof(running) + sizeof(ended) + sizeof(starting);

	if (out && size <= room)
	{
		memcpy(out, tasks, sizeof(tasks));
		out += sizeof(tasks);
		memcpy(out, &scheduler, sizeof(scheduler));
		out += sizeof(scheduler);
		memcpy(out, &running, sizeof(running));
		out += sizeof(running);
		memcpy(out, &ended, sizeof(ended));
		out += sizeof(ended);
		memcpy(out, &starting, sizeof(starting));
	}
	return size;
}

extern "C" void kernel_state_load(const void *from)
{
	const unsigned char *in = (const unsigned char *)from;

	memcpy(tasks, in, sizeof(tasks));
	in += sizeof(tasks);
	memcpy(&scheduler, in, sizeof(scheduler));
	in += sizeof(scheduler);
	memcpy(&running, in, sizeof(running));
	in += sizeof(running);
	memcpy(&ended, in, sizeof(ended));
	in += sizeof(ended);
	memcpy(&starting, in, sizeof(starting));
}
