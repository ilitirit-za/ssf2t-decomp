/**
 *    Name:        music_stream.cpp
 *    Description: the player's own music files: the ones in a folder, and one played as 16-bit stereo at a rate
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    A file's bytes are read whole by SDL (its names are UTF-8 on every platform), then told apart by their first
 *    bytes: "RIFF....WAVE" WAV, "OggS" Ogg (Vorbis), "fLaC" FLAC, an ID3 tag or an MPEG audio frame's sync MP3. Its
 *    decoder gives 16-bit frames of its own channels at its own rate; they are taken to stereo here (mono on both
 *    sides; more channels averaged, the even ones to the left and the odd to the right) and SDL's audio stream takes
 *    them to the rate wanted. At its end the decoder goes back to its start; one that gives nothing from its start
 *    has failed.
 */
#include "music_stream.h"

#include <SDL.h>

#define STB_VORBIS_HEADER_ONLY
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "third_party/stb_vorbis.c"
#define DR_MP3_NO_STDIO
#include "third_party/dr_mp3.h"
#define DR_FLAC_NO_STDIO
#include "third_party/dr_flac.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <memory>

namespace
{

constexpr size_t kChunk = 1024;    // frames decoded at a time

// A file's decoder: its own channels and rate, 16-bit frames
struct decoder
{
	int channels = 0, rate = 0;
	virtual ~decoder() = default;
	// up to 'frames' frames into 'into' ('frames' x channels samples): the frames given, 0 at the end (or failing)
	virtual size_t read(int16_t *into, size_t frames) = 0;
	virtual bool rewind() = 0;
};

struct wav_decoder : decoder
{
	std::vector<int16_t> samples;
	size_t at = 0;
	size_t read(int16_t *into, size_t frames) override
	{
		const size_t total = samples.size() / size_t(channels);
		const size_t given = std::min(frames, total - at);
		std::memcpy(into, samples.data() + at * size_t(channels), given * size_t(channels) * sizeof(int16_t));
		at += given;
		return given;
	}
	bool rewind() override
	{
		at = 0;
		return true;
	}
};

struct vorbis_decoder : decoder
{
	stb_vorbis *vorbis = nullptr;
	~vorbis_decoder() override
	{
		if (vorbis)
			stb_vorbis_close(vorbis);
	}
	size_t read(int16_t *into, size_t frames) override
	{
		const int given = stb_vorbis_get_samples_short_interleaved(vorbis, channels, into, int(frames) * channels);
		return given > 0 ? size_t(given) : 0;
	}
	bool rewind() override { return stb_vorbis_seek_start(vorbis) != 0; }
};

struct mp3_decoder : decoder
{
	drmp3 mp3{};
	bool open = false;
	~mp3_decoder() override
	{
		if (open)
			drmp3_uninit(&mp3);
	}
	size_t read(int16_t *into, size_t frames) override { return size_t(drmp3_read_pcm_frames_s16(&mp3, frames, into)); }
	bool rewind() override { return drmp3_seek_to_pcm_frame(&mp3, 0) != 0; }
};

struct flac_decoder : decoder
{
	drflac *flac = nullptr;
	~flac_decoder() override
	{
		if (flac)
			drflac_close(flac);
	}
	size_t read(int16_t *into, size_t frames) override { return size_t(drflac_read_pcm_frames_s16(flac, frames, into)); }
	bool rewind() override { return drflac_seek_to_pcm_frame(flac, 0) != 0; }
};

bool starts_with(const std::vector<uint8_t> &bytes, size_t at, const char *text)
{
	const size_t length = std::strlen(text);
	return bytes.size() >= at + length && std::memcmp(bytes.data() + at, text, length) == 0;
}

// an MPEG audio frame's header at the start: 11 bits of sync, a layer, a bit rate and a sample rate that are not
// the reserved ones
bool mpeg_frame(const std::vector<uint8_t> &bytes)
{
	if (bytes.size() < 4 || bytes[0] != 0xFF || (bytes[1] & 0xE0) != 0xE0)
		return false;
	const int version = (bytes[1] >> 3) & 3, layer = (bytes[1] >> 1) & 3, bitrate = bytes[2] >> 4,
		sample_rate = (bytes[2] >> 2) & 3;
	return version != 1 && layer != 0 && bitrate != 15 && sample_rate != 3;
}

std::unique_ptr<decoder> open_wav(const std::vector<uint8_t> &bytes, std::string &error)
{
	SDL_AudioSpec spec;
	Uint8 *buffer = nullptr;
	Uint32 length = 0;
	SDL_RWops *from = SDL_RWFromConstMem(bytes.data(), int(bytes.size()));
	if (!from || !SDL_LoadWAV_RW(from, 1, &spec, &buffer, &length))
	{
		error = std::string("Cannot read the WAV file (") + SDL_GetError() + ")";
		return nullptr;
	}
	// (to 16-bit samples of its own channels and rate)
	SDL_AudioCVT convert;
	if (spec.channels == 0 || SDL_BuildAudioCVT(&convert, spec.format, spec.channels, spec.freq, AUDIO_S16SYS,
		spec.channels, spec.freq) < 0)
	{
		SDL_FreeWAV(buffer);
		error = "The WAV file's samples are of a kind that cannot be played";
		return nullptr;
	}
	auto made = std::make_unique<wav_decoder>();
	made->channels = spec.channels;
	made->rate = spec.freq;
	std::vector<Uint8> work(size_t(length) * size_t(convert.len_mult > 0 ? convert.len_mult : 1));
	std::memcpy(work.data(), buffer, length);
	SDL_FreeWAV(buffer);
	convert.buf = work.data();
	convert.len = int(length);
	if (convert.needed && SDL_ConvertAudio(&convert) < 0)
	{
		error = "The WAV file's samples cannot be converted";
		return nullptr;
	}
	const size_t bytes_out = convert.needed ? size_t(convert.len_cvt) : size_t(length);
	made->samples.resize(bytes_out / sizeof(int16_t) / size_t(spec.channels) * size_t(spec.channels));
	std::memcpy(made->samples.data(), work.data(), made->samples.size() * sizeof(int16_t));
	return made;
}

std::unique_ptr<decoder> open_vorbis(const std::vector<uint8_t> &bytes, std::string &error)
{
	int failure = 0;
	stb_vorbis *vorbis = stb_vorbis_open_memory(bytes.data(), int(bytes.size()), &failure, nullptr);
	if (!vorbis)
	{
		error = failure == VORBIS_invalid_first_page || failure == VORBIS_invalid_stream ? "Not an Ogg Vorbis file"
			: failure == VORBIS_unexpected_eof ? "The Ogg Vorbis file is cut short" : "The Ogg Vorbis file is damaged";
		return nullptr;
	}
	auto made = std::make_unique<vorbis_decoder>();
	made->vorbis = vorbis;
	const stb_vorbis_info info = stb_vorbis_get_info(vorbis);
	made->channels = info.channels;
	made->rate = int(info.sample_rate);
	return made;
}

std::unique_ptr<decoder> open_mp3(const std::vector<uint8_t> &bytes, std::string &error)
{
	auto made = std::make_unique<mp3_decoder>();
	if (!drmp3_init_memory(&made->mp3, bytes.data(), bytes.size(), nullptr))
	{
		error = "The MP3 file is damaged";
		return nullptr;
	}
	made->open = true;
	made->channels = int(made->mp3.channels);
	made->rate = int(made->mp3.sampleRate);
	return made;
}

std::unique_ptr<decoder> open_flac(const std::vector<uint8_t> &bytes, std::string &error)
{
	drflac *flac = drflac_open_memory(bytes.data(), bytes.size(), nullptr);
	if (!flac)
	{
		error = "The FLAC file is damaged";
		return nullptr;
	}
	auto made = std::make_unique<flac_decoder>();
	made->flac = flac;
	made->channels = int(flac->channels);
	made->rate = int(flac->sampleRate);
	return made;
}

std::string lower(std::string text)
{
	for (char &c : text)
		c = char(std::tolower((unsigned char)c));
	return text;
}

} // namespace

struct music_stream
{
	std::vector<uint8_t> bytes;    // the file (the decoders read from it as they go)
	std::unique_ptr<decoder> source;
	SDL_AudioStream *convert = nullptr;
	std::vector<int16_t> own, stereo;    // a chunk of the decoder's frames, and the same in stereo
	size_t since_start = 0;              // frames given since the decoder last went back to its start
	std::string error;

	~music_stream()
	{
		if (convert)
			SDL_FreeAudioStream(convert);
	}

	// the decoder's next chunk, in stereo, into the converter: false where it gives none even from its start
	bool feed()
	{
		size_t frames = source->read(own.data(), kChunk);
		if (frames == 0)
		{
			// (its end, or a failure: from its start again, unless it gave nothing since it was there)
			if (since_start == 0 || !source->rewind())
				return false;
			since_start = 0;
			frames = source->read(own.data(), kChunk);
			if (frames == 0)
				return false;
		}
		since_start += frames;
		const int channels = source->channels;
		for (size_t frame = 0; frame < frames; frame++)
		{
			const int16_t *in = own.data() + frame * size_t(channels);
			int32_t left, right;
			if (channels == 1)
				left = right = in[0];
			else if (channels == 2)
			{
				left = in[0];
				right = in[1];
			}
			else
			{
				int32_t sums[2] = { 0, 0 }, counts[2] = { 0, 0 };
				for (int channel = 0; channel < channels; channel++)
				{
					sums[channel & 1] += in[channel];
					counts[channel & 1]++;
				}
				left = sums[0] / counts[0];
				right = sums[1] / counts[1];
			}
			stereo[frame * 2] = int16_t(left);
			stereo[frame * 2 + 1] = int16_t(right);
		}
		return SDL_AudioStreamPut(convert, stereo.data(), int(frames * 2 * sizeof(int16_t))) == 0;
	}
};

std::vector<std::string> music_files(const std::string &folder)
{
	std::vector<std::string> names;
	std::error_code failed;
	const std::filesystem::path path(std::u8string(folder.begin(), folder.end()));
	for (std::filesystem::directory_iterator at(path, failed), end; !failed && at != end; at.increment(failed))
	{
		if (!at->is_regular_file(failed))
			continue;
		const std::u8string own = at->path().filename().u8string();
		const std::string name(own.begin(), own.end());
		const std::string extension = lower(std::filesystem::path(at->path()).extension().string());
		if (name.empty() || name[0] == '.')
			continue;
		if (extension == ".wav" || extension == ".ogg" || extension == ".mp3" || extension == ".flac")
			names.push_back(name);
	}
	std::sort(names.begin(), names.end(), [](const std::string &a, const std::string &b) {
		const std::string la = lower(a), lb = lower(b);
		return la != lb ? la < lb : a < b;
	});
	return names;
}

music_stream *music_open(const std::string &path, int rate, std::string &error)
{
	auto stream = std::make_unique<music_stream>();
	SDL_RWops *file = SDL_RWFromFile(path.c_str(), "rb");
	if (!file)
	{
		error = "The file is not there, or cannot be opened";
		return nullptr;
	}
	const Sint64 size = SDL_RWsize(file);
	if (size < 0 || uint64_t(size) > MUSIC_FILE_MOST)
	{
		SDL_RWclose(file);
		error = size < 0 ? "The file cannot be read" : "The file is too large (more than 256 MB)";
		return nullptr;
	}
	stream->bytes.resize(size_t(size));
	const size_t got = size > 0 ? SDL_RWread(file, stream->bytes.data(), 1, size_t(size)) : 0;
	SDL_RWclose(file);
	if (got != size_t(size))
	{
		error = "The file cannot be read";
		return nullptr;
	}
	if (size == 0)
	{
		error = "The file is empty";
		return nullptr;
	}
	const std::vector<uint8_t> &bytes = stream->bytes;
	if (starts_with(bytes, 0, "RIFF") && starts_with(bytes, 8, "WAVE"))
		stream->source = open_wav(bytes, error);
	else if (starts_with(bytes, 0, "OggS"))
		stream->source = open_vorbis(bytes, error);
	else if (starts_with(bytes, 0, "fLaC"))
		stream->source = open_flac(bytes, error);
	else if (starts_with(bytes, 0, "ID3") || mpeg_frame(bytes))
		stream->source = open_mp3(bytes, error);
	else
		error = "Not a WAV, Ogg Vorbis, MP3 or FLAC file";
	if (!stream->source)
		return nullptr;
	decoder &source = *stream->source;
	if (source.channels < 1 || source.channels > 8 || source.rate < 1000 || source.rate > 384000)
	{
		error = "The file's channels or sample rate are not ones that can be played";
		return nullptr;
	}
	stream->convert = SDL_NewAudioStream(AUDIO_S16SYS, 2, source.rate, AUDIO_S16SYS, 2, rate);
	if (!stream->convert)
	{
		error = std::string("The file's sample rate cannot be converted (") + SDL_GetError() + ")";
		return nullptr;
	}
	stream->own.resize(kChunk * size_t(source.channels));
	stream->stereo.resize(kChunk * 2);
	// (a file with no sound from its start fails now, not as it plays)
	stream->since_start = 0;
	if (!stream->feed() || stream->since_start == 0)
	{
		error = "There is no sound in the file, or it is damaged";
		return nullptr;
	}
	return stream.release();
}

size_t music_read(music_stream *stream, int16_t *into, size_t frames)
{
	const int wanted = int(frames * 2 * sizeof(int16_t));
	while (stream->error.empty() && SDL_AudioStreamAvailable(stream->convert) < wanted)
		if (!stream->feed())
			stream->error = "The file stopped playing: it is damaged further on";
	const int got = SDL_AudioStreamGet(stream->convert, into, wanted);
	const size_t given = got > 0 ? size_t(got) / (2 * sizeof(int16_t)) : 0;
	if (given < frames)
		std::memset(into + given * 2, 0, (frames - given) * 2 * sizeof(int16_t));
	return given;
}

const char *music_error(const music_stream *stream)
{
	return stream->error.c_str();
}

void music_restart(music_stream *stream)
{
	SDL_AudioStreamClear(stream->convert);
	stream->error.clear();
	if (stream->source->rewind())
		stream->since_start = 0;
}

void music_close(music_stream *stream)
{
	delete stream;
}
