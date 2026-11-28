/**
 *    Name:        system/gfxram.cpp
 *    Description: namespace gfxram: the graphics RAM's clears, fills and block loads (tile blocks and
 *                 palette pages from the program ROM), its tile rows' adds and attribute writes, and an
 *                 object's tile address on a scroll layer
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* The ROM's banks of 0x400-byte blocks the block loads read: the first from 0x0D3E3C
   (credits_palette_pages_apply_from_table_data), the second from 0x2E0000, the third from 0x2E8000. */
static constexpr uint32_t BLOCKS_A = credits_palette_pages_apply_from_table_data_ADDRESS;
static constexpr uint32_t BLOCKS_B = 0x2E0000u;
static constexpr uint32_t BLOCKS_C = 0x2E8000u;

/* Copies block 'block' (0x400 bytes) of the bank at 'bank' to 'destination' (bank_copy_count). Returns the
   block's offset. The original has it three times (block_load_at_0000, _0400, _0800). */
static uint32_t block_load(uint32_t block, uint32_t bank, uint32_t destination)
{
	const uint32_t offset = (block << 8) << 2;
	const uint32_t source = bank + offset;
	cycles(78);
	bank_copy_count(source, destination);
	return offset;
}

/* Copies block 'block' (0x400 bytes) of the bank at 'bank' to 'destination', its colours at full
   brightness (copy_or_f000). The original has it three times (block_load_at_24000, _24400, _24800). */
static void block_load_bright(uint32_t block, uint32_t bank, uint32_t destination)
{
	const uint32_t source = bank + ((block << 8) << 2);
	cycles(78);
	gfxram::copy_or_f000(source, destination);
}

/* Clears the graphics RAM from 0x900000 to 0x903FFF. */
void gfxram::clear_low(void)
{
	uint32_t at = 0x900000u;
	const uint32_t last = 0x903FFFu;
	cycles(24);
	do
	{
		io_write16(at, 0u);
		at += 2u;
		cycles((at <= last) ? 44 : 42);
	} while (at <= last);
	cycles(8);
}

/* Adds 'amount' to a tile row of 16 words at 'row': when the row's first word plus the amount (or the
   word alone, for a negative amount) stays within 12 bits, only bit 'row_bit' of the mask longword at
   'mask' changes (cleared for a positive amount, set for a negative one) and the row is left as it is;
   else all 16 words get the amount. Returns the next row. */
uint32_t gfxram::row_add_mark(uint16_t amount, uint8_t row_bit, uint32_t row, uint32_t mask)
{
	uint16_t first = io_read16(row);
	cycles((int16_t)amount < 0 ? 22 : 20);
	if ((int16_t)amount >= 0)
	{
		first += amount;
		cycles(4);
	}
	const uint16_t above_12_bits = first & ~0xFFFu;
	cycles((above_12_bits == 0u) ? 18 : 16);
	if (above_12_bits == 0u)
	{
		row += 0x20u;
		const uint32_t bits = mem_read32(mask);
		cycles((int16_t)amount >= 0 ? 34 : 32);
		if ((int16_t)amount >= 0)
		{
			cycles((row_bit & 0x1Fu) > 0xFu ? 2 : 0);
			mem_write32(mask, bits & ~shl32(1u, (int)(row_bit & 0x1Fu)));
			cycles(36);
			return row;
		}
		cycles((row_bit & 0x1Fu) > 0xFu ? 2 : 0);
		mem_write32(mask, bits | shl32(1u, (int)(row_bit & 0x1Fu)));
		cycles(34);
		return row;
	}
	uint16_t count = 3u;
	uint16_t remaining = 0;
	cycles(8);
	do
	{
		for (uint32_t word = 0; word < 4u; word++)
		{
			io_write16(row, io_read16(row) + amount);
			row += 2u;
		}
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 58 : 62);
	} while (remaining != 0xFFFFu);
	cycles(16);
	return row;
}

/* Adds 'amount' to the 32 tile rows of 16 words from 'rows' (row_add_mark), each row's bit (31 down to 0)
   in the mask longword at 'mask'. */
void gfxram::rows_add_mark(uint16_t amount, uint32_t rows, uint32_t mask)
{
	uint16_t remaining = 0;

	uint16_t count = 0x1Fu;
	cycles(8);
	do
	{
		cycles(18);
		rows = gfxram::row_add_mark(amount, (uint8_t)count, rows, mask);
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 10 : 14);
	} while (remaining != 0xFFFFu);
	cycles(16);
}

/* Over 16 tile words from 'at', sets the top nibble of each word whose bit in D1 is set (from bit 0 up)
   to 'attribute' (the word's low 12 bits kept). D1's low word the bits shifted out; p_count's low word
   the loop's end (0xFFFF). 'mask' the bits picking the words, those shifted out after (the original's D1). */
void gfxram::tile_attr_masked_or(uint16_t attribute, uint32_t at, uint32_t &mask, uint32_t &p_count)
{
	uint16_t bits = (uint16_t)mask;
	uint16_t remaining = 0;

	uint16_t count = 0xFu;
	cycles(8);
	do
	{
		const bool marked = bits & 1u;
		bits = bits >> 1;
		cycles((!marked) ? 18 : 16);
		if (marked)
		{
			io_write16(at, (io_read16(at) & 0xFFFu) | attribute);
			cycles(28);
		}
		remaining = count - 1u;
		count = remaining;
		at += 2u;
		cycles((remaining != 0xFFFFu) ? 18 : 22);
	} while (remaining != 0xFFFFu);
	cycles(16);
	set_low_word(mask, bits);
	set_low_word(p_count, count);
}

/* Loads block 0x14 into the graphics RAM at 0x900400, then the scene's block at 0x900800 and its palette
   page (stage_tiles_palette_load). 'block' the block loaded, then what the load leaves (the original's D0). */
void gfxram::block_load_at_0400_b(uint32_t block)
{
	set_low_word(block, 0x14u);
	cycles(26);
	block = gfxram::block_load_at_0400(block);
	stage_tiles_palette_load(block);
}

/* Loads block 0x14 into the graphics RAM at 0x900000, 0x900400 and 0x900800 and palette page 0x14 into
   0x900C00. */
void gfxram::common_blocks_load(void)
{
	const uint32_t common = 0x14u;
	cycles(22);
	gfxram::block_load_at_0000(common);
	cycles(22);
	gfxram::block_load_at_0400(common);
	cycles(22);
	gfxram::block_load_at_0800(common);
	cycles(14);
	const uint32_t destination = GFX_RAM_900C00;
	const uint32_t source = 0x2F0400u + ((common << 8) << 2);
	cycles(78);
	bank_copy_count(source, destination);
}

/* Loads block 0x14 into the graphics RAM at 0x900400. Returns its offset. */
uint32_t gfxram::block_load_at_0400_14(void)
{
	const uint32_t common = 0x14u;
	cycles(14);
	return gfxram::block_load_at_0400(common);
}

/* Loads the stage's (stage_number) block into the graphics RAM at 0x900000. */
void gfxram::block_load_at_0000_scene(void)
{
	const uint32_t stage = stage_number;
	cycles(16);
	gfxram::block_load_at_0000(stage);
}

/* Loads block 'block' of the bank at 0x0D3E3C into the graphics RAM at 0x900000. Returns its offset. */
uint32_t gfxram::block_load_at_0000(uint32_t block)
{
	return block_load(block, BLOCKS_A, 0x900000u);
}

/* Loads the stage's (stage_number) block into the graphics RAM at 0x900400. */
void gfxram::block_load_at_0400_scene(void)
{
	const uint32_t stage = stage_number;
	cycles(16);
	gfxram::block_load_at_0400(stage);
}

/* Loads block 'block' of the bank at 0x2E0000 into the graphics RAM at 0x900400. Returns its offset. */
uint32_t gfxram::block_load_at_0400(uint32_t block)
{
	return block_load(block, BLOCKS_B, GFX_RAM_900400);
}

/* Loads the stage's (stage_number) block into the graphics RAM at 0x900800. */
void gfxram::block_load_at_0800_scene(void)
{
	const uint32_t stage = stage_number;
	cycles(16);
	gfxram::block_load_at_0800(stage);
}

/* Loads block 'block' of the bank at 0x2E8000 into the graphics RAM at 0x900800. Returns its offset. */
uint32_t gfxram::block_load_at_0800(uint32_t block)
{
	return block_load(block, BLOCKS_C, 0x900800u);
}

/* Loads block 'block' of the bank at 0x0D3E3C into the graphics RAM at 0x924000 at full brightness. */
void gfxram::block_load_at_24000(uint32_t block)
{
	block_load_bright(block, BLOCKS_A, GFX_RAM_924000);
}

/* Loads block 'block' of the bank at 0x2E0000 into the graphics RAM at 0x924400 at full brightness. */
void gfxram::block_load_at_24400(uint32_t block)
{
	block_load_bright(block, BLOCKS_B, 0x924400u);
}

/* Loads block 'block' of the bank at 0x2E8000 into the graphics RAM at 0x924800 at full brightness. */
void gfxram::block_load_at_24800(uint32_t block)
{
	block_load_bright(block, BLOCKS_C, 0x924800u);
}

/* ORs block 'block' of the bank at 0x0D3E3C into the graphics RAM at 0x900000 (or_masked_copy, whose
   result it returns). */
uint32_t gfxram::tile_block_copy(uint16_t block)
{
	const uint32_t destination = 0x900000u;
	const uint32_t source = BLOCKS_A + (((uint32_t)block << 8) << 2);
	cycles(94);
	return gfxram::or_masked_copy(source, destination);
}

/* Sets the top nibble (the brightness) of the 16 words at 0x900000: ORs 0xF000F000 into their eight
   longwords. */
void gfxram::words_or_f000(void)
{
	for (uint32_t longword = 0; longword < 8u; longword++)
	{
		const uint32_t at = 0x900000u + longword * 4u;
		io_write32(at, io_read32(at) | 0xF000F000u);
	}
	cycles(348);
}

/* ORs 0x400 bytes (32 times 8 longwords) from 'source' into the graphics RAM at 'destination', each
   longword's 0x0FFF0FFF bits cleared first (the top nibbles kept): the clear and the OR each a write of
   the low word, then of the high word. Returns the last longword read. */
uint32_t gfxram::or_masked_copy(uint32_t source, uint32_t destination)
{
	uint32_t value = 0;
	uint16_t remaining = 0;

	uint16_t count = 0x1Fu;
	cycles(8);
	do
	{
		for (uint32_t longword = 0; longword < 8u; longword++)
		{
			value = mem_read32(source);
			const uint32_t kept = io_read32(destination) & ~0xFFF0FFFu;
			io_write16(destination + 2u, kept);
			io_write16(destination, kept >> 16);
			const uint32_t at = destination;
			destination += 4u;
			const uint32_t combined = io_read32(at) | value;
			io_write16(at + 2u, combined);
			io_write16(at, combined >> 16);
			source += 4u;
		}
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 490 : 494);
	} while (remaining != 0xFFFFu);
	cycles(16);
	return value;
}

/* Copies 0x400 bytes (32 times 8 longwords) from 'source' to 'destination', ORing 0xF000F000 into each
   longword (both colours at full brightness). */
void gfxram::copy_or_f000(uint32_t source, uint32_t destination)
{
	uint16_t remaining = 0;

	uint16_t count = 0x1Fu;
	cycles(8);
	do
	{
		for (uint32_t longword = 0; longword < 8u; longword++)
		{
			const uint32_t at = destination;
			destination += 4u;
			io_write32(at, mem_read32(source) | 0xF000F000u);
			source += 4u;
		}
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 330 : 334);
	} while (remaining != 0xFFFFu);
	cycles(16);
}

/* The object's tile address on scroll 1 (tile_slice_layer_a) by its position: A0 the address, D1's
   low word its y. 'object_y' the object's y, in its low word (the original's D1). 'tile_address' the object's tile
   address (the original's A0). */
uint32_t gfxram::tileaddr_from_pos_scroll1(ram_ptr<struct object> object, uint32_t &object_y)
{
	uint32_t tile_address = 0;
	uint32_t ignored = 0;

	const uint16_t x = (uint16_t)object->pos_x;
	uint32_t y = (uint16_t)object->pos_y;
	cycles(24);
	tile_address = tile_slice_layer_a(x, y, ignored);
	set_low_word(object_y, y);
	return tile_address;
}

/* The object's tile address on scroll 2 (0x904000, tile_slice_main) by its position: A0 the address,
   D1's low word its y. 'object_y' the object's y, in its low word (the original's D1). */
uint32_t gfxram::tileaddr_from_pos_scroll2(ram_ptr<struct object> object, uint32_t &object_y)
{
	uint32_t map_at = 0;
	uint32_t ignored = 0;

	const uint16_t x = (uint16_t)object->pos_x;
	uint32_t y = (uint16_t)object->pos_y;
	cycles(24);
	map_at = tile_slice_main(x, y, ignored);
	set_low_word(object_y, y);
	return map_at;
}

/* The object's tile address on scroll 3 (0x908000, tile_slice_layer_b) by its position: A0 the
   address, D1's low word its y. 'object_y' the object's y, in its low word (the original's D1). 'tile_address' the
   object's tile address (the original's A0). */
uint32_t gfxram::tileaddr_from_pos_scroll3(ram_ptr<struct object> object, uint32_t &object_y)
{
	uint32_t tile_address = 0;
	uint32_t ignored = 0;

	const uint16_t x = (uint16_t)object->pos_x;
	uint32_t y = (uint16_t)object->pos_y;
	cycles(24);
	tile_address = tile_slice_layer_b(x, y, ignored);
	set_low_word(object_y, y);
	return tile_address;
}

/* Writes the word pair ('first', 'second') 'count_less_1' + 1 times from 'at'. */
void gfxram::fill_pair(uint16_t count_less_1, uint16_t first, uint16_t second, uint32_t at)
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
}

/* fill_pair: the original has it a second time (0x0060D0). */
void gfxram::fill_pair_b(uint16_t count_less_1, uint16_t first, uint16_t second, uint32_t at)
{
	gfxram::fill_pair(count_less_1, first, second, at);
}

/* Writes the word pair ('first', 'second') 4 times ('count_less_1' + 1) times from 'at'. */
void gfxram::fill_pair_x4(uint16_t count_less_1, uint16_t first, uint16_t second, uint32_t at)
{
	uint16_t remaining = 0;

	do
	{
		for (uint32_t pair = 0; pair < 4u; pair++)
		{
			io_write16(at, first);
			at += 2u;
			io_write16(at, second);
			at += 2u;
		}
		remaining = count_less_1 - 1u;
		count_less_1 = remaining;
		cycles((remaining != 0xFFFFu) ? 74 : 78);
	} while (remaining != 0xFFFFu);
	cycles(16);
}

/* Puts two runs of 8 longwords each (eight_longs_put) from gfxram_three_blocks_load_data_2 (0x0D917C),
   0x2ED1C0 and 0x2F55C0 into the graphics RAM at 0x900340, 0x9009C0 and 0x900DC0. Returns D0 as
   eight_longs_put leaves it. */
uint32_t gfxram::three_blocks_load(uint32_t count)
{
	uint32_t at = 0x900340u;
	uint32_t source = gfxram_three_blocks_load_data_2_ADDRESS;
	cycles(42);
	gfxram::eight_longs_put(count, at, source);
	cycles(18);
	gfxram::eight_longs_put(count, at, source);
	at = 0x9009C0u;
	source = 0x2ED1C0u;
	cycles(42);
	gfxram::eight_longs_put(count, at, source);
	cycles(18);
	gfxram::eight_longs_put(count, at, source);
	at = 0x900DC0u;
	source = 0x2F55C0u;
	cycles(42);
	gfxram::eight_longs_put(count, at, source);
	cycles(10);
	gfxram::eight_longs_put(count, at, source);
	return count;
}

/* ORs 8 longwords from A1 into the graphics RAM at A0, each longword's 0x0FFF0FFF bits cleared first;
   both left past them. p_count's low word the loop's end (0xFFFF). 'destination' the graphics RAM address, left past
   the longs (the original's A0). 'source' the longwords ORed in, left past them (the original's A1). */
void gfxram::eight_longs_put(uint32_t &p_count, uint32_t &destination, uint32_t &source)
{
	uint32_t at = destination;
	uint16_t remaining = 0;

	uint16_t count = 7u;
	cycles(8);
	do
	{
		const uint32_t value = (io_read32(at) & ~0xFFF0FFFu) | mem_read32(source);
		const uint32_t to = at;
		at += 4u;
		io_write32(to, value);
		remaining = count - 1u;
		count = remaining;
		source += 4u;
		cycles((remaining != 0xFFFFu) ? 64 : 68);
	} while (remaining != 0xFFFFu);
	cycles(16);
	set_low_word(p_count, count);
	destination = at;
}

/* Copies the records at 'records' (a word count, then that many records of 8 longwords) to 'at'. p_count
   and p_count_2's low words the two loops' ends (0xFFFF). */
void gfxram::record_block_copy(uint32_t records, uint32_t at, uint32_t &p_count, uint32_t &p_count_2)
{
	uint16_t count_2 = 0;
	uint16_t remaining = 0;

	uint16_t count = (uint16_t)(mem_read16(records) - 1u);
	records += 2u;
	cycles(12);
	do
	{
		count_2 = 7u;
		cycles(8);
		uint16_t longs_left = 0;
		do
		{
			const uint32_t to = at;
			at += 4u;
			io_write32(to, mem_read32(records));
			longs_left = count_2 - 1u;
			count_2 = longs_left;
			records += 4u;
			cycles((longs_left != 0xFFFFu) ? 30 : 34);
		} while (longs_left != 0xFFFFu);
		remaining = count - 1u;
		count = remaining;
		cycles((remaining != 0xFFFFu) ? 10 : 14);
	} while (remaining != 0xFFFFu);
	cycles(16);
	set_low_word(p_count, count);
	p_count_2 = (p_count_2 & 0xFFFF0000u) | count_2;
}
