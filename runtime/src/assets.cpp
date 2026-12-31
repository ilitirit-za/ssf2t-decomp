/**
 *    Name:        assets.cpp
 *    Description: the game's data as files extracted from the ROM set, and their loading (game/assets.h)
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "game/assets.h"

#include "game/data.h"
#include "game/table_files.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace
{

constexpr int kVersion = 1;

struct asset
{
	const char *file;
	uint8_t *region;
	size_t size;
};

const asset kAssets[] = {
	{ "program.bin", game_program, GAME_PROGRAM_SIZE },
	{ "fetch.bin", game_opcodes, GAME_PROGRAM_SIZE },
	{ "sound.bin", game_sound, GAME_SOUND_SIZE },
	{ "graphics.bin", game_graphics, GAME_GRAPHICS_SIZE },
	{ "samples.bin", game_samples, GAME_SAMPLES_SIZE },
	{ "qsound.bin", game_qsound_dsp, GAME_QSOUND_DSP_SIZE },
};

uint32_t crc32_of(const uint8_t *data, size_t size)
{
	uint32_t crc = 0xFFFFFFFFu;
	for (size_t at = 0; at < size; at++)
	{
		crc ^= data[at];
		for (int bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
	}
	return ~crc;
}

std::string path_in(const char *folder, const char *file)
{
	std::string path = folder;
	if (!path.empty() && path.back() != '/' && path.back() != '\\')
		path += '/';
	return path + file;
}

std::string problem;
game_table_counts table_counts;
uint32_t variant;

} // namespace

/* The folder the game's data was last loaded from (the stage pack loader looks there too) */
static char g_assets_folder[1024];

extern "C" const char *game_assets_folder(void)
{
	return g_assets_folder;
}

extern "C" const char *game_assets_write(const char *folder)
{
#ifdef _WIN32
	_mkdir(folder);
#else
	mkdir(folder, 0755);
#endif
	std::string manifest = "# ssf2t assets (game/assets.h): FILE SIZE CRC32, from the player's ROM set\nversion " +
		std::to_string(kVersion) + "\n";
	for (const asset &each : kAssets)
	{
		const std::vector<uint8_t> bytes(each.region, each.region + each.size);
		const std::string path = path_in(folder, each.file);
		FILE *out = std::fopen(path.c_str(), "wb");
		if (!out || std::fwrite(bytes.data(), 1, bytes.size(), out) != bytes.size())
		{
			if (out)
				std::fclose(out);
			problem = path + " cannot be written";
			return problem.c_str();
		}
		std::fclose(out);
		char line[96];
		std::snprintf(line, sizeof(line), "%s %zu %08X\n", each.file, bytes.size(), unsigned(crc32_of(bytes.data(), bytes.size())));
		manifest += line;
	}
	FILE *out = std::fopen(path_in(folder, "assets.txt").c_str(), "wb");
	if (!out)
	{
		problem = path_in(folder, "assets.txt") + " cannot be written";
		return problem.c_str();
	}
	std::fputs(manifest.c_str(), out);
	std::fclose(out);
	return nullptr;
}

extern "C" const char *game_assets_load(const char *folder)
{
	std::snprintf(g_assets_folder, sizeof(g_assets_folder), "%s", folder);
	FILE *list = std::fopen(path_in(folder, "assets.txt").c_str(), "rb");
	if (!list)
	{
		problem = "no assets in " + std::string(folder) + " (run ssf2t_extract on the ROM set)";
		return problem.c_str();
	}
	char line[256];
	int version = 0;
	struct listed { std::string file; size_t size; uint32_t crc; };
	std::vector<listed> files;
	while (std::fgets(line, sizeof(line), list))
	{
		char name[128];
		size_t size;
		unsigned crc;
		if (line[0] == '#')
			continue;
		if (std::sscanf(line, "version %d", &version) == 1)
			continue;
		if (std::sscanf(line, "%127s %zu %x", name, &size, &crc) == 3)
			files.push_back({ name, size, crc });
	}
	std::fclose(list);
	if (version != kVersion)
	{
		problem = "the assets in " + std::string(folder) + " are of another version: extract them again";
		return problem.c_str();
	}
	std::memset(game_key, 0, GAME_KEY_SIZE);    // (no key: the program is deciphered already)
	for (const asset &each : kAssets)
	{
		const listed *found = nullptr;
		for (const listed &file : files)
			if (file.file == each.file)
				found = &file;
		const std::string path = path_in(folder, each.file);
		FILE *in = found ? std::fopen(path.c_str(), "rb") : nullptr;
		if (!in || found->size != each.size || std::fread(each.region, 1, each.size, in) != each.size)
		{
			if (in)
				std::fclose(in);
			problem = path + " is missing or not the size it should be: extract the assets again";
			return problem.c_str();
		}
		std::fclose(in);
		if (crc32_of(each.region, each.size) != found->crc)
		{
			problem = path + " is not what was extracted (its CRC-32 differs): extract the assets again";
			return problem.c_str();
		}
	}
	table_counts = {};
	variant = 0u;
	if (const char *wrong = game_table_folder_apply(path_in(folder, "tables").c_str(), game_program, game_opcodes,
			GAME_PROGRAM_SIZE, &table_counts))
	{
		problem = std::string("the tables: ") + wrong;
		return problem.c_str();
	}
	if (table_counts.changed)
		variant = (crc32_of(game_program, GAME_PROGRAM_SIZE) ^ (crc32_of(game_opcodes, GAME_PROGRAM_SIZE) * 31u)) | 1u;
	return nullptr;
}

extern "C" game_table_counts game_assets_tables(void)
{
	return table_counts;
}

extern "C" uint32_t game_assets_variant(void)
{
	return variant;
}
