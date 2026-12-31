/**
 *    Name:        objects/stage/pack_anim.cpp
 *    Description: the object of type 0xFE (class 0x08): a piece of the stage pack's background whose
 *                 tiles animate, the GIF's animated elements (tools/stage_poc.py)
 *    Version:     0.1.0
 *    Created:     23-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C by
 *    tools/decompile.py and maintained by hand since the tag PRE-FREEZE.
 *
 *    Reads like the stages' own animated scenery (guile_stage_00): the object's variant picks its table
 *    of anim records out of the pack's anim area (in the program's free space, the stage pack loader
 *    put it there), and the start and the tick are the shared tile animation (tile_anim_pick,
 *    tile_anim_tick): the frame's tiles are blitted into the layer its plane_sel names, at the
 *    object's own position (the pack's are all on the main plane). No sound: the pack's stages are
 *    silent scenery.
 */
#include "game.h"

/* The object's states' dispatch words: the program's own (nothing jumps by them: the state itself
   picks the handler; the words are what the original's table would hold). */
static constexpr uint16_t stage_pack_anim_step_table[4] = { 0x0u, 0x2u, 0x4u, 0x6u };

/* The state handler: the start of its tile animation by variant (the pack's table, its offset in the
   object's unk0e word), the animation, and free. 'loop_word' the object loop's cleared word, unused.
   'dispatch_word' the state table's entry, then the word its handler leaves. */
void stage_pack_anim::step(uint32_t loop_word, uint32_t &dispatch_word, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	const uint16_t state = object->state;

	if (state / 2u >= sizeof(stage_pack_anim_step_table) / sizeof(stage_pack_anim_step_table[0]))
		invalid_jump(state);
	dispatch_word = (dispatch_word & ~0xFFFFu) | stage_pack_anim_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		start(dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case ANIMATE:
		tile_anim_tick_keep_count(object, dispatch_word, blit_count, tile_columns, tile_rows);
		return;
	case FREE:
	case FREE + 2:
		obj8_free_tail();
		return;
	default:
		invalid_jump(dispatch_word);
	}
}

/* Starts its tile animation, the pack's records for its variant, and blits the first frame.
   'tile_offset' the tile blit's map offset scratch, left as 'start_tile_anim' leaves it. */
void stage_pack_anim::start(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows)
{
	object->state += 2u;
	/* (a sprite list index, as the stages' own scenery objects set: the tile animation then blits its
	   frame at the object's position every time, rather than only when its own culling says it is near) */
	object->list_index = 6u;
	cycles(46);
	{
		/* the variant's entry (a word offset from the table) picks the records; variant 0 here */
		const uint32_t table = stage_pack_variant_table(object->unk0e);
		uint32_t count = blit_count;
		uint32_t columns = 0, rows = 0;

		object_methods(object).tile_anim_pick(object->variant, table, tile_offset, count, columns, rows);
		set_low_word(blit_count, count);
		set_low_word(tile_columns, columns);
		set_low_word(tile_rows, rows);
	}
}