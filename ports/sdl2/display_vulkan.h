/**
 *    Name:        display_vulkan.h
 *    Description: the window's display on Vulkan (display.h's backend): the game pass with its shaders, the overlay,
 *                 presenting with the mode asked for
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    display_vulkan.cpp where the build finds Vulkan (SSF2T_VULKAN), display_vulkan_none.cpp where it does not.
 */
#ifndef SSF2T_SDL2_DISPLAY_VULKAN_H
#define SSF2T_SDL2_DISPLAY_VULKAN_H

#include "display.h"

struct vulkan_image;

bool vulkan_available(void);
bool vulkan_open(SDL_Window *window);
void vulkan_close(void);
void vulkan_settings(display_shader shader, display_present_mode present);
void vulkan_output_size(int *width, int *height);
void vulkan_game(const uint32_t *pixels, int width, int height, SDL_Rect place);
void vulkan_fill(SDL_Rect rect, SDL_Color colour);
struct vulkan_image *vulkan_image_create(const uint32_t *pixels, int width, int height, int pitch);
void vulkan_image_destroy(struct vulkan_image *image);
void vulkan_image_draw(struct vulkan_image *image, SDL_Rect from, SDL_Rect to, SDL_Color tint);
bool vulkan_read(SDL_Surface *into);
void vulkan_present(void);
void vulkan_mark_input(void);

#endif
