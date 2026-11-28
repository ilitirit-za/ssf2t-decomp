/**
 *    Name:        display_vulkan_none.cpp
 *    Description: no Vulkan in this build (display_vulkan.h): SDL's renderer shows everything
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "display_vulkan.h"

bool vulkan_available(void) { return false; }
bool vulkan_open(SDL_Window *) { return false; }
void vulkan_close(void) {}
void vulkan_settings(display_shader, display_present_mode) {}
void vulkan_output_size(int *width, int *height) { *width = *height = 0; }
void vulkan_game(const uint32_t *, int, int, SDL_Rect) {}
void vulkan_fill(SDL_Rect, SDL_Color) {}
struct vulkan_image *vulkan_image_create(const uint32_t *, int, int, int) { return nullptr; }
void vulkan_image_destroy(struct vulkan_image *) {}
void vulkan_image_draw(struct vulkan_image *, SDL_Rect, SDL_Rect, SDL_Color) {}
bool vulkan_read(SDL_Surface *) { return false; }
void vulkan_present(void) {}
void vulkan_mark_input(void) {}
