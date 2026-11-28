/**
 *    Name:        objects/hud/hud.cpp
 *    Description: the HUD's drawing: the credits' task, the debug numbers, the name plates, the life bars'
 *                 caps and the super bars' frames in sprites, and the match's HUD objects
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The task at task_entry_table[4] (0x006478): by its arg0 (the table at 0x006488), the credits' display
   (0) or the debug numbers (2). */
void hud::dispatch(void)
{
	const ram_ptr<struct task> task = pointer_to(curr_tcb);
	const int16_t index = (int16_t)task->arg0 / 2;
	const uint16_t offset = hud_dispatch_table[index];

	cycles(56);
	switch (index)
	{
	case 0:
		arg0_0(task);
		return;
	case 1:
		arg0_2();
		return;
	default:
		invalid_jump(hud_dispatch_table_ADDRESS + (int16_t)offset);
	}
}

/* The credits' display, then the task ends. Over the network link: the credits (text 0x2E at x 0x160) with
   shared credits, else the coin passes (text 0x2E at x 0x160) and the credits (text 0x2D at x 0x40), each
   in object sprites, at most 9. Else, with credits, the credits' text (0xC, 0xD when a start costs more)
   and their count (at most 9 from 0x10) in tiles at 0x90D674; without, the task just ends. */
void hud::arg0_0(ram_ptr<struct task> task)
{
	uint32_t started = 0;
	uint32_t ignored = 0;

	/* (the text 'text' and the count, read once the text is out, at x and sprite) */
	const auto count_draw = [&](uint8_t text, const uint8_t &count, uint16_t x, uint32_t sprite) {
		task->arg0 = (task->arg0 & 0xFF00u) | text;
		cycles(34);
		object_text_type_step(task);
		started = 0u;
		uint8_t shown = count;
		cycles((shown < 0xAu) ? 58 : 56);
		if (shown >= 0xAu)
		{
			shown = 9u;
			cycles(8);
		}
		cycles(30);
		draw_byte_8000(shown, 0u, x, 0x18u, sprite, ignored, started);
	};

	const uint8_t link = net_link_active;
	cycles((link != 0u) ? 22 : 24);
	if (link != 0u)
	{
		task->scratch_14 = 1u;
		task->arg1 &= 0xFFu;
		task->arg1 &= 0xFF00u;
		const uint8_t separate = separate_credits;
		cycles((separate == 0u) ? 70 : 68);
		if (separate == 0u)
		{
			const uint8_t credits_now = credits;
			cycles((credits_now == 0u) ? 22 : 24);
			if (credits_now != 0u)
			{
				count_draw(0x2Eu, credits, 0x160u, 0x7093B8u);
				cycles(10);
			}
		}
		else
		{
			const uint8_t passes = coin_pass_count;
			cycles((passes == 0u) ? 22 : 20);
			if (passes != 0u)
				count_draw(0x2Eu, coin_pass_count, 0x160u, 0x7093B8u);
			const uint8_t credits_now = credits;
			cycles((credits_now == 0u) ? 22 : 24);
			if (credits_now != 0u)
			{
				count_draw(0x2Du, credits, 0x40u, 0x709378u);
				cycles(10);
			}
		}
	}
	else
	{
		const uint8_t credits_now = credits;
		cycles((credits_now == 0u) ? 22 : 20);
		if (credits_now == 0u)
		{
			cycles(10);
			task_exit_free();
			return;
		}
		task->scratch_14 = 1u;
		task->arg1 &= 0xFFu;
		task->arg1 &= 0xFF00u;
		task->arg0 = (task->arg0 & 0xFF00u) | 0xCu;
		const uint8_t costs_more = start_cost_less_1;
		cycles((costs_more == 0u) ? 86 : 84);
		if (costs_more != 0u)
		{
			task->arg0 = (task->arg0 & 0xFF00u) | 0xDu;
			cycles(16);
		}
		cycles(18);
		tile_text_type_step(task);
		uint32_t tile = 0x90D674u;
		uint8_t shown = credits;
		cycles((shown < 0x10u) ? 46 : 44);
		if (shown >= 0x10u)
		{
			shown = 9u;
			cycles(8);
		}
		started = 0u;
		cycles(30);
		draw_byte(shown, 0u, ignored, started, tile);
	}
	cycles(10);
	task_exit_free();
}

/* The debug numbers, then the task ends: five long words from 0xFFD6C2 down (every eighth byte) in
   digits at x 0x80, and the five from 0xFFD6C6 down in sprites at x 0x100, a row each from y 0x40. */
void hud::arg0_2(void)
{
	const uint16_t attributes = 0xDu;

	cycles(22);
	sprite::text_put_plain(0xFu);
	uint32_t sprite = 0x7090D0u;
	uint32_t value = 0xFFFFD6C2u;
	uint16_t row = 4u;
	cycles(28);
	do
	{
		const uint16_t y = (uint16_t)(0xC0u - ((uint32_t)row << 5));
		const uint32_t number = mem_read32(value);
		cycles(86);
		sprite = draw_word_80b0(number, 0u, attributes, 0x80u, y, sprite);
		row--;
		value -= 8u;
		cycles((row != 0xFFFFu) ? 30 : 34);
	} while (row != 0xFFFFu);
	value = 0xFFFFD6C6u;
	row = 4u;
	cycles(12);
	do
	{
		const uint16_t y = (uint16_t)(0xC0u - ((uint32_t)row << 5));
		const uint32_t number = mem_read32(value);
		cycles(82);
		sprite = long_sprites_put(number, attributes, 0x100u, y, sprite);
		row--;
		value -= 8u;
		cycles((row != 0xFFFFu) ? 30 : 34);
	} while (row != 0xFFFFu);
	cycles(10);
	task_exit_free();
}

/* Puts the low digit of 'digit' as a tile at A0 (and its attributes 'attr'), stepping on 0x80; a leading zero
   (D2 0 until the first digit) as a blank, D2 left 0. 'digit' the digit (its low nibble) (the original's D0). 'attr'
   the tile's attributes (the original's D3). 'digit_seen' nonzero once a digit is put, 0 for leading zeros (the
   original's D2). 'tile_dest' where the tile goes (the original's A0). */
void hud::nibble_put(uint8_t digit, uint16_t attr, uint32_t &digit_seen, uint32_t &tile_dest)
{
	cycles((uint8_t)digit_seen == 0u ? 14 : 12);
	if ((uint8_t)digit_seen == 0u)
	{
		digit_seen = 1u;
		digit &= 0xFu;
		cycles((digit != 0u) ? 22 : 20);
		if (digit == 0u)
		{
			digit_seen = 0u;
			io_write16(tile_dest, 0x20u);
			io_write16(tile_dest + 2u, attr);
			tile_dest += 0x80u;
			cycles(52);
			return;
		}
		cycles(12);    /* (the original tests D2 again, now set) */
	}
	io_write16(tile_dest, digit & 0xFu);
	io_write16(tile_dest + 2u, attr);
	tile_dest += 0x80u;
	cycles(64);
}

/* Puts the word 'value's four digits: its bytes, the high one first (byte_put_80b0). 'value' the word drawn (the
   original's D0). 'attr' the digits' attributes (the original's D3). 'tile_dest' where the digits go in the tile
   map, stepped on (the original's A0). */
void hud::word_put_80b0(uint16_t value, uint16_t attr, uint32_t &started, uint32_t &xy, uint32_t &tile_dest)
{
	const uint8_t low = (uint8_t)value;

	cycles(44);
	byte_put_80b0((uint8_t)(value >> 8), attr, started, xy, tile_dest);
	cycles(4);
	byte_put_80b0(low, attr, started, xy, tile_dest);
}

/* Puts the byte 'value's two digits (digit_put), the high one first. 'value' the byte drawn (the original's D0). 'attr'
   the digits' attributes (the original's D3). 'tile_dest' where the digits go in the tile map, stepped on (the
   original's A0). */
void hud::byte_put_80b0(uint8_t value, uint16_t attr, uint32_t &started, uint32_t &xy, uint32_t &tile_dest)
{
	cycles(36);
	digit_put((uint8_t)(value >> 4), attr, xy, started, tile_dest);
	cycles(14);
	digit_put(value, attr, xy, started, tile_dest);
}

/* Starts a sprite header (sprite::header, from 'x' and 'y') and puts the long 'value's eight digits as sprites,
   the high word first (word_sprites_put). Hands back where it stopped. 'value' the long drawn (the original's D0).
   'attr' the sprites' attributes (the original's D3). 'x' the header's x (the original's D5). 'y' the header's y
   (the original's D6). 'sprite_dest' where the sprites go, handed back stepped on (the original's A0). */
uint32_t hud::long_sprites_put(uint32_t value, uint16_t attr, uint32_t x, uint16_t y, uint32_t sprite_dest)
{
	uint32_t long_value = 0, sprite_header = 0, dest_cursor = 0;
	long_value = value;
	sprite_header = x;
	dest_cursor = sprite_dest;
	cycles(18);
	sprite_header = sprite::header(sprite_header, y);
	cycles(22);
	word_sprites_put((uint16_t)(long_value >> 16), attr, sprite_header, dest_cursor);
	cycles(4);
	word_sprites_put((uint16_t)long_value, attr, sprite_header, dest_cursor);
	return dest_cursor;
}

/* Puts the word 'value's bytes as sprites, the high one first (byte_sprites_put). 'value' the word drawn (the original's
   D0). 'attr' the sprites' attributes (the original's D3). 'sprite_header' the sprite's header, stepped on per place
   (the original's D5). 'sprite_dest' where the sprite goes (the original's A0). */
void hud::word_sprites_put(uint16_t value, uint16_t attr, uint32_t &sprite_header, uint32_t &sprite_dest)
{
	const uint8_t low = (uint8_t)value;

	cycles(44);
	byte_sprites_put(value >> 8, attr, sprite_header, sprite_dest);
	cycles(22);
	byte_sprites_put(low, attr, sprite_header, sprite_dest);
}

/* Puts the byte 'tile' (its two digits' tile, 0x80 on from 0x7F80's) as a sprite in both object RAM copies at
   A0, with the header D5 and the attributes d3, and posts the copy; D5 steps on 0xC0000 (the next
   place), A0 on 8. 'attr' the sprite's attributes (the original's D3). 'sprite_header' the sprite's header, stepped
   on per place (the original's D5). 'sprite_dest' where the sprite goes (the original's A0). 'tile' the byte drawn,
   made its two digits' tile (the original's D0). */
void hud::byte_sprites_put(uint16_t tile, uint16_t attr, uint32_t &sprite_header, uint32_t &sprite_dest)
{
	const uint32_t header = sprite_header;

	tile -= 0x7F80u;
	hud_sprites::pair_put(sprite_dest, header, tile, attr);
	sprite_header = header + 0xC0000u;
	sprite_dest += 8u;
	cycles(142);
	objram_copy_req_post();
}

/* Draws the life bars' caps (by the characters) and their ends at x 0xE010 and 0xE160, and the life bars
   (life_bars_gate). 'bar_count' set 0; takes the word the life bars' draw leaves in its low word (the original's
   D1). */
uint32_t hud::life_bar_caps_draw(uint32_t &count_2)
{
	uint32_t bar_count = 0;
	bar_count = 0;

	cycles(20);
	life_bar_caps_chars_draw(bar_count, count_2);
	cycles(54);
	uint32_t header = sprite::header_e040(0xE010u, 0xDCu) | 0x2000u;
	hud_sprites::pair_put(OBJECT_RAM_709110, header, 0xC7EFu, 0x2Cu);
	cycles(150);
	header = sprite::header_e040(0xE160u, 0xDCu) | 0x2000u;
	hud_sprites::pair_put(OBJECT_RAM_709160, header, 0xC7EFu, 0xCu);
	cycles(108);
	life_bars_gate(bar_count, count_2);
	return bar_count;
}

/* Draws both players' name plates by their characters from the region's tables (not for Akuma); player
   2's at its table's x. */
void hud::name_plates_draw(void)
{
	cycles((players[0]->char_akuma != 0u) ? 22 : 24);
	if (players[0]->char_akuma == 0u)
	{
		uint32_t plates = hud_name_plates_draw_data_3_ADDRESS;
		const uint16_t region_now = region;
		cycles((region_now == 0u) ? 38 : 36);
		if (region_now != 0u)
		{
			plates = hud_name_plates_draw_data_5_ADDRESS;
			cycles(16);
		}
		const uint8_t character = players[0]->character;
		cycles(58);
		name_plate_draw_char(character, 0xE020u, 0xD0u, 0x709090u, plates);
	}
	cycles((players[1]->char_akuma != 0u) ? 22 : 24);
	if (players[1]->char_akuma != 0u)
	{
		cycles(16);
		return;
	}
	uint32_t places_x = hud_name_plates_draw_data_2_ADDRESS;
	uint32_t plates = hud_name_plates_draw_data_3_ADDRESS;
	const uint16_t region_now = region;
	cycles((region_now == 0u) ? 38 : 36);
	if (region_now != 0u)
	{
		places_x = hud_name_plates_draw_data_4_ADDRESS;
		plates = hud_name_plates_draw_data_5_ADDRESS;
		cycles(16);
	}
	const uint16_t character_x2 = (uint16_t)((int8_t)players[1]->character * 2u);
	const uint16_t x = DATA16(places_x + (int16_t)character_x2) | 0xE000u;
	cycles(72);
	name_plate_draw_indexed(character_x2, x, 0xD0u, 0x7090D8u, plates);
}

/* Draws a name plate from the table 'plates' by the character. 'x' the strip's x (the original's D5). 'y' the strip's y
   (the original's D6). 'slot' the strip's sprites in the object RAM (the original's A0). 'plates' the name plates'
   table (the original's A3). */
void hud::name_plate_draw_char(uint16_t character, uint16_t x, uint16_t y, uint32_t slot, uint32_t plates)
{
	uint32_t plate_slot = 0, plate_table = 0;
	plate_slot = slot;
	plate_table = plates;
	cycles(8);
	name_plate_draw_indexed((uint16_t)((int8_t)character * 2u), x, y, plate_slot, plate_table);
}

/* Draws a name plate (a sprite strip at d5, 'y' into 'slot') from the table a3, at its self-relative offset by
   'character_x2'. 'character_x2' the character times 2, the plate's offset in the table (the original's D0). 'x' the strip's x
   (the original's D5). 'y' the strip's y (the original's D6). 'slot' the strip's sprites in the object RAM (the
   original's A0). 'plates' the name plates' table (the original's A3). */
void hud::name_plate_draw_indexed(uint16_t character_x2, uint16_t x, uint16_t y, uint32_t slot, uint32_t plates)
{
	uint32_t strip_slot = 0, plate_table = 0;
	strip_slot = slot;
	plate_table = plates;
	const uint32_t strip = plate_table + (int16_t)mem_read16(plate_table + (int16_t)character_x2);
	cycles(36);
	sprite::strip_put(x, y, strip_slot, strip);
}

/* Loads both players' characters' cap palettes (into 0x9000E0 and 0x900100) and puts their life bar caps
   (Akuma's his own: life_bar_cap_put's character 0x10). D1 and D3 the tiles of player 2's, as the
   original leaves them. 'cap_tile' takes player 2's cap tile in its low word (the original's D1). 'akuma_cap' takes
   player 2's Akuma cap tile in its low word (the original's D3). */
void hud::life_bar_caps_chars_draw(uint32_t &cap_tile, uint32_t &akuma_cap)
{
	const uint32_t palettes = hud_life_bar_caps_chars_draw_data_2_ADDRESS;

	uint16_t character = players[0]->character;
	cycles(54);
	char_palette_load(character, 0x9000E0u, palettes);
	character = players[1]->character;
	cycles(46);
	char_palette_load(character, 0x900100u, palettes);

	uint32_t cap = players[0]->character;
	uint32_t tile = 0x1127u;
	uint16_t akuma_tile = 0x1129u;
	uint32_t y = 0xD0u;
	cycles(74);
	cap_akuma_override(akuma_tile, pointer_to(0xFFFF844Eu), cap, tile, y);    /* (player 1) */
	cycles(38);
	life_bar_cap_put((uint16_t)cap, (uint16_t)tile, 0xE000u, (uint16_t)y, 0x7092C8u);

	cap = players[1]->character;
	tile = 0x1108u;
	akuma_tile = 0x1109u;
	y = 0xD0u;
	cycles(74);
	cap_akuma_override(akuma_tile, pointer_to(0xFFFF884Eu), cap, tile, y);    /* (player 2) */
	cycles(8);
	life_bar_cap_put((uint16_t)cap, (uint16_t)tile, 0xE160u, (uint16_t)y, 0x7092D0u);
	set_low_word(cap_tile, tile);
	akuma_cap = (akuma_cap & 0xFFFF0000u) | akuma_tile;
}

/* Puts a life bar cap's sprite in both object RAM copies at 'slot': its tile from the table 0x01057E by d0,
   the attributes d1, the header from 'x' and 'y'. 'cap' the cap's character (0x10 Akuma) (the original's D0).
   'attributes' the sprite's attributes (the original's D1). 'x' the header's x (the original's D5). 'y' the header's
   y (the original's D6). 'slot' the sprite in the object RAM (the original's A0). */
void hud::life_bar_cap_put(uint16_t cap, uint16_t attributes, uint32_t x, uint16_t y, uint32_t slot)
{
	uint32_t cap_x = 0, cap_slot = 0;
	cap_x = x;
	cap_slot = slot;
	const uint16_t tile = TABLE16(hud_life_bar_cap_put_data, (uint32_t)(int16_t)(cap * 2u));
	cycles(44);
	hud_sprites::pair_put(cap_slot, sprite::header_e000(cap_x, y), tile, attributes);
	cycles(116);
}

/* Merges the character's eight palette longs (a1 plus the character times 0x20) into the graphics RAM at
   a0, keeping its bits outside 0xFFF0FFF. 'dest' the palette in the graphics RAM (the original's A0). 'palettes' the
   characters' palette table (the original's A1). */
void hud::char_palette_load(uint16_t character, uint32_t dest, uint32_t palettes)
{
	uint32_t source = palettes + (uint16_t)((uint32_t)character << 5);
	uint16_t count = 7u;

	cycles(36);
	do
	{
		const uint32_t colour = mem_read32(source);
		const uint32_t kept = io_read32(dest) & ~0xFFF0FFFu;
		io_write16(dest + 2u, kept);
		io_write16(dest, kept >> 16);
		const uint32_t merged = io_read32(dest) | colour;
		io_write16(dest + 2u, merged);
		io_write16(dest, merged >> 16);
		dest += 4u;
		count--;
		source += 4u;
		cycles((count != 0xFFFFu) ? 70 : 74);
	} while (count != 0xFFFFu);
	cycles(16);
}

/* For Akuma: the cap's character 0x10, the tile d3, and bit 0x2000 in D6. 'akuma_tile' Akuma's cap attributes (the
   original's D3). 'cap' the cap's character (the original's D0). 'attributes' the cap's attributes (the original's
   D1). 'cap_y' the cap's y, bit 0x2000 for Akuma (the original's D6). */
void hud::cap_akuma_override(uint16_t akuma_tile, ram_ptr<struct player> player, uint32_t &cap, uint32_t &attributes, uint32_t &cap_y)
{
	cycles((player->char_akuma == 0u) ? 22 : 20);
	if (player->char_akuma != 0u)
	{
		set_low_byte(cap, 0x10u);
		set_low_word(attributes, akuma_tile);
		set_low_word(cap_y, (uint16_t)cap_y | 0x2000u);
		cycles(20);
	}
	cycles(16);
}

/* Draws the super bars' frames (two sprites each, in both object RAM copies) for the players with super
   moves (neither an old character nor Akuma), then the super bars (super_bars_p1_gate). 'state_word' takes the super
   meter state table's word the bars' draw leaves (the original's D1). 'work' what the super text's draw leaves (the
   original's D3). 'scratch' what the super text's draw leaves (the original's D4). */
void hud::super_bar_frames_draw(uint32_t &state_word, uint32_t &work, uint32_t &scratch)
{
	const uint32_t sprites = 0x708FB0u;
	uint32_t ignored = 0;

	/* (a frame's sprite at x, its tile 0xC7EF and attributes) */
	const auto frame_put = [&](uint32_t x, uint32_t offset, uint16_t attributes) {
		hud_sprites::pair_put(sprites + offset, sprite::header_e000(x, 0x24u) | 0x2000u, 0xC7EFu, attributes);
	};

	cycles((players[0]->char_old != 0u) ? 34 : 32);
	if (players[0]->char_old == 0u)
	{
		cycles((players[0]->char_akuma != 0u) ? 22 : 20);
		if (players[0]->char_akuma == 0u)
		{
			cycles(42);
			frame_put(0xE000u, 0x2C8u, 0x39u);
			cycles(150);
			frame_put(0xE040u, 0x2E8u, 0x19u);
			cycles(108);
		}
	}
	cycles((players[1]->char_old != 0u) ? 22 : 20);
	if (players[1]->char_old != 0u)
	{
		super_bars_p1_gate(state_word, ignored, work, scratch);
		return;
	}
	cycles((players[1]->char_akuma != 0u) ? 22 : 20);
	if (players[1]->char_akuma != 0u)
	{
		super_bars_p1_gate(state_word, ignored, work, scratch);
		return;
	}
	cycles(42);
	frame_put(0xE170u, 0x2F0u, 0x19u);
	cycles(150);
	frame_put(0xE130u, 0x310u, 0x39u);
	cycles(108);
	super_bars_p1_gate(state_word, ignored, work, scratch);
}

/* Spawns the match's HUD objects (type 0x21) once: variant 0; over the network link also 1 and 3, and a
   variant 2 for each side not in play (its step index the side), until none is free. Hands back the last
   object obj8_alloc gave. */
ram_ptr<struct object> hud::objects_spawn_once(ram_ptr<struct object> object)
{
	uint32_t ignored = 0, ignored_2 = 0;
	bool none_free = false;

	/* (allocates a type 0x21 of 'variant'; whether one was free) */
	const auto hud_alloc = [&](uint8_t variant) -> bool {
		ignored = obj8_alloc(ignored_2, object.address, none_free);
		cycles(none_free ? 10 : 8);
		if (none_free)
			return false;
		object->active = 1u;
		object->obj_type = OBJ_HUD_OBJ_21;
		object->variant = variant;
		return true;
	};

	const uint8_t spawned = hud_objects_spawned;
	cycles((spawned != 0u) ? 22 : 24);
	if (spawned == 0u)
	{
		hud_objects_spawned = 1u;
		cycles(34);
		ignored = obj8_alloc(ignored_2, object.address, none_free);
		cycles(none_free ? 10 : 12);
		if (!none_free)
		{
			object->active = 1u;
			object->obj_type = OBJ_HUD_OBJ_21;
			object->variant = 0u;
			object->step_index = 0u;
			const uint8_t link = net_link_active;
			cycles((link == 0u) ? 86 : 88);
			if (link != 0u)
			{
				cycles(18);
				if (hud_alloc(1u))
				{
					cycles(66);
					if (hud_alloc(3u))
					{
						const uint8_t in_play = players_in_play;
						cycles((in_play & 1u) != 0u ? 74 : 72);
						if ((in_play & 1u) == 0u)
						{
							cycles(18);
							if (!hud_alloc(2u))
							{
								cycles(16);
								return object;
							}
							object->step_index = 0u;
							cycles(64);
						}
						const uint8_t in_play_now = players_in_play;
						cycles((in_play_now & 2u) != 0u ? 26 : 24);
						if ((in_play_now & 2u) == 0u)
						{
							cycles(18);
							if (hud_alloc(2u))
							{
								object->step_index = 1u;
								cycles(64);
							}
						}
					}
				}
			}
		}
	}
	cycles(16);
	return object;
}
