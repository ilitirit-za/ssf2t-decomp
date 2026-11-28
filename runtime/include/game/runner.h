/**
 *    Name:        runner.h
 *    Description: the game a frame at a time, from the port's own task: the inputs for the frame, then the program run
 *                 to the frame's end, where it stops; between two frames a state can be saved and loaded (game/state.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    The board is set up as a port sets it up (the ROM set read, cps2_reset, the sound board attached), then
 *    game_runner_start; each game_runner_frame then sets the board's inputs and runs the program to the end of its next
 *    frame: VBLANK (the frame drawn, game/video.h), the board's events, the frame's sound closed (cs_end_frame).
 */
#ifndef GAME_RUNNER_H
#define GAME_RUNNER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The board's inputs for a frame, as cps2/machine.h has them (active low) */
typedef struct game_inputs
{
	uint16_t in0, in1, in2;
} game_inputs;

/* The program from its reset, its first frame not yet run; 'drawing': the frames drawn (game/video.h) */
void game_runner_start(int drawing);

/* Whether the frames from now are drawn (a run that shows nothing goes faster without) */
void game_runner_drawing(int drawing);

/* Runs the next frame with these inputs; returns the frame's number (the board's VBLANKs) */
uint64_t game_runner_frame(const game_inputs *inputs);

/* Called at each frame's end, after the frame's sound is closed (NULL: none): a port's own work at a frame's end */
extern void (*game_runner_frame_end)(void);

#ifdef __cplusplus
}
#endif

#endif
