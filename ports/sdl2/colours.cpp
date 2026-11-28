/**
 *    Name:        colours.cpp
 *    Description: the players' colour sets (colours.h)
 *    Version:     0.1.0
 *    Created:     25-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "colours.h"

#include "board_io.h"

#include "game/video.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <string>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

/* the characters' colour records, by character and colour index (src/table.cpp: the copy of the table's words in the
   host's order; its lists and records follow it, at offsets from where each starts) */
extern const void *player_colour_table_data;

namespace
{

#define PLAYER_CHARACTER  0x391u    /* u8: the character, 0-15 (character) */
#define PLAYER_COLOUR     0x3B1u    /* u8: the colour index (colour) */
#define PLAYER_AKUMA      0x3BDu    /* u8: Akuma (char_akuma) */
#define SIDE_PALETTE_0    0x010     /* player 1's first palette entry in the board's palette (object palette 1) */
#define SIDE_PALETTE_1    0x100     /* player 2's (object palette 0x10) */
#define ROW_PRESENT       12        /* of a palette's sixteen colours matching the record's: the record is there */
#define ENCODED_VERSION   1
#define SET_ENTRIES       (COLOURS_PALETTES * COLOURS_ENTRIES)

const char *const names[COLOURS_CHARACTERS] = { "ryu", "honda", "blanka", "guile", "ken", "chun-li", "zangief",
	"dhalsim", "bison", "sagat", "balrog", "vega", "cammy", "hawk", "fei-long", "dee-jay", "akuma" };

struct colour_set
{
	uint16_t rgb[SET_ENTRIES];
	colour_set() { for (uint16_t &each : rgb) each = COLOURS_KEEP; }
	bool any() const
	{
		for (uint16_t each : rgb)
			if (each != COLOURS_KEEP)
				return true;
		return false;
	}
};
using colour_book = std::map<int, colour_set>;    /* by character * COLOURS_INDICES + colour index */

colour_book local_book, remote_books[2];
const colour_book *side_books[2] = { &local_book, &local_book };
std::vector<uint8_t> remote_bytes[2];
std::string folder_path;

int key(int character, int colour)
{
	return character * COLOURS_INDICES + colour;
}

bool in_range(int character, int colour, int palette, int entry)
{
	return character >= 0 && character < COLOURS_CHARACTERS && colour >= 0 && colour < COLOURS_INDICES && palette >= 0
		&& palette < COLOURS_PALETTES && entry >= 0 && entry < COLOURS_ENTRIES;
}

/* The record's colours (SET_ENTRIES words): false when the table has none there */
bool record_of(int character, int colour, uint16_t out[SET_ENTRIES])
{
	const uint16_t *table = static_cast<const uint16_t *>(player_colour_table_data);

	if (!table || character < 0 || character >= COLOURS_CHARACTERS || colour < 0 || colour >= COLOURS_INDICES)
		return false;
	const int list = int16_t(table[character]) / 2;
	const int record = list + int16_t(table[list + colour]) / 2;
	const int rows = table[record];
	if (list <= 0 || record <= 0 || rows < 1 || rows > COLOURS_PALETTES)
		return false;
	for (int at = 0; at < SET_ENTRIES; at++)
		out[at] = at < rows * COLOURS_ENTRIES ? table[record + 1 + at] : 0;
	return true;
}

/* game/video.h: each side's set over the record's colours where the record is still in the palette */
void filter(uint16_t *palette)
{
	for (int side = 0; side < 2; side++)
	{
		int character, colour;
		uint16_t record[SET_ENTRIES];

		if (!colours_side_slot(side, &character, &colour))
			continue;
		const auto found = side_books[side]->find(key(character, colour));
		if (found == side_books[side]->end() || !record_of(character, colour, record))
			continue;
		uint16_t *words = palette + (side ? SIDE_PALETTE_1 : SIDE_PALETTE_0);
		for (int row = 0; row < COLOURS_PALETTES; row++)
		{
			uint16_t *at = words + row * COLOURS_ENTRIES;
			const uint16_t *game = record + row * COLOURS_ENTRIES;
			int matching = 0;

			for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
				matching += (at[entry] & 0x0FFF) == (game[entry] & 0x0FFF);
			if (matching < ROW_PRESENT)
				continue;
			for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
			{
				if ((at[entry] & 0x0FFF) != (game[entry] & 0x0FFF))
					continue;
				const uint16_t rgb = found->second.rgb[row * COLOURS_ENTRIES + entry];
				if (rgb != COLOURS_KEEP)
					at[entry] = uint16_t((at[entry] & 0xF000) | (rgb & 0x0FFF));
			}
		}
	}
}

std::string file_of(int character)
{
	return folder_path + "/palettes/" + names[character] + ".txt";
}

void make_folders(void)
{
	const std::string palettes = folder_path + "/palettes";
#ifdef _WIN32
	_mkdir(folder_path.c_str());
	_mkdir(palettes.c_str());
#else
	mkdir(folder_path.c_str(), 0755);
	mkdir(palettes.c_str(), 0755);
#endif
}

/* A character's file into the book (what cannot be read in it passed over) */
void read_file(int character)
{
	FILE *in = fopen(file_of(character).c_str(), "r");
	char line[512];
	int colour = -1;

	if (!in)
		return;
	while (fgets(line, sizeof(line), in))
	{
		int palette;
		char *rest;

		if (sscanf(line, " colour %d", &colour) == 1)
		{
			if (colour < 0 || colour >= COLOURS_INDICES)
				colour = -1;
			continue;
		}
		if (colour < 0 || sscanf(line, " palette %d", &palette) != 1 || palette < 0 || palette >= COLOURS_PALETTES
			|| !(rest = strchr(line, ':')))
			continue;
		rest++;
		colour_set &set = local_book[key(character, colour)];
		for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
		{
			char word[8];
			int used = 0;

			if (sscanf(rest, " %7s%n", word, &used) != 1)
				break;
			rest += used;
			if (strlen(word) == 3 && strspn(word, "0123456789abcdefABCDEF") == 3)
				set.rgb[palette * COLOURS_ENTRIES + entry] = uint16_t(strtoul(word, nullptr, 16));
		}
	}
	fclose(in);
}

/* A peer's bytes into a book: version, then for each set its character, colour index and SET_ENTRIES words */
void decode(const std::vector<uint8_t> &bytes, colour_book &into)
{
	const size_t each = 2 + 2 * SET_ENTRIES;

	into.clear();
	if (bytes.empty() || bytes[0] != ENCODED_VERSION)
		return;
	for (size_t at = 1; at + each <= bytes.size(); at += each)
	{
		const int character = bytes[at], colour = bytes[at + 1];
		if (character >= COLOURS_CHARACTERS || colour >= COLOURS_INDICES)
			continue;
		colour_set &set = into[key(character, colour)];
		for (int entry = 0; entry < SET_ENTRIES; entry++)
		{
			const uint16_t word = uint16_t(bytes[at + 2 + 2 * entry] | bytes[at + 3 + 2 * entry] << 8);
			set.rgb[entry] = word == COLOURS_KEEP ? COLOURS_KEEP : uint16_t(word & 0x0FFF);
		}
	}
}

} // namespace

void colours_load(const char *folder)
{
	folder_path = folder ? folder : ".";
	local_book.clear();
	for (int character = 0; character < COLOURS_CHARACTERS; character++)
		read_file(character);
	side_books[0] = side_books[1] = &local_book;
	video_colour_hook = filter;
}

bool colours_save(int character)
{
	if (character < 0 || character >= COLOURS_CHARACTERS)
		return false;
	bool any = false;
	for (int colour = 0; colour < COLOURS_INDICES; colour++)
	{
		const auto found = local_book.find(key(character, colour));
		any = any || (found != local_book.end() && found->second.any());
	}
	if (!any)
	{
		remove(file_of(character).c_str());
		return true;
	}
	make_folders();
	FILE *out = fopen(file_of(character).c_str(), "w");
	if (!out)
		return false;
	fprintf(out, "# %s's colours, by the colour index (0-5 the buttons LP MP HP LK MK HK, 6 Start, 7 the held button,\n"
		"# 8-9 the old version's, 10-11 the computer's): each palette's sixteen colours as red, green and blue hex\n"
		"# digits, or --- for the game's own. The colour editor (the title menu's) writes this file.\n", names[character]);
	for (int colour = 0; colour < COLOURS_INDICES; colour++)
	{
		const auto found = local_book.find(key(character, colour));
		if (found == local_book.end() || !found->second.any())
			continue;
		fprintf(out, "colour %d\n", colour);
		for (int palette = 0; palette < COLOURS_PALETTES; palette++)
		{
			const uint16_t *row = found->second.rgb + palette * COLOURS_ENTRIES;
			bool used = false;
			for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
				used = used || row[entry] != COLOURS_KEEP;
			if (!used)
				continue;
			fprintf(out, "palette %d:", palette);
			for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
				if (row[entry] == COLOURS_KEEP)
					fprintf(out, " ---");
				else
					fprintf(out, " %03X", row[entry] & 0x0FFF);
			fprintf(out, "\n");
		}
	}
	return fclose(out) == 0;
}

const char *colours_character_name(int character)
{
	return character >= 0 && character < COLOURS_CHARACTERS ? names[character] : "";
}

bool colours_side_slot(int side, int *character, int *colour)
{
	const uint32_t player = RAM_PLAYER(side);
	const int own = ram8(player + PLAYER_CHARACTER);

	*character = ram8(player + PLAYER_AKUMA) ? 16 : own;
	*colour = ram8(player + PLAYER_COLOUR);
	return own < 16 && *colour < COLOURS_INDICES;
}

int colours_rows(int character, int colour)
{
	const uint16_t *table = static_cast<const uint16_t *>(player_colour_table_data);
	uint16_t record[SET_ENTRIES];

	if (!record_of(character, colour, record))
		return 0;
	const int list = int16_t(table[character]) / 2;
	return table[list + int16_t(table[list + colour]) / 2];
}

uint16_t colours_game(int character, int colour, int palette, int entry)
{
	uint16_t record[SET_ENTRIES];

	if (!in_range(character, colour, palette, entry) || !record_of(character, colour, record))
		return 0;
	return record[palette * COLOURS_ENTRIES + entry];
}

uint16_t colours_get(int character, int colour, int palette, int entry)
{
	if (!in_range(character, colour, palette, entry))
		return COLOURS_KEEP;
	const auto found = local_book.find(key(character, colour));
	return found == local_book.end() ? COLOURS_KEEP : found->second.rgb[palette * COLOURS_ENTRIES + entry];
}

void colours_set(int character, int colour, int palette, int entry, uint16_t rgb)
{
	if (!in_range(character, colour, palette, entry))
		return;
	colour_set &set = local_book[key(character, colour)];
	set.rgb[palette * COLOURS_ENTRIES + entry] = rgb == COLOURS_KEEP ? COLOURS_KEEP : uint16_t(rgb & 0x0FFF);
	if (!set.any())
		local_book.erase(key(character, colour));
}

void colours_revert(int character)
{
	if (character < 0 || character >= COLOURS_CHARACTERS)
		return;
	for (int colour = 0; colour < COLOURS_INDICES; colour++)
		local_book.erase(key(character, colour));
	read_file(character);
}

std::vector<uint8_t> colours_encode(void)
{
	std::vector<uint8_t> bytes;
	const size_t each = 2 + 2 * SET_ENTRIES;

	bytes.push_back(ENCODED_VERSION);
	for (const auto &[at, set] : local_book)
	{
		if (!set.any() || bytes.size() + each > 16384)
			continue;
		bytes.push_back(uint8_t(at / COLOURS_INDICES));
		bytes.push_back(uint8_t(at % COLOURS_INDICES));
		for (uint16_t word : set.rgb)
		{
			bytes.push_back(uint8_t(word));
			bytes.push_back(uint8_t(word >> 8));
		}
	}
	return bytes;
}

void colours_side_from(int side, const std::vector<uint8_t> *bytes)
{
	if (side < 0 || side > 1)
		return;
	if (!bytes)
	{
		remote_books[side].clear();
		remote_bytes[side].clear();
	}
	else if (*bytes != remote_bytes[side])
	{
		remote_bytes[side] = *bytes;
		decode(*bytes, remote_books[side]);
		fprintf(stderr, "colours: player %d's colour sets came: %zu\n", side + 1, remote_books[side].size());
	}
	side_books[side] = &remote_books[side];
}

void colours_side_local(int side)
{
	if (side >= 0 && side <= 1)
		side_books[side] = &local_book;
}
