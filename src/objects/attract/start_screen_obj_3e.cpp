/**
 *    Name:        objects/attract/start_screen_obj_3e.cpp
 *    Description: the start screen's object of type 0x3E (class 0x08): one of the linked game's two captions
 *                 (when the link's flag B is clear), a screen_object caption of its own kind
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x08 object loop: screen_object's caption_step, with this kind. 'unused'
   unused word (the original's D0). 'jump_offset' word whose low half takes the step's jump-table offset (the
   original's D1). */
void start_screen_obj_3e::step(uint32_t unused, uint32_t &jump_offset, uint32_t &paint_count_2, uint32_t &paint_attribute)
{
	caption_step(kind(), jump_offset, paint_count_2, paint_attribute);
}

/* Its state table, its places' y (0x56, the lower one 0x6C) and its animations. */
caption_kind start_screen_obj_3e::kind(void)
{
	return { start_screen_obj_3e_step_table, start_screen_obj_3e_step_table_ADDRESS, 0x56u, 0x6Cu,
	         start_screen_obj_3e_init_anim_table_ADDRESS };
}
