/**
 *    Name:        character_art.h
 *    Description: a character's pictures out of the game's own data, without the game running: its animations, and
 *                 each frame as the objects the game would put into the sprite list, for the colour editor
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    The game picks a player's animation from its character's bank (system/set_animation.cpp, system/anim.cpp): the
 *    bank's word offsets (read as a PC-relative operand) lead to its groups' tables, whose word offsets lead to an
 *    animation's records of 0x18 bytes, one after another until a record whose frame word has its sign set (the
 *    next record then holds where the animation goes on). A record's long at +4 is its frame's sprite list, which
 *    emit_object (system/camera.cpp) puts out: its tile count (the sign: each tile with its own attribute word), the
 *    attribute word, the frame number (frame_lookup: the tiles' offsets), 0x3FFF where the tiles are in the second
 *    bank, the offset from the player's position, then the tiles (0 none, 0xF000 a block, 0xF200 an offset for the
 *    next, 0xFFxx xx of the offsets passed over, else a tile). The record's byte +0x13 flips it, +0x14 moves it
 *    down when it does. Here the same is read into a list of tiles, placed from the player's position, for player 1
 *    and facing right; the palettes are the board's (pal_pick's, emit_object's choices for player 1): 1-5 the
 *    character's five, any other one of the game's own.
 *    Every bank of the game is walked: what does not read as a record (a group's table is only as long as the next
 *    one leaves it) is passed over.
 */
#ifndef SSF2T_SDL2_CHARACTER_ART_H
#define SSF2T_SDL2_CHARACTER_ART_H

#include <stdint.h>

#include <vector>

#define ART_CHARACTERS 17    /* the sixteen, then Akuma (as colours.h counts them) */

struct art_tile
{
	int x, y;              /* the 16 x 16 tile's top left, from the player's position (y down) */
	uint32_t code;         /* the tile in the graphics ROMs */
	uint8_t palette;       /* the board's object palette (player 1's: 1-5 the character's) */
	bool flip_x, flip_y;
};

struct art_frame
{
	uint32_t record;       /* the animation record */
	int duration;          /* in ticks */
};

/* A character's animations (0-15, 16 Akuma; 'old' its old version's, none for Akuma), each its records in order */
const std::vector<std::vector<art_frame>> &art_animations(int character, bool old);

/* The animation records of all its animations, each once, with a frame to draw, in the order they come */
const std::vector<uint32_t> &art_poses(int character, bool old);

/* The record's frame as tiles, the first drawn over the others (the game's list order: the first in the list is on
   top): false when it has none */
bool art_frame_tiles(uint32_t record, int character, std::vector<art_tile> &tiles);

/* A tile's 256 pixels, 16 a row, each its palette entry (0-15, 15 transparent) */
const uint8_t *art_tile_pixels(uint32_t code);

#endif
