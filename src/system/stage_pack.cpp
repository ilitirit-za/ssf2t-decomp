/**
 *    Name:        system/stage_pack.cpp
 *    Description: the stage pack loader: a stage made outside the ROM (tools/stage_poc.py) that
 *                 loads as stage 0x1F, its tiles overlaid on the graphics the original stages
 *                 use and its data in the program's free space, with the per-stage table rows
 *                 and the scroll windows the branches in the load functions read
 *    Version:     0.1.0
 *    Created:     23-11-2026
 *    Modified:    23-11-2026
 *
 *    Super Street Fighter II Turbo (arcade, Capcom 1994): the game's 68000 program, decompiled into C by
 *    tools/decompile.py and maintained by hand since the tag PRE-FREEZE.
 *
 *    The pack (SPK1, tools/stage_poc.py writes it) is all big-endian:
 *
 *      u16 stage id (0x1F, game/stage_pack.h), u16 music id
 *      6 x u16 the camera record; 4 x u16 the bounds + u16 the ground's y
 *      6 x u8 the plane follow dispatch ids; u16 layer control, obj_pri, put bank
 *      u16 the graphics word, u16 the row scroll offset; u16 the later rounds' music id, u16 the
 *      reference stage (the ROM stage whose rows the pack does not carry are read: its palette
 *      blocks, its follow and raster dispatch, its shake, its row scroll parameters)
 *      then the sections' bytes and, at the end, their table: (offset, size) a section, in the
 *      order layer B's palette page (0x400 bytes, or none: the reference stage's), the main
 *      plane's page's last rows (up to 0x400 bytes, whole rows), the layer A / main / layer B
 *      windows (0x4000 bytes each), the layer A / main / layer B tile overlays, the anim area;
 *      the three graphics.bin base addresses of the tile overlays follow as u32s.
 *    SPK2 (tools/stage_poc.py --depths) has a tenth section after the anim area's: the main plane's 0x400 map
 *    rows' depth factors less 1, s16s in 1/4096ths. Each frame the row scroll moves each row by its factor times
 *    the camera's distance from the middle of its travel (stage_pack_row_scroll), so a floor and a wall drawn in
 *    perspective turn as the camera passes; an SPK1 pack's rows stay flat.
 *
 *    The anim area is copied to 0x380000 (the program's free space: game_program) and starts
 *    with the stage's object list (count less one, then 12-byte entries), whose anim objects
 *    carry the offset of their variant table in their unk0e word (objects/stage/pack_anim.cpp).
 *
 *    Only the fight's stage (stage_number) is ever the pack: the ROM has a scene 0x1F of its own
 *    (the winner screen), which the scenes' loads (stage_tiles_load) take as they always have.
 */
#include "game.h"

#include "game/assets.h"
#include "game/program.h"
#include "game/stage_pack.h"
#include "game/state.h"
#include "game/video.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

/* the free program space and the video RAM the windows and pages live in (runtime/include/cps2/machine.h) */
constexpr uint32_t STAGE_PACK_BASE = 0x380000u;
constexpr uint32_t STAGE_PACK_MAIN_MAP = 0x904000u;
constexpr uint32_t STAGE_PACK_LAYER_B_MAP = 0x908000u;
constexpr uint32_t STAGE_PACK_LAYER_A_MAP = 0x90C000u;
constexpr uint32_t STAGE_PACK_WINDOW = 0x4000u;
constexpr uint32_t STAGE_PACK_PAGE_MAIN = 0x900800u;     /* the main plane's colours */
constexpr uint32_t STAGE_PACK_PAGE_STAGE = 0x900C00u;    /* layer B's */
constexpr uint32_t STAGE_PACK_PAGE_SIZE = 0x400u;
constexpr uint32_t STAGE_PACK_PALETTE_ROW = 0x20u;       /* 16 colours */

/* the sections, in the pack's order */
enum : int
{
	SECTION_PAGE_STAGE, SECTION_PAGE_MAIN, SECTION_WINDOW_A, SECTION_WINDOW_MAIN, SECTION_WINDOW_B,
	SECTION_TILES_A, SECTION_TILES_MAIN, SECTION_TILES_B, SECTION_ANIM, SECTIONS_SPK1,
	SECTION_ROWS = SECTIONS_SPK1, SECTIONS    /* (SPK2's: the main plane's rows' depth factors) */
};
constexpr uint32_t STAGE_PACK_ROWS = 0x400u;    /* the row scroll table's rows: one factor each */

struct stage_pack
{
	uint16_t stage, music;
	uint16_t camera[6];
	uint16_t bounds[5];
	uint8_t plane[6];
	uint16_t layer_ctrl, priority, bank;
	uint16_t gfx_word, rowscroll;
	uint16_t music_later, reference;
	std::vector<uint8_t> bytes;
	uint32_t section[SECTIONS][2];
	uint32_t gfx_base[3];
	int16_t rows[STAGE_PACK_ROWS];    /* SPK2's: each map row's depth factor less 1, in 1/4096ths (SPK1: none) */
	bool parallax;
	bool loaded;
	bool tried;
};

static stage_pack the_pack;

/* the graphics the overlays replace, kept to put back when another stage or a scene loads (the renderer's
   unpacked tiles are thrown away both ways, so no tile is drawn from the bytes before) */
struct graphics_range
{
	uint32_t at, len;
};

static bool overlay_on;         /* the graphics overlay and the anim area are in place */
static graphics_range pack_ranges[3];
static int pack_range_count;
static std::vector<uint8_t> pack_graphics_backup;

static void stage_pack_state_loaded(void);
static void stage_pack_unoverlay(void);

static uint16_t pack_be16(const uint8_t *at)
{
	return (uint16_t)(at[0] << 8 | at[1]);
}

static uint32_t pack_be32(const uint8_t *at)
{
	return (uint32_t)pack_be16(at) << 16 | pack_be16(at + 2);
}

static const uint8_t *section_bytes(int which)
{
	return &the_pack.bytes[the_pack.section[which][0]];
}

static uint32_t section_size(int which)
{
	return the_pack.section[which][1];
}

static bool read_whole(const char *path, std::vector<uint8_t> &into)
{
	FILE *file = fopen(path, "rb");

	if (!file)
		return false;
	fseek(file, 0, SEEK_END);
	const long size = ftell(file);
	fseek(file, 0, SEEK_SET);
	if (size < 0x100)
	{
		fclose(file);
		return false;
	}
	into.resize((size_t)size);
	const bool ok = fread(into.data(), 1, into.size(), file) == into.size();
	fclose(file);
	return ok;
}

/* Reads the pack: SSF2T_STAGE_PACK's file, else stage_poc.bin in the working folder, its assets/ or ../assets/,
   or in the folder the game's data was loaded from (game_assets_folder). A pack that is not whole, or does not
   fit the places it goes to, is not taken. */
void stage_pack_init(void)
{
	const char *override_with = getenv("SSF2T_STAGE_PACK");
	std::vector<uint8_t> bytes;
	bool have = false;

	if (override_with && *override_with)
		have = read_whole(override_with, bytes);
	else
	{
		static const char *const places[] = { "stage_poc.bin", "assets/stage_poc.bin", "../assets/stage_poc.bin" };
		const char *folder = game_assets_folder();

		for (const char *place : places)
		{
			if (read_whole(place, bytes))
			{
				have = true;
				break;
			}
			if (folder && *folder)
			{
				const std::string path = std::string(folder) + "/" + place;

				if (read_whole(path.c_str(), bytes))
				{
					have = true;
					break;
				}
			}
		}
	}
	/* (the header's 50 bytes, the sections' table and the overlays' bases at the end: 9 * 8 + 3 * 4, SPK2 a
	   section more, its rows' depth factors) */
	const bool second = have && bytes.size() >= 4 && memcmp(bytes.data(), "SPK2", 4) == 0;
	const int sections = second ? SECTIONS : SECTIONS_SPK1;
	const size_t TABLE_SIZE = (size_t)sections * 8 + 3 * 4;
	if (!have || bytes.size() < 50 + TABLE_SIZE || (!second && memcmp(bytes.data(), "SPK1", 4) != 0))
		return;

	const uint8_t *header = bytes.data();
	stage_pack pack{};

	pack.stage = pack_be16(header + 4);
	pack.music = pack_be16(header + 6);
	for (int i = 0; i < 6; i++)
		pack.camera[i] = pack_be16(header + 8 + i * 2);
	for (int i = 0; i < 5; i++)
		pack.bounds[i] = pack_be16(header + 20 + i * 2);
	memcpy(pack.plane, header + 30, 6);
	pack.layer_ctrl = pack_be16(header + 36);
	pack.priority = pack_be16(header + 38);
	pack.bank = pack_be16(header + 40);
	pack.gfx_word = pack_be16(header + 42);
	pack.rowscroll = pack_be16(header + 44);
	pack.music_later = pack_be16(header + 46);
	pack.reference = pack_be16(header + 48);
	/* (the pack's id is the one the ports choose it by; its reference stage one of the ROM's 16) */
	if (pack.stage != GAME_STAGE_PACK_ID || pack.reference > STAGE_DEEJAY)
		return;

	const size_t table_at = bytes.size() - TABLE_SIZE;
	for (int i = 0; i < sections; i++)
	{
		pack.section[i][0] = pack_be32(&bytes[table_at + i * 8]);
		pack.section[i][1] = pack_be32(&bytes[table_at + i * 8 + 4]);
		if ((uint64_t)pack.section[i][0] + pack.section[i][1] > table_at || (pack.section[i][1] & 1u))
			return;
	}
	for (int i = 0; i < 3; i++)
		pack.gfx_base[i] = pack_be32(&bytes[table_at + sections * 8 + i * 4]);
	const uint32_t page_stage = pack.section[SECTION_PAGE_STAGE][1];
	const uint32_t page_main = pack.section[SECTION_PAGE_MAIN][1];
	if ((page_stage != 0u && page_stage != STAGE_PACK_PAGE_SIZE) || page_main > STAGE_PACK_PAGE_SIZE
		|| page_main % STAGE_PACK_PALETTE_ROW)
		return;
	for (int i = SECTION_WINDOW_A; i <= SECTION_WINDOW_B; i++)
		if (pack.section[i][1] != STAGE_PACK_WINDOW)
			return;
	for (int i = SECTION_TILES_A; i <= SECTION_TILES_B; i++)
		if ((uint64_t)pack.gfx_base[i - SECTION_TILES_A] + pack.section[i][1] > GAME_GRAPHICS_SIZE)
			return;
	if (pack.section[SECTION_ANIM][1] < 2u || pack.section[SECTION_ANIM][1] > GAME_PROGRAM_SIZE - STAGE_PACK_BASE)
		return;
	if (second)
	{
		if (pack.section[SECTION_ROWS][1] != STAGE_PACK_ROWS * 2u)
			return;
		for (uint32_t row = 0; row < STAGE_PACK_ROWS; row++)
			pack.rows[row] = (int16_t)pack_be16(&bytes[pack.section[SECTION_ROWS][0] + row * 2u]);
		pack.parallax = true;
	}
	pack.bytes = std::move(bytes);
	pack.loaded = true;
	pack.tried = true;
	the_pack = std::move(pack);
	game_state_loaded_hook = stage_pack_state_loaded;
	program_reset_hook = stage_pack_unoverlay;
}

bool stage_pack_enabled(void)
{
	if (!the_pack.tried)
	{
		the_pack.tried = true;
		stage_pack_init();
	}
	return the_pack.loaded;
}

extern "C" bool game_stage_pack_available(void)
{
	return stage_pack_enabled();
}

bool stage_pack_is(uint16_t stage)
{
	return stage == GAME_STAGE_PACK_ID && stage_pack_enabled();
}

/* The stage whose ROM rows a table read by the stage takes: the pack's reference stage for the packed
   stage, the stage itself otherwise */
uint16_t stage_pack_row(uint16_t stage)
{
	return stage_pack_is(stage) ? the_pack.reference : stage;
}

const uint16_t *stage_pack_camera(void)
{
	return the_pack.camera;
}

const uint16_t *stage_pack_bounds(void)
{
	return the_pack.bounds;
}

const uint8_t *stage_pack_plane(void)
{
	return the_pack.plane;
}

uint16_t stage_pack_layer_ctrl(void)
{
	return the_pack.layer_ctrl;
}

uint16_t stage_pack_obj_pri(void)
{
	return the_pack.priority;
}

uint16_t stage_pack_put_bank(void)
{
	return the_pack.bank;
}

uint16_t stage_pack_gfx_word(void)
{
	return the_pack.gfx_word;
}

/* The row scroll's word for map row 'row' with the camera 'from_middle' pixels right of the middle of its travel:
   what the row moves past the plane's own scroll, (factor - 1) times the camera's distance (SPK1: 0, flat) */
uint16_t stage_pack_row_scroll(uint32_t row, int16_t from_middle)
{
	if (!the_pack.parallax)
		return 0u;
	const int32_t value = (int32_t)the_pack.rows[row % STAGE_PACK_ROWS] * from_middle;
	return (uint16_t)(int16_t)((value + (value >= 0 ? 2048 : -2048)) / 4096);
}

uint16_t stage_pack_rowscroll(void)
{
	return the_pack.rowscroll;
}

uint16_t stage_pack_music(void)
{
	return the_pack.music;
}

uint16_t stage_pack_music_later(void)
{
	return the_pack.music_later;
}

/* the anim area's place in the program (the object list at its start) */
uint32_t stage_pack_object_list(void)
{
	return STAGE_PACK_BASE;
}

uint32_t stage_pack_variant_table(uint16_t at)
{
	return STAGE_PACK_BASE + at;
}

/* 'size' bytes of big-endian words into the graphics RAM at 'at' */
static void write_words(uint32_t at, const uint8_t *from, uint32_t size)
{
	for (uint32_t i = 0; i < size; i += 2)
		io_write16(at + i, pack_be16(from + i));
}

/* Puts the pack's tiles over the graphics the original stages use (each overlay range backed up) and its
   anim area into the program's free space. Neither is in a save state: stage_pack_state_loaded puts them
   back as the state's stage wants. */
static void stage_pack_overlay(void)
{
	if (overlay_on)
		return;
	pack_range_count = 0;
	pack_graphics_backup.clear();
	for (int i = SECTION_TILES_A; i <= SECTION_TILES_B; i++)
	{
		const uint32_t base = the_pack.gfx_base[i - SECTION_TILES_A];
		const uint32_t size = section_size(i);

		if (size == 0)
			continue;
		pack_ranges[pack_range_count].at = base;
		pack_ranges[pack_range_count].len = size;
		pack_range_count++;
		pack_graphics_backup.insert(pack_graphics_backup.end(), &game_graphics[base], &game_graphics[base + size]);
		memcpy(&game_graphics[base], section_bytes(i), size);
	}
	memcpy(&game_program[STAGE_PACK_BASE], section_bytes(SECTION_ANIM), section_size(SECTION_ANIM));
	video_tiles_flush();
	overlay_on = true;
}

/* Puts the graphics the overlays covered back, so that the original stages and the scenes draw from their
   own bytes again */
static void stage_pack_unoverlay(void)
{
	if (!overlay_on)
		return;
	size_t at = 0;

	for (int i = 0; i < pack_range_count; i++)
	{
		memcpy(&game_graphics[pack_ranges[i].at], pack_graphics_backup.data() + at, pack_ranges[i].len);
		at += pack_ranges[i].len;
	}
	pack_range_count = 0;
	pack_graphics_backup.clear();
	video_tiles_flush();
	overlay_on = false;
}

/* The load-time writes: the palette rows and the three scroll windows, straight into the video RAM (the
   column uploads are gated off for the packed stage). Called from the branches of the camera and palette
   loads, every load: the rounds' reloads write them again too. */
static void stage_pack_write_stage(void)
{
	if (section_size(SECTION_PAGE_STAGE) != 0u)
		write_words(STAGE_PACK_PAGE_STAGE, section_bytes(SECTION_PAGE_STAGE), STAGE_PACK_PAGE_SIZE);
	/* (the main page's last rows: the first are the reference stage's, which the round's intro and some of
	   the fighters' effects write) */
	write_words(STAGE_PACK_PAGE_MAIN + STAGE_PACK_PAGE_SIZE - section_size(SECTION_PAGE_MAIN),
		section_bytes(SECTION_PAGE_MAIN), section_size(SECTION_PAGE_MAIN));
	write_words(STAGE_PACK_LAYER_A_MAP, section_bytes(SECTION_WINDOW_A), STAGE_PACK_WINDOW);
	write_words(STAGE_PACK_MAIN_MAP, section_bytes(SECTION_WINDOW_MAIN), STAGE_PACK_WINDOW);
	write_words(STAGE_PACK_LAYER_B_MAP, section_bytes(SECTION_WINDOW_B), STAGE_PACK_WINDOW);
}

/* A stage loads: the packed stage puts its overlay and its pages and windows in place, any other takes the
   overlay away (the original stages' tiles are under it) */
void stage_pack_stage_changed(uint16_t stage)
{
	if (stage_pack_is(stage))
	{
		stage_pack_overlay();
		stage_pack_write_stage();
	}
	else
		stage_pack_unoverlay();
}

/* A scene loads its tiles (stage_tiles_load: never the pack, the ROM's scene 0x1F included) */
void stage_pack_scene_loaded(void)
{
	stage_pack_unoverlay();
}

/* Layer B's first row of colours again (after the finish's flash), merged as palette_row_merge_900c00 merges
   the ROM's (each colour's brightness nibble kept): the pack's, or its reference stage's */
void stage_pack_stage_row_restore(void)
{
	if (section_size(SECTION_PAGE_STAGE) == 0u)
	{
		palette_row_merge_900c00(0x2F0400u + ((uint32_t)the_pack.reference << 10));
		return;
	}
	const uint8_t *row = section_bytes(SECTION_PAGE_STAGE);

	for (uint32_t i = 0; i < STAGE_PACK_PALETTE_ROW; i += 2)
	{
		const uint32_t at = STAGE_PACK_PAGE_STAGE + i;

		io_write16(at, (uint16_t)((io_read16(at) & 0xF000u) | (pack_be16(row + i) & 0x0FFFu)));
	}
	cycles(460);
}

/* A save state put back: the overlay as the state's stage wants it (the graphics and the program are not in a
   state; the windows and pages, in the board's graphics RAM, are) */
static void stage_pack_state_loaded(void)
{
	if (stage_pack_is(stage_number))
		stage_pack_overlay();
	else
		stage_pack_unoverlay();
}

/* The gates: while the packed stage owns the scroll windows, every column upload is skipped (the windows were
   written whole at the load and the camera's travel stays inside them) */
bool stage_pack_windows_held(void)
{
	return overlay_on && stage_pack_is(stage_number);
}
