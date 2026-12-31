/**
 *    Name:        video.h
 *    Description: the game's video: the CPS-A/B's three tile layers and the CPS2's objects, drawn from the board
 *                 model's memories and registers into a frame of pixels
 *    Version:     0.1.0
 *    Created:     09-11-2026
 *    Modified:    07-12-2026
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

/* Throws the unpacked tiles away: call it when graphics.bin's bytes change underneath the
   renderer (the stage pack's overlay), so no tile is served from what was there before */
void video_tiles_flush(void);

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

/* A port's picture over the tile layers and under the objects (the window's Akuma place on the select screen): called
   once a frame's lines are all drawn, before its pixels are made, to put palette entries with video_overlay_put.
   NULL (the checkers'): nothing. Its pixels are the frame's like any other: the colour hook's, a recolour's */
typedef void (*video_overlay_fn)(void);
extern video_overlay_fn video_overlay_hook;

/* The overlay's own colours: VIDEO_OVERLAY_COLOURS palette entries past the board's (from VIDEO_OVERLAY_ENTRY), words as
   the board's (4 bits of brightness over red, green and blue), set by the port; the game's palette is not touched */
#define VIDEO_OVERLAY_COLOURS 32
#define VIDEO_OVERLAY_ENTRY   (6 * 512)    /* (CPS2_PALETTE_ENTRIES) */
extern uint16_t video_overlay_colours[VIDEO_OVERLAY_COLOURS];

/* (the overlay's) the frame's pixel (x, y), 0 to VIDEO_WIDTH-1 by 0 to VIDEO_HEIGHT-1, as palette entry 'entry' (the
   board's, or VIDEO_OVERLAY_ENTRY on), unless an object drew there */
void video_overlay_put(int x, int y, uint16_t entry);

/* (the overlay's) the palette entry the frame's pixel (x, y) has so far, the board's palette's word for it being
   cps2_board.palette[entry] (0 out of the frame) */
uint16_t video_overlay_entry(int x, int y);

/* A tile of the second layer (scroll 2, 16 x 16 pixels) by the code its map holds: its 256 pixels a row at a time,
   each 0-15 (15 transparent), or NULL for a code the bank does not have */
const uint8_t *video_layer2_tile(uint32_t map_code);

/* An object's 16 x 16 tile by its code: its 256 pixels a row at a time, each 0-15 (15 transparent) */
const uint8_t *video_object_tile(uint32_t code);

/* FNV-1a hash of the last frame's pixels (red, green, blue of each), as the game draws them (the stage fixes' left
   out) */
uint64_t video_frame_hash(void);

/* The stage fixes on (nonzero) or off (as the game draws its stages, the start's): Ryu's stage's navy filler at its
   corners filled from the stage's own tiles. From the next lines drawn */
void video_stage_fixes(int on);

#ifdef __cplusplus
}
#endif

#endif
