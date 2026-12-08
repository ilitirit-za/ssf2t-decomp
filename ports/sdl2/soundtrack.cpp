/**
 *    Name:        soundtrack.cpp
 *    Description: custom music: the stages' music from the player's own files, the arcade's, or none of the game's
 *    Version:     0.1.0
 *    Created:     08-12-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    The game's music is followed by the requests the sound program takes (sound_watch.h): a stage's music is its
 *    entry of the stage table (sound_req_d5_if_akuma_data, 0x01-0x10) or of the later rounds' faster one
 *    (obj8_type33_sub_state_start_data, 0x11-0x20), and 0xD5 and 0xD6 Akuma's; another music request (below 0x40)
 *    or the command FF00 (all stopped) ends it. The requests are looked at as the chip asks for the voices to
 *    silence (game/audio_tweaks.h's game_music_voices_hook, every 32 samples), so the arcade's music is silenced from
 *    its first notes, and again at each frame's end, where the file is opened, played and mixed in.
 *
 *    The game's music is silenced by its voices: track 16 + n (the music's) and track n (an effect's) both play on
 *    voice n, an effect taking the voice from the music; a voice is the music's while its music track plays and no
 *    effect, and after the music track stops until an effect takes it (a note's release is the music's still). The
 *    file follows the game's music's fade (sound_watch_music_gain) and the settings' volume.
 */
#include "soundtrack.h"

#include "game.h"
#include "game/audio_tweaks.h"
#include "music_stream.h"
#include "sound_watch.h"

#include <SDL.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
#include <set>

soundtrack_config soundtrack;

const char *const soundtrack_stage_keys[SOUNDTRACK_STAGES] = {
	"ryu", "honda", "blanka", "guile", "ken", "chunli", "zangief", "dhalsim", "bison", "sagat", "balrog", "vega",
	"cammy", "thawk", "feilong", "deejay", "akuma"
};
const char *const soundtrack_stage_names[SOUNDTRACK_STAGES] = {
	"Ryu", "E. Honda", "Blanka", "Guile", "Ken", "Chun-Li", "Zangief", "Dhalsim", "M. Bison", "Sagat", "Balrog",
	"Vega", "Cammy", "T. Hawk", "Fei Long", "Dee Jay", "Akuma"
};

namespace
{

constexpr int kAkuma = 16;
constexpr int kVoices = 16;
constexpr uint16_t kAkumaMusic = 0xD5u, kAkumaMusicLater = 0xD6u;
constexpr uint16_t kAllStopped = 0xFF00u;
constexpr int kTries = 8;    // files tried for a random choice before giving up

std::string g_folder, g_ini, g_music;    // the game's folder, music.ini, music/ (with its separator)
int g_rate = 48000;
bool g_enabled = true;
std::vector<std::string> g_files;              // music/'s files
std::map<std::string, std::string> g_bad;      // the files that could not be played, and why
std::set<std::string> g_good;                  // and the ones that could
std::set<std::string> g_logged;                // the problems written to the log already
std::mt19937 g_random(std::random_device{}());

// the game's music, as the requests the sound program took tell it
uint8_t g_tail;
bool g_tail_known;
int g_song = -1;                    // the stage whose music plays (0-16), -1 none of a stage's
uint32_t g_music_voices;            // the voices the music has
bool g_failed[SOUNDTRACK_STAGES];   // the stage's file could not be played (since its music started)

// the file playing
music_stream *g_stream;
int g_stream_stage = -1;
std::string g_stream_name;
std::vector<int16_t> g_buffer;

void log_once(const std::string &what)
{
	if (g_logged.insert(what).second)
		std::fprintf(stderr, "music: %s\n", what.c_str());
}

std::string trimmed(const std::string &text)
{
	size_t first = 0, last = text.size();
	while (first < last && std::isspace((unsigned char)text[first]))
		first++;
	while (last > first && std::isspace((unsigned char)text[last - 1]))
		last--;
	return text.substr(first, last - first);
}

std::string lower(std::string text)
{
	for (char &c : text)
		c = char(std::tolower((unsigned char)c));
	return text;
}

// the stage whose music the request starts (0-16), or -1
int stage_of(uint16_t code)
{
	if (code == kAkumaMusic || code == kAkumaMusicLater)
		return kAkuma;
	for (int stage = 0; stage < kAkuma; stage++)
		if (code == sound_req_d5_if_akuma_data[stage] || code == obj8_type33_sub_state_start_data[stage])
			return stage;
	return -1;
}

// the requests the sound program took since the last look: the music they start or stop
void observe()
{
	const uint8_t tail = sound_watch_tail();
	if (!g_tail_known)
	{
		g_tail = tail;
		g_tail_known = true;
		return;
	}
	for (int seen = 0; g_tail != tail && seen < SOUND_WATCH_REQUESTS; seen++, g_tail = uint8_t(g_tail + 0x10u))
	{
		const uint16_t code = sound_watch_request(g_tail);
		const int stage = stage_of(code);
		if (code == kAllStopped)
			g_song = -1;
		else if ((code >> 8) == 0xFFu)
			continue;
		else if (stage >= 0)
		{
			if (stage != g_song)
				g_failed[stage] = false;    // (its music starts: its file is tried again)
			g_song = stage;
		}
		else if (code != 0 && code < 0x40u)
			g_song = -1;    // (another music)
	}
	g_tail = tail;
}

// whether the stage's music is replaced (by its file, or by silence where the file failed and on_error says mute)
bool replaced(int stage)
{
	if (stage < 0 || soundtrack.mode != SOUNDTRACK_CUSTOM || soundtrack.stages[stage].kind == SOUNDTRACK_STAGE_ORIGINAL)
		return false;
	return !g_failed[stage] || soundtrack.error_mutes;
}

bool open_for(int stage);
void close_stream();

// the stage's file opened as its music starts, before anything is silenced (one that cannot be played is known
// then: with on_error original nothing of the arcade's music is silenced)
void prepare()
{
	const bool wanted = soundtrack.mode == SOUNDTRACK_CUSTOM && g_song >= 0
		&& soundtrack.stages[g_song].kind != SOUNDTRACK_STAGE_ORIGINAL && !g_failed[g_song];
	if (!wanted)
	{
		close_stream();
		return;
	}
	if (g_stream_stage != g_song)
	{
		close_stream();
		if (!open_for(g_song))
			g_failed[g_song] = true;
	}
}

// (game_music_voices_hook) the voices to silence: the music's, in Mute and where a stage's music is replaced
uint32_t music_voices()
{
	observe();
	prepare();
	for (int n = 0; n < kVoices; n++)
	{
		if (sound_watch_track_active(n))
			g_music_voices &= ~(1u << n);    // (an effect's)
		else if (sound_watch_track_active(kVoices + n))
			g_music_voices |= 1u << n;
	}
	return soundtrack.mode == SOUNDTRACK_MUTE || replaced(g_song) ? g_music_voices : 0u;
}

void close_stream()
{
	if (g_stream)
		music_close(g_stream);
	g_stream = nullptr;
	g_stream_stage = -1;
	g_stream_name.clear();
}

bool present(const std::string &name)
{
	return std::find(g_files.begin(), g_files.end(), name) != g_files.end();
}

// the stage's file opened: its choice, or a random one of those that can be played; false where none can
bool open_for(int stage)
{
	const soundtrack_stage &choice = soundtrack.stages[stage];
	std::vector<std::string> candidates;
	if (choice.kind == SOUNDTRACK_STAGE_FILE)
		candidates = choice.files;
	else
	{
		const std::vector<std::string> &pool = choice.files.empty() ? g_files : choice.files;
		for (const std::string &name : pool)
			if (!g_bad.count(name))
				candidates.push_back(name);
		std::shuffle(candidates.begin(), candidates.end(), g_random);
		if (candidates.size() > size_t(kTries))
			candidates.resize(size_t(kTries));
		if (candidates.empty())
		{
			log_once(std::string(soundtrack_stage_keys[stage]) + ": no file to choose from"
				+ (choice.files.empty() ? " in music/" : " in its list"));
			return false;
		}
	}
	for (const std::string &name : candidates)
	{
		std::string error;
		if (!present(name))
			error = "not in the music folder";
		else
		{
			g_stream = music_open(g_music + name, g_rate, error);
			if (g_stream)
			{
				g_stream_stage = stage;
				g_stream_name = name;
				g_bad.erase(name);
				g_good.insert(name);
				return true;
			}
			g_bad[name] = error;
		}
		log_once(std::string(soundtrack_stage_keys[stage]) + ": " + name + ": " + error);
	}
	return false;
}

void read_ini()
{
	soundtrack_config fresh;
	fresh.mode = SOUNDTRACK_ORIGINAL;
	fresh.error_mutes = false;
	fresh.volume = 100;
	for (soundtrack_stage &stage : fresh.stages)
	{
		stage.kind = SOUNDTRACK_STAGE_ORIGINAL;
		stage.files.clear();
	}
	soundtrack = fresh;
	SDL_RWops *file = SDL_RWFromFile(g_ini.c_str(), "rb");
	if (!file)
		return;    // (none yet: the defaults)
	std::string text;
	char chunk[4096];
	size_t got;
	while ((got = SDL_RWread(file, chunk, 1, sizeof(chunk))) > 0 && text.size() < 1024 * 1024)
		text.append(chunk, got);
	SDL_RWclose(file);
	int number = 0;
	size_t at = 0;
	while (at < text.size())
	{
		size_t end = text.find('\n', at);
		if (end == std::string::npos)
			end = text.size();
		std::string line = text.substr(at, end - at);
		at = end + 1;
		number++;
		// ('#' starts a comment at the line's start or after a space: a file's name may have one in it)
		for (size_t hash = line.find('#'); hash != std::string::npos; hash = line.find('#', hash + 1))
			if (hash == 0 || std::isspace((unsigned char)line[hash - 1]))
			{
				line.erase(hash);
				break;
			}
		line = trimmed(line);
		if (line.empty())
			continue;
		const size_t equals = line.find('=');
		const std::string where = "music.ini line " + std::to_string(number) + ": ";
		if (equals == std::string::npos)
		{
			log_once(where + "not \"name=value\", left out");
			continue;
		}
		const std::string name = lower(trimmed(line.substr(0, equals))), value = trimmed(line.substr(equals + 1));
		const std::string word = lower(value);
		if (name == "mode")
		{
			if (word == "custom" || word == "original" || word == "mute")
				soundtrack.mode = word == "custom" ? SOUNDTRACK_CUSTOM : word == "mute" ? SOUNDTRACK_MUTE : SOUNDTRACK_ORIGINAL;
			else
				log_once(where + "mode is custom, original or mute, left out");
		}
		else if (name == "on_error")
		{
			if (word == "original" || word == "mute")
				soundtrack.error_mutes = word == "mute";
			else
				log_once(where + "on_error is original or mute, left out");
		}
		else if (name == "volume")
		{
			char *rest = nullptr;
			const long percent = std::strtol(value.c_str(), &rest, 10);
			if (value.empty() || *rest || percent < 0 || percent > 200)
				log_once(where + "volume is 0-200, left out");
			else
				soundtrack.volume = int(percent);
		}
		else
		{
			int stage = -1;
			for (int which = 0; which < SOUNDTRACK_STAGES; which++)
				if (name == soundtrack_stage_keys[which])
					stage = which;
			if (stage < 0)
			{
				log_once(where + "no stage \"" + name + "\", left out");
				continue;
			}
			soundtrack_stage &choice = soundtrack.stages[stage];
			choice.files.clear();
			if (word == "original")
				choice.kind = SOUNDTRACK_STAGE_ORIGINAL;
			else if (word == "random")
				choice.kind = SOUNDTRACK_STAGE_RANDOM;
			else if (word.rfind("random:", 0) == 0)
			{
				choice.kind = SOUNDTRACK_STAGE_RANDOM;
				std::string list = value.substr(7);
				size_t from = 0;
				while (from <= list.size())
				{
					size_t comma = list.find(',', from);
					if (comma == std::string::npos)
						comma = list.size();
					const std::string file = trimmed(list.substr(from, comma - from));
					if (!file.empty())
						choice.files.push_back(file);
					from = comma + 1;
				}
				if (choice.files.empty())
					log_once(where + "\"random:\" with no files: any file in music/");
			}
			else if (value.empty())
			{
				choice.kind = SOUNDTRACK_STAGE_ORIGINAL;
				log_once(where + "no value: original");
			}
			else
			{
				choice.kind = SOUNDTRACK_STAGE_FILE;
				choice.files.push_back(value);
			}
		}
	}
}

} // namespace

void soundtrack_start(const char *folder, int rate)
{
	g_folder = folder ? folder : "";
	const char separator = !g_folder.empty() && g_folder.back() == '\\' ? '\\' : '/';
	if (!g_folder.empty() && g_folder.back() != separator)
		g_folder += separator;
	g_ini = g_folder + "music.ini";
	g_music = g_folder + "music" + separator;
	g_rate = rate > 0 ? rate : 48000;
	close_stream();
	read_ini();
	soundtrack_rescan();
}

void soundtrack_rescan(void)
{
	g_files = music_files(g_music.substr(0, g_music.size() - 1));
	g_bad.clear();
	g_good.clear();
	g_logged.clear();
	soundtrack_changed();
}

const std::vector<std::string> &soundtrack_files(void)
{
	return g_files;
}

std::string soundtrack_file_error(const std::string &name)
{
	if (!present(name))
		return "not in the music folder";
	const auto bad = g_bad.find(name);
	return bad == g_bad.end() ? "" : bad->second;
}

bool soundtrack_save(std::string &error)
{
	std::string text = "# Custom music (the options' Music page writes it). mode: custom, original or mute; on_error:\n"
		"# original or mute; volume: 0-200 percent. Each stage: original, random, \"random: a.ogg, b.ogg\", or a file\n"
		"# in the music folder beside this file.\n";
	text += std::string("mode=") + (soundtrack.mode == SOUNDTRACK_CUSTOM ? "custom" : soundtrack.mode == SOUNDTRACK_MUTE
		? "mute" : "original") + "\n";
	text += std::string("on_error=") + (soundtrack.error_mutes ? "mute" : "original") + "\n";
	text += "volume=" + std::to_string(soundtrack.volume) + "\n";
	for (int stage = 0; stage < SOUNDTRACK_STAGES; stage++)
	{
		const soundtrack_stage &choice = soundtrack.stages[stage];
		std::string value = "original";
		if (choice.kind == SOUNDTRACK_STAGE_FILE && !choice.files.empty())
			value = choice.files[0];
		else if (choice.kind == SOUNDTRACK_STAGE_RANDOM)
		{
			value = "random";
			for (size_t which = 0; which < choice.files.size(); which++)
				value += (which ? ", " : ": ") + choice.files[which];
		}
		text += std::string(soundtrack_stage_keys[stage]) + "=" + value + "\n";
	}
	SDL_RWops *file = SDL_RWFromFile(g_ini.c_str(), "wb");
	if (!file)
	{
		error = std::string("music.ini cannot be written (") + SDL_GetError() + ")";
		return false;
	}
	const bool written = SDL_RWwrite(file, text.data(), 1, text.size()) == text.size();
	SDL_RWclose(file);
	if (!written)
		error = "music.ini could not be written whole";
	return written;
}

std::string soundtrack_check_file(const std::string &name)
{
	if (!present(name))
		return "not in the music folder";
	if (g_good.count(name))
		return "";
	if (!g_bad.count(name))
	{
		std::string error;
		music_stream *tried = music_open(g_music + name, g_rate, error);
		if (tried)
		{
			music_close(tried);
			g_good.insert(name);
			return "";
		}
		g_bad[name] = error;
	}
	return g_bad[name];
}

void soundtrack_changed(void)
{
	close_stream();
	for (bool &failed : g_failed)
		failed = false;
}

void soundtrack_enable(bool on)
{
	g_enabled = on;
	if (!on)
	{
		close_stream();
		game_music_voices_hook = nullptr;
	}
}

void soundtrack_frame(int16_t *samples, size_t count)
{
	const bool active = g_enabled && soundtrack.mode != SOUNDTRACK_ORIGINAL;
	game_music_voices_hook = active ? music_voices : nullptr;
	if (g_enabled)
		observe();    /* (in Original too: the music playing is known when the mode changes) */
	if (!active)
	{
		close_stream();
		return;
	}
	prepare();
	if (!g_stream)
		return;
	const size_t frames = count / 2;
	g_buffer.resize(frames * 2);
	if (music_read(g_stream, g_buffer.data(), frames) < frames)
	{
		g_bad[g_stream_name] = music_error(g_stream);
		log_once(std::string(soundtrack_stage_keys[g_song]) + ": " + g_stream_name + ": " + music_error(g_stream));
		g_failed[g_song] = true;
		close_stream();
	}
	// (the game's music's fade, then the volume: 0x10000 whole, times the percentage)
	const int64_t gain = int64_t(sound_watch_music_gain()) * soundtrack.volume / 100;
	for (size_t at = 0; at < frames * 2; at++)
	{
		const int64_t mixed = samples[at] + (int64_t(g_buffer[at]) * gain >> 16);
		samples[at] = int16_t(std::clamp<int64_t>(mixed, -32768, 32767));
	}
}
