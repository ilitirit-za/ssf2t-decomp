/**
 *    Name:        video.h
 *    Description: the game's video: the CPS-A/B's three tile layers and the CPS2's objects, drawn from the board
 *                 model's memories and registers into a frame of pixels
 *    Version:     0.1.0
 *    Created:     09-11-2026
 *    Modified:    09-11-2026
 *
 *    license:BSD-3-Clause
 *    The board model (cps2/machine.h) is the only state, as MAME's drawing has it: a frame is drawn when VBLANK
 *    starts, from the video RAM, the CPS-A/B registers and the palette as they are then, and the object list latched
 *    at the VBLANK before.
 */
#ifndef GAME_VIDEO_H
#define GAME_VIDEO_H

#include <stdint.h>

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VIDEO_WIDTH   384
#define VIDEO_HEIGHT  224

/* Gets ready to draw: call it after the ROM set is read (the graphics ROMs, game/data.h) */
void video_attach(void);

/* Draws the frame: call it when VBLANK starts, before cps2_vblank_start (the lines not drawn yet) */
void video_draw(void);

/* Draws the frame's lines down to and with 'line' that are not drawn yet, with the registers as they are: call it
   as a raster interrupt comes (game/program.h's program_raster_line), before its handler changes them */
void video_draw_to_line(int line);

/* The last frame drawn: VIDEO_WIDTH x VIDEO_HEIGHT pixels, 0x00RRGGBB */
const uint32_t *video_frame(void);

/* Save states (game/state.h): what the drawing keeps between frames */
size_t video_state_save(void *into, size_t room);
void video_state_load(const void *from);

/* A port's change to the colours a frame is drawn in: called with a copy of the board's palette (CPS2_PALETTE_ENTRIES
   words, 4 bits of brightness over red, green and blue) to change in place before its colours are made; the game's
   own palette is not touched. NULL (the checkers', and the window's but where colour sets are in use): the board's */
typedef void (*video_palette_filter)(uint16_t *palette);
extern video_palette_filter video_colour_hook;

/* The last frame's pixels made again from its palette entries, with the palette as it is now and the hook as it is
   (a paused picture's colours changed) */
void video_recolour(void);

/* FNV-1a hash of the last frame's pixels (red, green, blue of each) */
uint64_t video_frame_hash(void);

#ifdef __cplusplus
}
#endif

#endif
