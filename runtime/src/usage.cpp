/**
 *    Name:        usage.cpp
 *    Description: which bytes of the graphics and the samples are read (game/usage.h)
 *    Version:     0.1.0
 *    Created:     29-12-2026
 *    Modified:    29-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "game/usage.h"

#include "game/data.h"

#include <cstdio>
#include <cstring>
#include <vector>

uint8_t *game_usage_graphics;
uint8_t *game_usage_samples;

namespace
{
constexpr char kMagic[6] = { 'U', 'S', 'A', 'G', 'E', '1' };
std::vector<uint8_t> graphics_bits, samples_bits;
}

extern "C" void game_usage_start(void)
{
	graphics_bits.assign(GAME_GRAPHICS_SIZE / 8, 0);
	samples_bits.assign(GAME_SAMPLES_SIZE / 8, 0);
	game_usage_graphics = graphics_bits.data();
	game_usage_samples = samples_bits.data();
}

extern "C" bool game_usage_save(const char *path)
{
	if (!game_usage_graphics)
		return false;
	std::vector<uint8_t> merged(sizeof(kMagic) + graphics_bits.size() + samples_bits.size());
	std::memcpy(merged.data(), kMagic, sizeof(kMagic));
	std::memcpy(merged.data() + sizeof(kMagic), graphics_bits.data(), graphics_bits.size());
	std::memcpy(merged.data() + sizeof(kMagic) + graphics_bits.size(), samples_bits.data(), samples_bits.size());
	/* (another run's marks kept: the file is the union of every run written to it) */
	if (std::FILE *before = std::fopen(path, "rb"))
	{
		std::vector<uint8_t> old(merged.size());
		const bool whole = std::fread(old.data(), 1, old.size(), before) == old.size()
			&& std::memcmp(old.data(), kMagic, sizeof(kMagic)) == 0;
		std::fclose(before);
		if (whole)
			for (size_t at = sizeof(kMagic); at < merged.size(); at++)
				merged[at] |= old[at];
	}
	std::FILE *out = std::fopen(path, "wb");
	if (!out)
		return false;
	const bool ok = std::fwrite(merged.data(), 1, merged.size(), out) == merged.size();
	return std::fclose(out) == 0 && ok;
}
