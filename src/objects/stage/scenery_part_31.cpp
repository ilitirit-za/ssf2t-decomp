/**
 *    Name:        objects/stage/scenery_part_31.cpp
 *    Description: the object of type 0x31 (obj_arms_family's variants, spawned by stage_scenery_1d at the game's
 *                 end): a flash of the screen for twelve frames, variant 1 shaking it up and down as well
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Variant 0's start (entry 0 of obj_arms_family_init's table at 0x04C754): palette fill 0xFFFF. */
uint32_t scenery_part_31::init_palette(uint32_t count)
{
	return start(0xFFFFu, count);
}

/* Variant 1's start (entry 1 of obj_arms_family_init's table at 0x04C754): palette fill 0xFF00. */
uint32_t scenery_part_31::init_palette_b(uint32_t count)
{
	return start(0xFF00u, count);
}

/* Lasts 12 frames, its colour off; fills the palette words at 0x9007C0 with `fill` and the 0x801 longs at
   0x90C000 on with the long scenery_part_31_init_palette_data_2_ADDRESS (the original's immediate). The two
   variants' starts are the same code at two places, but for the fill. Hands back the count's register, its
   low word run out. */
uint32_t scenery_part_31::start(uint16_t fill, uint32_t count)
{
	object->timer = 0xCu;
	my.fade_timer = 0u;
	cycles(58);
	palette_fill(fill);
	cycles(22);
	uint32_t address = 0x90C000u;
	set_low_word(count, 0x800u);
	cycles(20);
	uint16_t left;
	do
	{
		io_write32(address, scenery_part_31_init_palette_data_2_ADDRESS);
		left = count - 1u;
		set_low_word(count, left);
		address += 4u;
		cycles((left != 0xFFFFu) ? 22 : 26);
	} while (left != 0xFFFFu);
	cycles(16);
	return count;
}

/* Variant 0's run (entry 0 of obj_arms_family_state_2's table at 0x04C79E): flashes; at its end, cues the scene
   (scene_cue 1) and frees itself. */
void scenery_part_31::colour_free(void)
{
	flash(0xFFFu);
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return;
	}
	scene_cue = 1u;
	cycles(26);
	obj8_free(address_of(object));
}

/* Variant 1's run (entry 1 of obj_arms_family_state_2's table at 0x04C79E): flashes and scrolls the screen by
   8, up and down by turns; at its end, puts layer 1 back, cues the scene (scene_cue 1, game_over_route 2) and
   frees itself. Hands back screen_scroll_y's D1. */
uint32_t scenery_part_31::colour_scroll_free(void)
{
	flash(0xF00u);
	uint16_t shift = 8u;
	cycles(((object->timer & 1u) == 0u) ? 38 : 36);
	if ((object->timer & 1u) != 0u)
	{
		shift = 0xFFF8u;
		cycles(8);
	}
	cycles(18);
	const uint32_t scroll_word = screen_scroll_y(shift);
	const uint8_t timer = object->timer;
	object->timer = timer - 1u;
	cycles((timer != 1u) ? 26 : 24);
	if (timer != 1u)
	{
		cycles(16);
		return scroll_word;
	}
	layer1_cam_y = 0u;
	scene_cue = 1u;
	game_over_route = 2u;
	cycles(58);
	obj8_free(address_of(object));
	return scroll_word;
}

/* Sets the colour at 0x9007E4 from its fade_timer, then lights it on every fourth frame of its timer: layer 1
   0x100 down and the fade_timer `colour` (it is 0 and layer 1 at 0 on the others). The two runs' heads, the
   same code at two places but for the colour. */
void scenery_part_31::flash(uint16_t colour)
{
	cycles(18);
	colour_set();
	layer1_cam_y = 0u;
	my.fade_timer = 0u;
	cycles(((object->timer & 3u) != 0u) ? 62 : 60);
	if ((object->timer & 3u) == 0u)
	{
		layer1_cam_y = 0x100u;
		my.fade_timer = colour;
		cycles(32);
	}
}

/* Scrolls the whole screen by `shift` vertically (both layers' cameras and planes, screen_y; layer 1's only
   downward) and moves the sprites of both object RAM banks with it. */
uint32_t scenery_part_31::screen_scroll_y(uint16_t shift)
{
	cycles((int16_t)shift < 0 ? 14 : 12);
	if ((int16_t)shift >= 0)
	{
		layer1_cam_y += shift;
		cycles(16);
	}
	screen_y += shift;
	stage_cam_y1 += shift;
	layer2_cam_y += shift;
	layer3_cam_y += shift;
	cycles(98);
	objram_sprites_move_y(shift, 0x27u, 0x709068u);
	cycles(34);
	objram_sprites_move_y(shift, 0x27u, 0x9100B8u);
	cycles(34);
	objram_sprites_move_y(shift, 3u, 0x709250u);
	cycles(16);
	return objram_sprites_move_y(shift, 3u, 0x9102A0u);
}

/* Fills the palette longs at 0x9007C0 to 0x9007DC with the word `fill` twice. */
void scenery_part_31::palette_fill(uint16_t fill)
{
	const uint32_t pair = ((uint32_t)fill << 16) | fill;

	io_write32(GFX_RAM_9007C0, pair);
	io_write32(GFX_RAM_9007C4, pair);
	io_write32(GFX_RAM_9007C8, pair);
	io_write32(GFX_RAM_9007CC, pair);
	io_write32(GFX_RAM_9007D0, pair);
	io_write32(GFX_RAM_9007D4, pair);
	io_write32(GFX_RAM_9007D8, pair);
	io_write32(GFX_RAM_9007DC, pair);
	cycles(136);
}

/* Sets the colour at 0x9007E4 to its fade_timer, keeping its brightness bits. */
void scenery_part_31::colour_set(void)
{
	const uint16_t colour = my.fade_timer;

	io_write16(GFX_RAM_9007E4, io_read16(GFX_RAM_9007E4) & ~0xFFFu);
	io_write16(GFX_RAM_9007E4, io_read16(GFX_RAM_9007E4) | colour);
	cycles(68);
}
