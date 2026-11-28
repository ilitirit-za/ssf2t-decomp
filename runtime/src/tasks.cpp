/**
 *    Name:        tasks.c
 *    Description: native stacks for the game's tasks (host/tasks.h): fibers on Windows, the registers on the
 *                 task's stack on the Switch and Android (aarch64), ucontext elsewhere
 *    Version:     0.1.0
 *    Created:     29-10-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 */
#if defined(__APPLE__) && !defined(_XOPEN_SOURCE)
#define _XOPEN_SOURCE 600    /* (macOS keeps the ucontext routines behind it, and marks them deprecated) */
#endif
#include "host/tasks.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the C of a task nests as deep as the game's calls do, with the locals of the generated code */
#define TASK_STACK_SIZE (16u << 20)

#ifdef _WIN32

/* Windows x64: our own switch between stacks, not fibers (a fiber's saved context is the system's, which a save state
   cannot copy). A task's registers are kept on its own stack: the switch pushes what the x64 calling convention has a
   callee keep (RBX, RBP, RDI, RSI, R12-R15, XMM6-XMM15) and the thread's stack bounds in its TIB (the stack's base,
   its limit and its allocation, which stack probes and exception handling read: gs:[8], gs:[16], gs:[0x1478]), keeps
   the stack pointer in the task and takes the other task's. Boost.Context's Windows context does the same */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define TASK_SLOTS 64

struct host_task
{
	void *sp;              /* the stack pointer it was set aside at (its registers are just above) */
	void *stack;
	void (*start)(void);
	bool live;
};
#define TASK_LOW(task) ((unsigned char *)(task)->sp)    /* (the lowest stack address in use: its saved registers) */

extern "C" void host_task_swap(void **save_sp, void *load_sp);
extern "C" void host_task_trampoline(void);
extern "C" void host_task_entry(void);

static host_task main_task;
static host_task *current;
static host_task slots[TASK_SLOTS];

host_task *host_task_main(void)
{
	if (!current)
		current = &main_task;
	return &main_task;
}

extern "C" void host_task_entry(void)
{
	current->start();
	fprintf(stderr, "A task came to its end\n");
	exit(3);
}

/* The frame a new task's first switch pops: what host_task_swap pushes, then the trampoline as its return address */
static void *first_frame(host_task *task)
{
	uint64_t *top = (uint64_t *)((unsigned char *)task->stack + TASK_STACK_SIZE);
	unsigned char *frame;
	uint64_t *words;

	top -= 4;    /* (room above: the trampoline aligns and calls) */
	frame = (unsigned char *)top - (10 * 16 + 3 * 8 + 8 * 8 + 8);    /* (16-byte aligned: XMM saves are movaps) */
	memset(frame, 0, (size_t)((unsigned char *)top - frame));
	words = (uint64_t *)frame;
	/* the layout host_task_swap pops, from the stack pointer up: XMM6-15 (160 bytes), the TIB's allocation, limit and
	   base, R15 R14 R13 R12 RSI RDI RBX RBP, then the return address */
	words[160 / 8 + 0] = (uint64_t)(uintptr_t)task->stack;                                   /* DeallocationStack */
	words[160 / 8 + 1] = (uint64_t)(uintptr_t)task->stack;                                   /* StackLimit */
	words[160 / 8 + 2] = (uint64_t)(uintptr_t)((unsigned char *)task->stack + TASK_STACK_SIZE);   /* StackBase */
	words[160 / 8 + 3 + 8] = (uint64_t)(uintptr_t)host_task_trampoline;
	return frame;
}

host_task *host_task_create(void (*start)(void))
{
	host_task *task = NULL;

	for (int index = 0; index < TASK_SLOTS && !task; index++)
		if (!slots[index].live)
			task = &slots[index];
	if (task && !task->stack)
		task->stack = VirtualAlloc(NULL, TASK_STACK_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	if (!task || !task->stack)
	{
		fprintf(stderr, "A task could not be created\n");
		exit(3);
	}
	task->live = true;
	task->start = start;
	task->sp = first_frame(task);
	return task;
}

void host_task_switch(host_task *to)
{
	host_task *from = current;

	if (to == from)
		return;
	current = to;
	host_task_swap(&from->sp, to->sp);
}

void host_task_destroy(host_task *task)
{
	if (!task || task == current || task == &main_task)
		return;
	task->live = false;
}

#if defined(__GNUC__)
/* (GCC's and Clang's assembler; MSVC builds runtime/src/tasks_win64.asm, the same in MASM) */
__asm__(
	".text\n"
	".globl host_task_swap\n"
	"host_task_swap:\n"
	"	pushq %rbp\n"
	"	pushq %rbx\n"
	"	pushq %rdi\n"
	"	pushq %rsi\n"
	"	pushq %r12\n"
	"	pushq %r13\n"
	"	pushq %r14\n"
	"	pushq %r15\n"
	"	pushq %gs:0x08\n"           /* StackBase */
	"	pushq %gs:0x10\n"           /* StackLimit */
	"	pushq %gs:0x1478\n"         /* DeallocationStack */
	"	subq $160, %rsp\n"           /* (11 pushes from a call's entry: aligned again) */
	"	movaps %xmm6, 0x00(%rsp)\n"
	"	movaps %xmm7, 0x10(%rsp)\n"
	"	movaps %xmm8, 0x20(%rsp)\n"
	"	movaps %xmm9, 0x30(%rsp)\n"
	"	movaps %xmm10, 0x40(%rsp)\n"
	"	movaps %xmm11, 0x50(%rsp)\n"
	"	movaps %xmm12, 0x60(%rsp)\n"
	"	movaps %xmm13, 0x70(%rsp)\n"
	"	movaps %xmm14, 0x80(%rsp)\n"
	"	movaps %xmm15, 0x90(%rsp)\n"
	"	movq %rsp, (%rcx)\n"
	"	movq %rdx, %rsp\n"
	"	movaps 0x00(%rsp), %xmm6\n"
	"	movaps 0x10(%rsp), %xmm7\n"
	"	movaps 0x20(%rsp), %xmm8\n"
	"	movaps 0x30(%rsp), %xmm9\n"
	"	movaps 0x40(%rsp), %xmm10\n"
	"	movaps 0x50(%rsp), %xmm11\n"
	"	movaps 0x60(%rsp), %xmm12\n"
	"	movaps 0x70(%rsp), %xmm13\n"
	"	movaps 0x80(%rsp), %xmm14\n"
	"	movaps 0x90(%rsp), %xmm15\n"
	"	addq $160, %rsp\n"
	"	popq %gs:0x1478\n"
	"	popq %gs:0x10\n"
	"	popq %gs:0x08\n"
	"	popq %r15\n"
	"	popq %r14\n"
	"	popq %r13\n"
	"	popq %r12\n"
	"	popq %rsi\n"
	"	popq %rdi\n"
	"	popq %rbx\n"
	"	popq %rbp\n"
	"	ret\n"
	".globl host_task_trampoline\n"
	"host_task_trampoline:\n"
	"	andq $-16, %rsp\n"
	"	subq $32, %rsp\n"           /* (the callee's home space) */
	"	call host_task_entry\n"
	"	ud2\n");
#endif

#elif defined(__aarch64__) && (defined(__SWITCH__) || defined(__ANDROID__))

/* The Switch's C library and Android's have no ucontext: a task's registers are kept on its own stack. What
   a call keeps for its caller (AAPCS64: x19-x29, the return address x30, d8-d15) is pushed where the task
   stops and popped where it goes on; the stack pointer is all the task keeps beside it */
#define SAVED_BYTES 160    /* x19-x30 and d8-d15, 8 bytes each */

void host_switch_stacks(void **from_stack, void *to_stack);

__asm__(
	".text\n"
	".global host_switch_stacks\n"
	".type host_switch_stacks, %function\n"
	"host_switch_stacks:\n"
	"	sub sp, sp, #160\n"
	"	stp x19, x20, [sp, #0]\n"
	"	stp x21, x22, [sp, #16]\n"
	"	stp x23, x24, [sp, #32]\n"
	"	stp x25, x26, [sp, #48]\n"
	"	stp x27, x28, [sp, #64]\n"
	"	stp x29, x30, [sp, #80]\n"
	"	stp d8, d9, [sp, #96]\n"
	"	stp d10, d11, [sp, #112]\n"
	"	stp d12, d13, [sp, #128]\n"
	"	stp d14, d15, [sp, #144]\n"
	"	mov x2, sp\n"
	"	str x2, [x0]\n"
	"	mov sp, x1\n"
	"	ldp x19, x20, [sp, #0]\n"
	"	ldp x21, x22, [sp, #16]\n"
	"	ldp x23, x24, [sp, #32]\n"
	"	ldp x25, x26, [sp, #48]\n"
	"	ldp x27, x28, [sp, #64]\n"
	"	ldp x29, x30, [sp, #80]\n"
	"	ldp d8, d9, [sp, #96]\n"
	"	ldp d10, d11, [sp, #112]\n"
	"	ldp d12, d13, [sp, #128]\n"
	"	ldp d14, d15, [sp, #144]\n"
	"	add sp, sp, #160\n"
	"	ret\n"
	".size host_switch_stacks, .-host_switch_stacks\n");

struct host_task
{
	void *stack_pointer;    /* where it stopped: its registers on top */
	void *stack;
	void (*start)(void);
};

static host_task main_task;
static host_task *current;

host_task *host_task_main(void)
{
	if (!current)
		current = &main_task;
	return &main_task;
}

static void run_task(void)
{
	current->start();
	fprintf(stderr, "A task came to its end\n");
	exit(3);
}

host_task *host_task_create(void (*start)(void))
{
	host_task *task = calloc(1, sizeof(*task));
	uint64_t *registers;

	if (task)
		task->stack = malloc(TASK_STACK_SIZE);
	if (!task || !task->stack)
	{
		fprintf(stderr, "A task could not be created\n");
		exit(3);
	}
	task->start = start;
	/* its first switch pops registers that return into run_task, at the top of its stack (16-byte aligned) */
	registers = (uint64_t *)(((uintptr_t)task->stack + TASK_STACK_SIZE - SAVED_BYTES) & ~(uintptr_t)15);
	memset(registers, 0, SAVED_BYTES);
	registers[11] = (uint64_t)(uintptr_t)run_task;    /* (x30: where the first ret goes) */
	task->stack_pointer = registers;
	return task;
}

void host_task_switch(host_task *to)
{
	host_task *from = current;

	if (to == from)
		return;
	current = to;
	host_switch_stacks(&from->stack_pointer, to->stack_pointer);
}

void host_task_destroy(host_task *task)
{
	if (!task || task == current || task == &main_task)
		return;
	free(task->stack);
	free(task);
}

#else

#include <ucontext.h>

#ifdef __APPLE__
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

/* The tasks come from a pool of slots whose stacks are allocated once and kept, so that a task is always at the same
   addresses: a save state (host_tasks_save) is the slots' contexts and the parts of their stacks in use, and loading
   one puts them back where they were, every pointer into a stack still good */
#define TASK_SLOTS 64
#define STACK_MARGIN 4096u    /* below the deepest place a task was seen at: swapcontext's own frame */

struct host_task
{
	ucontext_t context;
	void *stack;
	void (*start)(void);
	unsigned char *low;    /* the lowest stack address in use when the task was last set aside (none: never run) */
	bool live;
};
#define TASK_LOW(task) ((task)->low)

static host_task main_task;
static host_task *current;
static host_task slots[TASK_SLOTS];

host_task *host_task_main(void)
{
	if (!current)
		current = &main_task;
	return &main_task;
}

static void run_task(void)
{
	current->start();
	fprintf(stderr, "A task came to its end\n");
	exit(3);
}

host_task *host_task_create(void (*start)(void))
{
	host_task *task = NULL;

	for (int index = 0; index < TASK_SLOTS && !task; index++)
		if (!slots[index].live)
			task = &slots[index];
	if (task && !task->stack)
		task->stack = malloc(TASK_STACK_SIZE);
	if (!task || !task->stack || getcontext(&task->context) != 0)
	{
		fprintf(stderr, "A task could not be created\n");
		exit(3);
	}
	task->live = true;
	task->start = start;
	task->low = NULL;
	task->context.uc_stack.ss_sp = task->stack;
	task->context.uc_stack.ss_size = TASK_STACK_SIZE;
	task->context.uc_link = NULL;
	makecontext(&task->context, run_task, 0);
	return task;
}

void host_task_switch(host_task *to)
{
	host_task *from = current;
	unsigned char here;

	if (to == from)
		return;
	from->low = &here;
	current = to;
	swapcontext(&from->context, &to->context);
}

void host_task_destroy(host_task *task)
{
	if (!task || task == current || task == &main_task)
		return;
	task->live = false;    /* (its stack stays, for the slot's next task) */
}

#endif

#if !(defined(__aarch64__) && (defined(__SWITCH__) || defined(__ANDROID__)))
#ifndef STACK_MARGIN
#define STACK_MARGIN 4096u    /* below the deepest place a task was seen at: the switch's own frame */
#endif

/* ---- save states: every slot's context and the part of its stack in use ---- */

static size_t stack_used(const host_task *task)
{
	const unsigned char *top = (const unsigned char *)task->stack + TASK_STACK_SIZE;
	const unsigned char *low = TASK_LOW(task) ? TASK_LOW(task) - STACK_MARGIN : top - STACK_MARGIN;

	if (low < (const unsigned char *)task->stack)
		low = (const unsigned char *)task->stack;
	return (size_t)(top - low);
}

bool host_tasks_can_save(void)
{
	return true;
}

size_t host_tasks_save(void *into, size_t room)
{
	unsigned char *out = (unsigned char *)into;
	size_t size = 0;

	for (int index = 0; index < TASK_SLOTS; index++)
	{
		host_task *task = &slots[index];
		const size_t used = task->live && task != current ? stack_used(task) : 0;
		const size_t need = sizeof(*task) + sizeof(size_t) + used;

		if (task->live && task == current)
		{
			fprintf(stderr, "A task's state was saved while it ran\n");
			exit(3);
		}
		if (out && size + need <= room)
		{
			memcpy(out + size, task, sizeof(*task));
			memcpy(out + size + sizeof(*task), &used, sizeof(used));
			if (used)
				memcpy(out + size + sizeof(*task) + sizeof(used), (unsigned char *)task->stack + TASK_STACK_SIZE - used,
					used);
		}
		size += need;
	}
	return size;
}

void host_tasks_load(const void *from)
{
	const unsigned char *in = (const unsigned char *)from;

	for (int index = 0; index < TASK_SLOTS; index++)
	{
		host_task *task = &slots[index];
		void *stack = task->stack;
		size_t used;

		memcpy(task, in, sizeof(*task));
		memcpy(&used, in + sizeof(*task), sizeof(used));
		in += sizeof(*task) + sizeof(used);
		/* (a slot keeps the stack it has: a state that had a task where this run has none takes it at load) */
		if (task->live && !stack && !task->stack)
			stack = malloc(TASK_STACK_SIZE);
		task->stack = stack ? stack : task->stack;
		if (used)
			memcpy((unsigned char *)task->stack + TASK_STACK_SIZE - used, in, used);
		in += used;
	}
}

#else
bool host_tasks_can_save(void)
{
	return false;    /* (the aarch64 tasks' are still to be done) */
}

size_t host_tasks_save(void *into, size_t room)
{
	(void)into;
	(void)room;
	return 0;
}

void host_tasks_load(const void *from)
{
	(void)from;
}
#endif

host_task *host_task_current(void)
{
	return current;
}
