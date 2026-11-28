/**
 *    Name:        tasks.h
 *    Description: native stacks for the game's tasks: code that runs as a thread of its own and is set
 *                 aside and taken up again where it was
 *    Version:     0.1.0
 *    Created:     29-10-2026
 *    Modified:    29-10-2026
 *
 *    license:BSD-3-Clause
 *    The translated program runs on a stack of its own (a fiber on Windows, a ucontext elsewhere), as deep as
 *    its calls nest with the generated code's locals, apart from the port's: program_stop goes back to the
 *    port from inside the program's frame, and only one runs at a time, so nothing is concurrent.
 */
#ifndef HOST_TASKS_H
#define HOST_TASKS_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct host_task host_task;

/* The task the calling thread already is: the one that starts the others and that they can go back to */
host_task *host_task_main(void);

/* A task that runs 'start' on a stack of its own the first time it is switched to; 'start' never returns */
host_task *host_task_create(void (*start)(void));

/* Sets the running task aside where it is and goes on with 'to' where it was set aside */
void host_task_switch(host_task *to);

host_task *host_task_current(void);

/* Frees a task that is not running and never will again (its stack with it) */
void host_task_destroy(host_task *task);

/* Save states of the tasks (rollback, game/state.h): whether this platform's tasks can be saved; every task's context
   and the part of its stack in use into 'into' (when it has 'room' bytes; NULL for the size), from the main task
   with every other task set aside; and those put back. A task created after the save is gone again, one destroyed
   after it is back, at the same addresses */
bool host_tasks_can_save(void);
size_t host_tasks_save(void *into, size_t room);
void host_tasks_load(const void *from);

#ifdef __cplusplus
}
#endif

#endif
