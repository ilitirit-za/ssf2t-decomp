/**
 *    Name:        blink.h
 *    Description: a port's way into the game's blinking items (the credit prompt, FREE PLAY or INSERT COIN, and the
 *                 like): an item left undrawn
 *    Version:     0.1.0
 *    Created:     26-11-2026
 *    Modified:    26-11-2026
 *
 *    license:BSD-3-Clause
 *    The game's blink task (blink_task, src/system/scene_parts.cpp) draws its item every 0x18 frames, by turns shown
 *    (the item's id) and taken away (the id with its top bit set). The hook is asked before each draw with the
 *    item's kind (its entry in the blink task's table of draws) and id: false leaves that draw out. NULL, as in every
 *    run but the window's menus', the game is as it was: the hook takes no time of the 68000's.
 */
#ifndef GAME_BLINK_H
#define GAME_BLINK_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*game_blink_filter)(int kind, uint8_t item);
extern game_blink_filter game_blink_hook;

#ifdef __cplusplus
}
#endif
#endif
