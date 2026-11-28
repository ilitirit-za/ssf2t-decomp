/**
 *    Name:        objects/hud/hud_part_39.cpp
 *    Description: the object of type 0x39: a player's portrait on the HUD (variant 0 player 1's, else player
 *                 2's), which slides in at its side
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x04E284): init, slide (object_methods::bar_side) and its end. 'loop_word' the object loop's
   word, unused (the original's D0). 'dispatch_word' word handed to the slide and back (the original's D1). */
uint32_t hud_part_39::step(uint32_t loop_word, uint32_t dispatch_word)
{
	const uint16_t state = object->state;
	const uint16_t offset = hud_part_39_step_table[state / 2u];

	cycles(40);
	switch (state)
	{
	case INIT:
		return init(offset);
	case SLIDE:
		return bar_side(dispatch_word);
	case FREE:
		free();
		return dispatch_word;
	default:
		invalid_jump(hud_part_39_step_table_ADDRESS + (int16_t)offset);
	}
}

/* Moves on to SLIDE, its slide's speed in its data pointer (0xD0000); places it by its player's character
   and side from the region's table (the portraits from 0xA on as character 8) and installs the character's
   portrait from the region's animations. 'offset' the step table's word the handler read (its high byte,
   clear, in the table's index). Hands back the place's offset (the original's D1 as it leaves it). */
uint32_t hud_part_39::init(uint16_t offset)
{
	object->state += 2u;
	object->list_index = 6u;
	ram_ptr<struct player> player = pointer_to(0xFFFF844Eu);    /* (player 1) */
	object->data_ptr = 0xD0000u;
	cycles((object->variant == 0u) ? 86 : 84);
	if (object->variant != 0u)
	{
		player = pointer_to(0xFFFF884Eu);    /* (player 2) */
		cycles(8);
	}

	uint16_t place_index = offset;
	set_low_byte(place_index, player->character);
	cycles((player->colour < 0xAu) ? 38 : 36);
	if (player->colour >= 0xAu)
	{
		set_low_byte(place_index, 8u);
		cycles(8);
	}
	place_index = (uint16_t)(place_index * 2u * 2u);
	const uint8_t side_x2 = (uint8_t)(player->index * 2u);
	set_low_byte(place_index, place_index + side_x2);
	uint32_t places = hud_part_39_init_data_2_ADDRESS;
	const uint16_t region_1 = region;
	cycles((region_1 == 0u) ? 62 : 60);
	if (region_1 != 0u)
	{
		places = hud_part_39_init_data_3_ADDRESS;
		cycles(8);
	}
	const uint32_t offset_x = DATA16(places + (int16_t)place_index);
	object->pos_x += offset_x;

	uint32_t anim_table = hud_part_39_init_anim_table_ADDRESS;
	const uint16_t region_2 = region;
	cycles((region_2 == 0u) ? 60 : 58);
	if (region_2 != 0u)
	{
		anim_table = hud_part_39_init_anim_table_2_ADDRESS;
		cycles(8);
	}
	uint32_t anim_index = player->character;
	cycles((player->colour < 0xAu) ? 38 : 36);
	if (player->colour >= 0xAu)
	{
		anim_index = 8u;
		cycles(8);
	}
	cycles(10);
	anim::install(anim_index, rom_pointer(anim_table), object);
	return offset_x;
}

/* Frees its slot. */
void hud_part_39::free(void)
{
	cycles(10);
	obj8_free(address_of(object));
}
