/**
 *    Name:        objects/stage/stage_props.cpp
 *    Description: code the stages' props share (stage_props): the start of a tile animation picked by variant
 *    Version:     0.1.0
 *    Created:     19-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Moves on and starts the tile animation the object's variant picks from the table at `tile_anims`. The
   original has it at several places, each with its own table: ken_stage_05's start (0x02A07E) and
   stage_prop_56's for variants 3 to 6, 8 and 9 (a copy of blanka_stage_08's). 'tile_columns' the column count the
   tile animation leaves (the original's D3). 'tile_rows' the row count the tile animation leaves (the original's
   D4). */
void stage_props::tiles_start(uint32_t tile_anims, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	tile_columns = 0; tile_rows = 0;

	object->state += 2u;
	cycles(46);
	tile_anim_pick(object->variant, tile_anims, tile_offset, blit_count, tile_columns, tile_rows);
}
