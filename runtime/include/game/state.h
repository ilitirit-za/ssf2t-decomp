/**
 *    Name:        state.h
 *    Description: save states of the whole game between two frames, for rollback: the board, the program's and its
 *                 kernel's own state, every task's context and stack, the sound board's and the drawing's
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    A state is saved and loaded from the port's own task between frames, when the program has stopped at its frame's
 *    end (program_frame_done calling program_stop) and every task of the game is set aside: the decompiled C keeps some
 *    of the game's state in its locals, on the tasks' stacks, and those are saved too. A state loads into the process
 *    that saved it (its tasks' stacks are at the same addresses), and only with the sequencer's sound board (the timed
 *    board runs a Z80 on a stack of its own).
 */
#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Whether this platform and build can save states */
bool game_state_supported(void);

/* The state into 'into' when it has 'room' bytes (NULL: none written); returns the state's size either way */
size_t game_state_save(void *into, size_t room);

/* A state game_state_save wrote, put back */
void game_state_load(const void *from);

/* Called after a state is put back (NULL: nothing): what the game keeps outside the state (the stage pack's
   graphics overlay, src/system/stage_pack.cpp) set again for the stage the state has */
extern void (*game_state_loaded_hook)(void);

#ifdef __cplusplus
}
#endif

#endif
