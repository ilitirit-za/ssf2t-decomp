/**
 *    Name:        scenes/test_screens.cpp
 *    Description: the test menu's helpers: the configuration page's rows and values, the tile viewers'
 *                 controls and drawing, the hex digits, the row cursor, the inputs with key repeat, the
 *                 text records and the sound page's helpers; the menu's scene step; and the session
 *                 script task and the frame tick's arming, which share the file
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

namespace
{
	/* The test menu's steps (scene_step, the table at 0x0CE5BC): draw the menu, move its cursor, run the
	   page chosen. */
	enum menu_step : uint16_t { MENU_START = 0x0, MENU_CHOOSE = 0x2, MENU_PAGE = 0x4 };
}

/* The continue row: toggles continue_enable (0xFF82DA) on input bit 2, 1 or 0x10; with the coinage
   setting 0x10 it turns it on instead, each frame whatever the input. */
void test_option_toggle_continue(uint8_t input)
{
	const uint8_t mask = 1u;
	const uint32_t setting_at = 0xFFFF82DAu;
	const uint8_t t1 = region8_option;
	cycles((t1 != 0x10u) ? 38 : 40);
	if (t1 != 0x10u)
	{
		tile_byte_toggle_if(mask, input, setting_at);
		return;
	}
	continue_enable = 1u;
	cycles(32);
}

/* The free play row: toggles cfg_free_play (0xFF8344) on input bit 2, 1 or 0x10. */
void test_option_toggle_free_play(uint8_t input)
{
	const uint8_t mask = 1u;
	const uint32_t setting_at = 0xFFFF8344u;
	cycles(22);
	tile_byte_toggle_if(mask, input, setting_at);
}

/* The difficulty row: steps difficulty_setting's low byte down (input bit 2) or up (1 or 0x10), within
   0-7. */
void test_option_difficulty_step(uint8_t input)
{
	uint8_t delta = 0xFFu;
	cycles((input & 2u) != 0u ? 24 : 22);
	if ((input & 2u) == 0u)
	{
		delta = 1u;
		cycles((input & 1u) != 0u ? 28 : 26);
		if ((input & 1u) == 0u)
		{
			cycles((input & 0x10u) != 0u ? 20 : 18);
			if ((input & 0x10u) == 0u)
			{
				cycles(16);
				return;
			}
		}
	}
	difficulty_setting = (difficulty_setting & 0xFF00u) | ((uint8_t)difficulty_setting + delta & 0xFFu);
	difficulty_setting &= 0xFF07u;
	cycles(52);
}

/* The turbo row: steps the turbo setting down (input bit 2) or up (1 or 0x10) within 0-4, wrapping;
   in region 6 it never rests on 0 (it wraps between 1 and 4). */
void test_option_step_turbo(uint8_t input)
{
	const uint8_t highest = 4u;
	uint8_t delta = 0xFFu;
	cycles((input & 2u) != 0u ? 32 : 30);
	if ((input & 2u) == 0u)
	{
		delta = 1u;
		cycles((input & 1u) != 0u ? 24 : 22);
		if ((input & 1u) == 0u)
		{
			cycles((input & 0x10u) != 0u ? 20 : 18);
			if ((input & 0x10u) == 0u)
			{
				cycles(16);
				return;
			}
		}
	}
	const uint8_t t1 = turbo + delta;
	turbo = t1;
	cycles((int8_t)t1 >= 0 ? 26 : 24);
	if ((int8_t)t1 < 0)
	{
		turbo = highest;
		cycles(22);
		cycles(16);
		return;
	}
	const uint8_t t2 = turbo;
	cycles((t2 <= highest) ? 22 : 20);
	if (t2 <= highest)
	{
		const uint16_t t3 = region;
		cycles((t3 != 6u) ? 26 : 24);
		if (t3 != 6u)
		{
			cycles(16);
			return;
		}
		const uint8_t t4 = turbo;
		cycles((t4 != 0u) ? 22 : 20);
		if (t4 != 0u)
		{
			cycles(16);
			return;
		}
		turbo = highest;
		cycles(12);
		cycles(16);
		return;
	}
	turbo = 0u;
	const uint16_t t5 = region;
	cycles((t5 != 6u) ? 42 : 40);
	if (t5 != 6u)
	{
		cycles(16);
		return;
	}
	turbo = 1u;
	cycles(26);
	cycles(16);
}

/* The flip screen row: toggles cfg_flip_screen's (0xFF82DE) bit 0x80 on input bit 2, 1 or 0x10. */
void test_option_toggle_flip_screen(uint8_t input)
{
	const uint8_t mask = 0x80u;
	const uint32_t setting_at = 0xFFFF82DEu;
	cycles(26);
	tile_byte_toggle_if(mask, input, setting_at);
}

/* The stereo row: toggles cfg_sound_stereo (0xFF8341) on input bit 2, 1 or 0x10. */
void test_option_toggle_stereo(uint8_t input)
{
	const uint8_t mask = 1u;
	const uint32_t setting_at = 0xFFFF8341u;
	cycles(22);
	tile_byte_toggle_if(mask, input, setting_at);
}

/* The demo sound row: toggles cfg_demo_sound (0xFF82DD) on input bit 2, 1 or 0x10. */
void test_option_toggle_demo_sound(uint8_t input)
{
	const uint8_t mask = 1u;
	const uint32_t setting_at = 0xFFFF82DDu;
	cycles(22);
	tile_byte_toggle_if(mask, input, setting_at);
}

/* The defaults row: on the panel's button 0x10, clears service_mode_enable and applies the region's
   default settings (settings_record_apply, the record by the table at 0x008558: by region, the
   entry 0xC for region 0 with ROM option 2). */
void test_option_load_defaults(void)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(18);
	const uint32_t pressed = input_panel_edge(0u);
	cycles((pressed & 0x10u) != 0u ? 20 : 18);
	if ((pressed & 0x10u) == 0u)
	{
		cycles(16);
		return;
	}
	cycles(12);
	service_mode_enable = 0u;
	uint32_t record_at = 0x8558u;
	const uint16_t t1 = region;
	uint16_t region_entry = t1;
	cycles((t1 != 0u) ? 46 : 44);
	if (t1 == 0u)
	{
		const uint8_t t2 = rom_option_2;
		cycles((t2 == 0u) ? 22 : 20);
		if (t2 != 0u)
		{
			region_entry = 0xCu;
			cycles(8);
		}
	}
	record_at += (int16_t)DATA16(record_at + (int16_t)region_entry);
	cycles(36);
	settings_record_apply(record_at, ignored, ignored_2);
}

/* XORs the byte at 'setting' with 'mask' when 'input' holds the bit 2, 1 or 0x10. 'mask' bits XORed into the byte
   (the original's D0). 'setting' address of the setting's byte (the original's A0). */
void tile_byte_toggle_if(uint8_t mask, uint8_t input, uint32_t setting)
{
	const uint32_t setting_at = setting;
	cycles((input & 2u) != 0u ? 20 : 18);
	if ((input & 2u) == 0u)
	{
		cycles((input & 1u) != 0u ? 20 : 18);
		if ((input & 1u) == 0u)
		{
			cycles((input & 0x10u) != 0u ? 20 : 18);
			if ((input & 0x10u) == 0u)
			{
				cycles(16);
				return;
			}
		}
	}
	mem_write8(setting_at, mem_read8(setting_at) ^ mask);
	cycles(28);
}

/* Draws the configuration page's values as text records: the coinage (by region8_option), continue,
   flip screen, demo sound, stereo, the turbo and the difficulty (their records by region and ROM
   option 2) and free play. 'text_record' receives the last text record's end byte (the original's D0).
   'last_attribute' receives the last text line's attribute (the original's D1). 'last_tile' receives the last text
   tile (the original's D2). */
void test_option_values_draw(uint32_t &text_record, uint32_t &last_attribute, uint32_t &last_tile)
{
	uint8_t record_base = 0;
	uint32_t ignored = 0, ignored_2 = 0;

	uint8_t record = region8_option >> 1;
	cycles(48);
	test_text_list_draw(record);
	uint32_t value_text = (uint8_t)(continue_enable + 0x32u);
	cycles(38);
	tilemap_band_effect_fill(value_text, ignored, ignored_2);
	value_text = (uint8_t)((cfg_flip_screen >> 7) + 0x34u);
	cycles(58);
	tilemap_band_effect_fill(value_text, ignored, ignored_2);
	value_text = (uint8_t)(cfg_demo_sound + 0x36u);
	cycles(38);
	tilemap_band_effect_fill(value_text, ignored, ignored_2);
	value_text = (uint8_t)(cfg_sound_stereo + 0x38u);
	cycles(38);
	tilemap_band_effect_fill(value_text, ignored, ignored_2);
	const uint16_t t1 = region;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		record_base = 0x16u;
		const uint16_t t2 = region;
		cycles((t2 == 2u) ? 34 : 32);
		if (t2 != 2u)
		{
			const uint16_t t3 = region;
			cycles((t3 == 6u) ? 26 : 24);
			if (t3 != 6u)
			{
				const uint16_t t4 = region;
				cycles((t4 == 8u) ? 26 : 24);
				if (t4 != 8u)
				{
					record_base = 0x1Bu;
					cycles(8);
				}
			}
		}
	}
	else
	{
		record_base = 0xCu;
		const uint8_t t5 = rom_option_2;
		cycles((t5 == 0u) ? 30 : 28);
		if (t5 != 0u)
		{
			record_base = 0x11u;
			cycles(18);
		}
	}
	record = (uint8_t)(uint16_t)(turbo_word + record_base);
	cycles(36);
	test_text_list_draw(record);
	const uint16_t t6 = region;
	cycles((t6 != 0u) ? 22 : 20);
	if (t6 != 0u)
	{
		record_base = 0x20u;
		const uint16_t t7 = region;
		cycles((t7 == 4u) ? 34 : 32);
		if (t7 != 4u)
		{
			record_base = 0x30u;
			cycles(8);
		}
	}
	else
	{
		record_base = 0x30u;
		const uint8_t t8 = rom_option_2;
		cycles((t8 == 0u) ? 26 : 24);
		if (t8 != 0u)
		{
			record_base = 0x38u;
			cycles(14);
		}
	}
	record = (uint8_t)((uint8_t)difficulty_setting + record_base);
	cycles(36);
	test_text_list_draw(record);
	value_text = (uint8_t)(cfg_free_play + 0x4Bu);
	cycles(30);
	text_record = value_text;
	tilemap_band_effect_fill(text_record, last_attribute, last_tile);
}

/* The configuration page's cursor: clears its mark, moves it up (input bit 8) or down (bit 4), draws
   text 0xC5 and, on the defaults row or the save row, text 0x45 or 0x46, and marks the row it is on
   (the rows' addresses from the table at 0x0CF01E). */
void test_option_cursor_step(uint8_t input)
{
	uint32_t last_attribute = 0, last_tile = 0;

	mem_write16(TABLE32(test_option_cursor_step_data, (uint32_t)(int16_t)(test_option_cursor * 2u)), 0x20u);
	cycles((input & 8u) == 0u ? 74 : 72);
	if ((input & 8u) == 0u)
	{
		cycles((input & 4u) == 0u ? 20 : 18);
		if ((input & 4u) != 0u)
		{
			cycles(18);
			test_option_cursor_down();
		}
	}
	else
	{
		cycles(18);
		test_option_cursor_up();
		cycles(10);
	}
	uint32_t text_record = 0xC5u;
	cycles(26);
	tilemap_band_effect_fill(text_record, last_attribute, last_tile);
	const uint16_t t1 = test_option_cursor;
	cycles((t1 != 0x10u) ? 26 : 24);
	if (t1 != 0x10u)
	{
		const uint16_t t2 = test_option_cursor;
		cycles((t2 != 0x12u) ? 26 : 24);
		if (t2 == 0x12u)
		{
			text_record = 0x46u;
			cycles(26);
			tilemap_band_effect_fill(text_record, last_attribute, last_tile);
		}
	}
	else
	{
		text_record = 0x45u;
		cycles(26);
		tilemap_band_effect_fill(text_record, last_attribute, last_tile);
		cycles(10);
	}
	mem_write16(TABLE32(test_option_cursor_step_data, (uint32_t)(int16_t)(test_option_cursor * 2u)), 0x3Eu);
	cycles(70);
}

/* Moves the configuration page's cursor up a row (from the first to the last), skipping the continue
   row (8) with the coinage setting 0x10, which turns the continue on. */
void test_option_cursor_up(void)
{
	uint16_t t3 = 0;

	do
	{
		const uint16_t t1 = test_option_cursor;
		cycles((t1 == 0u) ? 22 : 20);
		if (t1 == 0u)
		{
			test_option_cursor = 0x12u;
			cycles(26);
		}
		else
		{
			test_option_cursor -= 2u;
			cycles(16);
		}
		const uint8_t t2 = region8_option;
		cycles((t2 != 0x10u) ? 26 : 24);
		if (t2 != 0x10u)
			break;
		t3 = test_option_cursor;
		cycles((t3 == 8u) ? 26 : 24);
	} while (t3 == 8u);
	cycles(16);
}

/* Moves the configuration page's cursor down a row (from the last to the first), skipping the continue
   row (8) with the coinage setting 0x10. */
void test_option_cursor_down(void)
{
	uint16_t t3 = 0;

	do
	{
		const uint16_t t1 = test_option_cursor;
		cycles((t1 == 0x12u) ? 26 : 24);
		if (t1 == 0x12u)
		{
			test_option_cursor = 0u;
			cycles(26);
		}
		else
		{
			test_option_cursor += 2u;
			cycles(16);
		}
		const uint8_t t2 = region8_option;
		cycles((t2 != 0x10u) ? 26 : 24);
		if (t2 != 0x10u)
			break;
		t3 = test_option_cursor;
		cycles((t3 == 8u) ? 26 : 24);
	} while (t3 == 8u);
	cycles(16);
}

/* The viewers' palette (test_viewer_palette_copy): fills 0x801 longs from 0x908000 with 0x56010000 and
   sets the 17 longs from 0x900C00. */
uint32_t test_viewer_palette_load(void)
{
	const uint32_t fill_at = 0x908000u;
	const uint32_t entries = GFX_RAM_900C00;
	const uint32_t fill = 0x56010000u;
	cycles(46);
	test_viewer_palette_copy(fill, fill_at, entries);
	return fill;
}

/* Viewer D's palette (test_viewer_palette_copy): fills 0x801 longs from 0x904000 with 0x20010000 and
   sets the 17 longs from 0x900800. */
uint32_t test_viewer_palette_load_b(void)
{
	const uint32_t fill_at = 0x904000u;
	const uint32_t entries = 0x900800u;
	const uint32_t fill = 0x20010000u;
	cycles(36);
	test_viewer_palette_copy(fill, fill_at, entries);
	return fill;
}

/* Fills 0x801 longs from 'fill_at' with 'fill', then sets 0x7950765 into the 0xFFF0FFF field of each of the 17
   longs from 'entries'. 'fill' long filled in (the original's D2). 'fill_at' first of the 0x801 longs filled (the
   original's A0). 'entries' first of the 17 longs whose 0xFFF0FFF field is set (the original's A1). */
void test_viewer_palette_copy(uint32_t fill, uint32_t fill_at, uint32_t entries)
{
	uint16_t t1 = 0, t4 = 0;

	uint16_t count = 0x800u;
	cycles(8);
	do
	{
		io_write32(fill_at, fill);
		t1 = count - 1u;
		count = t1;
		fill_at += 4u;
		cycles((t1 != 0xFFFFu) ? 22 : 26);
	} while (t1 != 0xFFFFu);
	count = 0x10u;
	cycles(8);
	do
	{
		const uint32_t t2 = io_read32(entries) & ~0xFFF0FFFu;
		io_write16(entries + 2u, t2);
		io_write16(entries, t2 >> 16);
		const uint32_t t3 = io_read32(entries) | 0x7950765u;
		io_write16(entries + 2u, t3);
		io_write16(entries, t3 >> 16);
		t4 = count - 1u;
		count = t4;
		entries += 4u;
		cycles((t4 != 0xFFFFu) ? 66 : 70);
	} while (t4 != 0xFFFFu);
	cycles(16);
}

/* Viewer A's address: steps test_viewer_address by 0x10 (0x40 with input bit 0x10) up (bit 8) or down
   (bit 4), the addresses running 0-0xFFFF and then 0x8000-0xF7FF (test_viewer_objects_mode), wrapping. 'input'
   input: bit 0x10 the bigger step, 8 up, 4 down (the original's D0). */
uint32_t test_viewer_a_address_step(uint8_t input, uint32_t request_arg)
{
	uint32_t address_step = request_arg;

	set_low_word(address_step, 0x10u);
	cycles((input & 0x10u) == 0u ? 28 : 26);
	if ((input & 0x10u) != 0u)
	{
		set_low_word(address_step, address_step << 2);
		cycles(10);
	}
	cycles((input & 8u) != 0u ? 20 : 18);
	if ((input & 8u) != 0u)
		return test_viewer_a_address_up(address_step);
	cycles((input & 4u) != 0u ? 20 : 18);
	if ((input & 4u) == 0u)
	{
		cycles(16);
		return address_step;
	}
	const uint8_t t1 = test_viewer_objects_mode;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		test_viewer_address -= address_step;
		const uint16_t t2 = test_viewer_address;
		cycles((t2 >= 0x8000u) ? 42 : 40);
		if (t2 >= 0x8000u)
		{
			cycles(16);
			return address_step;
		}
		test_viewer_objects_mode = 0u;
		set_low_word(address_step, test_viewer_address);
		address_step = address_step & ~0xFF00u;
		test_viewer_address = 0xFF00u;
		test_viewer_address |= address_step;
		cycles(84);
		return address_step;
	}
	const uint16_t t3 = test_viewer_address;
	test_viewer_address = t3 - address_step;
	cycles((uint16_t)address_step <= t3 ? 26 : 24);
	if ((uint16_t)address_step <= t3)
	{
		cycles(16);
		return address_step;
	}
	test_viewer_objects_mode = 1u;
	set_low_word(address_step, test_viewer_address);
	test_viewer_address = 0xF800u;
	test_viewer_address += address_step;
	cycles(76);
	return address_step;
}

/* Moves viewer A's address up by 'address_step', over 0-0xFFFF and then 0x8000-0xF7FF (test_viewer_objects_mode),
   wrapping. 'address_step' the amount added to the address (the original's D1). */
uint32_t test_viewer_a_address_up(uint32_t address_step)
{
	bool carry = false;

	const uint8_t t1 = test_viewer_objects_mode;
	cycles((t1 != 0u) ? 22 : 20);
	if (t1 != 0u)
	{
		const uint16_t t2 = test_viewer_address;
		carry = (uint16_t)(t2 + address_step) < t2;
		test_viewer_address = t2 + address_step;
		cycles(carry ? 26 : 24);
		if (!carry)
		{
			const uint16_t t3 = test_viewer_address;
			cycles((t3 < 0xF800u) ? 26 : 24);
			if (t3 < 0xF800u)
			{
				cycles(16);
				return address_step;
			}
		}
		test_viewer_objects_mode = 0u;
		set_low_word(address_step, test_viewer_address);
		set_low_word(address_step, address_step + 0x800u);
		test_viewer_address = 0u;
		test_viewer_address += address_step;
		cycles(84);
		return address_step;
	}
	const uint16_t t4 = test_viewer_address;
	carry = (uint16_t)(t4 + address_step) < t4;
	test_viewer_address = t4 + address_step;
	cycles((!carry) ? 26 : 24);
	if (!carry)
	{
		cycles(16);
		return address_step;
	}
	test_viewer_objects_mode = 1u;
	set_low_word(address_step, test_viewer_address);
	test_viewer_address = 0x8000u;
	test_viewer_address += address_step;
	cycles(76);
	return address_step;
}

/* Puts viewer A's flip labels, "ON" or "OFF" by test_viewer_flags' bits 0x20 (at 0x90D594) and 0x40
   (at 0x90D014). */
void test_viewer_a_flag_labels(void)
{
	uint32_t label_at = 0x90D594u;
	uint8_t flip = (uint8_t)(test_viewer_flags & 0x20u);
	cycles(50);
	tilemap_row_label_put(flip, label_at);
	label_at = 0x90D014u;
	flip = (uint8_t)(test_viewer_flags & 0x40u);
	cycles(42);
	tilemap_row_label_put(flip, label_at);
}

/* Puts viewer A's palette block (test_viewer_index) in hex at 0x90C514. */
uint32_t test_viewer_a_byte_a_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C514u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t block = (uint8_t)test_viewer_index;
	cycles(50);
	draw_byte(block, attr, ignored, started, tile_at);
	return started;
}

/* Puts viewer A's palette (test_viewer_cursor) in hex at 0x90C994. */
uint32_t test_viewer_a_byte_b_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C994u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t palette = (uint8_t)test_viewer_cursor;
	cycles(50);
	draw_byte(palette, attr, ignored, started, tile_at);
	return started;
}

/* Viewer A's objects in the first layout: 8 rows of 16 objects, 0x10 apart, from x 0x90 and y 0x50, their
   tiles counting from test_viewer_address (with bit 0x2000 set in the y word in the high range),
   their attribute the palette and the flips; written into the object RAM at 0x708FB0 and 0x910000
   alike, then the copy posted. */
void test_viewer_a_objects_put(void)
{
	uint16_t t3 = 0, t4 = 0;

	uint32_t objram_at = 0x708FB0u;
	uint32_t copy_at = 0x910000u;
	uint16_t x = 0x90u | put_bank;
	uint16_t y = 0x50u;
	uint16_t tile = test_viewer_address;
	test_viewer_objects_mode_saved = test_viewer_objects_mode;
	const uint16_t attr = test_viewer_cursor | test_viewer_flags;
	uint16_t count = 7u;
	cycles(116);
	do
	{
		uint16_t count_2 = 0xFu;
		cycles(8);
		do
		{
			io_write16(objram_at, x);
			io_write16(copy_at, x);
			objram_at += 2u;
			io_write16(objram_at, y);
			copy_at += 2u;
			io_write16(copy_at, y);
			const uint8_t t1 = test_viewer_objects_mode;
			objram_at += 2u;
			copy_at += 2u;
			cycles((t1 == 0u) ? 54 : 52);
			if (t1 != 0u)
			{
				io_write16(objram_at - 2u, io_read16(objram_at - 2u) | 0x2000u);
				io_write16(copy_at - 2u, io_read16(copy_at - 2u) | 0x2000u);
				cycles(40);
			}
			io_write16(objram_at, tile);
			io_write16(copy_at, tile);
			objram_at += 2u;
			io_write16(objram_at, attr);
			copy_at += 2u;
			io_write16(copy_at, attr);
			x += 0x10u;
			const uint8_t t2 = test_viewer_objects_mode;
			objram_at += 2u;
			copy_at += 2u;
			cycles((t2 != 0u) ? 62 : 60);
			if (t2 != 0u)
			{
				tile++;
				cycles((tile < 0xF800u) ? 22 : 20);
				if (tile >= 0xF800u)
				{
					test_viewer_objects_mode = 0u;
					tile = 0u;
					cycles(24);
				}
			}
			else
			{
				const bool carry = (uint16_t)(tile + 1u) < tile;
				tile++;
				cycles((!carry) ? 14 : 12);
				if (carry)
				{
					test_viewer_objects_mode = 1u;
					tile = 0x8000u;
					cycles(34);
				}
			}
			t3 = count_2 - 1u;
			count_2 = t3;
			cycles((t3 != 0xFFFFu) ? 10 : 14);
		} while (t3 != 0xFFFFu);
		x -= 0x100u;
		y += 0x10u;
		t4 = count - 1u;
		count = t4;
		cycles((t4 != 0xFFFFu) ? 26 : 30);
	} while (t4 != 0xFFFFu);
	test_viewer_objects_mode = test_viewer_objects_mode_saved;
	cycles(30);
	objram_copy_req_post();
}

/* Viewer A's objects in the second layout: as test_viewer_a_objects_put, 0x18 apart from x 0x48 and
   y 0x38. 'last_y' the y after the last row (the original's D1). 'next_tile' the tile after the last object (the
   original's D2). */
void test_viewer_a_objects_put_b(uint32_t &last_y, uint32_t &next_tile)
{
	uint16_t t3 = 0, t4 = 0;

	uint32_t dest = 0x708FB0u;
	uint32_t mirror = 0x910000u;
	uint16_t y = 0x38u;
	uint16_t x = 0x48u | put_bank;
	uint16_t tile = test_viewer_address;
	test_viewer_objects_mode_saved = test_viewer_objects_mode;
	const uint16_t attr = test_viewer_cursor | test_viewer_flags;
	uint16_t count = 7u;
	cycles(116);
	do
	{
		uint16_t count_2 = 0xFu;
		cycles(8);
		do
		{
			io_write16(dest, x);
			io_write16(mirror, x);
			dest += 2u;
			io_write16(dest, y);
			mirror += 2u;
			io_write16(mirror, y);
			const uint8_t t1 = test_viewer_objects_mode;
			dest += 2u;
			mirror += 2u;
			cycles((t1 == 0u) ? 54 : 52);
			if (t1 != 0u)
			{
				io_write16(dest - 2u, io_read16(dest - 2u) | 0x2000u);
				io_write16(mirror - 2u, io_read16(mirror - 2u) | 0x2000u);
				cycles(40);
			}
			io_write16(dest, tile);
			io_write16(mirror, tile);
			dest += 2u;
			io_write16(dest, attr);
			mirror += 2u;
			io_write16(mirror, attr);
			x += 0x18u;
			const uint8_t t2 = test_viewer_objects_mode;
			dest += 2u;
			mirror += 2u;
			cycles((t2 != 0u) ? 62 : 60);
			if (t2 != 0u)
			{
				tile++;
				cycles((tile < 0xF800u) ? 22 : 20);
				if (tile >= 0xF800u)
				{
					test_viewer_objects_mode = 0u;
					tile = 0u;
					cycles(24);
				}
			}
			else
			{
				const bool carry = (uint16_t)(tile + 1u) < tile;
				tile++;
				cycles((!carry) ? 14 : 12);
				if (carry)
				{
					test_viewer_objects_mode = 1u;
					tile = 0x8000u;
					cycles(34);
				}
			}
			t3 = count_2 - 1u;
			count_2 = t3;
			cycles((t3 != 0xFFFFu) ? 10 : 14);
		} while (t3 != 0xFFFFu);
		x -= 0x180u;
		y += 0x18u;
		t4 = count - 1u;
		count = t4;
		cycles((t4 != 0xFFFFu) ? 26 : 30);
	} while (t4 != 0xFFFFu);
	test_viewer_objects_mode = test_viewer_objects_mode_saved;
	cycles(30);
	objram_copy_req_post();
	last_y = (last_y & 0xFFFF0000u) | y;
	next_tile = (next_tile & 0xFFFF0000u) | tile;
}

/* Puts viewer A's eight row addresses in hex from 0x90C328, from test_viewer_address in steps of 0x10
   (over its two ranges). 'remaining' receives the last address's nibbles left (0) (the original's D1). 'next_nibble'
   receives the last nibble put (the original's D2). */
void test_viewer_a_address_column_put(uint32_t &remaining, uint32_t &next_nibble)
{
	remaining = 0;
	next_nibble = 0;
	uint16_t t2 = 0;

	uint32_t at = 0x90C328u;
	uint16_t row_address = test_viewer_address;
	uint16_t count = 7u;
	cycles(32);
	do
	{
		cycles(18);
		hex_digits_column_put(row_address, at, remaining, next_nibble);
		const uint8_t t1 = test_viewer_objects_mode;
		at += 8u;
		cycles((t1 == 0u) ? 38 : 36);
		if (t1 == 0u)
		{
			const bool carry = (uint16_t)(row_address + 0x10u) < row_address;
			row_address += 0x10u;
			cycles((!carry) ? 18 : 16);
			if (carry)
			{
				row_address = 0x8000u;
				cycles(8);
			}
		}
		else
		{
			row_address += 0x10u;
			cycles((row_address < 0xF800u) ? 26 : 24);
			if (row_address >= 0xF800u)
			{
				row_address = 0u;
				cycles(18);
			}
		}
		t2 = count - 1u;
		count = t2;
		cycles((t2 != 0xFFFFu) ? 10 : 14);
	} while (t2 != 0xFFFFu);
	cycles(16);
}

/* Viewer A's header in the second layout: test_viewer_address's high byte in hex at 0x90C490 followed by
   "XX", then eight rows of sixteen hex bytes from 0x90C098, the first its low byte, the rest counting
   on from the D1 draw_byte leaves. 'shown_byte' the byte drawn last, counting on (the original's D1).
   'digit_started' the digits' leading-zero flag (the original's D2). */
void test_viewer_a_header_put(uint32_t &shown_byte, uint32_t &digit_started)
{
	uint16_t t1 = 0, t2 = 0;

	uint32_t at = 0x90C490u;
	set_low_byte(digit_started, 1u);
	const uint16_t attr = 3u;
	uint8_t address_byte = (uint8_t)(test_viewer_address >> 8u);
	cycles(58);
	draw_byte(address_byte, attr, shown_byte, digit_started, at);
	io_write16(at, 0x58u);
	io_write16(at + 2u, 3u);
	io_write16(at + 0x80u, 0x58u);
	io_write16(at + 0x82u, 3u);
	at = 0x90C098u;
	address_byte = (uint8_t)test_viewer_address;
	uint16_t count = 7u;
	cycles(96);
	do
	{
		uint16_t count_2 = 0xFu;
		cycles(8);
		do
		{
			cycles(18);
			draw_byte(address_byte, attr, shown_byte, digit_started, at);
			at += 0x80u;
			shown_byte = (uint16_t)(shown_byte + 1u);
			address_byte = (uint8_t)shown_byte;
			t1 = count_2 - 1u;
			count_2 = t1;
			cycles((t1 != 0xFFFFu) ? 26 : 30);
		} while (t1 != 0xFFFFu);
		t2 = count - 1u;
		count = t2;
		at -= 0x17F4u;
		cycles((t2 != 0xFFFFu) ? 26 : 30);
	} while (t2 != 0xFFFFu);
	cycles(16);
}

/* Puts viewer B's flip labels (as test_viewer_a_flag_labels). */
void test_viewer_b_flag_labels(void)
{
	uint32_t label_at = 0x90D594u;
	uint8_t flip = (uint8_t)(test_viewer_flags & 0x20u);
	cycles(50);
	tilemap_row_label_put(flip, label_at);
	label_at = 0x90D014u;
	flip = (uint8_t)(test_viewer_flags & 0x40u);
	cycles(42);
	tilemap_row_label_put(flip, label_at);
}

/* Puts viewer B's palette page (test_viewer_index) in hex at 0x90C514. */
uint32_t test_viewer_b_byte_a_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C514u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t palette_page = (uint8_t)test_viewer_index;
	cycles(50);
	draw_byte(palette_page, attr, ignored, started, tile_at);
	return started;
}

/* Puts viewer B's palette (test_viewer_cursor) in hex at 0x90C994. */
uint32_t test_viewer_b_byte_b_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C994u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t palette = (uint8_t)test_viewer_cursor;
	cycles(50);
	draw_byte(palette, attr, ignored, started, tile_at);
	return started;
}

/* Viewer B's tiles in the first layout: 16 rows of 16 tiles from 0x90C828, counting from
   test_viewer_address (within 0x3FFF at each row's end), their attribute the palette and the flips. */
void test_viewer_b_tiles_put(void)
{
	uint16_t t1 = 0, t2 = 0;

	uint32_t cell = 0x90C828u;
	uint16_t tile = test_viewer_address;
	const uint16_t attr = test_viewer_cursor | test_viewer_flags;
	uint16_t count = 0xFu;
	cycles(56);
	do
	{
		uint16_t count_2 = 0xFu;
		cycles(8);
		do
		{
			io_write16(cell, tile);
			io_write16(cell + 2u, attr);
			tile++;
			cell += 0x80u;
			t1 = count_2 - 1u;
			count_2 = t1;
			cycles((t1 != 0xFFFFu) ? 54 : 58);
		} while (t1 != 0xFFFFu);
		tile &= 0x3FFFu;
		t2 = count - 1u;
		count = t2;
		cell -= 0x7FCu;
		cycles((t2 != 0xFFFFu) ? 34 : 38);
	} while (t2 != 0xFFFFu);
	cycles(16);
}

/* Viewer B's tiles in the second layout: 8 rows of 16 tiles from 0x90C528, a tile apart each way. */
void test_viewer_b_tiles_put_b(void)
{
	uint16_t t1 = 0, t2 = 0;

	uint32_t cell = 0x90C528u;
	uint16_t tile = test_viewer_address;
	const uint16_t attr = test_viewer_cursor | test_viewer_flags;
	uint16_t count = 7u;
	cycles(56);
	do
	{
		uint16_t count_2 = 0xFu;
		cycles(8);
		do
		{
			io_write16(cell, tile);
			io_write16(cell + 2u, attr);
			tile++;
			cell += 0x100u;
			t1 = count_2 - 1u;
			count_2 = t1;
			cycles((t1 != 0xFFFFu) ? 54 : 58);
		} while (t1 != 0xFFFFu);
		tile &= 0x3FFFu;
		t2 = count - 1u;
		count = t2;
		cell -= 0xFF8u;
		cycles((t2 != 0xFFFFu) ? 34 : 38);
	} while (t2 != 0xFFFFu);
	cycles(16);
}

/* Puts viewer B's sixteen row addresses in hex from 0x90C628, from test_viewer_address in steps of 0x10
   (within 0x3FFF). 'remaining' receives the last address's nibbles left (0) (the original's D1). 'next_nibble'
   receives the last nibble put (the original's D2). */
void test_viewer_b_address_column_put(uint32_t &remaining, uint32_t &next_nibble)
{
	remaining = 0;
	next_nibble = 0;
	uint16_t t1 = 0;

	uint32_t at = 0x90C628u;
	uint16_t row_address = test_viewer_address;
	uint16_t count = 0xFu;
	cycles(32);
	do
	{
		cycles(18);
		hex_digits_column_put(row_address, at, remaining, next_nibble);
		row_address = (row_address + 0x10u) & 0x3FFFu;
		t1 = count - 1u;
		count = t1;
		at += 4u;
		cycles((t1 != 0xFFFFu) ? 42 : 46);
	} while (t1 != 0xFFFFu);
	cycles(16);
}

/* Puts viewer B's eight row addresses in the second layout, from 0x90C328 two rows apart. 'remaining' receives the
   last address's nibbles left (0) (the original's D1). 'next_nibble' receives the last nibble put (the original's
   D2). */
void test_viewer_b_address_column_put_b(uint32_t &remaining, uint32_t &next_nibble)
{
	remaining = 0;
	next_nibble = 0;
	uint16_t t1 = 0;

	uint32_t at = 0x90C328u;
	uint16_t row_address = test_viewer_address;
	uint16_t count = 7u;
	cycles(32);
	do
	{
		cycles(18);
		hex_digits_column_put(row_address, at, remaining, next_nibble);
		row_address = (row_address + 0x10u) & 0x3FFFu;
		t1 = count - 1u;
		count = t1;
		at += 8u;
		cycles((t1 != 0xFFFFu) ? 42 : 46);
	} while (t1 != 0xFFFFu);
	cycles(16);
}

/* Puts viewer C's flip labels (as test_viewer_a_flag_labels). */
void test_viewer_c_flag_labels(void)
{
	uint32_t label_at = 0x90D594u;
	uint8_t flip = (uint8_t)(test_viewer_flags & 0x20u);
	cycles(50);
	tilemap_row_label_put(flip, label_at);
	label_at = 0x90D014u;
	flip = (uint8_t)(test_viewer_flags & 0x40u);
	cycles(42);
	tilemap_row_label_put(flip, label_at);
}

/* Puts viewer C's palette block (test_viewer_index) in hex at 0x90C514. */
uint32_t test_viewer_c_byte_a_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C514u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t block = (uint8_t)test_viewer_index;
	cycles(50);
	draw_byte(block, attr, ignored, started, tile_at);
	return started;
}

/* Puts viewer C's palette (test_viewer_cursor) in hex at 0x90C994. */
uint32_t test_viewer_c_byte_b_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C994u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t palette = (uint8_t)test_viewer_cursor;
	cycles(50);
	draw_byte(palette, attr, ignored, started, tile_at);
	return started;
}

/* Viewer C's tiles: 8 rows of 16 tiles in the tile map from 0x904154, counting from test_viewer_address
   over its two ranges (0x2000 added to the tile in the low one), their attribute the palette and the
   flips. */
void test_viewer_c_tiles_put(void)
{
	uint16_t t2 = 0, t4 = 0;

	uint32_t cell = 0x904154u;
	uint16_t tile = test_viewer_address;
	const uint16_t attr = test_viewer_cursor | test_viewer_flags;
	test_viewer_tiles_mode_saved = test_viewer_tiles_mode;
	uint16_t count = 7u;
	cycles(76);
	do
	{
		uint16_t count_2 = 0xFu;
		cycles(8);
		do
		{
			uint16_t mapped = (uint16_t)tile;
			const uint8_t t1 = test_viewer_tiles_mode;
			cycles((t1 != 0u) ? 26 : 24);
			if (t1 == 0u)
			{
				mapped += 0x2000u;
				cycles(8);
			}
			io_write16(cell, mapped);
			io_write16(cell + 2u, attr);
			tile++;
			cell += 0x40u;
			t2 = count_2 - 1u;
			count_2 = t2;
			cycles((t2 != 0xFFFFu) ? 42 : 46);
		} while (t2 != 0xFFFFu);
		const uint8_t t3 = test_viewer_tiles_mode;
		cell -= 0x3FCu;
		cycles((t3 != 0u) ? 38 : 36);
		if (t3 != 0u)
		{
			cycles((tile < 0xF800u) ? 18 : 16);
			if (tile >= 0xF800u)
			{
				test_viewer_tiles_mode = 0u;
				tile = 0u;
				cycles(24);
			}
		}
		else
		{
			cycles((tile < 0x37F0u) ? 18 : 16);
			if (tile >= 0x37F0u)
			{
				test_viewer_tiles_mode = 1u;
				tile = 0xF000u;
				cycles(34);
			}
		}
		t4 = count - 1u;
		count = t4;
		cycles((t4 != 0xFFFFu) ? 10 : 14);
	} while (t4 != 0xFFFFu);
	test_viewer_tiles_mode = test_viewer_tiles_mode_saved;
	cycles(36);
}

/* Puts viewer C's eight row addresses in hex from 0x90C328, in steps of 0x10 over the two ranges. 'remaining'
   receives the last address's nibbles left (0) (the original's D1). 'next_nibble' receives the last nibble put (the
   original's D2). */
void test_viewer_c_address_column_put(uint32_t &remaining, uint32_t &next_nibble)
{
	remaining = 0;
	next_nibble = 0;
	uint16_t t2 = 0;

	uint32_t at = 0x90C328u;
	uint16_t row_address = test_viewer_address;
	uint16_t count = 7u;
	cycles(32);
	do
	{
		cycles(18);
		hex_digits_column_put(row_address, at, remaining, next_nibble);
		const uint8_t t1 = test_viewer_tiles_mode;
		at += 8u;
		cycles((t1 == 0u) ? 38 : 36);
		if (t1 == 0u)
		{
			row_address += 0x10u;
			cycles((int16_t)row_address <= 0x37F0 ? 26 : 24);
			if ((int16_t)row_address > 0x37F0)
			{
				row_address = 0xF000u;
				cycles(8);
			}
		}
		else
		{
			row_address += 0x10u;
			cycles((row_address < 0xF7FFu) ? 26 : 24);
			if (row_address >= 0xF7FFu)
			{
				row_address = 0u;
				cycles(18);
			}
		}
		t2 = count - 1u;
		count = t2;
		cycles((t2 != 0xFFFFu) ? 10 : 14);
	} while (t2 != 0xFFFFu);
	cycles(16);
}

/* Puts viewer D's flip labels (as test_viewer_a_flag_labels). */
void test_viewer_d_flag_labels(void)
{
	uint32_t label_at = 0x90D594u;
	uint8_t flip = (uint8_t)(test_viewer_flags & 0x20u);
	cycles(50);
	tilemap_row_label_put(flip, label_at);
	label_at = 0x90D014u;
	flip = (uint8_t)(test_viewer_flags & 0x40u);
	cycles(42);
	tilemap_row_label_put(flip, label_at);
}

/* Puts viewer D's palette page (test_viewer_index) in hex at 0x90C514. */
uint32_t test_viewer_d_byte_a_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C514u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t palette_page = (uint8_t)test_viewer_index;
	cycles(50);
	draw_byte(palette_page, attr, ignored, started, tile_at);
	return started;
}

/* Puts viewer D's palette (test_viewer_cursor) in hex at 0x90C994. */
uint32_t test_viewer_d_byte_b_put(uint32_t ring_cursor)
{
	uint32_t started = ring_cursor;
	uint32_t ignored = 0;

	uint32_t tile_at = 0x90C994u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint8_t palette = (uint8_t)test_viewer_cursor;
	cycles(50);
	draw_byte(palette, attr, ignored, started, tile_at);
	return started;
}

/* Viewer D's tiles: 4 rows of 8 tiles in the tile map from 0x908048, counting from test_viewer_address
   over its two ranges (0x5600 added to the tile in the low one), their attribute the palette and the
   flips. */
void test_viewer_d_tiles_put(void)
{
	uint16_t t2 = 0, t4 = 0;

	uint32_t cell = 0x908048u;
	uint16_t tile = test_viewer_address;
	const uint16_t attr = test_viewer_cursor | test_viewer_flags;
	test_viewer_tiles_mode_saved = test_viewer_tiles_mode;
	uint16_t count = 3u;
	cycles(76);
	do
	{
		uint16_t count_2 = 7u;
		cycles(8);
		do
		{
			uint16_t mapped = (uint16_t)tile;
			const uint8_t t1 = test_viewer_tiles_mode;
			cycles((t1 != 0u) ? 26 : 24);
			if (t1 == 0u)
			{
				mapped += 0x5600u;
				cycles(8);
			}
			io_write16(cell, mapped);
			io_write16(cell + 2u, attr);
			tile++;
			cell += 0x20u;
			t2 = count_2 - 1u;
			count_2 = t2;
			cycles((t2 != 0xFFFFu) ? 42 : 46);
		} while (t2 != 0xFFFFu);
		const uint8_t t3 = test_viewer_tiles_mode;
		cell -= 0xFCu;
		cycles((t3 != 0u) ? 38 : 36);
		if (t3 != 0u)
		{
			cycles((tile < 0x4000u) ? 18 : 16);
			if (tile >= 0x4000u)
			{
				test_viewer_tiles_mode = 0u;
				tile = 0u;
				cycles(24);
			}
		}
		else
		{
			cycles((tile < 0x9FFu) ? 18 : 16);
			if (tile >= 0x9FFu)
			{
				test_viewer_tiles_mode = 1u;
				tile = 0x3E00u;
				cycles(34);
			}
		}
		t4 = count - 1u;
		count = t4;
		cycles((t4 != 0xFFFFu) ? 10 : 14);
	} while (t4 != 0xFFFFu);
	test_viewer_tiles_mode = test_viewer_tiles_mode_saved;
	cycles(36);
}

/* Puts viewer D's four row addresses in hex from 0x90C220, in steps of 8 over the two ranges. 'remaining' receives
   the last address's nibbles left (0) (the original's D1). 'next_nibble' receives the last nibble put (the
   original's D2). */
void test_viewer_d_address_column_put(uint32_t &remaining, uint32_t &next_nibble)
{
	remaining = 0;
	next_nibble = 0;
	uint16_t t2 = 0;

	uint32_t at = 0x90C220u;
	uint16_t row_address = test_viewer_address;
	uint16_t count = 3u;
	cycles(32);
	do
	{
		cycles(18);
		hex_digits_column_put(row_address, at, remaining, next_nibble);
		const uint8_t t1 = test_viewer_tiles_mode;
		at += 0x10u;
		cycles((t1 == 0u) ? 38 : 36);
		if (t1 == 0u)
		{
			row_address += 8u;
			cycles((int16_t)row_address <= 0x9FF ? 26 : 24);
			if ((int16_t)row_address > 0x9FF)
			{
				row_address = 0x3E00u;
				cycles(8);
			}
		}
		else
		{
			row_address += 8u;
			cycles((row_address < 0x3FFFu) ? 26 : 24);
			if (row_address >= 0x3FFFu)
			{
				row_address = 0u;
				cycles(18);
			}
		}
		t2 = count - 1u;
		count = t2;
		cycles((t2 != 0xFFFFu) ? 10 : 14);
	} while (t2 != 0xFFFFu);
	cycles(16);
}

/* Puts 'number' as four hex digits from 'at' (a character, 0x80 bytes, apart): written from the last, the low
   nibble at 'at' + 0x180, back to the first. 'number' word put as four hex digits (the original's D0). 'at' where the
   first digit goes (the original's A0). 'remaining' receives the last address's nibbles left (0) (the original's
   D1). 'next_nibble' receives the last nibble put (the original's D2). */
void hex_digits_column_put(uint16_t number, uint32_t at, uint32_t &remaining, uint32_t &next_nibble)
{
	remaining = 0;
	next_nibble = 0;

	remaining = number;
	next_nibble = remaining;
	uint32_t cell = at + 0x180u;
	cycles(46);
	hex_digit_column_step(remaining, next_nibble, cell);
	cycles(18);
	hex_digit_column_step(remaining, next_nibble, cell);
	cycles(18);
	hex_digit_column_step(remaining, next_nibble, cell);
	hex_digit_column_step(remaining, next_nibble, cell);
}

/* Writes one hex digit (the low nibble of 'next_nibble', its tile from the table at 0x0D00A8) at 'cell' with
   attribute 3, steps 'cell' back a character (0x80) and shifts 'remaining' for the next nibble. 'remaining' the
   number's nibbles still to put; comes back shifted on (the original's D1). 'next_nibble' the digit put in its low
   nibble; comes back as the next (the original's D2). 'cell' where the digit goes; comes back a character back (the
   original's A1). */
void hex_digit_column_step(uint32_t &remaining, uint32_t &next_nibble, uint32_t &cell)
{
	uint16_t nibbles = (uint16_t)remaining;
	uint8_t digit = (uint8_t)next_nibble;
	uint32_t at = cell;

	uint16_t tile = hex_digit_column_step_data[digit & 0xFu];
	io_write16(at + 2u, 3u);
	io_write16(at, tile);
	at -= 0x80u;
	nibbles = (uint16_t)nibbles >> 4;
	tile = (uint16_t)nibbles;
	cycles(104);
	set_low_word(remaining, nibbles);
	set_low_word(next_nibble, tile);
	cell = at;
}

/* Puts "OFF" at 'at' for 'on' 0, else "ON " (three characters, attribute 3). 'on' nonzero for "ON " (the original's
   D0). 'at' where the label goes (the original's A0). */
void tilemap_row_label_put(uint8_t on, uint32_t at)
{
	const uint32_t label_at = at;
	cycles((on == 0u) ? 14 : 16);
	if (on == 0u)
	{
		io_write16(label_at, 0x4Fu);
		io_write16(label_at + 2u, 3u);
		io_write16(label_at + 0x80u, 0x46u);
		io_write16(label_at + 0x82u, 3u);
		io_write16(label_at + 0x100u, 0x46u);
		io_write16(label_at + 0x102u, 3u);
		cycles(92);
	}
	else
	{
		io_write16(label_at, 0x4Fu);
		io_write16(label_at + 2u, 3u);
		io_write16(label_at + 0x80u, 0x4Eu);
		io_write16(label_at + 0x82u, 3u);
		io_write16(label_at + 0x100u, 0x20u);
		io_write16(label_at + 0x102u, 3u);
		cycles(102);
	}
	cycles(16);
}

/* Moves a list's cursor (test_menu_saved_step, even) up or down by player 1's input with key repeat,
   wrapping between 0 and the last row 'row_limit', clearing the old row's mark and marking the new one at the
   addresses the list's table at 'rows' holds. p_zero comes back clear when button 0x10 was pressed. 'rows' list's table
   of row addresses (the original's A0). 'row_limit' the list's last row; comes back as the marked row's offset (the
   original's D1). */
void row_cursor_step(uint32_t rows, uint32_t &row_limit, bool &p_zero)
{
	uint16_t last_row = (uint16_t)row_limit;
	bool zero = p_zero;
	uint32_t row_offset = 0;

	const uint32_t mark = mem_read32(rows + (int16_t)(test_menu_saved_step * 2u));
	mem_write16(mark, 0x20u);
	mem_write16(mark + 2u, 3u);
	cycles(80);
	const uint32_t input = input_p1_repeat_filter(0u);
	cycles((input & 8u) == 0u ? 20 : 18);
	if ((input & 8u) != 0u)
	{
		const uint16_t t1 = test_menu_saved_step;
		test_menu_saved_step = t1 - 2u;
		cycles((int16_t)t1 >= 2 ? 30 : 28);
		if ((int16_t)t1 < 2)
		{
			test_menu_saved_step = last_row;
			cycles(12);
		}
	}
	cycles((input & 4u) == 0u ? 20 : 18);
	if ((input & 4u) != 0u)
	{
		test_menu_saved_step += 2u;
		const uint16_t t2 = test_menu_saved_step;
		cycles((int16_t)t2 <= (int16_t)last_row ? 42 : 40);
		if ((int16_t)last_row < (int16_t)t2)
		{
			test_menu_saved_step = 0u;
			cycles(16);
			row_cursor_mark((uint8_t)input, rows, row_offset, zero);
			set_low_word(row_limit, row_offset);
			p_zero = zero;
			return;
		}
	}
	row_cursor_mark((uint8_t)input, rows, row_offset, zero);
	set_low_word(row_limit, row_offset);
	p_zero = zero;
}

/* Marks the cursor's row (test_menu_saved_step) of the list at 'rows' with an 'A' (attribute 3), and sets
   p_zero when 'input' lacks button 0x10. 'input' player 1's input with key repeat (the original's D0). 'rows' list's
   table of row addresses (the original's A0). 'row_offset' receives the marked row's offset in the table (the
   original's D1). */
void row_cursor_mark(uint8_t input, uint32_t rows, uint32_t &row_offset, bool &p_zero)
{
	bool zero = p_zero;

	const uint16_t offset = (uint16_t)(test_menu_saved_step * 2u);
	const uint32_t mark = mem_read32(rows + (int16_t)offset);
	mem_write16(mark, 0x41u);
	mem_write16(mark + 2u, 3u);
	zero = (input & 0x10u) == 0u;
	cycles(88);
	set_low_word(row_offset, offset);
	p_zero = zero;
}

/* Posts spawn request 0xC00 (argument 2) and sleeps a frame at a time until it is done (spawn_busy). 'request_arg'
   the request's argument (2), handed back (the original's D1). Returns the spawn ring's write cursor left (the
   original's D2). */
uint32_t spawn_request_c00_and_wait(uint32_t &request_arg)
{
	uint32_t ring_cursor = 0;
	uint32_t ignored = 0;
	uint8_t t1 = 0;

	spawn_busy = 1u;
	const uint16_t task_entry = 0xC00u;
	const uint16_t task_arg = 2u;
	cycles(50);
	spawn_request_post(task_entry, task_arg, ring_cursor, ignored);
	do
	{
		const uint16_t sleep_frames = 1u;
		cycles(26);
		task_sleep(sleep_frames);
		t1 = spawn_busy;
		cycles((t1 != 0u) ? 22 : 20);
	} while (t1 != 0u);
	gfx_base_mode = 0u;
	cycles(32);
	set_low_word(request_arg, task_arg);
	return ring_cursor;
}

/* Posts spawn request 0xC10 (argument 2) and sleeps a frame at a time until it is done (spawn_busy). 'request_arg'
   the request's argument (2), handed back (the original's D1). Returns the spawn ring's write cursor left (the
   original's D2). */
uint32_t spawn_request_c10_and_wait(uint32_t &request_arg)
{
	uint32_t ring_cursor = 0;
	uint32_t ignored = 0;
	uint8_t t1 = 0;

	spawn_busy = 1u;
	const uint16_t task_entry = 0xC10u;
	const uint16_t task_arg = 2u;
	cycles(50);
	spawn_request_post(task_entry, task_arg, ring_cursor, ignored);
	do
	{
		const uint16_t sleep_frames = 1u;
		cycles(26);
		task_sleep(sleep_frames);
		t1 = spawn_busy;
		cycles((t1 != 0u) ? 22 : 20);
	} while (t1 != 0u);
	cycles(16);
	set_low_word(request_arg, task_arg);
	return ring_cursor;
}

/* Player 1's input with key repeat: what is freshly pressed, and once something has been held for 0x20
   frames (input_p1_repeat_count counts them, from when nothing was held) everything held, each frame. 'input_word'
   the long whose low word takes the input (the original's D0). */
uint32_t input_p1_repeat_filter(uint32_t input_word)
{
	const uint16_t t1 = p1_input_prev;
	set_low_word(input_word, t1);
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		input_p1_repeat_count = 0u;
		cycles(16);
		set_low_word(input_word, (uint16_t)~input_word);
		input_word = input_word & (p1_input | 0xFFFF0000u);
		input_p1_repeat_count++;
		cycles(48);
		return input_word;
	}
	const uint8_t t2 = input_p1_repeat_count;
	cycles((int8_t)t2 < 0x20 ? 26 : 24);
	if ((int8_t)t2 < 0x20)
	{
		set_low_word(input_word, (uint16_t)~input_word);
		input_word = input_word & (p1_input | 0xFFFF0000u);
		input_p1_repeat_count++;
		cycles(48);
		return input_word;
	}
	set_low_word(input_word, p1_input);
	cycles(28);
	return input_word;
}

/* The same key repeat for player 2 (input_p2_repeat_count counts the frames). 'input_word' the long whose low word
   takes the input (the original's D0). */
uint32_t input_p2_repeat_filter(uint32_t input_word)
{
	const uint16_t t1 = p2_input_prev;
	set_low_word(input_word, t1);
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		input_p2_repeat_count = 0u;
		cycles(16);
		set_low_word(input_word, (uint16_t)~input_word);
		input_word = input_word & (p2_input | 0xFFFF0000u);
		input_p2_repeat_count++;
		cycles(48);
		return input_word;
	}
	const uint8_t t2 = input_p2_repeat_count;
	cycles((int8_t)t2 < 0x20 ? 26 : 24);
	if ((int8_t)t2 < 0x20)
	{
		set_low_word(input_word, (uint16_t)~input_word);
		input_word = input_word & (p2_input | 0xFFFF0000u);
		input_p2_repeat_count++;
		cycles(48);
		return input_word;
	}
	set_low_word(input_word, p2_input);
	cycles(28);
	return input_word;
}

/* The panel's freshly pressed buttons: the previous panel_state byte inverted and anded with the new
   one. 'panel_bits' the long whose low byte takes the panel's fresh bits (the original's D0). */
uint32_t input_panel_edge(uint32_t panel_bits)
{
	set_low_byte(panel_bits, panel_state >> 16u);
	set_low_byte(panel_bits, (uint8_t)~panel_bits);
	panel_bits = panel_bits & ((uint8_t)(panel_state >> 24u) | 0xFFFFFF00u);
	cycles(44);
	return panel_bits;
}

/* Whether both start bits (0x10 and 0x20) were freshly pressed. */
bool input_start_fresh_both(void)
{
	cycles(18);
	const uint32_t pressed = input_panel_edge(0u);
	const bool zero = (uint8_t)((pressed & 0x30u) - 0x30u) == 0u;
	cycles(32);
	return zero;
}

/* The test menu's loop, for good: each frame runs the menu's step (scene_step) by the table at
   0x0CE5BC, sleeps a frame and runs the frame's head (test_menu::frame_head, which may leave the
   menu). 'work' the menu's scratch long (the original's D0). 'request_arg' the spawn request's argument (the
   original's D1). 'ring_cursor' the spawn request's ring cursor (the original's D2). 'tile_count' the long the pages
   hand on in 'tile_count' (the original's D3). */
void test_menu_scene_step(uint32_t work, uint32_t request_arg, uint32_t ring_cursor, uint32_t tile_count)
{
	uint32_t work_word = work;
	uint32_t request = request_arg;
	uint32_t spawn_cursor = ring_cursor;
	uint32_t tile_long = tile_count;
	cycles(12);
	for (;;)
	{
		const uint16_t step = scene_step;
		set_low_word(work_word, test_menu_scene_step_table[(int16_t)step / 2]);
		cycles(48);
		switch (step)
		{
		case MENU_START:
			test_menu::start(work_word, request, spawn_cursor);
			break;
		case MENU_CHOOSE:
			request = test_menu::cursor_step(request);
			break;
		case MENU_PAGE:
			test_menu::dispatch(work_word, request, spawn_cursor, tile_long);
			break;
		default:
			invalid_jump(test_menu_scene_step_table_ADDRESS + (int16_t)work_word);
		}
		set_low_word(work_word, 1u);
		cycles(26);
		task_sleep((uint16_t)work_word);
		cycles(18);
		test_menu::frame_head((uint16_t)spawn_cursor, work_word, request);
		cycles(10);
	}
}

/* Draws text record 'text_record' (from the table tilemap_band_effect_fill_data) into the tile map at 0x90C000:
   each line starts with its position (two bytes) and attribute, then its characters a column (0x80)
   apart up to a 0x2F, which starts the next line, or a 0, which ends the record; the character 2
   stands for 0x2F. With its bit 0x80, record 'text_record' & 0x7F is blanked instead (tile 0x20 for each
   character). 'text_record' the text record drawn; comes back as its end byte (the original's D0). 'last_attribute'
   receives the last line's attribute (the original's D1). 'last_tile' receives the last tile written (the original's
   D2). */
void tilemap_band_effect_fill(uint32_t &text_record, uint32_t &last_attribute, uint32_t &last_tile)
{
	uint16_t record_index = (uint16_t)text_record;
	uint32_t record = 0, at = 0, read_char = 0, attribute = 0, tile = 0;

	record_index = (uint16_t)record_index;
	const bool carry = record_index >> 7;
	record_index = (uint8_t)((uint32_t)record_index << 1);
	cycles(carry ? 26 : 24);
	if (carry)
	{
		record = tilemap_band_effect_fill_data_ADDRESS + (int16_t)TABLE16(tilemap_band_effect_fill_data, record_index);
		read_char = 0u;
		cycles(38);
		for (;;)
		{
			tile = DATA8(record);
			tile = (uint16_t)(tile << 7);
			record++;
			attribute = DATA8(record);
			tile = (uint16_t)(tile + attribute);
			at = 0x90C000u + (int16_t)tile;
			record++;
			attribute = DATA8(record);
			tile = 0x20u;
			record++;
			cycles(88);
			for (;;)
			{
				const uint8_t t1 = DATA8(record);
				read_char = t1;
				record++;
				cycles((t1 == 0u) ? 18 : 16);
				if (t1 == 0u)
				{
					cycles(16);
					text_record = read_char;
					last_attribute = attribute;
					last_tile = tile;
					return;
				}
				cycles((read_char == 0x2Fu) ? 18 : 16);
				if (read_char == 0x2Fu)
					break;
				io_write16(at, tile);
				io_write16(at + 2u, attribute);
				at += 0x80u;
				cycles(38);
			}
		}
	}
	record = tilemap_band_effect_fill_data_ADDRESS + (int16_t)TABLE16(tilemap_band_effect_fill_data, record_index);
	read_char = 0u;
	cycles(38);
	for (;;)
	{
		const uint16_t line_row = (uint16_t)((uint32_t)DATA8(record) << 7);
		record++;
		attribute = DATA8(record);
		at = 0x90C000u + (int16_t)(line_row + attribute);
		record++;
		attribute = DATA8(record);
		record++;
		cycles(80);
		for (;;)
		{
			const uint8_t t2 = DATA8(record);
			tile = t2;
			record++;
			cycles((t2 == 0u) ? 22 : 20);
			if (t2 == 0u)
			{
				cycles(16);
				text_record = read_char;
				last_attribute = attribute;
				last_tile = tile;
				return;
			}
			cycles((tile == 0x2Fu) ? 18 : 16);
			if (tile == 0x2Fu)
				break;
			cycles((tile != 2u) ? 18 : 16);
			if (tile == 2u)
			{
				tile = 0x2Fu;
				cycles(8);
			}
			io_write16(at, tile);
			io_write16(at + 2u, attribute);
			at += 0x80u;
			cycles(46);
		}
	}
}

/* Draws text record 'text_record' of the table test_screens_test_text_list_draw_data, as tilemap_band_effect_fill
   does its own (a copy of its code with another table, handing nothing back). 'text_record' the text record drawn
   (the original's D0). */
void test_text_list_draw(uint16_t text_record)
{
	uint32_t text_at = 0, cell = 0;
	uint16_t attribute = 0, tile = 0;

	text_record &= 0xFFu;
	const bool carry = text_record >> 7;
	text_record = (uint8_t)((uint32_t)text_record << 1);
	cycles(carry ? 26 : 24);
	if (carry)
	{
		text_at = test_screens_test_text_list_draw_data_ADDRESS + (int16_t)TABLE16(test_screens_test_text_list_draw_data, text_record);
		cycles(38);
		for (;;)
		{
			tile = (uint16_t)((uint32_t)DATA8(text_at) << 7);
			text_at++;
			attribute = DATA8(text_at);
			cell = 0x90C000u + (int16_t)(tile + attribute);
			text_at++;
			attribute = DATA8(text_at);
			tile = 0x20u;
			text_at++;
			cycles(88);
			for (;;)
			{
				const uint8_t t1 = DATA8(text_at);
				const uint8_t character = t1;
				text_at++;
				cycles((t1 == 0u) ? 18 : 16);
				if (t1 == 0u)
				{
					cycles(16);
					return;
				}
				cycles((character == 0x2Fu) ? 18 : 16);
				if (character == 0x2Fu)
					break;
				io_write16(cell, tile);
				io_write16(cell + 2u, attribute);
				cell += 0x80u;
				cycles(38);
			}
		}
	}
	text_at = test_screens_test_text_list_draw_data_ADDRESS + (int16_t)TABLE16(test_screens_test_text_list_draw_data, text_record);
	cycles(38);
	for (;;)
	{
		tile = (uint16_t)((uint32_t)DATA8(text_at) << 7);
		text_at++;
		attribute = DATA8(text_at);
		cell = 0x90C000u + (int16_t)(tile + attribute);
		text_at++;
		attribute = DATA8(text_at);
		text_at++;
		cycles(80);
		for (;;)
		{
			const uint8_t t2 = DATA8(text_at);
			tile = t2;
			text_at++;
			cycles((t2 == 0u) ? 22 : 20);
			if (t2 == 0u)
			{
				cycles(16);
				return;
			}
			cycles((tile == 0x2Fu) ? 18 : 16);
			if (tile == 0x2Fu)
				break;
			cycles((tile != 2u) ? 18 : 16);
			if (tile == 2u)
			{
				tile = 0x2Fu;
				cycles(8);
			}
			io_write16(cell, tile);
			io_write16(cell + 2u, attribute);
			cell += 0x80u;
			cycles(46);
		}
	}
}

/* Plays the sound page's code: sound request test_sound_code with 0x10. 'sound_pan' the request's pan (0x10) (the
   original's D2). 'third_long' the request's third longword (0) (the original's D3). */
void test_sound_play(uint32_t &sound_pan, uint32_t &third_long)
{
	const uint32_t sound_id = test_sound_code;
	sound_pan = 0x10u;
	third_long = 0u;
	cycles(36);
	sound_req_ring_put(sound_id, sound_pan, third_long);
}

/* Posts sound request 0xFF00 (stops the sound). 'cleared' receives 0 (the original's D0). 'sound_id' receives the
   stop request's id (the original's D1). 'sound_pan' receives the stop request's pan (the original's D2). 'third'
   receives the stop request's third long (the original's D3). */
void sound_req_ff00(uint32_t &cleared, uint32_t &sound_id, uint32_t &sound_pan, uint32_t &third)
{
	cleared = 0u;
	sound_id = 0xFF00u;
	sound_pan = 0u;
	third = 0u;
	cycles(36);
	sound_req_ring_put(sound_id, sound_pan, third);
}

/* Puts the sound test's code 0xFF29B2 in hex at 0x90CD20 and returns the last byte drawn (the original's D1).
   'started' receives the draw's started flag (the original's D2). 'attribute' receives the digits' attribute (the
   original's D3). */
uint32_t test_sound_code_put(uint32_t &started, uint32_t &attribute)
{
	uint32_t drawn_byte = 0;

	uint32_t cell = 0x90CD20u;
	set_low_byte(started, 1u);
	uint16_t attr = 3u;
	uint16_t code = test_sound_code;
	cycles(58);
	draw_word(code, attr, drawn_byte, started, cell);
	cycles(16);
	attribute = (attribute & 0xFFFF0000u) | attr;
	return drawn_byte;
}

/* Clears the 0x81 bytes of sound work RAM from 0xFFE28E. */
void test_sound_ram_clear(void)
{
	uint16_t t1 = 0;

	uint16_t count = 0x80u;
	uint32_t dest = 0xFFFFE28Eu;
	cycles(20);
	do
	{
		mem_write8(dest, 0u);
		t1 = count - 1u;
		count = t1;
		dest++;
		cycles((t1 != 0xFFFFu) ? 22 : 26);
	} while (t1 != 0xFFFFu);
	cycles(16);
}

/* Player 1's input with key repeat for the sound page, as input_p1_repeat_filter (a copy of its code),
   its count in input_p1_repeat_count_b. 'input_word' the long whose low word takes the input (the original's D0). */
uint32_t input_p1_repeat_filter_b(uint32_t input_word)
{
	const uint16_t t1 = p1_input_prev;
	set_low_word(input_word, t1);
	cycles((t1 == 0u) ? 22 : 20);
	if (t1 == 0u)
	{
		input_p1_repeat_count_b = 0u;
		cycles(16);
		set_low_word(input_word, (uint16_t)~input_word);
		input_word = input_word & (p1_input | 0xFFFF0000u);
		input_p1_repeat_count_b++;
		cycles(48);
		return input_word;
	}
	const uint8_t t2 = input_p1_repeat_count_b;
	cycles((int8_t)t2 < 0x20 ? 26 : 24);
	if ((int8_t)t2 < 0x20)
	{
		set_low_word(input_word, (uint16_t)~input_word);
		input_word = input_word & (p1_input | 0xFFFF0000u);
		input_p1_repeat_count_b++;
		cycles(48);
		return input_word;
	}
	set_low_word(input_word, p1_input);
	cycles(28);
	return input_word;
}

/* A spawn-sequence task with its first-level dispatch table and a tail-call spawner stub,
   0x0E7DB6-0x0E7EC4 (map line 952, code/manual 1.00), 270 bytes / 135 words. 'bit' bit toggled (its low 3 bits) (the
   original's D1). 'flag_byte' the byte whose bit is toggled (the original's A2). */
void session_script_region_offsets_as_code(uint8_t bit, uint32_t flag_byte, ram_ptr<struct task> task)
{
	const uint32_t byte_at = flag_byte;
	mem_write8(byte_at, mem_read8(byte_at) ^ shl32(1u, (int)(bit & 7u)));
	mem_write16(test_screens_session_script_region_offsets_as_code_data_ADDRESS, test_screens_session_script_region_offsets_as_code_data + 0x35Au);
	cycles(52);
	session_script_task(task);
}

/* Slot 5's task entry: runs session_script_task on the current task's block. */
void session_script_task_entry(void)
{
	const uint32_t task = curr_tcb;
	cycles(16);
	session_script_task(pointer_to(task));
}

/* Plays the session's scripted text by region and entry (0x0E7DB6), sleeping between its parts. */
void session_script_task(ram_ptr<struct task> task)
{
	uint16_t spawn_entry = 0, spawn_arg = 0, sleep_frames = 0, task_entry = 0;
	uint32_t ignored = 0, ignored_2 = 0, ignored_3 = 0, ignored_4 = 0;

	uint32_t script = 0xE7DB6u + (int16_t)PROGRAM16(0xE7DB6u + (int16_t)region);
	script += (int16_t)DATA16(script + (int16_t)(task->arg0 * 2u));
	task->tag = 0u;
	task->scratch_17 = 0u;
	script += (int16_t)DATA16(script + (int16_t)(task->arg1 * 2u));
	cycles(138);
	for (;;)
	{
		const uint16_t t1 = DATA16(script + (int16_t)(((uint32_t)task->tag << 8u) | task->scratch_17));
		const uint16_t script_word = t1;
		cycles((int16_t)t1 < 0 ? 36 : 38);
		if ((int16_t)t1 < 0)
		{
			const uint16_t kind = script_word & ~0xFFu;
			cycles((kind == 0xC000u) ? 30 : 28);
			if (kind == 0xC000u)
			{
				sleep_frames = script_word & 0xFFu;
				cycles(30);
				task_sleep(sleep_frames);
				cycles(10);
				sleep_frames = 0xAu;
				cycles(22);
				task_sleep(sleep_frames);
				const uint32_t tag_halfword = (((uint32_t)task->tag << 8u) | task->scratch_17) + 2u;
				task->tag = (uint8_t)(tag_halfword >> 8u);
				task->scratch_17 = (uint8_t)tag_halfword;
				cycles(30);
				continue;
			}
			script_task_running = 0u;
			cycles((script_word != 0x8000u) ? 34 : 32);
			if (script_word != 0x8000u)
				break;
			task->tag = 0u;
			task->scratch_17 = 0u;
			cycles(26);
			continue;
		}
		scene_busy = 1u;
		const uint16_t t2 = region;
		cycles((t2 == 6u) ? 42 : 40);
		if (t2 == 6u)
		{
			task_entry = 0x3400u;
			spawn_entry = 0x3400u;
			spawn_arg = (uint16_t)script_word;
			cycles(34);
			spawn_request_post(task_entry, script_word, ignored, ignored_2);
		}
		else
		{
			const uint16_t t3 = region;
			cycles((t3 != 0u) ? 22 : 20);
			if (t3 != 0u)
			{
				task_entry = 0x2C00u;
				spawn_entry = 0x2C00u;
				spawn_arg = (uint16_t)script_word;
				cycles(34);
				spawn_request_post(task_entry, script_word, ignored, ignored_2);
				cycles(10);
			}
			else
			{
				task_entry = 0x2800u;
				spawn_entry = 0x2800u;
				spawn_arg = (uint16_t)script_word;
				cycles(34);
				spawn_request_post(task_entry, script_word, ignored, ignored_2);
				cycles(10);
			}
		}
		for (;;)
		{
			const uint8_t t4 = scene_busy;
			cycles((t4 == 0u) ? 22 : 20);
			if (t4 == 0u)
				break;
			cycles(18);
			session_sleep_tick();
			cycles(10);
		}
		sleep_frames = 0x50u;
		cycles(22);
		task_sleep(sleep_frames);
		scene_busy = 1u;
		task_entry = (uint16_t)spawn_entry;
		const uint16_t task_arg = spawn_arg | 0x8000u;
		cycles(50);
		spawn_request_post(task_entry, task_arg, ignored, ignored_2);
		for (;;)
		{
			const uint8_t t5 = scene_busy;
			cycles((t5 == 0u) ? 22 : 20);
			if (t5 == 0u)
				break;
			cycles(18);
			session_sleep_tick();
			cycles(10);
		}
		sleep_frames = 0xAu;
		cycles(22);
		task_sleep(sleep_frames);
		const uint32_t tag_halfword_2 = (((uint32_t)task->tag << 8u) | task->scratch_17) + 2u;
		task->tag = (uint8_t)(tag_halfword_2 >> 8u);
		task->scratch_17 = (uint8_t)tag_halfword_2;
		cycles(30);
	}
	cycles(10);
	task_exit(ignored_3, ignored_4);
}

/* Turns the frame tick on at the rate 0x60. */
void test_frame_tick_arm(void)
{
	frame_tick_enabled = 1u;
	frame_tick_rate = 0x60u;
	cycles(48);
}
