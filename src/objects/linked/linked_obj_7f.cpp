/**
 *    Name:        objects/linked/linked_obj_7f.cpp
 *    Description: the linked game's object of type 0x7F: once the scene's cue is 2, a picture placed by the
 *                 slots' round and the board: a player's character (variant non-zero) or the round's picture
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    18-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The state handler (0x06824E), called by the object loop: its init, its drawing, and its end. 'loop_word' the
   object loop's zeroed word, unused (the original's D0). 'jump_word' the state table's word, then what the handler
   it runs leaves (the original's D1). */
uint32_t linked_obj_7f::step(uint32_t loop_word, uint32_t jump_word)
{
	const uint16_t state = object->state;

	jump_word = (jump_word & ~0xFFFFu) | linked_obj_7f_step_table[state / 2u];
	cycles(40);
	switch (state)
	{
	case INIT:
		return init(jump_word);
	case DRAW:
		return draw(jump_word);
	case FREE:
	case FREE_6:
		obj_types_7e_7f_87_free();
		return jump_word;
	default:
		invalid_jump(linked_obj_7f_step_table_ADDRESS + (int16_t)jump_word);
	}
}

/* Waits for the scene's cue 2. Then, at the places of the round and the board (the table 0x0686A4: two
   places of two words): a non-zero variant stands at the first place (an odd spawn_param at the second),
   0x28 lower, moved by its text (text_pick), with the character of player 1 (spawn_param 0) or player 2
   from the region's table; variant 0 stands midway between the two places, with the animation of the
   round and the board (spawn_param 0) or the second table's first. Then it moves on in draw list 6, and
   draws. 'dispatch_word' the state table's word, handed back while waiting, else handed to the draw (the original's
   D1). */
uint32_t linked_obj_7f::init(uint32_t dispatch_word)
{
	uint32_t result_word = 0;
	result_word = dispatch_word;
	cycles((scene_cue == 2u) ? 26 : 24);
	if (scene_cue != 2u)
	{
		cycles(16);
		return result_word;
	}

	uint32_t draw_word = 0;    /* (what the original leaves in d1 for the drawing) */
	cycles((object->variant != 0u) ? 22 : 20);
	if (object->variant != 0u)
	{
		draw_word = (uint16_t)(link_board_id << 3);
		uint16_t place = (uint16_t)(((uint32_t)slot_round_8 << 5) + draw_word);
		cycles((object->spawn_param & 1u) == 0u ? 90 : 88);
		if ((object->spawn_param & 1u) != 0u)
		{
			place += 4u;
			cycles(4);
		}
		const uint32_t at = 0x686A4u + place;
		object->pos_x = DATA16(at);
		object->pos_y = DATA16(at + 2u);
		object->unk0e = DATA16(at + 2u);
		object->pos_y += 0x28u;
		cycles(102);
		text_pick();

		ram_ptr<struct player> player = players[PLAYER_1];
		cycles((object->spawn_param == 0u) ? 30 : 28);
		if (object->spawn_param != 0u)
		{
			player = players[PLAYER_2];
			cycles(8);
		}
		uint32_t anim_table = linked_obj_7f_init_anim_table_3_ADDRESS;
		cycles((region == 0u) ? 46 : 44);
		if (region != 0u)
		{
			anim_table = linked_obj_7f_init_anim_table_4_ADDRESS;
			cycles(8);
		}
		cycles(18);
		anim::install(player->character, rom_pointer(anim_table), object);
	}
	else
	{
		const uint32_t at = 0x686A4u + (uint16_t)(((uint32_t)slot_round_8 << 5) + (uint16_t)(link_board_id << 3));
		const uint16_t first_x = DATA16(at);
		draw_word = DATA16(at + 2u);
		object->pos_x = (uint16_t)(first_x + DATA16(at + 4u)) >> 1;
		object->pos_y = draw_word;
		object->unk0e = draw_word;
		cycles((object->spawn_param == 0u) ? 170 : 168);
		if (object->spawn_param == 0u)
		{
			cycles(62);
			anim::install((uint8_t)(slot_round_8 * 2u * 2u + link_board_id), rom_pointer(linked_obj_7f_init_anim_table_ADDRESS),
				object);
			cycles(10);
		}
		else
		{
			cycles(30);
			anim::install(0u, rom_pointer(linked_obj_7f_init_anim_table_2_ADDRESS), object);
			cycles(10);
		}
	}
	object->state += 2u;
	object->tile_bank = 0xA000u;
	object->list_index = 6u;
	cycles(48);
	return draw(draw_word);
}

/* Draws it. 'dispatch_word' the word handed to the draw dispatch, as it leaves it (the original's D1). */
uint32_t linked_obj_7f::draw(uint32_t dispatch_word)
{
	cycles(10);
	return obj_class_dispatch(dispatch_word);
}

/* Moves it across by its text's offset (the region's table, 0x068E56 or 0x068E76, by the obj_work_91 of the
   object 0x300 on), leftwards for spawn_param 0. */
void linked_obj_7f::text_pick(void)
{
	uint32_t offsets = linked_obj_7f_text_pick_data_2_ADDRESS;
	cycles((region == 0u) ? 30 : 28);
	if (region != 0u)
	{
		offsets = linked_obj_7f_text_pick_data_3_ADDRESS;
		cycles(8);
	}
	uint16_t offset = DATA16(offsets + (uint16_t)(OBJECT(address_of(object) + 0x300u)->obj_work_91 * 2u));
	cycles((object->spawn_param != 0u) ? 56 : 54);
	if (object->spawn_param == 0u)
	{
		offset = (uint16_t)-offset;
		cycles(4);
	}
	object->pos_x += offset;
	cycles(32);
}
