/**
 *    Name:        projectiles/gou_hadouken_0b.cpp
 *    Description: the projectile of type 0x0B (class 0x04): Akuma's big Gou Hadouken, a big_fireball of its own kind
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler, called by the class-0x04 object loop: big_fireball's, with this kind. 'cleared' the zero the
   object loop hands in, unused (the original's D0). 'dispatch_word' the caller's D1, its low word set to the state's
   jump offset and handed on to the state (the original's D1). 'sound_pan' the caller's pan word, handed on to the
   state (saved around a launch's sound request) (the original's D2). 'third' the caller's third word, handed on to
   the state (its low word 0xC0 after a launch) (the original's D3). 'kept_pointer' the caller's A4, handed back as
   the state leaves it (the effect's or owner's address) (the original's A4). */
void gou_hadouken_0b::dispatch(uint32_t cleared, uint32_t &dispatch_word, uint32_t &sound_pan, uint32_t &third, uint32_t &kept_pointer)
{
	big_fireball(object).dispatch(kind(), dispatch_word, sound_pan, third, kept_pointer);
}

/* Its tables, hit box and motion. */
big_fireball_kind gou_hadouken_0b::kind(void)
{
	return { gou_hadouken_0b_dispatch_table, gou_hadouken_0b_dispatch_table_ADDRESS, 0x763D8u, 0x767CCu,
	         big_fireball_launch_data_2_ADDRESS, big_fireball_launch_data, gou_hadouken_0b_anim_table_ADDRESS,
	         big_fireball_fly_table, big_fireball_fly_table_ADDRESS, gou_hadouken_0b_fly_shrink_once_table,
	         gou_hadouken_0b_fly_shrink_once_table_ADDRESS, gou_hadouken_0b_fly_shrink_twice_table,
	         gou_hadouken_0b_fly_shrink_twice_table_ADDRESS };
}
