/**
 *    Name:        qsf_player.cpp
 *    Description: plays the game's QSound songs. With --song it plays any sound ID in the ROM set
 *                 through the game's own decompiled Z80 sound program and the QSound chip model. With
 *                 --pack it first applies a song pack (a converted pack made by tools/audio_to_qsound.py
 *                 or an extracted original-theme pack) to the loaded sound image, then plays that sound
 *                 ID. Renders to a 48 kHz WAV and/or live audio through SDL2.
 *
 *    Usage: qsf_player --rom DIR | --assets DIR --song ID [--seconds S] [--wav FILE] [--play]
 *           qsf_player --rom DIR | --assets DIR --pack DIR [--seconds S] [--wav FILE] [--play]
 *
 *    Without --wav the player plays through SDL2 (when built with it) and keeps looping until interrupted;
 *    --seconds limits that live playback. When a WAV is written, --seconds defaults to ten seconds for a ROM
 *    song and to a pack's intro plus loop plus two seconds. A pack directory has sequence.bin,
 *    instruments.bin, descriptors.bin, samples.bin, pack.ini and optionally lengths.bin.
 *
 *    license:BSD-3-Clause
 */
#include "csound.h"

#include "cps2/machine.h"
#include "game/assets.h"
#include "game/data.h"
#include "game/frame.h"
#include "sound/board.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#if defined(SSF2T_PLAYER_SDL2) && SSF2T_PLAYER_SDL2
#include <SDL.h>
#endif

namespace
{

constexpr double kQsoundRate = 8000000.0 * 5.0 / 1664.0;    /* the same clock the sound board uses */
constexpr double kOutputRate = 48000.0;
constexpr uint32_t kSoundTable = 0x9006;                     /* Z80 address */
constexpr uint32_t kInstrumentTable = 0x7000;                /* Z80 address */
constexpr uint32_t kSampleTable = 0x8000;                    /* Z80 address, bank 0 */
constexpr uint32_t kInstrumentCount = 256;
constexpr uint32_t kSampleCount = 255;

struct pack_info
{
	std::string title;
	uint32_t sound_id = 0;
	uint32_t sequence_linear = 0;
	uint32_t instrument_base = 0;
	uint32_t sample_base = 0;
	uint32_t instrument_count = 0;   /* defaults to chunk_count, the sample record count */
	uint32_t chunk_count = 0;
	uint32_t chunk_samples = 0;
	uint32_t intro_chunks = 0;
	uint32_t intro_samples = 0;
	double intro_seconds = 0;
	double loop_seconds = 0;
	bool original = false;           /* original ROM samples: packed records, no guard bytes */
};

uint64_t g_cycles = 0;

void fail(const std::string &message)
{
	std::fprintf(stderr, "qsf_player: %s\n", message.c_str());
	std::exit(1);
}

void usage()
{
	std::fprintf(stderr,
		"usage: qsf_player --rom DIR | --assets DIR\n"
		"                  --song ID | --pack DIR\n"
		"                  [--seconds S] [--wav FILE] [--play]\n"
		"\n"
		"Plays a QSound song through the game's own Z80 sound program and QSound chip model.\n"
		"\n"
		"  --rom DIR       the game's ROM set folder\n"
		"  --assets DIR    an extracted assets folder (sound.bin and the other files)\n"
		"  --song ID       a sound ID from the ROM set (the stage themes are IDs 1..16)\n"
		"  --pack DIR      a converted or original-theme song pack; it is applied in memory\n"
		"  --seconds S     how much to render or play; live playback loops until interrupted without it\n"
		"  --wav FILE      write 48 kHz, 16-bit stereo PCM to FILE (default: 10 s, or the pack's intro plus loop plus 2)\n"
		"  --play          play through SDL2 (the default when --wav is absent)\n");
}

std::vector<uint8_t> read_file(const std::string &path)
{
	std::ifstream in(path, std::ios::binary | std::ios::ate);
	if (!in)
		fail("cannot read " + path);
	const std::streamsize size = in.tellg();
	in.seekg(0);
	std::vector<uint8_t> bytes(static_cast<size_t>(size));
	if (!in.read(reinterpret_cast<char *>(bytes.data()), size))
		fail("cannot read " + path);
	return bytes;
}

std::map<std::string, std::string> read_ini(const std::string &path)
{
	std::ifstream in(path);
	if (!in)
		fail("cannot read " + path);
	std::map<std::string, std::string> values;
	std::string line;
	while (std::getline(in, line))
	{
		const size_t equals = line.find('=');
		if (equals == std::string::npos)
			continue;
		std::string key = line.substr(0, equals), value = line.substr(equals + 1);
		auto trim = [](std::string &text) {
			const size_t first = text.find_first_not_of(" \t\r\n");
			const size_t last = text.find_last_not_of(" \t\r\n");
			text = first == std::string::npos ? std::string() : text.substr(first, last - first + 1);
		};
		trim(key);
		trim(value);
		if (!key.empty() && !value.empty())
			values[key] = value;
	}
	return values;
}

uint32_t record_uint(const std::map<std::string, std::string> &values, const char *key, uint32_t fallback,
	bool required)
{
	const auto found = values.find(key);
	if (found == values.end())
	{
		if (required)
			fail(std::string("the pack has no ") + key);
		return fallback;
	}
	try
	{
		const unsigned long long value = std::stoull(found->second, nullptr, 0);
		if (value > 0xFFFFFFFFull)
			throw std::out_of_range("too large");
		return static_cast<uint32_t>(value);
	}
	catch (const std::exception &)
	{
		fail(std::string("the pack's ") + key + " is not a number: " + found->second);
		return fallback;
	}
}

double record_double(const std::map<std::string, std::string> &values, const char *key, double fallback)
{
	const auto found = values.find(key);
	if (found == values.end())
		return fallback;
	try
	{
		return std::stod(found->second);
	}
	catch (const std::exception &)
	{
		fail(std::string("the pack's ") + key + " is not a number: " + found->second);
		return fallback;
	}
}

uint8_t sound_rom_bank0(uint16_t address)
{
	return game_sound[0x10000u + (address - 0x8000u)];
}

uint32_t sound_header_for(uint32_t sound_id)
{
	const uint32_t count = (uint32_t(sound_rom_bank0(0x9000)) << 8) | sound_rom_bank0(0x9001);
	if (count == 0)
		fail("the sound ROM says it has no sound IDs");
	const uint32_t index = sound_id % count;
	const uint16_t entry = uint16_t(kSoundTable + index * 4u);
	const uint32_t page = sound_rom_bank0(entry);
	const uint32_t offset = (uint32_t(sound_rom_bank0(uint16_t(entry + 1))) << 8) | sound_rom_bank0(uint16_t(entry + 2));
	const int64_t position = 0x10000 + int64_t(page) * 0x10000 + offset - 0x8000;
	if (position < 0x10000 || position + 0x40 > std::streamsize(GAME_SOUND_SIZE))
		fail("the sound table points outside the sound ROM");
	return static_cast<uint32_t>(position);
}

void apply_pack(const std::string &folder, pack_info &info)
{
	const std::string root = folder + "/";
	const auto values = read_ini(root + "pack.ini");
	const auto title = values.find("title");
	if (title != values.end())
		info.title = title->second;
	info.sound_id = record_uint(values, "sound_id", 0, true);
	info.sequence_linear = record_uint(values, "sequence_linear", 0, true);
	info.instrument_base = record_uint(values, "instrument_base", 0, false);
	info.sample_base = record_uint(values, "sample_base", 0, false);
	info.chunk_count = record_uint(values, "chunk_count", 0, true);
	info.instrument_count = record_uint(values, "instrument_count", info.chunk_count, false);
	info.chunk_samples = record_uint(values, "chunk_samples", 0, true);
	info.intro_chunks = record_uint(values, "intro_chunks", 0, false);
	info.intro_samples = record_uint(values, "intro_samples", 0, false);
	info.intro_seconds = record_double(values, "intro_seconds", 0);
	info.loop_seconds = record_double(values, "loop_seconds", 0);
	info.original = record_uint(values, "original", 0, false) != 0;
	if (info.chunk_count == 0 || info.chunk_samples == 0 || info.chunk_samples > 0x8000)
		fail("the pack's chunk count or size is not usable");
	if (info.instrument_count == 0)
		fail("the pack's instrument count is not usable");
	if (info.intro_chunks >= info.chunk_count)
		fail("the pack's intro chunk count is not usable");
	/* (in 64 bits: a pack's numbers can be large enough for the sum to wrap round to a small one) */
	if (uint64_t(info.instrument_base) + info.instrument_count > kInstrumentCount)
		fail("the pack's instruments run past the instrument table");
	if (uint64_t(info.sample_base) + info.chunk_count > kSampleCount)
		fail("the pack's samples run past the sample table");

	/* Newer packs give each record its own length; older packs have one intro length and fixed loop chunks. */
	std::vector<uint32_t> record_lengths;
	bool has_lengths = false;
	std::ifstream lengths_file(root + "lengths.bin", std::ios::binary | std::ios::ate);
	if (lengths_file)
	{
		const std::streamsize size = lengths_file.tellg();
		if (size != std::streamsize(info.chunk_count) * 4)
			fail("the pack's lengths file is the wrong size");
		lengths_file.seekg(0);
		std::vector<uint8_t> bytes(static_cast<size_t>(size));
		if (!lengths_file.read(reinterpret_cast<char *>(bytes.data()), size))
			fail("cannot read " + root + "lengths.bin");
		record_lengths.resize(info.chunk_count);
		for (uint32_t index = 0; index < info.chunk_count; index++)
		{
			const uint32_t length = uint32_t(bytes[index * 4u]) | uint32_t(bytes[index * 4u + 1u]) << 8
				| uint32_t(bytes[index * 4u + 2u]) << 16 | uint32_t(bytes[index * 4u + 3u]) << 24;
			if (length == 0 || length > info.chunk_samples)
				fail("the pack's lengths file has a length outside its record");
			record_lengths[index] = length;
		}
		has_lengths = true;
	}
	else
	{
		if (info.original)
			fail("this original pack has no lengths.bin");
		if (info.intro_chunks > 1)
			fail("this pack has more than one intro record but no lengths.bin");
		if (info.intro_chunks && (info.intro_samples == 0 || info.intro_samples > info.chunk_samples))
			fail("the pack's intro sample length is not usable");
	}

	const auto sequence = read_file(root + "sequence.bin");
	const auto instruments = read_file(root + "instruments.bin");
	const auto descriptors = read_file(root + "descriptors.bin");
	const auto samples = read_file(root + "samples.bin");
	if (instruments.size() != size_t(info.instrument_count) * 8u
		|| descriptors.size() != size_t(info.chunk_count) * 8u)
		fail("the pack's instrument or sample descriptor file is the wrong size");
	if (info.original)
	{
		size_t total = 0;
		for (const uint32_t length : record_lengths)
			total += length;
		if (samples.size() != total)
			fail("the original pack's sample file is the wrong size");
	}
	else if (samples.size() != size_t(info.chunk_count) * info.chunk_samples)
		fail("the pack's sample file is the wrong size");
	if (uint64_t(info.sequence_linear) + sequence.size() > GAME_SOUND_SIZE)
		fail("the pack's sequence does not fit in the sound ROM");
	if (info.sequence_linear != sound_header_for(info.sound_id))
		fail("the pack was built for a different sound ROM or sound ID");

	std::memcpy(game_sound + info.sequence_linear, sequence.data(), sequence.size());
	std::memcpy(game_sound + kInstrumentTable + info.instrument_base * 8u, instruments.data(), instruments.size());

	const uint32_t table = 0x10000u + kSampleTable - 0x8000u;    /* game_sound offset, bank 0 */
	std::memcpy(game_sound + table + info.sample_base * 8u, descriptors.data(), descriptors.size());

	size_t tight_offset = 0;
	for (uint32_t index = 0; index < info.chunk_count; index++)
	{
		const uint8_t *descriptor = descriptors.data() + index * 8u;
		const uint32_t bank = descriptor[0];
		const uint32_t start = uint32_t(descriptor[1]) | uint32_t(descriptor[2]) << 8;
		const uint32_t end = uint32_t(descriptor[5]) | uint32_t(descriptor[6]) << 8;
		const uint32_t expected = has_lengths ? record_lengths[index]
			: (index < info.intro_chunks ? info.intro_samples : info.chunk_samples);
		if (bank >= 64u || end > 0x10000u || end - start != expected)
			fail("the pack's sample descriptor does not match its chunk");
		uint8_t *destination = game_samples + bank * 0x10000u + start;
		if (info.original)
		{
			std::memcpy(destination, samples.data() + tight_offset, expected);
			tight_offset += expected;
			continue;    /* the original samples use their own loops; no guard byte */
		}
		const uint8_t *source = samples.data() + size_t(index) * info.chunk_samples;
		/* (the record alone, which the descriptor was checked for: its padding could run past the sample ROM) */
		std::memcpy(destination, source, expected);
		/* Hold the next sample's first value for the sub-sample gap before the retrigger. */
		uint32_t next = index + 1u;
		if (next >= info.chunk_count)
			next = info.intro_chunks;    /* the first loop record, or record 0 when there is no intro */
		game_samples[bank * 0x10000u + end] = samples[size_t(next) * info.chunk_samples];
	}
}

void board_release()
{
	cps2_write16(0x804040u, 0x0008u, 0xFFFFu);
}

void run_frames(int count, std::vector<int16_t> *capture)
{
	for (int frame = 0; frame < count; frame++)
	{
		g_cycles += CPS2_FRAME_CYCLES;
		cps2_board.cycles = g_cycles;
		cs_end_frame(g_cycles);
		size_t samples = 0;
		const int16_t *mix = cs_frame_mix(&samples);
		if (capture && samples)
			capture->insert(capture->end(), mix, mix + samples);
	}
}

void post_sound(uint16_t sound_id)
{
	if ((sound_id >> 8) == 0xFFu)
		fail("sound IDs FF00..FFFF are control commands; give a normal sound ID");
	uint8_t *shared = &cps2_board.qsound_ram[0][0];
	std::memset(shared, 0, 0x10);
	shared[0] = uint8_t(sound_id >> 8);
	shared[1] = uint8_t(sound_id);
	shared[0x0F] = 0;    /* command waiting: the Z80 takes the 16-byte block at C000 */
}

std::vector<int16_t> render(double seconds)
{
	const size_t wanted = size_t(std::llround(seconds * kQsoundRate));
	std::vector<int16_t> samples;
	samples.reserve(wanted * 2u);
	while (samples.size() / 2u < wanted)
		run_frames(1, &samples);
	samples.resize(wanted * 2u);
	return samples;
}

std::vector<int16_t> resample_48k(const std::vector<int16_t> &samples)
{
	const size_t in_frames = samples.size() / 2u;
	if (in_frames < 2u)
		return samples;
	const size_t out_frames = size_t(std::llround(double(in_frames) * kOutputRate / kQsoundRate));
	std::vector<int16_t> out(out_frames * 2u);
	for (size_t frame = 0; frame < out_frames; frame++)
	{
		const double position = double(frame) * kQsoundRate / kOutputRate;
		size_t first = size_t(position);
		if (first + 1u >= in_frames)
			first = in_frames - 2u;
		const double fraction = std::clamp(position - double(first), 0.0, 1.0);
		for (int channel = 0; channel < 2; channel++)
		{
			const double a = samples[first * 2u + channel];
			const double b = samples[(first + 1u) * 2u + channel];
			out[frame * 2u + channel] = int16_t(std::llround(a + (b - a) * fraction));
		}
	}
	return out;
}

void write_u16(std::ofstream &out, uint16_t value)
{
	const uint8_t bytes[2] = { uint8_t(value), uint8_t(value >> 8) };
	out.write(reinterpret_cast<const char *>(bytes), 2);
}

void write_u32(std::ofstream &out, uint32_t value)
{
	const uint8_t bytes[4] = { uint8_t(value), uint8_t(value >> 8), uint8_t(value >> 16), uint8_t(value >> 24) };
	out.write(reinterpret_cast<const char *>(bytes), 4);
}

void write_wav(const std::string &path, const std::vector<int16_t> &samples)
{
	std::ofstream out(path, std::ios::binary);
	if (!out)
		fail("cannot write " + path);
	const uint64_t data_bytes = uint64_t(samples.size()) * 2u;
	if (data_bytes > 0xFFFFFF00ull)
		fail("the WAV is too large for a 32-bit RIFF size");
	out.write("RIFF", 4);
	write_u32(out, uint32_t(36u + data_bytes));
	out.write("WAVEfmt ", 8);
	write_u32(out, 16);
	write_u16(out, 1);                 /* PCM */
	write_u16(out, 2);                 /* channels */
	write_u32(out, uint32_t(kOutputRate));
	write_u32(out, uint32_t(kOutputRate) * 4u);    /* byte rate */
	write_u16(out, 4);                 /* block align */
	write_u16(out, 16);                /* bits */
	out.write("data", 4);
	write_u32(out, uint32_t(data_bytes));
	out.write(reinterpret_cast<const char *>(samples.data()), std::streamsize(data_bytes));
	if (!out)
		fail("cannot write " + path);
}

void play_sdl(const std::vector<int16_t> &samples)
{
#if defined(SSF2T_PLAYER_SDL2) && SSF2T_PLAYER_SDL2
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");    /* Ctrl+C and timeout(1) end the wait loops */
	if (SDL_Init(SDL_INIT_AUDIO) != 0)
		fail(std::string("SDL cannot start its audio: ") + SDL_GetError());
	SDL_AudioSpec wanted;
	SDL_zero(wanted);
	wanted.freq = int(kOutputRate);
	wanted.format = AUDIO_S16SYS;
	wanted.channels = 2;
	wanted.samples = 2048;
	SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &wanted, nullptr, 0);
	if (!device)
	{
		const std::string error = SDL_GetError();
		SDL_Quit();
		fail(std::string("no audio device: ") + error);
	}
	SDL_PauseAudioDevice(device, 0);
	const size_t total = samples.size() * sizeof(int16_t);
	const size_t burst = size_t(kOutputRate) * 2u * sizeof(int16_t);    /* one second */
	size_t offset = 0;
	while (offset < total)
	{
		if (SDL_GetQueuedAudioSize(device) < burst * 4u)
		{
			const size_t take = std::min(burst, total - offset);
			if (SDL_QueueAudio(device, reinterpret_cast<const uint8_t *>(samples.data()) + offset,
				Uint32(take)) != 0)
			{
				const std::string error = SDL_GetError();
				SDL_CloseAudioDevice(device);
				SDL_Quit();
				fail(std::string("SDL cannot queue audio: ") + error);
			}
			offset += take;
		}
		else
			SDL_Delay(50);
	}
	while (SDL_GetQueuedAudioSize(device) > 0)
		SDL_Delay(50);
	SDL_CloseAudioDevice(device);
	SDL_Quit();
#else
	(void)samples;
	fail("this build has no SDL2; use --wav FILE instead");
#endif
}

void play_sdl_loop()
{
#if defined(SSF2T_PLAYER_SDL2) && SSF2T_PLAYER_SDL2
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");    /* Ctrl+C and timeout(1) end the wait loops */
	if (SDL_Init(SDL_INIT_AUDIO) != 0)
		fail(std::string("SDL cannot start its audio: ") + SDL_GetError());
	SDL_AudioSpec wanted;
	SDL_zero(wanted);
	wanted.freq = int(kOutputRate);
	wanted.format = AUDIO_S16SYS;
	wanted.channels = 2;
	wanted.samples = 2048;
	SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &wanted, nullptr, 0);
	if (!device)
	{
		const std::string error = SDL_GetError();
		SDL_Quit();
		fail(std::string("no audio device: ") + error);
	}
	SDL_AudioStream *stream = SDL_NewAudioStream(AUDIO_S16SYS, 2, int(std::lround(kQsoundRate)),
		AUDIO_S16SYS, 2, int(kOutputRate));
	if (!stream)
	{
		const std::string error = SDL_GetError();
		SDL_CloseAudioDevice(device);
		SDL_Quit();
		fail(std::string("SDL cannot convert the audio rate: ") + error);
	}
	SDL_PauseAudioDevice(device, 0);
	std::vector<int16_t> native, converted;
	const Uint32 low_water = Uint32(kOutputRate) * 2u * 2u * 4u;    /* queue less than four seconds */
	for (;;)
	{
		if (SDL_GetQueuedAudioSize(device) < low_water)
		{
			native.clear();
			run_frames(60, &native);    /* a little over a second of QSound output */
			if (SDL_AudioStreamPut(stream, native.data(), int(native.size() * sizeof(int16_t))) != 0)
			{
				const std::string error = SDL_GetError();
				SDL_FreeAudioStream(stream);
				SDL_CloseAudioDevice(device);
				SDL_Quit();
				fail(std::string("SDL cannot convert queued audio: ") + error);
			}
			const int available = SDL_AudioStreamAvailable(stream);
			if (available > 0)
			{
				converted.resize(size_t(available) / sizeof(int16_t));
				const int got = SDL_AudioStreamGet(stream, converted.data(), available);
				if (got > 0 && SDL_QueueAudio(device, converted.data(), Uint32(got)) != 0)
				{
					const std::string error = SDL_GetError();
					SDL_FreeAudioStream(stream);
					SDL_CloseAudioDevice(device);
					SDL_Quit();
					fail(std::string("SDL cannot queue audio: ") + error);
				}
			}
		}
		else
			SDL_Delay(50);
	}
#else
	fail("this build has no SDL2; use --wav FILE instead");
#endif
}

} // namespace

int main(int argc, char **argv)
{
	std::string rom, assets, pack, wav;
	uint32_t song = 0;
	bool have_song = false, play = false, seconds_given = false;
	double seconds = 0;

	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		const bool has_value = index + 1 < argc;
		if (argument == "--rom" && has_value)
			rom = argv[++index];
		else if (argument == "--assets" && has_value)
			assets = argv[++index];
		else if (argument == "--song" && has_value)
		{
			try
			{
				const unsigned long value = std::stoul(argv[++index], nullptr, 0);
				if (value > 0xFFFFul)
					throw std::out_of_range("too large");
				song = uint32_t(value);
				have_song = true;
			}
			catch (const std::exception &)
			{
				fail(std::string("not a sound ID: ") + argv[index]);
			}
		}
		else if (argument == "--pack" && has_value)
			pack = argv[++index];
		else if (argument == "--seconds" && has_value)
		{
			try
			{
				seconds = std::stod(argv[++index]);
			}
			catch (const std::exception &)
			{
				fail(std::string("not a number of seconds: ") + argv[index]);
			}
			if (!(seconds > 0))
				fail("--seconds must be greater than zero");
			seconds_given = true;
		}
		else if (argument == "--wav" && has_value)
			wav = argv[++index];
		else if (argument == "--play")
			play = true;
		else if (argument == "--help" || argument == "-h")
		{
			usage();
			return 0;
		}
		else
		{
			usage();
			return 1;
		}
	}

	if (rom.empty() == assets.empty())
	{
		usage();
		return 1;
	}
	if (have_song == !pack.empty())
	{
		usage();
		return 1;
	}
	if (!play && wav.empty())
		play = true;

	const char *problem = rom.empty() ? game_assets_load(assets.c_str()) : game_rom_set_load(rom.c_str());
	if (problem)
		fail(std::string(rom.empty() ? "the assets cannot be read: " : "the ROM set cannot be read: ") + problem);

	pack_info info;
	if (!pack.empty())
		apply_pack(pack, info);
	else
	{
		info.sound_id = song;
		info.title = "sound " + std::to_string(song);
	}

	const bool finite = seconds_given || !wav.empty();
	if (!seconds_given)
		seconds = pack.empty() ? 10.0
			: (info.loop_seconds > 0 ? info.intro_seconds + info.loop_seconds + 2.0 : 10.0);

	cps2_board.eeprom_instant = true;
	cps2_reset();
	sound_board_choose(SOUND_SEQUENCER);
	cs_attach();
	cps2_board.qsound_ram[0][0xFFD] = 0x88;    /* game_ready */
	cps2_board.qsound_ram[0][0xFFE] = 0xFF;    /* stereo */
	cps2_board.qsound_ram[0][0x00F] = 0xFF;    /* no command waiting */
	board_release();
	run_frames(10, nullptr);                   /* settle and start the sound program */
	cps2_board.qsound_ram[0][0xFFF] = 0xFF;    /* the 68000's answer to the handshake */
	run_frames(2, nullptr);
	post_sound(uint16_t(info.sound_id));

	std::printf("%s\n", info.title.c_str());
	if (!pack.empty() && info.loop_seconds > 0)
	{
		if (info.original)
			std::printf("original QSound sequence; loop about %.3f s\n", info.loop_seconds);
		else
			std::printf("intro %.3f s, then loop %.3f s\n", info.intro_seconds, info.loop_seconds);
	}
	if (!finite)
	{
		std::printf("sound ID %u, playing (loops until interrupted; Ctrl+C to stop)\n", info.sound_id);
		std::fflush(stdout);
		play_sdl_loop();
		return 0;
	}

	std::vector<int16_t> samples = render(seconds);
	const std::vector<int16_t> output = resample_48k(samples);
	std::printf("sound ID %u, rendered %.3f s, 48 kHz stereo\n", info.sound_id, seconds);
	if (!wav.empty())
	{
		write_wav(wav, output);
		std::printf("wrote %s\n", wav.c_str());
	}
	if (play)
		play_sdl(output);
	return 0;
}
