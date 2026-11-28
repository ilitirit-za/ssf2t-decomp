/**
 *    Name:        objects/effects/debug_overlay_59.cpp
 *    Description: the object of type 0x59: a debug marker that shows a player's body span, on either
 *                 side of either player by its page (a button press turns the page)
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x057ECE), called by the class-0x08 object loop: start, show and its end. 'unused' unused word
   (the original's D0). 'jump_offset' step's jump-table offset handed back (the original's D1). */
uint32_t debug_overlay_59::step(uint32_t unused, uint32_t jump_offset)
{
	const uint16_t state = object->state;

	jump_offset = (jump_offset & ~0xFFFFu) | debug_overlay_59_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case FREE:
		free();
		return jump_offset;
	case INIT:
		init();
		return jump_offset;
	case SHOW:
		return show();
	default:
		invalid_jump(debug_overlay_59_step_table_ADDRESS + (int16_t)jump_offset);
	}
}

/* Frees the marker's slot. */
void debug_overlay_59::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}

/* Places the marker 0x28 up, on page 0, in draw list 2, with its picture (0x057FAC). */
void debug_overlay_59::init(void)
{
	object->state += 2u;
	object->pos_y = 0x28;
	my.page = 0u;
	object->list_index = 2u;
	cycles(82);
	anim::install_resolved(rom_pointer(debug_overlay_59_init_anim_record_ADDRESS), object);
}

/* Ends (state FREE) when debug_mode is set without its switch (debug_switches_c bit 2); turns the page
   (of 4) on a new press of panel_state's bit 0 (in its top byte, not in the byte below it); and places the
   marker by its page (the table at 0x057F48): 0 and 1 by player 1, 2 and 3 by player 2. */
uint32_t debug_overlay_59::show(void)
{
	cycles((debug_mode == 0u) ? 22 : 20);
	if (debug_mode != 0u)
	{
		cycles((debug_switches_c & 4u) != 0u ? 26 : 24);
		if ((debug_switches_c & 4u) == 0u)
		{
			object->state += 2u;
			cycles(16);
		}
	}
	const uint32_t pressed = ~(uint8_t)(panel_state >> 16u) & (uint8_t)(panel_state >> 24u);
	cycles((pressed & 1u) == 0u ? 48 : 46);
	if ((pressed & 1u) != 0u)
	{
		my.page++;
		my.page &= 3u;
		cycles(36);
	}
	const uint8_t page = my.page;
	const uint32_t offset = debug_overlay_59_step_state_2_table[(uint16_t)(page * 2u) / 2u];
	uint16_t pos_x = 0;
	cycles(56);
	switch (page)
	{
	case 0u:
		pos_x = place_facing_away(players[0]);
		break;
	case 1u:
		pos_x = place_facing(players[0]);
		break;
	case 2u:
		pos_x = place_facing_away(players[1]);
		break;
	case 3u:
		pos_x = place_facing(players[1]);
		break;
	default:
		invalid_jump(debug_overlay_59_step_state_2_table_ADDRESS + (int16_t)offset);
	}
	object->pos_x = pos_x;
	cycles(22);
	return obj_cull_service(offset);
}

/* Pages 0 and 2 (0x057F50, 0x057F7E, the same code for each player): facing the other way from the
   player, the player's body span from him, toward the left when the marker faces right. Hands back the
   marker's x. (The original writes the player's facing first, then its opposite.) */
uint16_t debug_overlay_59::place_facing_away(ram_ptr<struct player> player)
{
	uint16_t span = player->body_span;
	object->facing = player->facing;
	const uint8_t facing = object->facing ^ 1u;
	object->facing = facing;
	cycles((facing == 0u) ? 62 : 60);
	if (facing != 0u)
	{
		span = (uint16_t)(0u - span);
		cycles(4);
	}
	cycles(28);
	return (uint16_t)(span + player->pos_x);
}

/* Pages 1 and 3 (0x057F6A, 0x057F98, the same code for each player): facing as the player does, the
   player's body span from him, toward the left when he faces right. Hands back the marker's x. */
uint16_t debug_overlay_59::place_facing(ram_ptr<struct player> player)
{
	uint16_t span = player->body_span;
	const uint8_t facing = player->facing;
	object->facing = facing;
	cycles((facing == 0u) ? 42 : 40);
	if (facing != 0u)
	{
		span = (uint16_t)(0u - span);
		cycles(4);
	}
	cycles(28);
	return (uint16_t)(span + player->pos_x);
}
