/**
 *    Name:        display.cpp
 *    Description: the window's display (display.h): the backend chosen, and SDL's renderer as one
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    SDL's renderer draws the game pass as the window always has: the frame a whole number of times larger with sharp
 *    pixels into a target texture, then that smoothly into its place (smooth pixels), or nearest. Vulkan's
 *    backend is display_vulkan.cpp.
 */
#include "display.h"

#include "display_vulkan.h"

#include <stdlib.h>
#include <string.h>

struct display_image
{
	SDL_Texture *texture;          /* (SDL's renderer) */
	struct vulkan_image *vulkan;   /* (Vulkan's) */
};

namespace
{

display_kind open_kind = DISPLAY_SDL;
display_shader shader = DISPLAY_SHARP;
display_present_mode present_mode = DISPLAY_LOW_LATENCY;
SDL_Window *window;
SDL_Renderer *renderer;
SDL_Texture *frame;              /* the board's frame */
SDL_Texture *scaled;             /* the frame a whole number of times larger, sharp */
int scaled_times, frame_width, frame_height;

bool sdl_open(void)
{
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE);
	if (!renderer)
		renderer = SDL_CreateRenderer(window, -1, 0);
	return renderer != NULL;
}

void sdl_game(const uint32_t *pixels, int width, int height, SDL_Rect place)
{
	int times;

	if (!frame || frame_width != width || frame_height != height)
	{
		if (frame)
			SDL_DestroyTexture(frame);
		frame = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
		frame_width = width;
		frame_height = height;
	}
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	if (!frame)
		return;
	SDL_UpdateTexture(frame, NULL, pixels, width * (int)sizeof(uint32_t));
	if (shader == DISPLAY_NEAREST)
	{
		SDL_RenderCopy(renderer, frame, NULL, &place);
		return;
	}
	/* the frame a whole number of times with sharp pixels, then softened the rest of the way: only the pixels' edges
	   blend, whatever the shape */
	times = SDL_max(1, SDL_min(place.w / width, place.h / height));
	if (!scaled || scaled_times != times)
	{
		if (scaled)
			SDL_DestroyTexture(scaled);
		scaled = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, width * times,
			height * times);
		scaled_times = times;
		if (scaled)
			SDL_SetTextureScaleMode(scaled, SDL_ScaleModeLinear);
	}
	if (scaled && SDL_SetRenderTarget(renderer, scaled) == 0)
	{
		SDL_RenderCopy(renderer, frame, NULL, NULL);
		SDL_SetRenderTarget(renderer, NULL);
		SDL_RenderCopy(renderer, scaled, NULL, &place);
	}
	else
		SDL_RenderCopy(renderer, frame, NULL, &place);
}

/* An ARGB8888 copy of the surface, its colour key as alpha 0 */
SDL_Surface *with_alpha(SDL_Surface *surface)
{
	SDL_Surface *copy = SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ARGB8888, 0);
	Uint32 key;

	if (!copy)
		return NULL;
	if (SDL_GetColorKey(surface, &key) == 0)
	{
		Uint8 r, g, b;
		SDL_GetRGB(key, surface->format, &r, &g, &b);
		const Uint32 keyed = (Uint32)r << 16 | (Uint32)g << 8 | b;
		for (int y = 0; y < copy->h; y++)
		{
			Uint32 *row = (Uint32 *)((Uint8 *)copy->pixels + y * copy->pitch);
			for (int x = 0; x < copy->w; x++)
				row[x] = (row[x] & 0x00FFFFFFu) == keyed ? 0u : (row[x] | 0xFF000000u);
		}
	}
	return copy;
}

} // namespace

Uint32 display_window_flags(display_kind wanted)
{
	if (getenv("SSF2T_VULKAN_HEADLESS"))
		return 0u;    /* (Vulkan with no surface: the offscreen tests) */
	return wanted != DISPLAY_SDL && vulkan_available() ? (Uint32)SDL_WINDOW_VULKAN : 0u;
}

bool display_open(SDL_Window *on, display_kind wanted)
{
	window = on;
	if (wanted != DISPLAY_SDL && ((SDL_GetWindowFlags(window) & SDL_WINDOW_VULKAN) || getenv("SSF2T_VULKAN_HEADLESS"))
		&& vulkan_open(window))
	{
		open_kind = DISPLAY_VULKAN;
		vulkan_settings(shader, present_mode);
		return true;
	}
	open_kind = DISPLAY_SDL;
	return sdl_open();
}

void display_close(void)
{
	if (open_kind == DISPLAY_VULKAN)
		vulkan_close();
	if (scaled)
		SDL_DestroyTexture(scaled);
	if (frame)
		SDL_DestroyTexture(frame);
	if (renderer)
		SDL_DestroyRenderer(renderer);
	scaled = frame = NULL;
	renderer = NULL;
}

display_kind display_kind_open(void)
{
	return open_kind;
}

const char *display_kind_name(display_kind kind)
{
	static const char *const names[DISPLAY_KINDS] = { "Auto", "Vulkan", "SDL" };
	return kind >= 0 && kind < DISPLAY_KINDS ? names[kind] : "";
}

const char *display_shader_name(display_shader which)
{
	static const char *const names[DISPLAY_SHADERS] = { "Sharp", "Nearest", "Scanlines", "CRT", "Jinc2", "MMPX", "Tube" };
	return which >= 0 && which < DISPLAY_SHADERS ? names[which] : "";
}

const char *display_present_name(display_present_mode mode)
{
	static const char *const names[DISPLAY_PRESENTS] = { "Low latency", "Vsync" };
	return mode >= 0 && mode < DISPLAY_PRESENTS ? names[mode] : "";
}

void display_settings(display_shader which, display_present_mode mode)
{
	shader = which;
	present_mode = mode;
	if (open_kind == DISPLAY_VULKAN)
		vulkan_settings(which, mode);
}

void display_output_size(int *width, int *height)
{
	if (open_kind == DISPLAY_VULKAN)
		vulkan_output_size(width, height);
	else
		SDL_GetRendererOutputSize(renderer, width, height);
}

void display_game(const uint32_t *pixels, int width, int height, SDL_Rect place)
{
	if (open_kind == DISPLAY_VULKAN)
		vulkan_game(pixels, width, height, place);
	else
		sdl_game(pixels, width, height, place);
}

void display_fill(SDL_Rect rect, SDL_Color colour)
{
	if (open_kind == DISPLAY_VULKAN)
	{
		vulkan_fill(rect, colour);
		return;
	}
	SDL_SetRenderDrawBlendMode(renderer, colour.a == 255 ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(renderer, colour.r, colour.g, colour.b, colour.a);
	SDL_RenderFillRect(renderer, &rect);
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

display_image *display_image_create(SDL_Surface *surface)
{
	SDL_Surface *rgba = with_alpha(surface);
	display_image *image;

	if (!rgba)
		return NULL;
	image = (display_image *)calloc(1, sizeof(*image));
	if (image)
	{
		if (open_kind == DISPLAY_VULKAN)
			image->vulkan = vulkan_image_create((const uint32_t *)rgba->pixels, rgba->w, rgba->h, rgba->pitch);
		else
		{
			image->texture = SDL_CreateTextureFromSurface(renderer, rgba);
			if (image->texture)
				SDL_SetTextureBlendMode(image->texture, SDL_BLENDMODE_BLEND);
		}
		if (!image->texture && !image->vulkan)
		{
			free(image);
			image = NULL;
		}
	}
	SDL_FreeSurface(rgba);
	return image;
}

void display_image_destroy(display_image *image)
{
	if (!image)
		return;
	if (image->texture)
		SDL_DestroyTexture(image->texture);
	if (image->vulkan)
		vulkan_image_destroy(image->vulkan);
	free(image);
}

void display_image_draw(display_image *image, SDL_Rect from, SDL_Rect to, SDL_Color tint)
{
	if (!image)
		return;
	if (image->vulkan)
	{
		vulkan_image_draw(image->vulkan, from, to, tint);
		return;
	}
	SDL_SetTextureColorMod(image->texture, tint.r, tint.g, tint.b);
	SDL_RenderCopy(renderer, image->texture, &from, &to);
}

bool display_read(SDL_Surface *into)
{
	if (open_kind == DISPLAY_VULKAN)
		return vulkan_read(into);
	return SDL_RenderReadPixels(renderer, NULL, SDL_PIXELFORMAT_ARGB8888, into->pixels, into->pitch) == 0;
}

void display_mark_input(void)
{
	if (open_kind == DISPLAY_VULKAN)
		vulkan_mark_input();
}

void display_present(void)
{
	if (open_kind == DISPLAY_VULKAN)
		vulkan_present();
	else
		SDL_RenderPresent(renderer);
}
