/**
 *    Name:        music_check.cpp
 *    Description: the custom music integration test's measure (tests/integration/custom_music.cmake): two recordings
 *                 of the window's sound (--record's BASE.pcm, 16-bit stereo at 48000) compared a stretch at a time
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Usage: music_check tone TEST ARCADE    some stretch of TEST has a 1 kHz tone ARCADE has not
 *           music_check silenced TEST ARCADE    some stretch loud in ARCADE is all but silent in TEST
 *           music_check quieter TEST ARCADE    some stretch loud in ARCADE is under 60% as loud in TEST (the music
 *                                              gone, the effects and voices with it kept)
 *    The two are recordings of the same control script's run (the same game, so the same frames, a stretch for a
 *    stretch); a stretch is 100 frames (80500 sample frames). Exits 0 if so, 1 if not, 2 if a file cannot be read.
 */
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

namespace
{

constexpr int kRate = 48000;
constexpr size_t kStretch = 80500;    // sample frames: 100 of the board's frames at 48000

bool load(const char *path, std::vector<int16_t> &into)
{
	std::ifstream in(path, std::ios::binary | std::ios::ate);
	if (!in)
		return false;
	const std::streamsize size = in.tellg();
	in.seekg(0);
	into.resize(size_t(size) / sizeof(int16_t));
	return bool(in.read(reinterpret_cast<char *>(into.data()), std::streamsize(into.size() * sizeof(int16_t))));
}

// the left side's level over the stretch from 'first' (sample frames)
double level(const std::vector<int16_t> &samples, size_t first)
{
	double sum = 0;
	for (size_t frame = first; frame < first + kStretch; frame++)
		sum += double(samples[frame * 2]) * samples[frame * 2];
	return std::sqrt(sum / double(kStretch));
}

// the left side's strength at 'hertz' over the stretch (Goertzel's)
double strength(const std::vector<int16_t> &samples, size_t first, double hertz)
{
	const double k = 2 * std::cos(2 * 3.14159265358979 * hertz / kRate);
	double s1 = 0, s2 = 0;
	for (size_t frame = first; frame < first + kStretch; frame++)
	{
		const double s0 = samples[frame * 2] + k * s1 - s2;
		s2 = s1;
		s1 = s0;
	}
	return std::sqrt(std::fmax(0.0, s1 * s1 + s2 * s2 - k * s1 * s2)) / double(kStretch);
}

} // namespace

int main(int argc, char **argv)
{
	if (argc != 4 || (std::strcmp(argv[1], "tone") != 0 && std::strcmp(argv[1], "silenced") != 0
		&& std::strcmp(argv[1], "quieter") != 0))
	{
		std::fprintf(stderr, "Usage: music_check tone|silenced|quieter TEST ARCADE\n");
		return 2;
	}
	std::vector<int16_t> test, arcade;
	if (!load(argv[2], test) || !load(argv[3], arcade))
	{
		std::fprintf(stderr, "music_check: cannot read %s or %s\n", argv[2], argv[3]);
		return 2;
	}
	const size_t frames = std::min(test.size(), arcade.size()) / 2;
	const bool tone = std::strcmp(argv[1], "tone") == 0, quieter = std::strcmp(argv[1], "quieter") == 0;
	double best_test = 0, best_arcade = 0;
	for (size_t first = 0; first + kStretch <= frames; first += kStretch)
	{
		if (tone)
		{
			const double in_test = strength(test, first, 1000), in_arcade = strength(arcade, first, 1000);
			if (in_test > 500 && in_arcade < 150)
			{
				std::printf("tone: at %zu, %.0f against the arcade's %.0f\n", first / 805, in_test, in_arcade);
				return 0;
			}
			if (in_test - in_arcade > best_test - best_arcade)
			{
				best_test = in_test;
				best_arcade = in_arcade;
			}
		}
		else
		{
			const double in_test = level(test, first), in_arcade = level(arcade, first);
			if (quieter ? in_arcade > 1000 && in_test < in_arcade * 0.6 : in_arcade > 800 && in_test < 50)
			{
				std::printf("%s: at %zu, %.0f against the arcade's %.0f\n", argv[1], first / 805, in_test, in_arcade);
				return 0;
			}
			if (in_arcade - in_test > best_arcade - best_test)
			{
				best_test = in_test;
				best_arcade = in_arcade;
			}
		}
	}
	std::printf("%s: no such stretch (the nearest %.0f against the arcade's %.0f)\n", argv[1], best_test, best_arcade);
	return 1;
}
