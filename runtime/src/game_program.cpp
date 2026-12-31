/**
 *    Name:        game_program.c
 *    Description: the decompiled 68000 program (src/) as a port runs it: its reset, its run on
 *                 a stack of its own, the frames, the status register and the interrupts, and its data
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    On the CPS2 board. The program runs with frame timing by default (game/frame.h): instructions take no time, and the board moves on to the
 *    start of its next VBLANK where the scheduler finds nothing to do (frame_wait): the lines of the frame pass at
 *    once (the raster counters count them), and VBLANK begins (line 240), where the board raises IRQ2 and latches
 *    the object list. A raster interrupt the counters raise before then stops the lines at its own line, where the
 *    program, idle, takes it (next_frame). The interrupts are taken there and after a write of the status
 *    register (take_interrupts), as MAME's core takes them between two instructions: the handler of the level's
 *    autovector runs, in supervisor mode with the mask at its level, and RTE (return_from_exception) puts back the
 *    status register the interrupt found.
 *
 *    The program's data is the ROM set's (game/data.h): what the 68000 reads as data, and with the program function
 *    codes (a PC-relative operand: PROGRAM16) what the board deciphers. Only data: the code is the C.
 */
#include "game/support.h"

#include "cps2/machine.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/program.h"
#include "game/input_hook.h"
#include "game/reversal.h"
#include "game/music.h"
#include "game/blink.h"
#include "game/ladder.h"
#include "game/select_place.h"
#include "game/audio_tweaks.h"
#include "game/frame_delay.h"
#include "game/select_time.h"
#include "game/ai_reaction.h"
#include "game/life_bar.h"
#include "game/state.h"
#include "host/tasks.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR_MASK      0xA700u    /* the system byte: trace, supervisor, the interrupt mask */
#define SR_S         0x2000u
#define MAX_DEPTH    16

void (*program_vblank_start)(void);
void (*program_frame_done)(void);
void (*program_raster_line)(int line);
game_reversal_request game_reversal_hook;    /* (game/reversal.h: a port's, NULL but in Training Mode) */
void (*game_state_loaded_hook)(void);        /* (game/state.h: the stage pack's, NULL until one is read) */
void (*program_reset_hook)(void);            /* (game/program.h: likewise) */
game_input_filter game_input_hook;           /* (game/input_hook.h: likewise) */
int game_frame_delay_reduced;                /* (game/frame_delay.h: a port's choice, 0 the original's) */
int game_select_time_long;                   /* (game/select_time.h: likewise) */
int game_ai_reaction_delay;                  /* (game/ai_reaction.h: likewise) */
struct game_ai_seen_state game_ai_seen[2];
/* (game/audio_tweaks.h: the window's changes to the chip's mixing, none of them on at the start) */
game_audio_tweaks game_audio = { 0, 0u, -1, 100, 0, 100, 100, 100, 100, 100 };
uint32_t game_music_voices_off;
game_music_voices_fn game_music_voices_hook;
game_music_choice game_music_hook;           /* (game/music.h: likewise) */
game_blink_filter game_blink_hook;           /* (game/blink.h: the window's menus') */
game_ladder_choice game_ladder_hook;         /* (game/ladder.h: the window's Arcade order) */
game_select_place_choice game_select_place_hook;    /* (game/select_place.h: the window's Akuma place) */
game_life_bar_hold game_life_bar_hook;       /* (game/life_bar.h: Training Mode's infinite health) */

static uint32_t status = 0x2700u;           /* the status register's system byte, as the reset leaves it */
static uint32_t saved[MAX_DEPTH];           /* what each interrupt being handled found */
static size_t depth;
static uint32_t interrupts;
uint64_t program_cycles;                    /* the 68000's time (game/program.h) */
static bool cycle_timing;
static bool fine_timing;                    /* (mode 2) the line taken at every cycles() charge */
uint64_t program_due_at = UINT64_MAX;       /* (fine timing) the clock at which the next line is due */
static bool taking_due;
static host_task *stopped_task;             /* the task the program stopped in (a frame can end inside one) */
#define INTERRUPT_CYCLES 44u                /* an interrupt's own processing, m68000/timing.py's INTERRUPT */
#define RESET_CYCLES     34u                /* the reset's, before the first instruction (MAME's core) */
static host_task *port_task;
static host_task *program_task;             /* the program's own, while it runs or is stopped */

/* the kernel's tasks let go (kernel.c), when the program starts again */
void kernel_reset(void);

/* the last functions and blocks that ran (with tracing on), shown when the program stops */
#define TRACE_SIZE 48
static uint32_t traced[TRACE_SIZE];
static unsigned traced_count;

void game_trace(uint32_t address)
{
	traced[traced_count++ % TRACE_SIZE] = address;
}

void game_trace_block(uint32_t address)
{
	traced[traced_count++ % TRACE_SIZE] = address | 0x80000000u;
}

static void show_trace(void)
{
	if (!traced_count)
		return;
	fprintf(stderr, "the last functions (F) and blocks (B) that ran:");
	for (unsigned index = traced_count > TRACE_SIZE ? traced_count - TRACE_SIZE : 0; index < traced_count; index++)
		fprintf(stderr, " %c%06X", traced[index % TRACE_SIZE] & 0x80000000u ? 'B' : 'F',
			(unsigned)traced[index % TRACE_SIZE] & 0xFFFFFFu);
	fprintf(stderr, "\n");
}

static GAME_NORETURN void stopped(const char *what, uint32_t address)
{
	show_trace();
	fprintf(stderr, "68000 stopped: %s %06X (frame %llu)\n", what, (unsigned)address & 0xFFFFFFu,
		(unsigned long long)cps2_board.frame);
	exit(3);
}

/* ---- the program's data ---- */

const uint8_t *data_at(uint32_t address)
{
	address &= 0xFFFFFFu;
	if (address < GAME_PROGRAM_SIZE)
		return &game_program[address];
	if (address >= CPS2_WORK_RAM)
		return cps2_work_ram_byte(address);    /* (a pointer the program set to the work RAM) */
	stopped("the program read data where it has none, at", address);
}

/* A record of the program's data, its bytes the other way round (game/support.h): from a few copies (a record is
   read where the C names it: no pointer to one outlives its expression) */
#define RECORD_COPIES 32
#define RECORD_MAX    256u

const void *data_record(uint32_t address, uint32_t size)
{
	static uint8_t copies[RECORD_COPIES][RECORD_MAX];
	static unsigned next;
	uint8_t *copy;

	address &= 0xFFFFFFu;
	if (address >= CPS2_WORK_RAM && address + size <= CPS2_WORK_RAM + CPS2_WORK_RAM_SIZE)
		return cps2_work_ram_at(address, size);    /* (a pointer the program set to the work RAM) */
	if (size > RECORD_MAX || address + size > GAME_PROGRAM_SIZE)
		stopped("the program read a record it has no data for at", address);
	copy = copies[next++ % RECORD_COPIES];
	for (uint32_t at = 0; at < size; at++)
		copy[size - 1u - at] = game_program[address + at];
	return copy;
}

/* Every table of the registry (src/table.c): its place in a copy of the whole program with its elements in the host's
   byte order: the program as it is for a table of bytes, with its words the other way round for one of words, with
   its longs the other way round for one of longs (a copy for each place of the table's address in its element). A
   table read by an index the C does not bound reads on into the program, as the original does. 'program' is the
   program as the table's reads see it: as data (game_program), or with the program function codes, deciphered
   (game_opcodes: a table the code reads PC-relative) */
static uint8_t *swapped_copy(const uint8_t *program, uint32_t element, uint32_t first)
{
	uint8_t *copy = (uint8_t *)malloc(GAME_PROGRAM_SIZE + 8u);

	if (!copy)
		stopped("no memory for the program's tables, at", 0);
	memset(copy, 0, GAME_PROGRAM_SIZE + 8u);
	memcpy(copy, program, GAME_PROGRAM_SIZE);
	for (uint32_t at = first; at + element <= GAME_PROGRAM_SIZE; at += element)
		for (uint32_t low = at, high = at + element - 1u; low < high; low++, high--)
		{
			const uint8_t byte = copy[low];

			copy[low] = copy[high];
			copy[high] = byte;
		}
	return copy;
}

static void load_tables(void)
{
	uint8_t *words[2][2] = { { NULL, NULL }, { NULL, NULL } };
	uint8_t *longs[2][4] = { { NULL, NULL, NULL, NULL }, { NULL, NULL, NULL, NULL } };

	for (size_t index = 0; index < game_table_count; index++)
	{
		const game_table *table = &game_tables[index];
		const uint32_t address = table->address & 0xFFFFFFu;
		const uint8_t *program = table->program ? game_opcodes : game_program;
		uint8_t **copy;

		if (address >= GAME_PROGRAM_SIZE)
			stopped("a table of the program's outside it, at", address);
		if (table->element <= 1)
		{
			*table->data = &program[address];
			continue;
		}
		if (table->element == 2)
			copy = &words[table->program ? 1 : 0][address & 1u];
		else if (table->element == 4)
			copy = &longs[table->program ? 1 : 0][address & 3u];
		else
			stopped("a table of the program's whose elements it cannot copy, at", address);
		if (!*copy)
			*copy = swapped_copy(program, table->element, address % table->element);
		*table->data = &(*copy)[address];
	}
}

/* ---- the code the board runs by address ---- */

void (*program_code_at(uint32_t address))(void)
{
	size_t low = 0, high = game_code_count;

	address &= 0xFFFFFFu;
	while (low < high)
	{
		const size_t middle = (low + high) / 2;

		if (game_code[middle].address < address)
			low = middle + 1;
		else
			high = middle;
	}
	if (low < game_code_count && game_code[low].address == address)
		return game_code[low].function;
	stopped("no code of the program the board runs starts at", address);
}

void invalid_jump(uint32_t address)
{
	stopped("a jump to a place no case of its switch has,", address);
}

void lost_stack(uint32_t address)
{
	stopped("the code keeps a stack the C does not have at", address);
}

/* ---- the status register and the interrupts ---- */

uint32_t program_status(void)
{
	return status;
}

void program_set_status(uint32_t value)
{
	status = value & SR_MASK;
}

void write_status(uint32_t value)
{
	status = value & SR_MASK;
}

void return_from_exception(void)
{
	if (depth)
		status = saved[depth - 1];
}

/* What the code carries in its registers as global variables (src/table.c, where the profile's CARRIED_REGISTERS
   makes any; none otherwise) */
#if defined(__GNUC__)
#ifdef __cplusplus
extern "C" {    /* (as support.h declares them: built as C++, a const at namespace scope is otherwise its file's own) */
#endif
#ifdef __cplusplus
extern __attribute__((weak)) uint32_t *const game_context[1] = { 0 };
extern __attribute__((weak)) const size_t game_context_count = 0;
#else
__attribute__((weak)) uint32_t *const game_context[1] = { 0 };
__attribute__((weak)) const size_t game_context_count = 0;
#endif
#ifdef __cplusplus
}
#endif
#endif

/* An interrupt's handler, with what the code carries in its registers (game_context) put back when it returns, as
   the handlers put back the registers they save (movem.l D0-D7/A0-A6) */
#define MAX_CONTEXT 32

static void run_handler(void (*handler)(void))
{
	uint32_t kept[MAX_CONTEXT];

	if (game_context_count > MAX_CONTEXT)
		stopped("the program carries more values in its registers than the runtime keeps, at", 0);
	for (size_t index = 0; index < game_context_count; index++)
		kept[index] = *game_context[index];
	handler();
	for (size_t index = 0; index < game_context_count; index++)
		*game_context[index] = kept[index];
}

void take_interrupts(void)
{
	for (;;)
	{
		const int level = cps2_irq_level();
		void (*handler)(void);

		if (level == 0 || (uint32_t)level <= (status >> 8 & 7u))
			return;
		if (depth == MAX_DEPTH)
			stopped("too many interrupts nest, at level", (uint32_t)level);
		/* (the vector as the 68000 reads it, as data; the acknowledge clears both lines, irqack_r) */
		handler = program_code_at(data32(4u * (24u + (uint32_t)level)));
		cps2_irq_acknowledge();
		saved[depth++] = status;
		status = (status & ~0x8700u) | SR_S | (uint32_t)level << 8;
		interrupts++;
		program_cycles += INTERRUPT_CYCLES;
		run_handler(handler);
		depth--;
	}
}

/* ---- the frame ---- */

/* The board moves on to the start of its next VBLANK: the lines after the last one began, and this frame's to
   line 240, the raster counters counting them; the frame is drawn when VBLANK starts, before the board's events.
   A raster interrupt the counters ask for before line 240 stops the lines there: the board is at that line, the
   lines down to it are drawn (program_raster_line), and the interrupt is taken where the program is idle, as the
   board takes it mid-frame (its handler reads the counter at 0 and sets the scroll for the lines below); the
   next call goes on from the line after. (One at line 240 comes with VBLANK's, as before.) */
static int next_line = -1;    /* the line the frame's lines go on from; -1 before they begin */

/* (cycle timing) the board's next line starts, by the 68000's time: the lines after VBLANK began are the last
   frame's */
static uint64_t next_line_start(void)
{
	const uint64_t frame = cps2_board.frame + 1u;
	const uint64_t start = (frame - 1u) * CPS2_FRAME_CYCLES;
	const int line = next_line < 0 ? (frame > 1u ? CPS2_VBLANK_START + 1 : 0) : next_line;

	return (line > CPS2_VBLANK_START ? start - CPS2_FRAME_CYCLES : start) + CPS2_LINE_START(line);
}

static bool next_line_due(void)
{
	return program_cycles >= next_line_start();
}

static void update_due_at(void)
{
	program_due_at = fine_timing ? next_line_start() : UINT64_MAX;
}

static void next_frame(void)
{
	const uint64_t frame = cps2_board.frame + 1u;
	const uint64_t start = (frame - 1u) * CPS2_FRAME_CYCLES;

	if (next_line < 0)
		next_line = frame > 1u ? CPS2_VBLANK_START + 1 : 0;
	for (;;)
	{
		/* (cycle timing: the lines the program's clock has come to, one at a time) */
		if (cycle_timing && !next_line_due())
			return;
		const int line = next_line;
		const int delay = cps2_scanline(line);

		next_line = line + 1 == CPS2_LINES ? 0 : line + 1;
		if (delay >= 0)
		{
			cps2_raster_irq();
			if (line != CPS2_VBLANK_START)
			{
				cps2_board.cycles = (line > CPS2_VBLANK_START ? start - CPS2_FRAME_CYCLES : start)
					+ CPS2_LINE_START(line) + (uint64_t)delay;
				if (program_raster_line)
					program_raster_line(line);
				return;
			}
		}
		if (line == CPS2_VBLANK_START)
			break;
	}
	next_line = -1;
	cps2_board.cycles = start + CPS2_LINE_START(CPS2_VBLANK_START);
	if (program_vblank_start)
		program_vblank_start();
	cps2_vblank_start();
	if (program_frame_done)
		program_frame_done();
}

void frame_wait(void)
{
	if (cycle_timing ? next_line_due() : game_frame_idle())
		next_frame();
	update_due_at();
	take_interrupts();
}

/* (fine timing) a cycles() charge found the board's next line due: the lines the clock has come to, then the
   interrupts they raise, here in whatever task is running (as the board's come inside a task's work) */
void program_due(void)
{
	if (!fine_timing || taking_due)
	{
		if (!fine_timing)
			program_due_at = UINT64_MAX;
		return;
	}
	taking_due = true;
	if (next_line_due())
		next_frame();
	taking_due = false;
	update_due_at();
	take_interrupts();
}

void stop(uint32_t value)
{
	write_status(value);
	while (cps2_irq_level() == 0 || (uint32_t)cps2_irq_level() <= (status >> 8 & 7u))
	{
		/* (stopped, the 68000's time goes on to the board's next line) */
		if (cycle_timing && !next_line_due())
			program_cycles = next_line_start();
		next_frame();
	}
	update_due_at();
	take_interrupts();
}

void program_cycle_timing(int mode)
{
	/* (turned on in a run: the clock from the board's present, which frame timing's clock falls behind) */
	if (mode && !cycle_timing && program_cycles < cps2_board.cycles)
		program_cycles = cps2_board.cycles;
	cycle_timing = mode != 0;
	fine_timing = mode == 2;
	update_due_at();
}

int program_cycle_timing_on(void)
{
	return cycle_timing;
}

void reset_devices(void)
{
	/* (the board connects nothing to the 68000's RESET line) */
}

/* ---- the program as a port runs it (game/program.h) ---- */

void program_reset(void)
{
	static bool loaded;

	if (!loaded)
	{
		load_tables();
		loaded = true;
	}
	else
	{
		/* (a reset after a run: the stopped program and its tasks are let go, and it starts from nothing) */
		kernel_reset();
		host_task_destroy(program_task);
		program_task = NULL;
		next_line = -1;
	}
	if (program_reset_hook)
		program_reset_hook();
	status = 0x2700u;
	depth = 0;
	interrupts = 0;
	memset(game_ai_seen, 0, sizeof(game_ai_seen));
	program_cycles = RESET_CYCLES;
	stopped_task = NULL;
	taking_due = false;
	update_due_at();
}

static void run_program(void)
{
	game_entry();
	stopped("the program came to its end at", 0);
}

void program_run(void)
{
	host_task *resume;

	port_task = host_task_main();
	if (!program_task)
		program_task = host_task_create(run_program);
	/* (where it stopped: the scheduler's, or a task's when a frame ended inside one, fine timing) */
	resume = stopped_task ? stopped_task : program_task;
	stopped_task = NULL;
	host_task_switch(resume);
}

void program_stop(void)
{
	stopped_task = host_task_current();
	host_task_switch(port_task);
}

/* (game/state.h) the program's own: the status register, the interrupts being handled, its host task, the frame's
   line, the 68000's time, the task a frame stopped in */
extern "C" size_t program_state_save(void *into, size_t room)
{
	unsigned char *out = (unsigned char *)into;
	const size_t size = sizeof(status) + sizeof(saved) + sizeof(depth) + sizeof(interrupts) + sizeof(program_task)
		+ sizeof(next_line) + sizeof(program_cycles) + sizeof(stopped_task) + sizeof(taking_due);

	if (out && size <= room)
	{
		memcpy(out, &status, sizeof(status));
		out += sizeof(status);
		memcpy(out, saved, sizeof(saved));
		out += sizeof(saved);
		memcpy(out, &depth, sizeof(depth));
		out += sizeof(depth);
		memcpy(out, &interrupts, sizeof(interrupts));
		out += sizeof(interrupts);
		memcpy(out, &program_task, sizeof(program_task));
		out += sizeof(program_task);
		memcpy(out, &next_line, sizeof(next_line));
		out += sizeof(next_line);
		memcpy(out, &program_cycles, sizeof(program_cycles));
		out += sizeof(program_cycles);
		memcpy(out, &stopped_task, sizeof(stopped_task));
		out += sizeof(stopped_task);
		memcpy(out, &taking_due, sizeof(taking_due));    /* (a frame can end inside program_due's lines) */
	}
	return size;
}

extern "C" void program_state_load(const void *from)
{
	const unsigned char *in = (const unsigned char *)from;

	memcpy(&status, in, sizeof(status));
	in += sizeof(status);
	memcpy(saved, in, sizeof(saved));
	in += sizeof(saved);
	memcpy(&depth, in, sizeof(depth));
	in += sizeof(depth);
	memcpy(&interrupts, in, sizeof(interrupts));
	in += sizeof(interrupts);
	memcpy(&program_task, in, sizeof(program_task));
	in += sizeof(program_task);
	memcpy(&next_line, in, sizeof(next_line));
	in += sizeof(next_line);
	memcpy(&program_cycles, in, sizeof(program_cycles));
	in += sizeof(program_cycles);
	memcpy(&stopped_task, in, sizeof(stopped_task));
	in += sizeof(stopped_task);
	memcpy(&taking_due, in, sizeof(taking_due));
	update_due_at();
}

extern "C" size_t ai_reaction_state_save(void *into, size_t room)
{
	if (into && sizeof(game_ai_seen) <= room)
		memcpy(into, game_ai_seen, sizeof(game_ai_seen));
	return sizeof(game_ai_seen);
}

extern "C" void ai_reaction_state_load(const void *from)
{
	memcpy(game_ai_seen, from, sizeof(game_ai_seen));
}

uint64_t program_frames(void)
{
	return cps2_board.frame;
}

uint32_t program_interrupts(void)
{
	return interrupts;
}
