/**
 *    Name:        usage.h
 *    Description: which bytes of the graphics and the samples the game's drawing and sound read, for a smaller
 *                 copy of the data that holds only them (tools/web_usage.cpp, the browser build's)
 *    Version:     0.1.0
 *    Created:     29-12-2026
 *    Modified:    29-12-2026
 *
 *    license:BSD-3-Clause
 *    Off (both NULL) until game_usage_start: a bit for each byte of game/data.h's graphics and samples, set as the
 *    renderer unpacks a tile (runtime/src/video.cpp: every tile of every object in the list, off the screen too) and
 *    as the QSound chip reads a sample (qsound_hle.h). Only the renderer and the QSound chip read those regions: the
 *    game's program never does, so what is not read can be left out without the game running otherwise.
 */
#ifndef GAME_USAGE_H
#define GAME_USAGE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern uint8_t *game_usage_graphics;    /* a bit a byte of game_graphics; NULL while not recording */
extern uint8_t *game_usage_samples;     /* a bit a byte of game_samples */

static inline void game_usage_mark(uint8_t *bits, uint32_t at)
{
	if (bits)
		bits[at >> 3] |= (uint8_t)(1u << (at & 7u));
}

/* The recording begun, nothing marked yet */
void game_usage_start(void);

/* The marks written to PATH, with what PATH held already (another run's) added: false when it cannot be written.
   The file: "USAGE1", then the graphics' bits, then the samples' */
bool game_usage_save(const char *path);

#ifdef __cplusplus
}
#endif
#endif
