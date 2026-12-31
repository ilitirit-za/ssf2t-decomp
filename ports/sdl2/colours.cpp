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

#include "akuma_choice.h"
#include "board_io.h"
#include "palette_choice.h"

#include "game/data.h"
#include "game/video.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <filesystem>
#include <map>
#include <string>

/* the characters' colour records, by character and colour index (src/table.cpp: the copy of the table's words in the
   host's order; its lists and records follow it, at offsets from where each starts) */
extern const void *player_colour_table_data;

namespace
{

#define PLAYER_CHARACTER  0x391u    /* u8: the character, 0-15 (character) */
#define PLAYER_COLOUR     0x3B1u    /* u8: the colour index (colour) */
#define PLAYER_AKUMA      0x3BDu    /* u8: Akuma (char_akuma) */
#define PLAYER_HUMAN      0x38Eu    /* u8: a player's, not the computer's (human_controlled) */
#define SIDE_PALETTE_0    0x010     /* player 1's first palette entry in the board's palette (object palette 1) */
#define SIDE_PALETTE_1    0x100     /* player 2's (object palette 0x10) */
#define ROW_PRESENT       12        /* of a palette's sixteen colours matching the record's: the record is there */
#define PORTRAIT_TABLE    0x031C48u    /* the large portraits' palettes: 0x500 bytes a character, 0x80 a colour index */
#define PORTRAIT_COLOURS  10           /* (colour indices past these have one portrait palette for all) */
#define PORTRAIT_ENTRIES  64
#define PORTRAIT_SIDE_0   0x400        /* player 1's portrait palettes in the board's palette (from 0x900800) */
#define PORTRAIT_SIDE_1   0x500        /* player 2's (from 0x900A00) */
#define PORTRAIT_ROWS     8            /* the portrait's four, then the beaten portrait's (the same but its wounds) */
#define PORTRAIT_NEAR     6            /* a portrait colour follows a fighter's within this (squared, in steps) */
#define ENCODED_VERSION   2         /* (1: the buttons' sets alone) */
#define ENCODED_MOST      16384
#define SET_ENTRIES       (COLOURS_PALETTES * COLOURS_ENTRIES)

namespace fs = std::filesystem;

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

struct custom_colour
{
	std::string name;
	int base = 0;
	colour_set set;
};

/* a player's colours: the buttons' sets, the custom colours (by character, in the order of their names) and the
   choices (a custom colour's name for each character, empty none) */
struct player_colours
{
	colour_book book;
	std::vector<custom_colour> customs[COLOURS_CHARACTERS];
	std::string chosen[COLOURS_CHARACTERS];
};

player_colours local;                          /* this window's: its sets, its custom colours, player 1's choices */
std::string local_chosen_2[COLOURS_CHARACTERS];    /* player 2's choices on this window */
player_colours remote[2];
const player_colours *side_colours[2] = { &local, &local };
int side_player[2] = { 0, 1 };                 /* (a side of this window's: whose choices) */
std::vector<uint8_t> remote_bytes[2];
std::string folder_path;
const palette_choice_state *choice_state;

int key(int character, int colour)
{
	return character * COLOURS_INDICES + colour;
}

bool valid_character(int character)
{
	return character >= 0 && character < COLOURS_CHARACTERS;
}

bool valid_entry(int palette, int entry)
{
	return palette >= 0 && palette < COLOURS_PALETTES && entry >= 0 && entry < COLOURS_ENTRIES;
}

/* The record's colours (SET_ENTRIES words): false when the table has none there */
bool record_of(int character, int colour, uint16_t out[SET_ENTRIES])
{
	const uint16_t *table = static_cast<const uint16_t *>(player_colour_table_data);

	if (!table || !valid_character(character) || colour < 0 || colour >= COLOURS_INDICES)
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

std::string *chosen_of(int player, int character)
{
	return player ? &local_chosen_2[character] : &local.chosen[character];
}

custom_colour *custom_at(int character, int slot)
{
	const int index = slot - COLOURS_INDICES;
	if (!valid_character(character) || index < 0 || index >= int(local.customs[character].size()))
		return nullptr;
	return &local.customs[character][size_t(index)];
}

int custom_index(const player_colours &of, int character, const std::string &name)
{
	if (name.empty())
		return -1;
	for (size_t index = 0; index < of.customs[character].size(); index++)
		if (of.customs[character][index].name == name)
			return int(index);
	return -1;
}

/* The custom colour a side is drawn in: its saved choice moved by the select screen's steps (none for the
   computer's side: neither human nor in play) */
const custom_colour *side_custom(int side, int character)
{
	const player_colours &of = *side_colours[side];
	/* (a player's side: human, or still in play, as the loser is on the winner's screen, the game's now) */
	if (!valid_character(character)
		|| (!ram8(RAM_PLAYER(side) + PLAYER_HUMAN) && !(ram8(RAM_PLAYERS_IN_PLAY) & (1 << side))))
		return nullptr;
	const int count = int(of.customs[character].size());
	if (!count)
		return nullptr;
	const std::string &name = &of == &local ? *chosen_of(side_player[side], character) : of.chosen[character];
	int at = custom_index(of, character, name) + 1;    /* (0 none) */
	if (choice_state)
		at = ((at + choice_state->steps[side][character]) % (count + 1) + count + 1) % (count + 1);
	return at ? &of.customs[character][size_t(at - 1)] : nullptr;
}

/* ---- the large portraits ---- */

/* A portrait palette's colour (red, green, blue) for the character's colour index */
uint16_t portrait_colour(int character, int colour, int entry)
{
	const uint32_t at = PORTRAIT_TABLE + uint32_t(character) * 0x500u + uint32_t(colour) * 0x80u + uint32_t(entry) * 2u;
	return uint16_t((game_program[at] << 8 | game_program[at + 1]) & 0x0FFF);
}

int channel(uint16_t rgb, int which)
{
	return (rgb >> (8 - 4 * which)) & 15;
}

/* How much colours vary over the game's portrait colour indices (0: the same in all) */
bool varies(const uint16_t values[PORTRAIT_COLOURS])
{
	double spread = 0;
	for (int which = 0; which < 3; which++)
	{
		double mean = 0;
		for (int colour = 0; colour < PORTRAIT_COLOURS; colour++)
			mean += channel(values[colour], which);
		mean /= PORTRAIT_COLOURS;
		for (int colour = 0; colour < PORTRAIT_COLOURS; colour++)
			spread += (channel(values[colour], which) - mean) * (channel(values[colour], which) - mean);
	}
	return spread / PORTRAIT_COLOURS > 0.5;
}

/* Which of the fighter's colours each portrait colour follows, for a colour index: the fighter colour and the colour
   index whose colours it follows ('from' -1: none). The portraits are drawn in their own palettes, whose colours are
   not the fighter's one for one, so it is read from the game's own colours:
   - a portrait colour that changes over the colour indices (the clothes) follows a fighter colour that changes too:
     the one nearest it in this colour index, and nearest it by the same difference in the others;
   - one that does not change (the skin, the hair) follows the nearest fighter colour that does not change either;
   and only one within PORTRAIT_NEAR of it. (A portrait the game draws the same for every colour, as Ken's, shares its
   clothes' colours with the eyes and the teeth: its clothes keep the game's colours, as the game's own do.) */
struct portrait_link
{
	int8_t from, colour;
};

const portrait_link *portrait_map(int character, int colour)
{
	static portrait_link maps[16][PORTRAIT_COLOURS][PORTRAIT_ENTRIES];
	static bool made[16][PORTRAIT_COLOURS];
	portrait_link *map = maps[character][colour];

	if (made[character][colour])
		return map;
	made[character][colour] = true;
	uint16_t fighter[PORTRAIT_COLOURS][SET_ENTRIES], portrait[PORTRAIT_COLOURS][PORTRAIT_ENTRIES];
	for (int index = 0; index < PORTRAIT_COLOURS; index++)
	{
		if (!record_of(character, index, fighter[index]))
			memset(fighter[index], 0, sizeof(fighter[index]));
		for (int entry = 0; entry < SET_ENTRIES; entry++)
			fighter[index][entry] &= 0x0FFF;
		for (int entry = 0; entry < PORTRAIT_ENTRIES; entry++)
			portrait[index][entry] = portrait_colour(character, index, entry);
	}
	bool fighter_varies[SET_ENTRIES];
	for (int entry = 0; entry < SET_ENTRIES; entry++)
	{
		uint16_t values[PORTRAIT_COLOURS];
		for (int index = 0; index < PORTRAIT_COLOURS; index++)
			values[index] = fighter[index][entry];
		fighter_varies[entry] = varies(values);
	}
	auto distance = [](uint16_t a, uint16_t b) {
		int near = 0;
		for (int which = 0; which < 3; which++)
			near += (channel(a, which) - channel(b, which)) * (channel(a, which) - channel(b, which));
		return near;
	};
	for (int entry = 0; entry < PORTRAIT_ENTRIES; entry++)
	{
		uint16_t values[PORTRAIT_COLOURS];
		for (int index = 0; index < PORTRAIT_COLOURS; index++)
			values[index] = portrait[index][entry];
		map[entry] = { -1, int8_t(colour) };
		if (varies(values))
		{
			double best = 1e9;
			int best_near = 0;
			for (int from = 0; from < SET_ENTRIES; from++)
			{
				if (from % COLOURS_ENTRIES == 15 || !fighter_varies[from])
					continue;
				const int near = distance(portrait[colour][entry], fighter[colour][from]);
				double mean[3] = { 0, 0, 0 }, spread = 0;
				for (int which = 0; which < 3; which++)
				{
					for (int index = 0; index < PORTRAIT_COLOURS; index++)
						mean[which] += channel(portrait[index][entry], which) - channel(fighter[index][from], which);
					mean[which] /= PORTRAIT_COLOURS;
					for (int index = 0; index < PORTRAIT_COLOURS; index++)
					{
						const double off = channel(portrait[index][entry], which) - channel(fighter[index][from], which)
							- mean[which];
						spread += off * off;
					}
				}
				const double score = near + 0.3 * spread / PORTRAIT_COLOURS;
				if (score < best)
				{
					best = score;
					best_near = near;
					map[entry].from = int8_t(from);
				}
			}
			if (best_near > PORTRAIT_NEAR)
				map[entry].from = -1;
			continue;
		}
		int best = PORTRAIT_NEAR + 1;
		for (int from = 0; from < SET_ENTRIES; from++)
			if (from % COLOURS_ENTRIES != 15 && !fighter_varies[from])
			{
				const int near = distance(portrait[colour][entry], fighter[colour][from]);
				if (near < best)
				{
					best = near;
					map[entry] = { int8_t(from), int8_t(colour) };
				}
			}
	}
	return map;
}

/* A side's large portrait (the select screen's, the versus screen's, the winner's and the beaten one's) in its
   colours: each portrait colour that follows a fighter colour moved as that one is ('full': the fighter's colours as
   drawn), where the portrait's palettes are in place (as the fighter's rows are found; the beaten portrait's rows,
   after the portrait's four, are its rows but for the wounds' colours, which do not match and are kept). The game
   draws colour index 'colour''s portrait; it is drawn as index 'drawn''s ('record' that index's fighter colours),
   a custom colour's base, before it is moved: a custom colour is the base's colours with its own changes, and moving
   another index's portrait to the base's colours by the differences between the two fighters' leaves colours that
   match neither (the headband, the skin's shades) */
void recolour_portrait(uint16_t *palette, int side, int character, int colour, int drawn,
	const uint16_t record[SET_ENTRIES], const uint16_t full[SET_ENTRIES])
{
	if (character >= 16 || colour >= PORTRAIT_COLOURS || drawn >= PORTRAIT_COLOURS)
		return;
	const portrait_link *map = portrait_map(character, drawn);
	uint16_t reference[PORTRAIT_COLOURS][SET_ENTRIES];
	bool referenced[PORTRAIT_COLOURS] = {};
	uint16_t *words = palette + (side ? PORTRAIT_SIDE_1 : PORTRAIT_SIDE_0);
	for (int row = 0; row < PORTRAIT_ROWS; row++)
	{
		uint16_t *at = words + row * COLOURS_ENTRIES;
		const int first = (row % (PORTRAIT_ENTRIES / COLOURS_ENTRIES)) * COLOURS_ENTRIES;
		int matching = 0;
		for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
			matching += (at[entry] & 0x0FFF) == portrait_colour(character, colour, first + entry);
		if (matching < ROW_PRESENT)
			continue;
		for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
		{
			const int index = first + entry, from = map[index].from, by = map[index].colour;
			if ((at[entry] & 0x0FFF) != portrait_colour(character, colour, index))
				continue;
			const uint16_t game = portrait_colour(character, drawn, index);
			at[entry] = uint16_t((at[entry] & 0xF000) | game);
			if (from < 0 || full[from] == (record[from] & 0x0FFF))
				continue;
			/* (moved by the difference from the fighter colour it follows, in the colour index it follows) */
			if (!referenced[by])
			{
				referenced[by] = true;
				if (!record_of(character, by, reference[by]))
					memset(reference[by], 0, sizeof(reference[by]));
			}
			uint16_t rgb = 0;
			for (int which = 0; which < 3; which++)
			{
				const int value = channel(game, which) + channel(full[from], which)
					- channel(uint16_t(reference[by][from] & 0x0FFF), which);
				rgb = uint16_t(rgb | std::clamp(value, 0, 15) << (8 - 4 * which));
			}
			at[entry] = uint16_t((at[entry] & 0xF000) | rgb);
		}
	}
}

/* The colours a side's player wants for the character and colour index: its custom colour whole (the base's own
   colours where it keeps them), else the button's set (COLOURS_KEEP where it keeps the game's); false neither */
bool wanted_colours(int side, int character, int colour, uint16_t wanted[SET_ENTRIES])
{
	uint16_t base[SET_ENTRIES];
	const custom_colour *custom = side_custom(side, character);
	if (custom && record_of(character, custom->base, base))
	{
		for (int at = 0; at < SET_ENTRIES; at++)
			wanted[at] = custom->set.rgb[at] != COLOURS_KEEP ? custom->set.rgb[at] : uint16_t(base[at] & 0x0FFF);
		return true;
	}
	const auto found = side_colours[side]->book.find(key(character, colour));
	if (found == side_colours[side]->book.end())
		return false;
	memcpy(wanted, found->second.rgb, sizeof(uint16_t) * SET_ENTRIES);
	return true;
}

/* Whose portrait a side's portrait palettes hold (its four rows), false none: the side's character and colour index
   where they are there, else any's (the winner's screen shows the loser after its record is the computer's) */
bool portrait_shown(const uint16_t *palette, int side, int *character, int *colour)
{
	const uint16_t *words = palette + (side ? PORTRAIT_SIDE_1 : PORTRAIT_SIDE_0);
	auto holds = [words](int who, int index) {
		for (int row = 0; row < PORTRAIT_ENTRIES / COLOURS_ENTRIES; row++)
		{
			int matching = 0;
			for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
				matching += (words[row * COLOURS_ENTRIES + entry] & 0x0FFF)
					== portrait_colour(who, index, row * COLOURS_ENTRIES + entry);
			if (matching < ROW_PRESENT)
				return false;
		}
		return true;
	};
	int own, index;
	if (colours_side_slot(side, &own, &index) && own < 16 && index < PORTRAIT_COLOURS && holds(own, index))
	{
		*character = own;
		*colour = index;
		return true;
	}
	for (int who = 0; who < 16; who++)
		for (index = 0; index < PORTRAIT_COLOURS; index++)
			if (holds(who, index))
			{
				*character = who;
				*colour = index;
				return true;
			}
	return false;
}

/* game/video.h: each side's colours over the record's where the record is still in the palette, and its portrait's */
void filter(uint16_t *palette)
{
	for (int side = 0; side < 2; side++)
	{
		int character, colour;
		uint16_t record[SET_ENTRIES], wanted[SET_ENTRIES];

		/* the portrait (whoever's it is; a custom colour's drawn from its base's) */
		if (portrait_shown(palette, side, &character, &colour) && wanted_colours(side, character, colour, wanted))
		{
			const custom_colour *custom = side_custom(side, character);
			const int drawn = custom && custom->base < PORTRAIT_COLOURS ? custom->base : colour;
			if (record_of(character, drawn, record))
			{
				uint16_t full[SET_ENTRIES];
				for (int at = 0; at < SET_ENTRIES; at++)
					full[at] = wanted[at] != COLOURS_KEEP ? uint16_t(wanted[at] & 0x0FFF) : uint16_t(record[at] & 0x0FFF);
				recolour_portrait(palette, side, character, colour, drawn, record, full);
			}
		}

		/* the fighter */
		if (!colours_side_slot(side, &character, &colour) || !record_of(character, colour, record)
			|| !wanted_colours(side, character, colour, wanted))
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
				const uint16_t rgb = wanted[row * COLOURS_ENTRIES + entry];
				if (rgb != COLOURS_KEEP)
					at[entry] = uint16_t((at[entry] & 0xF000) | (rgb & 0x0FFF));
			}
		}
	}
}

/* ---- the files ---- */

std::string file_of(int character)
{
	return folder_path + "/palettes/" + names[character] + ".txt";
}

std::string folder_of(int character)
{
	return folder_path + "/palettes/" + names[character];
}

std::string chosen_file(void)
{
	return folder_path + "/palettes/chosen.txt";
}

bool make_folder(const std::string &path)
{
	std::error_code error;
	fs::create_directories(fs::path(path), error);
	return !error;
}

/* A palette's line ("palette N: ..." with sixteen colours) into a set (false: not one) */
bool read_palette_line(const char *line, colour_set &set)
{
	int palette;
	const char *rest;

	if (sscanf(line, " palette %d", &palette) != 1 || palette < 0 || palette >= COLOURS_PALETTES
		|| !(rest = strchr(line, ':')))
		return false;
	rest++;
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
	return true;
}

void write_palettes(FILE *out, const colour_set &set)
{
	for (int palette = 0; palette < COLOURS_PALETTES; palette++)
	{
		const uint16_t *row = set.rgb + palette * COLOURS_ENTRIES;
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

/* A character's buttons' file into the book (what cannot be read in it passed over) */
void read_file(int character)
{
	FILE *in = fopen(file_of(character).c_str(), "r");
	char line[512];
	int colour = -1;

	if (!in)
		return;
	while (fgets(line, sizeof(line), in))
	{
		if (sscanf(line, " colour %d", &colour) == 1)
		{
			if (colour < 0 || colour >= COLOURS_INDICES)
				colour = -1;
			continue;
		}
		if (colour >= 0)
		{
			const auto found = local.book.find(key(character, colour));
			colour_set set = found != local.book.end() ? found->second : colour_set();
			if (read_palette_line(line, set) && set.any())
				local.book[key(character, colour)] = set;
		}
	}
	fclose(in);
}

bool name_allowed(const std::string &name)
{
	if (name.empty() || name.size() > COLOURS_NAME_MOST || name[0] == ' ' || name.back() == ' ')
		return false;
	for (char each : name)
		if (!isalnum((unsigned char)each) && each != ' ' && each != '-' && each != '_')
			return false;
	return true;
}

void sort_customs(int character)
{
	std::sort(local.customs[character].begin(), local.customs[character].end(),
		[](const custom_colour &a, const custom_colour &b) { return a.name < b.name; });
}

/* A character's custom colours from its folder */
void read_customs(int character)
{
	std::error_code error;
	local.customs[character].clear();
	for (const fs::directory_entry &each : fs::directory_iterator(fs::path(folder_of(character)), error))
	{
		const fs::path path = each.path();
		const std::string name = path.stem().string();
		if (path.extension() != ".txt" || !name_allowed(name))
			continue;
		FILE *in = fopen(path.string().c_str(), "r");
		if (!in)
			continue;
		custom_colour custom;
		char line[512];
		custom.name = name;
		while (fgets(line, sizeof(line), in))
		{
			int base;
			if (sscanf(line, " base %d", &base) == 1 && base >= 0 && base < COLOURS_INDICES)
				custom.base = base;
			else
				read_palette_line(line, custom.set);
		}
		fclose(in);
		local.customs[character].push_back(custom);
	}
	sort_customs(character);
}

void read_choices(void)
{
	FILE *in = fopen(chosen_file().c_str(), "r");
	char line[256];

	for (int character = 0; character < COLOURS_CHARACTERS; character++)
		local.chosen[character].clear(), local_chosen_2[character].clear();
	if (!in)
		return;
	while (fgets(line, sizeof(line), in))
	{
		int player, used = 0;
		char who[32];

		if (sscanf(line, " player %d %31s %n", &player, who, &used) < 2 || player < 1 || player > 2 || !used)
			continue;
		std::string name = line + used;
		while (!name.empty() && (name.back() == '\n' || name.back() == '\r' || name.back() == ' '))
			name.pop_back();
		for (int character = 0; character < COLOURS_CHARACTERS; character++)
			if (!strcmp(who, names[character]) && name_allowed(name))
				*chosen_of(player - 1, character) = name;
	}
	fclose(in);
}

bool write_choices(void)
{
	bool any = false;
	for (int player = 0; player < 2; player++)
		for (int character = 0; character < COLOURS_CHARACTERS; character++)
			any = any || !chosen_of(player, character)->empty();
	if (!any)
	{
		remove(chosen_file().c_str());
		return true;
	}
	if (!make_folder(folder_path + "/palettes"))
		return false;
	FILE *out = fopen(chosen_file().c_str(), "w");
	if (!out)
		return false;
	fprintf(out, "# Each player's custom colour for each character, chosen on the character select screen (Select\n"
		"# held, Left and Right): player <1 or 2> <character> <the custom colour's name>\n");
	for (int player = 0; player < 2; player++)
		for (int character = 0; character < COLOURS_CHARACTERS; character++)
			if (!chosen_of(player, character)->empty())
				fprintf(out, "player %d %s %s\n", player + 1, names[character], chosen_of(player, character)->c_str());
	return fclose(out) == 0;
}

/* ---- netplay's bytes ---- */

void put16(std::vector<uint8_t> &bytes, uint16_t word)
{
	bytes.push_back(uint8_t(word));
	bytes.push_back(uint8_t(word >> 8));
}

void put_set(std::vector<uint8_t> &bytes, const colour_set &set)
{
	for (uint16_t word : set.rgb)
		put16(bytes, word);
}

void put_name(std::vector<uint8_t> &bytes, const std::string &name)
{
	bytes.push_back(uint8_t(name.size()));
	bytes.insert(bytes.end(), name.begin(), name.end());
}

struct reader
{
	const std::vector<uint8_t> &bytes;
	size_t at = 1;
	bool bad = false;

	bool room(size_t count)
	{
		bad = bad || at + count > bytes.size();
		return !bad;
	}
	int byte(void) { return room(1) ? bytes[at++] : 0; }
	int word(void) { return room(2) ? (at += 2, bytes[at - 2] | bytes[at - 1] << 8) : 0; }
	void set(colour_set &into)
	{
		for (uint16_t &each : into.rgb)
		{
			const uint16_t word16 = uint16_t(word());
			each = word16 == COLOURS_KEEP ? COLOURS_KEEP : uint16_t(word16 & 0x0FFF);
		}
	}
	std::string name(void)
	{
		const int length = byte();
		if (!room(size_t(length)))
			return std::string();
		std::string got(bytes.begin() + long(at), bytes.begin() + long(at) + length);
		at += size_t(length);
		return got;
	}
};

/* A peer's bytes into its colours: version 1, its sets (each its character, colour index and SET_ENTRIES words);
   version 2, the count of its sets and the sets, the count of its custom colours and each (its character, base,
   name and words), then its choice for each character (a name) */
void decode(const std::vector<uint8_t> &bytes, player_colours &into)
{
	into = player_colours();
	if (bytes.empty() || (bytes[0] != 1 && bytes[0] != ENCODED_VERSION))
		return;
	reader in{ bytes };
	if (bytes[0] == 1)
	{
		while (in.at + 2 + 2 * SET_ENTRIES <= bytes.size())
		{
			const int character = in.byte(), colour = in.byte();
			colour_set set;
			in.set(set);
			if (valid_character(character) && colour < COLOURS_INDICES)
				into.book[key(character, colour)] = set;
		}
		return;
	}
	for (int count = in.word(); count > 0 && !in.bad; count--)
	{
		const int character = in.byte(), colour = in.byte();
		colour_set set;
		in.set(set);
		if (!in.bad && valid_character(character) && colour < COLOURS_INDICES)
			into.book[key(character, colour)] = set;
	}
	for (int count = in.word(); count > 0 && !in.bad; count--)
	{
		custom_colour custom;
		const int character = in.byte();
		custom.base = in.byte();
		custom.name = in.name();
		in.set(custom.set);
		if (!in.bad && valid_character(character) && custom.base < COLOURS_INDICES && name_allowed(custom.name))
			into.customs[character].push_back(custom);
	}
	for (int character = 0; character < COLOURS_CHARACTERS && !in.bad; character++)
		into.chosen[character] = in.name();
}

} // namespace

void colours_load(const char *folder)
{
	folder_path = folder ? folder : ".";
	local = player_colours();
	for (int character = 0; character < COLOURS_CHARACTERS; character++)
	{
		read_file(character);
		read_customs(character);
	}
	read_choices();
	side_colours[0] = side_colours[1] = &local;
	side_player[0] = 0;
	side_player[1] = 1;
	video_colour_hook = filter;
}

bool colours_save(int character)
{
	if (!valid_character(character))
		return false;
	bool ok = true;

	/* the buttons' sets */
	bool any = false;
	for (int colour = 0; colour < COLOURS_INDICES; colour++)
	{
		const auto found = local.book.find(key(character, colour));
		any = any || (found != local.book.end() && found->second.any());
	}
	if (!any)
		remove(file_of(character).c_str());
	else if (!make_folder(folder_path + "/palettes"))
		ok = false;
	else if (FILE *out = fopen(file_of(character).c_str(), "w"))
	{
		fprintf(out, "# %s's colours, by the colour index (0-5 the buttons LP MP HP LK MK HK, 6 Start, 7 the held "
			"button,\n# 8-9 the old version's, 10-11 the computer's): each palette's sixteen colours as red, green and "
			"blue hex\n# digits, or --- for the game's own. The colour editor (the title menu's) writes this file.\n",
			names[character]);
		for (int colour = 0; colour < COLOURS_INDICES; colour++)
		{
			const auto found = local.book.find(key(character, colour));
			if (found == local.book.end() || !found->second.any())
				continue;
			fprintf(out, "colour %d\n", colour);
			write_palettes(out, found->second);
		}
		ok = fclose(out) == 0 && ok;
	}
	else
		ok = false;

	/* the custom colours: each its file, and the folder's other files (those removed or renamed) gone */
	std::error_code error;
	std::vector<fs::path> stale;
	for (const fs::directory_entry &each : fs::directory_iterator(fs::path(folder_of(character)), error))
		if (each.path().extension() == ".txt" && custom_index(local, character, each.path().stem().string()) < 0)
			stale.push_back(each.path());
	for (const fs::path &path : stale)
		fs::remove(path, error);
	if (!local.customs[character].empty() && !make_folder(folder_of(character)))
		return false;
	for (const custom_colour &custom : local.customs[character])
	{
		FILE *out = fopen((folder_of(character) + "/" + custom.name + ".txt").c_str(), "w");
		if (!out)
		{
			ok = false;
			continue;
		}
		fprintf(out, "# A custom colour of %s's, made from the colour index below (--- its colours): the colour "
			"editor\n# writes this file; Select held, Left and Right choose it on the character select screen.\n",
			names[character]);
		fprintf(out, "base %d\n", custom.base);
		write_palettes(out, custom.set);
		ok = fclose(out) == 0 && ok;
	}
	if (local.customs[character].empty())
		fs::remove(fs::path(folder_of(character)), error);    /* (only when empty) */
	return write_choices() && ok;
}

void colours_revert(int character)
{
	if (!valid_character(character))
		return;
	for (int colour = 0; colour < COLOURS_INDICES; colour++)
		local.book.erase(key(character, colour));
	read_file(character);
	read_customs(character);
	read_choices();
}

const char *colours_character_name(int character)
{
	return valid_character(character) ? names[character] : "";
}

bool colours_side_slot(int side, int *character, int *colour)
{
	const uint32_t player = RAM_PLAYER(side);
	const int own = ram8(player + PLAYER_CHARACTER);

	*character = ram8(player + PLAYER_AKUMA) ? 16 : own;
	*colour = ram8(player + PLAYER_COLOUR);
	return own < 16 && *colour < COLOURS_INDICES;
}

int colours_slot_base(int character, int slot)
{
	const custom_colour *custom = custom_at(character, slot);
	return custom ? custom->base : slot;
}

int colours_rows(int character, int slot)
{
	const uint16_t *table = static_cast<const uint16_t *>(player_colour_table_data);
	const int colour = colours_slot_base(character, slot);
	uint16_t record[SET_ENTRIES];

	if (!record_of(character, colour, record))
		return 0;
	const int list = int16_t(table[character]) / 2;
	return table[list + int16_t(table[list + colour]) / 2];
}

uint16_t colours_game(int character, int slot, int palette, int entry)
{
	uint16_t record[SET_ENTRIES];

	if (!valid_entry(palette, entry) || !record_of(character, colours_slot_base(character, slot), record))
		return 0;
	return record[palette * COLOURS_ENTRIES + entry];
}

uint16_t colours_get(int character, int slot, int palette, int entry)
{
	if (!valid_character(character) || !valid_entry(palette, entry))
		return COLOURS_KEEP;
	if (slot >= COLOURS_INDICES)
	{
		const custom_colour *custom = custom_at(character, slot);
		return custom ? custom->set.rgb[palette * COLOURS_ENTRIES + entry] : COLOURS_KEEP;
	}
	const auto found = local.book.find(key(character, slot));
	return found == local.book.end() ? COLOURS_KEEP : found->second.rgb[palette * COLOURS_ENTRIES + entry];
}

void colours_set(int character, int slot, int palette, int entry, uint16_t rgb)
{
	if (!valid_character(character) || !valid_entry(palette, entry) || slot < 0)
		return;
	rgb = rgb == COLOURS_KEEP ? COLOURS_KEEP : uint16_t(rgb & 0x0FFF);
	if (slot >= COLOURS_INDICES)
	{
		if (custom_colour *custom = custom_at(character, slot))
			custom->set.rgb[palette * COLOURS_ENTRIES + entry] = rgb;
		return;
	}
	colour_set &set = local.book[key(character, slot)];
	set.rgb[palette * COLOURS_ENTRIES + entry] = rgb;
	if (!set.any())
		local.book.erase(key(character, slot));
}

int colours_custom_count(int character)
{
	return valid_character(character) ? int(local.customs[character].size()) : 0;
}

const char *colours_custom_name(int character, int index)
{
	const custom_colour *custom = custom_at(character, COLOURS_INDICES + index);
	return custom ? custom->name.c_str() : "";
}

int colours_custom_add(int character, int from_slot)
{
	if (!valid_character(character))
		return -1;
	custom_colour custom;
	custom.base = colours_slot_base(character, from_slot);
	for (int palette = 0; palette < COLOURS_PALETTES; palette++)
		for (int entry = 0; entry < COLOURS_ENTRIES; entry++)
			custom.set.rgb[palette * COLOURS_ENTRIES + entry] = colours_get(character, from_slot, palette, entry);
	for (int number = 1;; number++)
	{
		custom.name = "Custom " + std::to_string(number);
		if (custom_index(local, character, custom.name) < 0)
			break;
	}
	local.customs[character].push_back(custom);
	sort_customs(character);
	return custom_index(local, character, custom.name);
}

int colours_custom_rename(int character, int index, const char *name)
{
	custom_colour *custom = custom_at(character, COLOURS_INDICES + index);
	const std::string wanted = name ? name : "";
	if (!custom || !name_allowed(wanted))
		return -1;
	if (wanted == custom->name)
		return index;
	if (custom_index(local, character, wanted) >= 0)
		return -1;
	for (int player = 0; player < 2; player++)
		if (*chosen_of(player, character) == custom->name)
			*chosen_of(player, character) = wanted;
	custom->name = wanted;
	sort_customs(character);
	return custom_index(local, character, wanted);
}

void colours_custom_remove(int character, int index)
{
	custom_colour *custom = custom_at(character, COLOURS_INDICES + index);
	if (!custom)
		return;
	for (int player = 0; player < 2; player++)
		if (*chosen_of(player, character) == custom->name)
			chosen_of(player, character)->clear();
	local.customs[character].erase(local.customs[character].begin() + index);
}

int colours_chosen(int player, int character)
{
	if (!valid_character(character) || player < 0 || player > 1)
		return -1;
	return custom_index(local, character, *chosen_of(player, character));
}

void colours_choose_steps(int player, int character, int steps)
{
	if (!valid_character(character) || player < 0 || player > 1 || !steps)
		return;
	const int count = int(local.customs[character].size());
	int at = custom_index(local, character, *chosen_of(player, character)) + 1;
	at = ((at + steps) % (count + 1) + count + 1) % (count + 1);
	*chosen_of(player, character) = at ? local.customs[character][size_t(at - 1)].name : std::string();
	write_choices();
}

void colours_choice_state(const palette_choice_state *state)
{
	choice_state = state;
}

const palette_choice_state *colours_choice_current(void)
{
	return choice_state;
}

/* The select screen's panel's slot: the side's, but Akuma's while it has him armed on Ryu (akuma_choice.h): the
   picture itself is still Ryu's (colours_side_slot) */
static void panel_slot(int side, int *character, int *colour)
{
	colours_side_slot(side, character, colour);
	if (akuma_choice_armed(side))
		*character = 16;
}

const char *colours_side_custom(int side)
{
	int character, colour;
	if (side < 0 || side > 1)
		return nullptr;
	panel_slot(side, &character, &colour);
	const custom_colour *custom = side_custom(side, character);
	return custom ? custom->name.c_str() : nullptr;
}

bool colours_side_custom_rgb(int side, uint16_t rgb[SET_ENTRIES])
{
	int character, colour;
	uint16_t base[SET_ENTRIES];
	if (side < 0 || side > 1)
		return false;
	panel_slot(side, &character, &colour);
	return side_custom(side, character) && record_of(character, colour, base) && wanted_colours(side, character, colour,
		rgb);
}

int colours_side_custom_count(int side, int character)
{
	if (side < 0 || side > 1 || !valid_character(character))
		return 0;
	return int(side_colours[side]->customs[character].size());
}

std::vector<uint8_t> colours_encode(void)
{
	std::vector<uint8_t> sets, customs, chosen;
	int set_count = 0, custom_count = 0;

	for (int character = 0; character < COLOURS_CHARACTERS; character++)
		put_name(chosen, local.chosen[character]);
	for (const auto &[at, set] : local.book)
	{
		if (!set.any() || sets.size() + 2 + 2 * SET_ENTRIES + chosen.size() + 5 > ENCODED_MOST)
			continue;
		sets.push_back(uint8_t(at / COLOURS_INDICES));
		sets.push_back(uint8_t(at % COLOURS_INDICES));
		put_set(sets, set);
		set_count++;
	}
	/* (the custom colours chosen first, the rest as far as there is room) */
	for (int pass = 0; pass < 2; pass++)
		for (int character = 0; character < COLOURS_CHARACTERS; character++)
			for (const custom_colour &custom : local.customs[character])
			{
				const bool picked = custom.name == local.chosen[character];
				if (picked != (pass == 0)
					|| sets.size() + customs.size() + 3 + custom.name.size() + 2 * SET_ENTRIES + chosen.size() + 5
						> ENCODED_MOST)
					continue;
				customs.push_back(uint8_t(character));
				customs.push_back(uint8_t(custom.base));
				put_name(customs, custom.name);
				put_set(customs, custom.set);
				custom_count++;
			}
	std::vector<uint8_t> bytes;
	bytes.push_back(ENCODED_VERSION);
	put16(bytes, uint16_t(set_count));
	bytes.insert(bytes.end(), sets.begin(), sets.end());
	put16(bytes, uint16_t(custom_count));
	bytes.insert(bytes.end(), customs.begin(), customs.end());
	bytes.insert(bytes.end(), chosen.begin(), chosen.end());
	return bytes;
}

void colours_side_from(int side, const std::vector<uint8_t> *bytes)
{
	if (side < 0 || side > 1)
		return;
	if (!bytes)
	{
		remote[side] = player_colours();
		remote_bytes[side].clear();
	}
	else if (*bytes != remote_bytes[side])
	{
		remote_bytes[side] = *bytes;
		decode(*bytes, remote[side]);
		int customs = 0;
		for (const auto &each : remote[side].customs)
			customs += int(each.size());
		fprintf(stderr, "colours: player %d's colour sets came: %zu, custom colours %d\n", side + 1,
			remote[side].book.size(), customs);
	}
	side_colours[side] = &remote[side];
}

void colours_side_local(int side, int player)
{
	if (side < 0 || side > 1)
		return;
	side_colours[side] = &local;
	side_player[side] = player;
}
