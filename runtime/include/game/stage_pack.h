/**
 *    Name:        stage_pack.h
 *    Description: a port's view of the stage pack: a stage made outside the ROM (tools/stage_poc.py) that the game
 *                 loads as stage GAME_STAGE_PACK_ID when the pack file is found (src/system/stage_pack.cpp)
 *    Version:     0.1.0
 *    Created:     23-11-2026
 *    Modified:    23-11-2026
 *    Author:      ilitirit
 *
 *    license:BSD-3-Clause
 */
#ifndef GAME_STAGE_PACK_H
#define GAME_STAGE_PACK_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The stage id the pack loads as */
#define GAME_STAGE_PACK_ID 0x1F

/* Whether a pack was found and read (looked for once, at the first call) */
bool game_stage_pack_available(void);

#ifdef __cplusplus
}
#endif
#endif
