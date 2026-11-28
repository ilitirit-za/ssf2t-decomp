/**
 *    Name:        objects/attract/attract_intro_1a.cpp
 *    Description: the attract intro's object of type 0x1A (class 0x08): one that glides in from the left on
 *                 list 4 (its run is the shared obj_substate_dispatch_cull)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* State INIT (the first entry of attract_intro_1a_scene_step's table, 0x02ED42): places it at x -0x50,
   y 0x10 on list 4 with the speed 0x780 and the slowing 0x14 and its animation by its variant. */
void attract_intro_1a::scene_init(void)
{
	object->state += 2u;
	object->plane_sel = 0xFFu;
	object->list_index = 4u;
	object->pos_x = -0x50;
	object->pos_y = 0x10;
	object->vel_x = 0x780u;
	object->vel_y = 0u;
	object->accel_x = 0x14u;
	object->accel_y = 0u;
	cycles(174);
	anim::install(object->variant, rom_pointer(attract_intro_1a_scene_init_anim_table_ADDRESS), object);
}

/* State FREE: frees its slot. */
void attract_intro_1a::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
