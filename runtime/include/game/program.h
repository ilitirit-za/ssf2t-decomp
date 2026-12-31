/**
 *    Name:        program.h
 *    Description: the decompiled 68000 program as a port runs it: its reset, its run on a stack of its own, the
 *                 frames it makes
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    The program runs with frame timing (game/frame.h): it takes no time, and the board
 *    moves on to the start of its next VBLANK when the program has nothing to do; or with cycle timing (below). Each time, after the board's
 *    VBLANK events (IRQ2, the object list's latch), program_frame_done runs: the port applies its controls, takes
 *    the frame's hashes, and calls program_stop when it has had enough.
 */
#ifndef GAME_PROGRAM_H
#define GAME_PROGRAM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The CPU as the 68000's reset leaves it, from the program's vectors */
void program_reset(void);

/* Called as the program is reset (NULL: nothing): what the game changed outside the board (the stage pack's
   graphics overlay, src/system/stage_pack.cpp) put back as the data has it */
extern void (*program_reset_hook)(void);

/* Runs the program, on a stack of its own, until program_stop */
void program_run(void);

/* Called by program_frame_done: program_run returns */
void program_stop(void);

/* The port's, on the way to the next frame: VBLANK starts (line 240: the frame is drawn, before the board's events),
   and the frame is done (after them) */
extern void (*program_vblank_start)(void);
extern void (*program_frame_done)(void);

/* The port's, as a raster interrupt comes at 'line' of the frame (before its handler runs): the lines down to it
   are drawn with the registers as they are, as MAME's screen updates them in part there */
extern void (*program_raster_line)(int line);

/* The 68000's time (the decompiler's CPU_TIMING: the C says the cycles its instructions take, cycles() in
   game/support.h): the program's clock, its cycles since the reset. With cycle timing on (program_cycle_timing), the
   board takes its next line or its VBLANK at the frame wait only once the clock has come to it, as on the board: the program loops its scheduler meanwhile, as the board's 68000 spends its spare time, which the
   speed settings (Turbo) count (game/frame.h); a frame whose work runs long takes its interrupts late. Off (the
   default), the board moves on at the frame wait whenever the program is idle: frame timing */
extern uint64_t program_cycles;
/* 0 frame timing; 1 cycle timing at the frame wait only; 2 fine cycle timing:
   the board's line is also taken at every cycles() charge of the C (each block's end, before each call) once the
   clock has come to it, its interrupt then and there, as the board's interrupts come inside a task's work: a
   tick that comes while the task a tick woke has not run yet is lost, as on the board, which the Turbo speeds show */
void program_cycle_timing(int mode);
int program_cycle_timing_on(void);

/* The frames so far, and the interrupts the program took */
uint64_t program_frames(void);
uint32_t program_interrupts(void);

#ifdef __cplusplus
}
#endif

#endif
