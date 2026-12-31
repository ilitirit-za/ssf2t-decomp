/**
 *    Name:        display.h
 *    Description: how the window shows things, apart from what it shows: the game's frame, the menus and panels
 *                 over it, and the picture presented, on one of two backends (SDL's renderer, or Vulkan)
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    A picture is made in passes, each after the one before:
 *      1. the game pass: the board's frame (runtime/src/video.cpp's, 384 x 224), scaled into its place;
 *      2. the display shaders, on the game pass (Vulkan; display_settings);
 *      3. the overlay: rectangles and images (the letters of the menus, the panels, the ping) over the picture;
 *      4. presenting it.
 *    Nothing here changes what the game does: the frame is made by the board's renderer before it comes here, and the
 *    checkers hash that frame. (A later game pass may draw the game otherwise, from its state, in place of the frame.)
 *    The backend is chosen as the window is made (display_window_flags, display_open): Vulkan where it can be, else
 *    SDL's renderer.
 */
#ifndef SSF2T_SDL2_DISPLAY_H
#define SSF2T_SDL2_DISPLAY_H

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum
{
	DISPLAY_AUTO,      /* Vulkan where it can be, else SDL's renderer */
	DISPLAY_VULKAN,
	DISPLAY_SDL,
	DISPLAY_KINDS
} display_kind;

/* What the game pass does on top of placing the frame (the shaders: Vulkan's; SDL's renderer has the first two) */
typedef enum
{
	DISPLAY_SHARP,        /* a whole number of times larger with sharp pixels, then smoothly the rest of the way */
	DISPLAY_NEAREST,      /* every pixel the nearest of the frame's */
	DISPLAY_SCANLINES,    /* sharp, with dark lines between the frame's */
	DISPLAY_CRT,          /* a CRT's look: scanlines, a shadow mask, a little glow */
	DISPLAY_JINC2,        /* a two-lobe windowed Jinc resampler: smooth, the pixels rounded off */
	DISPLAY_MMPX,         /* MMPX (McGuire and Gagiu): the edges redrawn at twice the size, the frame's colours kept */
	DISPLAY_TUBE,         /* the tube modelled: the beam's spot, the phosphors, the glass, all of it in light */
	DISPLAY_SHADERS
} display_shader;

/* How the picture is presented (Vulkan; SDL's renderer presents as it does) */
typedef enum
{
	DISPLAY_LOW_LATENCY,    /* no waiting for the screen's refresh, no tearing (Vulkan's mailbox), else immediate */
	DISPLAY_VSYNC,          /* every picture waits for the screen's refresh (FIFO) */
	DISPLAY_PRESENTS
} display_present_mode;

typedef struct display_image display_image;

/* The window flags the backend needs as the window is made (SDL_WINDOW_VULKAN for Vulkan, where it can be) */
Uint32 display_window_flags(display_kind wanted);
/* The backend on the window (made with display_window_flags' flags): false when none can be */
bool display_open(SDL_Window *window, display_kind wanted);
void display_close(void);
display_kind display_kind_open(void);
const char *display_kind_name(display_kind kind);
const char *display_shader_name(display_shader shader);
const char *display_present_name(display_present_mode mode);

/* The game pass's shader and the presenting (applied from the next picture) */
void display_settings(display_shader shader, display_present_mode present);

/* The picture's size in pixels */
void display_output_size(int *width, int *height);

/* The game pass: the picture cleared, then the frame (width x height pixels, 0x00RRGGBB) into 'place' */
void display_game(const uint32_t *pixels, int width, int height, SDL_Rect place);
/* The overlay: a rectangle of the colour (blended by its alpha) */
void display_fill(SDL_Rect rect, SDL_Color colour);
/* An image from a surface (its alpha, or its colour key as transparent), drawn tinted (the letters' sheet) */
display_image *display_image_create(SDL_Surface *surface);
void display_image_destroy(display_image *image);
void display_image_draw(display_image *image, SDL_Rect from, SDL_Rect to, SDL_Color tint);
/* The picture as it will be presented, into an ARGB8888 surface of its size (a screenshot): false if it cannot */
bool display_read(SDL_Surface *into);
/* The picture to the screen */
void display_present(void);
/* (a measurement) the frame's inputs were read now: with SSF2T_LATENCY_LOG=FILE, Vulkan writes for each picture the
   time from the reading of the inputs it shows to its being on the screen (VK_KHR_present_wait) */
void display_mark_input(void);

#endif
