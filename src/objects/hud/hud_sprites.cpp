/**
 *    Name:        objects/hud/hud_sprites.cpp
 *    Description: what the HUD's sprite drawing shares (hud.cpp, hud_meters.cpp): a sprite in both object
 *                 RAM copies
 *    Version:     0.1.0
 *    Created:     19-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Writes a sprite (its header, tile and attributes) at a0 in the object RAM and again in its copy
   (0x207050 on). The original has this inline at each sprite of the name plates' caps, the life and super
   bars and their frames, and the debug numbers. */
void hud_sprites::pair_put(uint32_t sprite_dest, uint32_t header, uint16_t tile, uint16_t attributes)
{
	io_write32(sprite_dest, header);
	io_write16(sprite_dest + 4u, tile);
	io_write16(sprite_dest + 6u, attributes);
	io_write32(sprite_dest + 0x207050u, header);
	io_write16(sprite_dest + 0x207054u, tile);
	io_write16(sprite_dest + 0x207056u, attributes);
}
