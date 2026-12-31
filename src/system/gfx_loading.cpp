/**
 *    Name:        system/gfx_loading.cpp
 *    Description: loads into the graphics RAM: a tile map block, the stage's tile banks, the palette pages, and
 *                 the block copies they use
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    19-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C++ and
 *    maintained by hand.
 */
#include "game.h"

/* Copies the tile map block at gfx_loading_tilemap_upload_16lw_data (16 times 8 longwords) into the
   graphics RAM at 0x900600, by bank_copy. */
void tilemap_upload_16lw(void)
{
	const uint32_t source = gfx_loading_tilemap_upload_16lw_data_ADDRESS;
	const uint32_t destination = 0x900600u;
	const uint16_t groups_less_1 = 0xFu;
	cycles(42);
	bank_copy(groups_less_1, source, destination);
}

/* Loads the scene's tile block at 0x900800 and copies its palette page from 0x2F0400 to the graphics RAM
   at 0x900C00. 'block' the scene's block, then what the load leaves (the original's D0). */
void stage_tiles_palette_load(uint32_t block)
{
	block = (block & ~0xFFFFu) | scroll_tiles_scene;
	cycles(30);
	block = gfxram::block_load_at_0800(block);
	/* The page's offset is D0 shifted whole: the high word block_load_at_0800 leaves in it shifts in
	   with the scene (as the original's lsl.l). */
	block = (block & ~0xFFFFu) | scroll_tiles_scene;
	cycles(22);
	const uint32_t destination = GFX_RAM_900C00;
	const uint32_t source = 0x2F0400u + ((block << 8) << 2);
	cycles(78);
	bank_copy_count(source, destination);
}

/* Loads the stage's tile banks (0x0025A2, 0x0025BE, 0x0025DA for the stage set 0xFF8C68) and copies its
   palette page from 0x2F0400 to the graphics RAM at 0x900C00. 'block' the scene's block, then what the loads leave
   (the original's D0). */
void stage_tiles_load(uint32_t block)
{
	stage_pack_scene_loaded();    /* (a scene's tiles: the stage pack's overlay comes off) */
	block = (block & ~0xFFFFu) | scroll_tiles_scene;
	cycles(30);
	block = gfxram::block_load_at_0000(block);
	block = (block & ~0xFFFFu) | scroll_tiles_scene;
	cycles(30);
	block = gfxram::block_load_at_0400(block);
	block = (block & ~0xFFFFu) | scroll_tiles_scene;
	cycles(30);
	block = gfxram::block_load_at_0800(block);
	/* As stage_tiles_palette_load: the high word block_load_at_0800 leaves shifts in with the scene. */
	block = (block & ~0xFFFFu) | scroll_tiles_scene;
	cycles(22);
	const uint32_t destination = GFX_RAM_900C00;
	const uint32_t source = 0x2F0400u + ((block << 8) << 2);
	cycles(78);
	bank_copy_count(source, destination);
}

/* Loads the scene's three tile blocks, then the stage's palette page (0x400 bytes from 0x2F0400 +
   stage_number * 0x400) into the graphics RAM at 0x900C00. Returns the page's offset (D0). */
uint32_t palette_page_load(void)
{
	if (stage_pack_is(stage_number))
	{
		/* the stage made outside the ROM: its reference stage's blocks and page, then its own pages and its
		   windows over them */
		const uint32_t reference = stage_pack_row(stage_number);
		cycles(34);
		gfxram::block_load_at_0000(reference);
		cycles(34);
		gfxram::block_load_at_0400(reference);
		cycles(34);
		gfxram::block_load_at_0800(reference);
		cycles(104);
		bank_copy_count(0x2F0400u + ((reference << 8) << 2), GFX_RAM_900C00);
		stage_pack_stage_changed(stage_number);
		return (reference << 8) << 2;
	}
	stage_pack_stage_changed(stage_number);    /* (another stage: the pack's overlay comes off) */
	cycles(18);
	gfxram::block_load_at_0000_scene();
	cycles(18);
	gfxram::block_load_at_0400_scene();
	cycles(18);
	gfxram::block_load_at_0800_scene();
	cycles(10);
	const uint32_t page_offset = ((uint32_t)stage_number << 8) << 2;
	const uint32_t destination = GFX_RAM_900C00;
	const uint32_t source = 0x2F0400u + page_offset;
	cycles(94);
	bank_copy_count(source, destination);
	return page_offset;
}

/* Copies palette page 'page' from 0x2E0000 (0x400 bytes a page) into the graphics RAM at 0x900400,
   keeping the masked bits (gfxram::or_masked_copy, whose result it returns). */
uint32_t palette_page_load_from_2e(uint16_t page)
{
	const uint32_t destination = GFX_RAM_900400;
	const uint32_t source = 0x2E0000u + (((uint32_t)page << 8) << 2);
	cycles(94);
	return gfxram::or_masked_copy(source, destination);
}

/* Copies palette page 'page' from 0x2F0400 (0x400 bytes a page) into the graphics RAM at 0x900C00,
   keeping the masked bits (gfxram::or_masked_copy, whose result it returns). */
uint32_t palette_page_load_from_2f(uint16_t page)
{
	const uint32_t destination = GFX_RAM_900C00;
	const uint32_t source = 0x2F0400u + (((uint32_t)page << 8) << 2);
	cycles(94);
	return gfxram::or_masked_copy(source, destination);
}

/* Copies one 0x400-byte page (32 times 8 longwords) from 'source' to 'destination' by bank_copy. */
void bank_copy_count(uint32_t source, uint32_t destination)
{
	const uint16_t groups_less_1 = 0x1Fu;
	cycles(8);
	bank_copy(groups_less_1, source, destination);
}

/* Copies 'groups_less_1' + 1 groups of 8 longwords from 'source' to 'destination' (the original's
   unrolled loop of eight move.l (a0)+,(a1)+). */
void bank_copy(uint16_t groups_less_1, uint32_t source, uint32_t destination)
{
	uint16_t remaining = 0;

	do
	{
		for (uint32_t longword = 0; longword < 8u; longword++)
		{
			const uint32_t to = destination;
			destination += 4u;
			io_write32(to, mem_read32(source));
			source += 4u;
		}
		remaining = groups_less_1 - 1u;
		groups_less_1 = remaining;
		cycles((remaining != 0xFFFFu) ? 170 : 174);
	} while (remaining != 0xFFFFu);
	cycles(16);
}

/* Copies 8 longwords from A0 to A1 (eight move.l (a0)+,(a1)+), leaving both past them. 'source' the longwords
   copied, left past them (the original's A0). 'destination' where they go, left past them (the original's A1). */
void copy_8_lwords(uint32_t &source, uint32_t &destination)
{
	for (uint32_t repeat = 0; repeat < 8u; repeat++)
	{
		const uint32_t to = destination;
		destination += 4u;
		io_write32(to, io_read32(source));
		source += 4u;
	}
	cycles(176);
}

/* Copies a record of 8 longwords from 'source' to 'destination', adding 0xF000F000 to each (one long
   addition over the brightness nibbles of both its colour words). */
void copy_record_raise_bright(uint32_t source, uint32_t destination)
{
	for (uint32_t longword = 0; longword < 8u; longword++)
		io_write32(destination + longword * 4u, mem_read32(source + longword * 4u) + 0xF000F000u);
	cycles(336);
}

/* Writes the word stage_gfx_word_set_data gives for the stage (stage_number) into the graphics RAM at
   0x900140. */
void stage_gfx_word_set(void)
{
	if (stage_pack_is(stage_number))
	{
		/* the stage made outside the ROM: its own word */
		io_write16(GFX_RAM_900140, stage_pack_gfx_word());
		cycles(66);
		return;
	}
	io_write16(GFX_RAM_900140, stage_gfx_word_set_data[(int16_t)(stage_number * 2u) / 2]);
	cycles(66);
}
