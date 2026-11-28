/**
 *    Name:        rom_set.c
 *    Description: the player's ROM set into the board's memory (game/data.h), from a .zip or a folder
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    Each of the set's 24 files, and the QSound chip's ROM, is known by its CRC32: in a .zip by its own, whatever its name (stored or
 *    deflated: inflate.c); in a folder by MAME's name, or in the folder's ssf2t.zip. The regions are laid out
 *    after ROM_START( ssf2t ), init_cps2crypt and init_cps2_video in MAME's src/mame/capcom/cps2.cpp
 *    (BSD-3-Clause).
 */
#include "game/data.h"

#include "cps2/crypt.h"
#include "inflate.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ZIP_END             0x06054B50u    /* the end of the central directory */
#define ZIP_ENTRY           0x02014B50u    /* a central directory entry */
#define ZIP_LOCAL           0x04034B50u    /* a local header */
#define ZIP_STORED          0
#define ZIP_DEFLATED        8
#define ZIP_COMMENT_MOST    0xFFFFu
#define SET_ZIP             "ssf2t.zip"    /* MAME's name for the set's .zip */

uint8_t game_program[GAME_PROGRAM_SIZE];
uint8_t game_opcodes[GAME_PROGRAM_SIZE];
uint8_t game_sound[GAME_SOUND_SIZE];
uint8_t game_graphics[GAME_GRAPHICS_SIZE];
uint8_t game_samples[GAME_SAMPLES_SIZE];
uint8_t game_key[GAME_KEY_SIZE];
uint8_t game_qsound_dsp[GAME_QSOUND_DSP_SIZE];

typedef struct
{
	const char *name;
	uint32_t crc, size;
} rom_file;

enum
{
	P03, P04, P05, P06, P07, P08, P09,
	G13, G15, G17, G19, G14, G16, G18, G20, G21, G23, G25, G27,
	S01, S02, Q11, Q12, KEY, DSP, FILES
};

static const rom_file files[FILES] = {
	{ "sfxe.03c", 0x2fa1f396u, 0x080000u },
	{ "sfxe.04a", 0xd0bc29c6u, 0x080000u },
	{ "sfxe.05", 0x65222964u, 0x080000u },
	{ "sfxe.06a", 0x8fe9f531u, 0x080000u },
	{ "sfxe.07", 0x8a7d0cb6u, 0x080000u },
	{ "sfxe.08", 0x74c24062u, 0x080000u },
	{ "sfx.09", 0x642fae3fu, 0x080000u },
	{ "sfx.13m", 0xcf94d275u, 0x200000u },
	{ "sfx.15m", 0x5eb703afu, 0x200000u },
	{ "sfx.17m", 0xffa60e0fu, 0x200000u },
	{ "sfx.19m", 0x34e825c5u, 0x200000u },
	{ "sfx.14m", 0xb7cc32e7u, 0x100000u },
	{ "sfx.16m", 0x8376ad18u, 0x100000u },
	{ "sfx.18m", 0xf5b1b336u, 0x100000u },
	{ "sfx.20m", 0x459d5c6bu, 0x100000u },
	{ "sfx.21m", 0xe32854afu, 0x100000u },
	{ "sfx.23m", 0x760f2927u, 0x100000u },
	{ "sfx.25m", 0x1ee90208u, 0x100000u },
	{ "sfx.27m", 0xf814400fu, 0x100000u },
	{ "sfx.01", 0xb47b8835u, 0x020000u },
	{ "sfx.02", 0x0022633fu, 0x020000u },
	{ "sfx.11m", 0x9bdbd476u, 0x200000u },
	{ "sfx.12m", 0xa05e3aabu, 0x200000u },
	{ "ssf2t.key", 0x524d608eu, 0x000014u },
	{ "dl-1425.bin", 0xd6cf5ef5u, 0x006000u },    /* the QSound chip's (MAME's qsound device) */
};

/* where MAME keeps the QSound chip's ROM: the device's own sets */
static const char *const device_zips[] = { "qsound.zip", "qsound_hle.zip" };

static uint32_t crc32_of(const uint8_t *data, uint32_t size)
{
	static uint32_t table[256];
	uint32_t crc = 0xFFFFFFFFu, index;
	int bit;

	if (table[1] == 0u)
		for (index = 0; index < 256u; index++)
		{
			table[index] = index;
			for (bit = 0; bit < 8; bit++)
				table[index] = (table[index] >> 1) ^ (0xEDB88320u & (0u - (table[index] & 1u)));
		}
	for (index = 0; index < size; index++)
		crc = (crc >> 8) ^ table[(crc ^ data[index]) & 0xFFu];
	return ~crc;
}

static uint32_t little16(const uint8_t *bytes)
{
	return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8;
}

static uint32_t little32(const uint8_t *bytes)
{
	return little16(bytes) | little16(bytes + 2) << 16;
}

/* A whole file into memory (the caller frees it), or NULL */
static uint8_t *read_whole(const char *path, size_t *size)
{
	FILE *input = fopen(path, "rb");
	uint8_t *data = NULL;
	long length;

	if (!input)
		return NULL;
	if (fseek(input, 0, SEEK_END) == 0 && (length = ftell(input)) > 0 && fseek(input, 0, SEEK_SET) == 0
		&& (data = (uint8_t *)malloc((size_t)length)) != NULL && fread(data, 1, (size_t)length, input) != (size_t)length)
	{
		free(data);
		data = NULL;
	}
	fclose(input);
	if (data)
		*size = (size_t)length;
	return data;
}

/* The set's files in the .zip 'zip' ('size' bytes) into 'chips', by their CRC32: 0 when it is no .zip */
static int read_zip(const uint8_t *zip, size_t size, uint8_t **chips)
{
	size_t end, entry, local;
	uint32_t entries, index;
	int file;

	if (size < 22)
		return 0;
	for (end = size - 22;; end--)
	{
		if (little32(zip + end) == ZIP_END)
			break;
		if (end == 0 || size - end > 22 + ZIP_COMMENT_MOST)
			return 0;
	}
	entries = little16(zip + end + 10);
	entry = little32(zip + end + 16);
	for (index = 0; index < entries; index++)
	{
		uint32_t method, crc, packed, unpacked;

		if (entry > size || size - entry < 46 || little32(zip + entry) != ZIP_ENTRY)
			return 0;
		method = little16(zip + entry + 10);
		crc = little32(zip + entry + 16);
		packed = little32(zip + entry + 20);
		unpacked = little32(zip + entry + 24);
		local = little32(zip + entry + 42);
		entry += 46 + little16(zip + entry + 28) + little16(zip + entry + 30) + little16(zip + entry + 32);
		for (file = 0; file < FILES; file++)
			if (!chips[file] && files[file].crc == crc && files[file].size == unpacked)
				break;
		if (file == FILES || local > size || size - local < 30 || little32(zip + local) != ZIP_LOCAL)
			continue;
		local += 30 + little16(zip + local + 26) + little16(zip + local + 28);
		if (local > size || packed > size - local || (method == ZIP_STORED && packed != unpacked)
			|| !(chips[file] = (uint8_t *)malloc(unpacked)))
			continue;    /* (what the entry says does not fit the file) */
		if ((method == ZIP_STORED ? (memcpy(chips[file], zip + local, unpacked), 1)
				: method == ZIP_DEFLATED && inflate_raw(zip + local, packed, chips[file], unpacked))
			&& crc32_of(chips[file], unpacked) == crc)
			continue;
		free(chips[file]);
		chips[file] = NULL;
	}
	return 1;
}

/* The set's files in the folder 'folder' into 'chips', by their MAME names and their CRC32 */
static void read_folder(const char *folder, uint8_t **chips)
{
	char path[1024];
	int file;

	for (file = 0; file < FILES; file++)
	{
		size_t size = 0;

		snprintf(path, sizeof(path), "%s/%s", folder, files[file].name);
		chips[file] = read_whole(path, &size);
		if (chips[file] && (size != files[file].size || crc32_of(chips[file], files[file].size) != files[file].crc))
		{
			free(chips[file]);
			chips[file] = NULL;
		}
	}
}

/* ROM_LOAD16_WORD_SWAP: the file's bytes in pairs, each pair the other way round */
static void load_word_swap(uint8_t *out, const uint8_t *file, uint32_t size)
{
	uint32_t index;

	for (index = 0; index < size; index += 2u)
	{
		out[index] = file[index + 1u];
		out[index + 1u] = file[index];
	}
}

/* ROM_LOAD64_WORD: the file's 16-bit words, one in every 8 bytes from 'out' */
static void load_64_word(uint8_t *out, const uint8_t *file, uint32_t size)
{
	uint32_t word;

	for (word = 0; word < size / 2u; word++)
	{
		out[word * 8u] = file[word * 2u];
		out[word * 8u + 1u] = file[word * 2u + 1u];
	}
}

/* cps2_state::unshuffle: the 64-bit rows of 'rows' rows, the second quarter swapped with the third, in
   halves and again down to pairs */
static void unshuffle(uint8_t *buffer, uint32_t rows)
{
	uint8_t row[8];
	uint32_t index;

	if (rows == 2u)
		return;
	rows /= 2u;
	unshuffle(buffer, rows);
	unshuffle(buffer + rows * 8u, rows);
	for (index = 0; index < rows / 2u; index++)
	{
		memcpy(row, buffer + (rows / 2u + index) * 8u, 8);
		memcpy(buffer + (rows / 2u + index) * 8u, buffer + (rows + index) * 8u, 8);
		memcpy(buffer + (rows + index) * 8u, row, 8);
	}
}

const char *game_rom_set_load(const char *source)
{
	static char problem[96];
	static const int graphics[3][4] = {
		{ G13, G15, G17, G19 }, { G14, G16, G18, G20 }, { G21, G23, G25, G27 } };
	static const uint32_t graphics_at[3] = { 0x000000u, 0x800000u, 0xC00000u };
	uint8_t *chips[FILES] = { NULL };
	size_t size = 0;
	uint8_t *whole = read_whole(source, &size);
	int file, bank, chip;

	if (whole)
	{
		const int zip = read_zip(whole, size, chips);

		free(whole);
		if (!zip)
			return "not a .zip";
	}
	else
	{
		char zip_path[1024];

		read_folder(source, chips);
		/* (a folder that holds the set's .zip, as MAME keeps it) */
		snprintf(zip_path, sizeof(zip_path), "%s/" SET_ZIP, source);
		if ((whole = read_whole(zip_path, &size)) != NULL)
		{
			read_zip(whole, size, chips);
			free(whole);
		}
	}
	if (!chips[DSP])
	{
		/* the QSound chip's ROM in the device's own .zip, in the folder or beside the set's .zip */
		char folder[1024], zip_path[1100];
		const char *slash = strrchr(source, '/');
		size_t index;

		snprintf(folder, sizeof(folder), "%s", source);
		for (index = 0; index < 2 && !chips[DSP]; index++)
		{
			size_t which;

			if (index == 1)
			{
				if (!slash)
					snprintf(folder, sizeof(folder), ".");
				else
					snprintf(folder, sizeof(folder), "%.*s", (int)(slash - source), source);
			}
			for (which = 0; which < sizeof(device_zips) / sizeof(device_zips[0]) && !chips[DSP]; which++)
			{
				snprintf(zip_path, sizeof(zip_path), "%s/%s", folder, device_zips[which]);
				if ((whole = read_whole(zip_path, &size)) != NULL)
				{
					read_zip(whole, size, chips);
					free(whole);
				}
			}
		}
	}
	problem[0] = '\0';
	for (file = 0; file < FILES && !problem[0]; file++)
		if (!chips[file])
			snprintf(problem, sizeof(problem), "no %s (or not this version of it)", files[file].name);
	if (!problem[0])
	{
		cps2_key key;
		uint32_t at;

		memset(game_program, 0, sizeof(game_program));
		for (file = P03; file <= P09; file++)
			load_word_swap(game_program + (uint32_t)(file - P03) * 0x80000u, chips[file], files[file].size);
		memset(game_graphics, 0, sizeof(game_graphics));
		for (bank = 0; bank < 3; bank++)
			for (chip = 0; chip < 4; chip++)
				load_64_word(game_graphics + graphics_at[bank] + (uint32_t)chip * 2u, chips[graphics[bank][chip]],
					files[graphics[bank][chip]].size);
		for (at = 0; at < GAME_GRAPHICS_SIZE; at += 0x200000u)
			unshuffle(game_graphics + at, 0x200000u / 8u);
		memset(game_sound, 0, sizeof(game_sound));
		memcpy(game_sound, chips[S01], 0x8000u);
		memcpy(game_sound + 0x10000u, chips[S01] + 0x8000u, 0x18000u);
		memcpy(game_sound + 0x28000u, chips[S02], 0x20000u);
		load_word_swap(game_samples, chips[Q11], 0x200000u);
		load_word_swap(game_samples + 0x200000u, chips[Q12], 0x200000u);
		memcpy(game_key, chips[KEY], GAME_KEY_SIZE);
		/* ROM_REGION16_LE, ROM_LOAD16_WORD: the file's first 8 KB as they are; ROM_IGNORE the rest */
		memcpy(game_qsound_dsp, chips[DSP], GAME_QSOUND_DSP_SIZE);
		cps2_key_decode(game_key, &key);
		cps2_decrypt(game_program, game_opcodes, GAME_PROGRAM_SIZE / 2u, &key);
	}
	for (file = 0; file < FILES; file++)
		free(chips[file]);
	return problem[0] ? problem : NULL;
}
