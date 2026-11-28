/**
 *    Name:        system/screen_fills.cpp
 *    Description: the screen's fills and clears: the scroll layers' tile maps filled blank, the object RAM
 *                 (and its copy) cleared, whole or in part; the test and boot screens' bands
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 *
 *    The tile maps are pairs of words (tile, attribute): scroll 1 at 0x90C000, scroll 2 at 0x904000, scroll
 *    3 at 0x908000. The object RAM is at 0x708000, its copy (which the frame uploads) from 0x910000; an
 *    object is 8 bytes, and the word 0x8000 at 0x7095F2 ends the list.
 */
#include "game.h"

/* Clears 'count_less_1' + 1 objects (8 bytes) from p_at and as many from p_copy_at; both left past them.
   The original has the loop inline five times. */
static void clear_object_pairs(uint32_t &p_at, uint32_t &p_copy_at, uint16_t count_less_1)
{
	const uint32_t zero = 0u;
	uint16_t remaining = 0;

	do
	{
		io_write32(p_at, zero);
		p_at += 4u;
		io_write32(p_at, zero);
		const uint32_t copy_first = p_copy_at;
		p_copy_at += 4u;
		io_write32(copy_first, zero);
		const uint32_t copy_second = p_copy_at;
		p_copy_at += 4u;
		io_write32(copy_second, zero);
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		p_at += 4u;
		cycles((remaining != 0xFFFFu) ? 58 : 62);
	} while (remaining != 0xFFFFu);
}

/* Clears 'count_less_1' + 1 objects (8 bytes) from 'at'. */
static void clear_objects_from(uint32_t at, uint16_t count_less_1)
{
	const uint32_t zero = 0u;
	uint16_t remaining = 0;

	do
	{
		io_write32(at, zero);
		at += 4u;
		io_write32(at, zero);
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		at += 4u;
		cycles((remaining != 0xFFFFu) ? 34 : 38);
	} while (remaining != 0xFFFFu);
}

/* The end of clear_objects and clear_others: the object RAM's first 0x1F6 objects (up to 0x708FB0)
   cleared, the list's end marked, the clear and the copy asked for. The original has it three times. */
static void clear_low_objects_and_post(void)
{
	cycles(20);
	clear_objects_from(0x708000u, 0x1F5u);
	io_write16(OBJECT_RAM_7095F2, 0x8000u);
	objram_clear_req = 1u;
	cycles(46);
	objram_copy_req_post();
}

/* Fills scroll 2 (0x2000, 0) and scroll 3 (0x5600, 0) blank, clears unread_82be and unread_82c0, clears
   the objects ('clear'), fills the planes at 0x920000 (fill_planes) and scroll 1 (0x20, 0) blank. D1
   and D2 the last pair. The original has it twice (fill_setup74_bc, fill_setup750_a). 'fill_tile' the last fill
   pair's first word (the original's D1). 'fill_attr' the last fill pair's second word (the original's D2). */
static void fill_setup(void (*clear)(void), uint32_t &fill_tile, uint32_t &fill_attr)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(50);
	gfxram::fill_pair_b(0xFFFu, 0x2000u, 0u, 0x904000u);
	cycles(50);
	gfxram::fill_pair_b(0xFFFu, 0x5600u, 0u, 0x908000u);
	unread_82be = 0u;
	unread_82c0 = 0u;
	cycles(46);
	clear();
	cycles(18);
	fill_planes(fill_tile, fill_attr);
	fill_tile = 0x20u;
	fill_attr = 0u;
	cycles(42);
	gfxram::fill_pair_b(0xFFFu, (uint16_t)fill_tile, (uint16_t)fill_attr, 0x90C000u);
}

/* The screen blank and the objects cleared (fill_setup with clear_objects). 'fill_tile' the last fill pair's first
   word (the original's D1). 'fill_attr' the last fill pair's second word (the original's D2). */
void fill_setup74_bc(uint32_t &fill_tile, uint32_t &fill_attr)
{
	fill_setup(clear_objects, fill_tile, fill_attr);
}

/* The screen blank and the objects but the players' held ones cleared (fill_setup with clear_others). 'fill_tile'
   the last fill pair's first word (the original's D1). 'fill_attr' the last fill pair's second word (the original's
   D2). */
void fill_setup750_a(uint32_t &fill_tile, uint32_t &fill_attr)
{
	fill_setup(clear_others, fill_tile, fill_attr);
}

/* Clears the objects: all of them out of the linked game (clear_all_objects); in it, the objects from
   0x708FB0 (and their copies) but the credit display's 8 while there are credits, and with separate
   credits and a coin passed also the following 8, and the low objects (clear_low_objects_and_post). */
void clear_objects(void)
{
	const uint8_t linked = net_link_active;
	cycles((linked == 0u) ? 22 : 24);
	if (linked == 0u)
	{
		clear_all_objects();
		return;
	}
	uint32_t at = 0x708FB0u;
	uint32_t copy_at = 0x910000u;
	cycles(32);
	clear_object_pairs(at, copy_at, 0x71u);
	const uint8_t credit_count = credits;
	cycles((credit_count == 0u) ? 22 : 20);
	if (credit_count == 0u)
	{
		cycles(8);
		clear_object_pairs(at, copy_at, 7u);
	}
	else
	{
		at += 0x40u;
		copy_at += 0x40u;
		cycles(26);
	}
	const uint8_t separate = separate_credits;
	cycles((separate == 0u) ? 22 : 20);
	if (separate != 0u)
	{
		const uint8_t passes = coin_pass_count;
		cycles((passes != 0u) ? 22 : 20);
		if (passes != 0u)
		{
			clear_low_objects_and_post();
			return;
		}
	}
	cycles(8);
	clear_object_pairs(at, copy_at, 7u);
	clear_low_objects_and_post();
}

/* Clears the objects from 0x708FB0 (and their copies), but the 7 of a player whose session_hold is set
   (from 0x708FB0 for player 1, the next 7 for player 2), then the low objects
   (clear_low_objects_and_post). */
void clear_others(void)
{
	uint32_t copy_at = 0x910038u;
	const uint8_t p1_hold = players[0]->session_hold;
	uint32_t at = 0x708FE8u;
	cycles((p1_hold == 0u) ? 82 : 80);
	if (p1_hold != 0u)
	{
		at -= 0x38u;
		copy_at -= 0x38u;
		cycles(40);
		clear_object_pairs(at, copy_at, 6u);
	}
	const uint8_t p2_hold = players[1]->session_hold;
	at += 0x38u;
	copy_at += 0x38u;
	cycles((p2_hold == 0u) ? 54 : 52);
	if (p2_hold != 0u)
	{
		at -= 0x38u;
		copy_at -= 0x38u;
		cycles(40);
		clear_object_pairs(at, copy_at, 6u);
	}
	cycles(8);
	clear_object_pairs(at, copy_at, 0xB9u);
	clear_low_objects_and_post();
}

/* Clears the whole object RAM (0x2BE objects from 0x708000) and marks the list's end, clears the copy
   (0xC8 objects from 0x910000), and asks for the clear and the copy. Returns 0 (D1). */
uint32_t clear_all_objects(void)
{
	const uint32_t zero = 0u;
	cycles(24);
	clear_objects_from(0x708000u, 0x2BDu);
	io_write16(OBJECT_RAM_7095F2, 0x8000u);
	cycles(40);
	clear_objects_from(0x910000u, 0xC7u);
	objram_clear_req = 1u;
	cycles(26);
	objram_copy_req_post();
	return zero;
}

/* Fills scroll 2 (0x2000, 0) and scroll 3 (0x5600, 0) blank (by fours), the planes at 0x920000
   (fill_planes), clears unread_82be and unread_82c0 and every object (clear_all_objects), and fills
   scroll 1 (0x20, 0) blank. p_d1 and p_d2 the last pair. 'fill_tile' the last fill pair's first word (the original's
   D1). 'fill_attr' the last fill pair's second word (the original's D2). */
void fill_setup76_bc(uint32_t &fill_tile, uint32_t &fill_attr)
{
	uint32_t ignored = 0, ignored_2 = 0;

	cycles(50);
	gfxram::fill_pair_x4(0x3FFu, 0x2000u, 0u, 0x904000u);
	cycles(50);
	gfxram::fill_pair_x4(0x3FFu, 0x5600u, 0u, 0x908000u);
	cycles(18);
	fill_planes(ignored, ignored_2);
	unread_82be = 0u;
	unread_82c0 = 0u;
	cycles(46);
	ignored = clear_all_objects();
	fill_tile = 0x20u;
	fill_attr = 0u;
	cycles(42);
	gfxram::fill_pair_x4(0x3FFu, (uint16_t)fill_tile, (uint16_t)fill_attr, 0x90C000u);
}

/* Halts the objects (objects_halted), clears the 0xC8 objects from 0x708FB0 and their copies, marks the
   list's end and asks for the copy. Returns 0 (D1). */
uint32_t clear_tail(void)
{
	const uint32_t zero = 0u;

	objects_halted = 1u;
	uint32_t at = 0x708FB0u;
	uint32_t copy_at = 0x910000u;
	cycles(52);
	clear_object_pairs(at, copy_at, 0xC7u);
	io_write16(OBJECT_RAM_7095F2, 0x8000u);
	cycles(30);
	objram_copy_req_post();
	return zero;
}

/* Fills scroll 1 (0x20, 0) blank. D1's low word and D2 the pair. 'fill_tile' the last fill pair's first word (the
   original's D1). 'fill_attr' the last fill pair's second word (the original's D2). */
uint32_t fill_setup775_c(uint32_t &fill_tile)
{
	uint32_t fill_attr = 0;
	const uint16_t blank = 0x20u;
	fill_attr = 0u;
	cycles(42);
	gfxram::fill_pair_x4(0x3FFu, blank, (uint16_t)fill_attr, 0x90C000u);
	fill_tile = (fill_tile & 0xFFFF0000u) | blank;
	return fill_attr;
}

/* Fills the 0x2000 words from 0x918000 with the pair (0x2000, 0). Returns 0 (D2). */
uint32_t fill_setup7794(void)
{
	const uint32_t zero = 0u;
	cycles(42);
	gfxram::fill_pair_x4(0x3FFu, 0x2000u, (uint16_t)zero, 0x918000u);
	return zero;
}

/* Clears the four planes of 0x400 bytes at 0x920000, 0x921000, 0x922000 and 0x923000. D1 and D2 0. 'fill_tile' the
   last fill pair's first word (the original's D1). 'fill_attr' the last fill pair's second word (the original's D2). */
void fill_planes(uint32_t &fill_tile, uint32_t &fill_attr)
{
	cycles(46);
	gfxram::fill_pair_x4(0x7Fu, 0u, 0u, 0x920000u);
	cycles(46);
	gfxram::fill_pair_x4(0x7Fu, 0u, 0u, 0x921000u);
	cycles(46);
	gfxram::fill_pair_x4(0x7Fu, 0u, 0u, 0x922000u);
	fill_tile = 0u;
	fill_attr = 0u;
	cycles(38);
	gfxram::fill_pair_x4(0x7Fu, (uint16_t)fill_tile, (uint16_t)fill_attr, 0x923000u);
}

/* Fills 0x920000 with 32 copies of the 64-byte pattern at 0x007888. */
void gfxram_920000_pattern_fill(void)
{
	uint16_t remaining = 0;

	uint32_t at = 0x920000u;
	uint16_t count = 0x1Fu;
	cycles(20);
	do
	{
		uint32_t pattern = 0x7888u;
		uint16_t longs_count = 0xFu;
		uint16_t longs_left = 0;
		cycles(16);
		do
		{
			const uint32_t to = at;
			at += 4u;
			io_write32(to, DATA32(pattern));
			longs_left = longs_count - 1u;
			longs_count = longs_left;
			pattern += 4u;
			cycles((longs_left != 0xFFFFu) ? 30 : 34);
		} while (longs_left != 0xFFFFu);
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 10 : 14);
	} while (remaining != 0xFFFFu);
	cycles(16);
}

/* Paints the three bands of the boot screen's tile map: 10 full rows at 0x90C000, 0x1C framed rows at
   0x90C500 (test_screen_band_paint_1b), 10 full rows at 0x90D300. */
void test_screen_bands_paint(void)
{
	cycles(30);
	tile_band_paint(0x90C000u);
	cycles(30);
	test_screen_band_paint_1b(0x90C500u);
	cycles(12);
	tile_band_paint(0x90D300u);
}

/* Paints 10 rows of a band from 'at' (0x80 bytes a row): 32 pairs (0x11, 0x1F) each. */
void tile_band_paint(uint32_t at)
{
	uint16_t remaining = 0;

	const uint16_t tile = 0x11u;
	const uint16_t attribute = 0x1Fu;
	uint16_t count = 9u;
	cycles(24);
	do
	{
		cycles(30);
		fill_word_pair(tile, attribute, 0x1Fu, at);
		at += 0x80u;
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 18 : 22);
	} while (remaining != 0xFFFFu);
	cycles(16);
}

/* Paints 0x1C framed rows of a band from 'at', its left border's attribute 0x9F (tile_band_paint_rows). */
void test_screen_band_paint_1b(uint32_t at)
{
	const uint16_t count_less_1 = 0x1Bu;
	cycles(8);
	tile_band_paint_rows(count_less_1, at, 0x9Fu);
}

/* Paints 'count_less_1' + 1 framed rows of a band from 'at' (0x80 bytes a row): 8 pairs (0x11,
   'left_attribute'), 14 blanks (0x20, 0), 10 pairs (0x11, 0x1F). */
void tile_band_paint_rows(uint16_t count_less_1, uint32_t at, uint16_t left_attribute)
{
	uint16_t remaining = 0;

	do
	{
		uint32_t row = at;
		cycles(46);
		row = fill_word_pair(0x11u, left_attribute, 7u, row);
		cycles(42);
		row = fill_word_pair(0x20u, 0u, 0xDu, row);
		cycles(42);
		fill_word_pair(0x11u, 0x1Fu, 9u, row);
		at += 0x80u;
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		cycles((remaining != 0xFFFFu) ? 18 : 22);
	} while (remaining != 0xFFFFu);
	cycles(16);
}

/* Writes the word pair ('first', 'second') 'count_less_1' + 1 times from 'at'. Returns the place after
   them. */
uint32_t fill_word_pair(uint16_t first, uint16_t second, uint16_t count_less_1, uint32_t at)
{
	uint16_t remaining = 0;

	do
	{
		io_write16(at, first);
		at += 2u;
		io_write16(at, second);
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		at += 2u;
		cycles((remaining != 0xFFFFu) ? 26 : 30);
	} while (remaining != 0xFFFFu);
	cycles(16);
	return at;
}

/* Paints the boot screen's three bands as test_screen_bands_paint, the middle one's left border with the
   attribute 0x1F (test_screen_band_paint_framed). */
void test_screen_bands_paint_alt(void)
{
	cycles(30);
	tile_band_paint(0x90C000u);
	cycles(30);
	test_screen_band_paint_framed(0x90C500u);
	cycles(22);
	tile_band_paint(0x90D300u);
}

/* Paints 0x1C framed rows of a band from 'at', its left border's attribute 0x1F (tile_band_paint_rows,
   which the original has inline here). */
void test_screen_band_paint_framed(uint32_t at)
{
	const uint16_t count_less_1 = 0x1Bu;
	cycles(8);
	tile_band_paint_rows(count_less_1, at, 0x1Fu);
}

/* Paints 0x30 framed rows of scroll 1's map from 0x90C000, its left border's attribute 0x9F
   (tile_band_paint_rows). */
void scroll1_map_band_paint_2f(void)
{
	const uint16_t count_less_1 = 0x2Fu;
	cycles(26);
	tile_band_paint_rows(count_less_1, 0x90C000u, 0x9Fu);
}
