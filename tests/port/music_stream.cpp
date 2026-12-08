/**
 *    Name:        music_stream.cpp
 *    Description: unit test of the player's own music files (ports/sdl2/music_stream.h): the folder's files, each
 *                 kind played and played again from its start, and every kind of file that cannot be played failing
 *                 with a reason, never crashing
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    Usage: music_stream DATA_FOLDER (tests/data/music: a 0.3 second 440 Hz tone as Ogg Vorbis stereo at 44100, MP3
 *    mono at 32000, FLAC stereo at 48000 and FLAC 5.1 at 48000). The WAV files and the damaged ones are written here,
 *    into a folder of the test's own.
 */
#include "music_stream.h"

#include "check.h"

#include <SDL.h>

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{

constexpr int kRate = 48000;
std::string g_data;        // the fixtures
std::string g_scratch;     // the test's own files

std::vector<uint8_t> read_file(const std::string &path)
{
	std::ifstream in(path, std::ios::binary);
	return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string write_file(const std::string &name, const std::vector<uint8_t> &bytes)
{
	const std::string path = g_scratch + "/" + name;
	std::ofstream out(path, std::ios::binary);
	out.write(reinterpret_cast<const char *>(bytes.data()), std::streamsize(bytes.size()));
	return path;
}

void put16(std::vector<uint8_t> &into, uint32_t value)
{
	into.push_back(uint8_t(value));
	into.push_back(uint8_t(value >> 8));
}

void put32(std::vector<uint8_t> &into, uint32_t value)
{
	put16(into, value & 0xFFFF);
	put16(into, value >> 16);
}

// a WAV file of a 440 Hz tone: 'channels' at 'rate', 'bits' 8 or 16, 'seconds' long
std::vector<uint8_t> wav_tone(int channels, int rate, int bits, double seconds)
{
	const uint32_t frames = uint32_t(rate * seconds), bytes_per = uint32_t(bits / 8);
	const uint32_t data = frames * uint32_t(channels) * bytes_per;
	std::vector<uint8_t> out = { 'R', 'I', 'F', 'F' };
	put32(out, 36 + data);
	for (char c : std::string("WAVEfmt "))
		out.push_back(uint8_t(c));
	put32(out, 16);
	put16(out, 1);
	put16(out, uint32_t(channels));
	put32(out, uint32_t(rate));
	put32(out, uint32_t(rate * channels) * bytes_per);
	put16(out, uint32_t(channels) * bytes_per);
	put16(out, uint32_t(bits));
	for (char c : std::string("data"))
		out.push_back(uint8_t(c));
	put32(out, data);
	for (uint32_t frame = 0; frame < frames; frame++)
	{
		const double value = std::sin(2.0 * 3.14159265358979 * 440.0 * frame / rate) * 0.5;
		for (int channel = 0; channel < channels; channel++)
		{
			if (bits == 8)
				out.push_back(uint8_t(128 + int(value * 127)));
			else
				put16(out, uint32_t(uint16_t(int16_t(value * 32767))));
		}
	}
	return out;
}

// The stream plays 'seconds' (more than the file: it starts again at its end): its frames all given, sound in
// both sides, about 440 Hz, and no error
void plays(const std::string &path, double seconds = 1.0)
{
	std::string error;
	music_stream *stream = music_open(path, kRate, error);
	CHECK(stream != nullptr);
	if (!stream)
	{
		std::printf("  %s: %s\n", path.c_str(), error.c_str());
		return;
	}
	const size_t frames = size_t(kRate * seconds);
	std::vector<int16_t> samples(frames * 2);
	size_t given = 0;
	while (given < frames)
	{
		const size_t part = std::min<size_t>(512, frames - given);
		CHECK_EQ(music_read(stream, samples.data() + given * 2, part), part);
		given += part;
	}
	CHECK_EQ(std::string(music_error(stream)), std::string(""));
	// sound on both sides, and in the last quarter too (from the file's start again)
	double left = 0, right = 0, last = 0;
	int crossings = 0;
	for (size_t frame = 0; frame < frames; frame++)
	{
		left += std::abs(samples[frame * 2]);
		right += std::abs(samples[frame * 2 + 1]);
		if (frame >= frames * 3 / 4)
			last += std::abs(samples[frame * 2]);
		if (frame > 0 && (samples[frame * 2 - 2] < 0) != (samples[frame * 2] < 0))
			crossings++;
	}
	CHECK(left / double(frames) > 1000);
	CHECK(right / double(frames) > 1000);
	CHECK(last / double(frames / 4) > 1000);
	// (440 Hz is 880 crossings a second; the gaps at the file's ends take a few)
	const double hertz = crossings / 2.0 / seconds;
	CHECK(hertz > 380 && hertz < 470);
	music_restart(stream);
	CHECK_EQ(music_read(stream, samples.data(), 256), size_t(256));
	music_close(stream);
}

// The file cannot be played: no stream, and a reason
void fails(const std::string &path, const char *expected_part = nullptr)
{
	std::string error;
	music_stream *stream = music_open(path, kRate, error);
	CHECK(stream == nullptr);
	CHECK(!error.empty());
	if (expected_part)
		CHECK(error.find(expected_part) != std::string::npos);
	std::printf("  %s: %s\n", std::filesystem::path(path).filename().string().c_str(), error.c_str());
	if (stream)
		music_close(stream);
}

TEST(each_kind_of_file_plays_and_starts_again)
{
	plays(g_data + "/tone.ogg");
	plays(g_data + "/tone.mp3");
	plays(g_data + "/tone.flac");
	plays(g_data + "/tone_51.flac");
	plays(write_file("stereo16.wav", wav_tone(2, 44100, 16, 0.3)));
	plays(write_file("mono8.wav", wav_tone(1, 22050, 8, 0.3)));
	plays(write_file("six.wav", wav_tone(6, 48000, 16, 0.3)));
}

TEST(a_file_is_told_by_what_it_holds_not_its_name)
{
	plays(write_file("ogg named.mp3", read_file(g_data + "/tone.ogg")));
	plays(write_file("FLAC IN CAPITALS.OGG", read_file(g_data + "/tone.flac")));
}

TEST(a_name_beyond_ascii_is_read_on_every_platform)
{
	// (the name as UTF-8, written through a path made from it, as music_files gives names and music_open takes them)
	const std::string name = "Ry\xC5\xAB \xE3\x83\x86\xE3\x83\xBC\xE3\x83\x9E.ogg";
	const std::string folder = g_scratch + "/unicode";
	std::filesystem::create_directories(folder);
	const std::vector<uint8_t> bytes = read_file(g_data + "/tone.ogg");
	std::ofstream(std::filesystem::path(folder) / std::u8string(name.begin(), name.end()), std::ios::binary)
		.write(reinterpret_cast<const char *>(bytes.data()), std::streamsize(bytes.size()));
	const std::vector<std::string> names = music_files(folder);
	CHECK(names.size() == 1 && names[0] == name);
	if (names.size() == 1)
		plays(folder + "/" + names[0]);
}

TEST(files_that_cannot_be_played_say_why)
{
	fails(g_scratch + "/not there.ogg", "not there");
	fails(write_file("empty.ogg", {}), "empty");
	fails(write_file("text.mp3", std::vector<uint8_t>(400, 'x')), "Not a WAV");
	std::vector<uint8_t> ogg = read_file(g_data + "/tone.ogg"), flac = read_file(g_data + "/tone.flac"),
		mp3 = read_file(g_data + "/tone.mp3");
	fails(write_file("ogg cut.ogg", std::vector<uint8_t>(ogg.begin(), ogg.begin() + 60)));
	fails(write_file("ogg page only.ogg", std::vector<uint8_t>(ogg.begin(), ogg.begin() + 4)));
	fails(write_file("flac header only.flac", std::vector<uint8_t>(flac.begin(), flac.begin() + 8)));
	fails(write_file("mp3 header only.mp3", std::vector<uint8_t>(mp3.begin(), mp3.begin() + 4)));
	std::vector<uint8_t> wav = wav_tone(2, 44100, 16, 0.3);
	fails(write_file("wav no data.wav", std::vector<uint8_t>(wav.begin(), wav.begin() + 44)));
	fails(write_file("wav cut.wav", std::vector<uint8_t>(wav.begin(), wav.begin() + 20)));
	std::vector<uint8_t> riff_garbage(200, 0xAB);
	const char riff[] = "RIFF\0\0\0\0WAVE";
	std::copy(riff, riff + 12, riff_garbage.begin());
	fails(write_file("riff garbage.wav", riff_garbage));
}

TEST(a_file_damaged_further_on_plays_what_it_can_and_never_crashes)
{
	// (the Ogg's pages after its first ones garbled: it plays its start, then either starts again or stops with a
	//  reason; it must not crash or give more frames than asked)
	std::vector<uint8_t> ogg = read_file(g_data + "/tone.ogg");
	for (size_t at = ogg.size() / 2; at < ogg.size(); at++)
		ogg[at] = uint8_t(ogg[at] * 31 + 7);
	std::string error;
	music_stream *stream = music_open(write_file("ogg garbled.ogg", ogg), kRate, error);
	if (stream)
	{
		std::vector<int16_t> samples(4096 * 2);
		for (int part = 0; part < 50; part++)
			CHECK(music_read(stream, samples.data(), 4096) <= 4096);
		music_close(stream);
	}
	else
		CHECK(!error.empty());
}

TEST(the_folder_lists_its_music_files_in_order)
{
	const std::string folder = g_scratch + "/folder";
	std::filesystem::create_directories(folder + "/sub.ogg");
	for (const char *name : { "b.ogg", "A.MP3", "c.flac", "d.wav", "notes.txt", ".hidden.ogg", "e.Ogg", "f.opus" })
		std::ofstream(folder + "/" + name) << "x";
	const std::vector<std::string> names = music_files(folder);
	const std::vector<std::string> expected = { "A.MP3", "b.ogg", "c.flac", "d.wav", "e.Ogg" };
	CHECK(names == expected);
	CHECK(music_files(g_scratch + "/no such folder").empty());
}

} // namespace

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		std::fprintf(stderr, "Usage: music_stream DATA_FOLDER\n");
		return 1;
	}
	g_data = argv[1];
	g_scratch = (std::filesystem::temp_directory_path() / "ssf2t_music_stream_test").string();
	std::filesystem::remove_all(g_scratch);
	std::filesystem::create_directories(g_scratch);
	SDL_SetMainReady();
	const int result = check::run_all(1, argv);
	std::filesystem::remove_all(g_scratch);
	return result;
}
