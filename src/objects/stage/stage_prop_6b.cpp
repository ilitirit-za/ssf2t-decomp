/**
 *    Name:        objects/stage/stage_prop_6b.cpp
 *    Description: the stage object of type 0x6B: a tile animation drawn twice, 0x100 lower and in its place,
 *                 both at the same frame
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x05FE96), called by the stage objects' loop: start, animate, free. 'unused' not read, the
   loop's zero word (the original's D0). 'tile_offset' the tile offset the tile animation leaves (the original's D1).
   'tile_columns' the column count the tile animation leaves (the original's D3). 'tile_rows' the row count the tile
   animation leaves (the original's D4). */
void stage_prop_6b::step(uint32_t unused, uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;
	uint32_t jump_word = (tile_offset & ~0xFFFFu) | stage_prop_6b_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case START:
		start(jump_word, blit_count, tile_columns, tile_rows);
		break;
	case ANIMATE:
		animate(jump_word, blit_count, tile_columns, tile_rows);
		break;
	case FREE:
	case FREE_2:
		obj8_free_tail();
		break;
	default:
		invalid_jump(stage_prop_6b_step_table_ADDRESS + (int16_t)jump_word);
	}
	tile_offset = jump_word;
}

/* Draws on plane 2 in list 2, and shows its tile animation's first frame 0x100 lower and in its place.
   'tile_columns' the column count the tile animation leaves (the original's D3). 'tile_rows' the row count the tile
   animation leaves (the original's D4). */
void stage_prop_6b::start(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	uint32_t ignored = 0, ignored_2 = 0;

	object->state += 2u;
	object->plane_sel = 2u;
	object->list_index = 2u;
	object->pos_y += 0x100u;
	cycles(94);
	tile_anim_first_frame(stage_prop_6b_init_anim_ptr_ADDRESS, tile_offset, blit_count, ignored, ignored_2);

	tile_columns = 0; tile_rows = 0;
	object->pos_y -= 0x100u;
	cycles(38);
	tile_anim_first_frame(stage_prop_6b_init_anim_ptr_ADDRESS, tile_offset, blit_count, tile_columns, tile_rows);
}

/* Animates its tiles 0x100 lower, then from the same animation state again in its place. 'tile_offset' the tile
   offset the tile animation leaves (the original's D1). 'tile_columns' the column count the tile animation leaves
   (the original's D3). 'tile_rows' the row count the tile animation leaves (the original's D4). */
void stage_prop_6b::animate(uint32_t &tile_offset, uint32_t &count, uint32_t &tile_columns, uint32_t &tile_rows)
{

	object->pos_y += 0x100u;
	my.saved_anim_ptr = object->anim_ptr;
	my.saved_frames_left = object->anim_frames_left;
	my.saved_frame = object->anim_frame;
	cycles(106);
	tile_anim_tick(object, tile_offset, count, tile_columns, tile_rows);

	object->pos_y -= 0x100u;
	object->anim_ptr = my.saved_anim_ptr;
	object->anim_frames_left = my.saved_frames_left;
	object->anim_frame = my.saved_frame;
	cycles(98);
	tile_anim_tick(object, tile_offset, count, tile_columns, tile_rows);
}
