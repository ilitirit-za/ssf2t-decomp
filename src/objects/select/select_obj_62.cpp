/**
 *    Name:        objects/select/select_obj_62.cpp
 *    Description: the select screen's object of type 0x62 (class 0x08): a place of the ladder (its variant),
 *                 which picks its tiles once by whether its fight is done, is the next, or is to come, and is
 *                 freed
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Its one step: its place's word in the ladder's record (its low byte the tiles' pick) and in background's
   words (negative when the place's fight is done). A done place takes its tiles from select_obj_62_step_data_4;
   the first place from ladder_index on that is not done, the next fight, from select_obj_62_step_data_3; any
   other the first tiles of select_obj_62_step_data_2. Then frees its slot. Hands back the ladder's record in
   A4, and tile_anim_pick's registers. 'tile_offset' the tile offset the tile pick leaves (the original's D1).
   'blit_count' low word: the blit count the tile pick leaves (the original's D2). 'tile_columns' low word: the tile
   columns the tile pick leaves (the original's D3). 'tile_rows' low word: the tile rows the tile pick leaves (the
   original's D4). 'ladder' the ladder's record, handed back (the original's A4). */
void select_obj_62::step(uint32_t &tile_offset, uint32_t &blit_count, uint32_t &tile_columns, uint32_t &tile_rows, uint32_t &ladder)
{
	uint32_t place_word = tile_offset;
	uint32_t blit_word = blit_count;

	const auto tiles_pick_and_free = [&](uint8_t pick, uint32_t tiles, int cycles_before) {
		uint32_t columns = 0, rows = 0;
		cycles(cycles_before);
		cycles(18);
		tile_anim_pick(pick, tiles, place_word, blit_word, columns, rows);
		cycles(10);
		obj8_free(address_of(object));
		tile_offset = place_word;
		set_low_word(blit_count, blit_word);
		set_low_word(tile_columns, columns);
		set_low_word(tile_rows, rows);
	};

	ladder = ladder_record;
	const uint16_t place_x2 = (uint8_t)(object->variant * 2u);
	const uint8_t pick = (uint8_t)mem_read16(ladder + place_x2);
	cycles((int16_t)RAM16(background_ADDRESS + place_x2) < 0 ? 82 : 84);
	if ((int16_t)RAM16(background_ADDRESS + place_x2) < 0)
	{
		tiles_pick_and_free(pick, select_obj_62_step_data_4_ADDRESS, 12);
		return;
	}

	uint16_t offset = ladder_index;
	set_low_word(place_word, offset);
	offset = (uint16_t)(offset * 2u);
	cycles(20);
	for (;;)
	{
		const uint16_t word = RAM16(background_ADDRESS + (uint32_t)(int16_t)offset);
		cycles((int16_t)word >= 0 ? 24 : 22);
		if ((int16_t)word >= 0)
			break;
		offset += 2u;
		set_low_word(place_word, place_word + 1u);
		cycles(18);
	}
	cycles((uint8_t)place_word == object->variant ? 22 : 20);
	if ((uint8_t)place_word == object->variant)
		tiles_pick_and_free(pick, select_obj_62_step_data_3_ADDRESS, 22);
	else
		tiles_pick_and_free(0u, select_obj_62_step_data_2_ADDRESS, 22);
}
