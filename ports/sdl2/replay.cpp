/**
 *    Name:        replay.cpp
 *    Description: a netplay match kept as a replay (replay.h)
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    28-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "replay.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

namespace
{

constexpr char magic[8] = { 'S', 'S', 'F', '2', 'T', 'R', 'P', 'L' };
constexpr uint16_t version = 3;    /* (the latest read: the match rules' revision plus one, match_rules.h) */
constexpr char record_magic[4] = { 'M', 'E', 'T', 'A' };
constexpr uint16_t record_version = 1;

void put(std::vector<uint8_t> &out, uint64_t value, int bytes)
{
	for (int at = 0; at < bytes; at++)
		out.push_back(uint8_t(value >> (8 * at)));
}

void put_text(std::vector<uint8_t> &out, const std::string &text)
{
	put(out, std::min<size_t>(text.size(), 0xFFFF), 2);
	out.insert(out.end(), text.begin(), text.begin() + long(std::min<size_t>(text.size(), 0xFFFF)));
}

struct reader
{
	const std::vector<uint8_t> &bytes;
	size_t at = 0;
	bool bad = false;

	uint64_t get(int count)
	{
		if (at + size_t(count) > bytes.size())
		{
			bad = true;
			return 0;
		}
		uint64_t value = 0;
		for (int index = 0; index < count; index++)
			value |= uint64_t(bytes[at + size_t(index)]) << (8 * index);
		at += size_t(count);
		return value;
	}
	std::vector<uint8_t> block(size_t count)
	{
		if (at + count > bytes.size())
		{
			bad = true;
			return {};
		}
		std::vector<uint8_t> out(bytes.begin() + long(at), bytes.begin() + long(at + count));
		at += count;
		return out;
	}
	std::string text()
	{
		const std::vector<uint8_t> got = block(size_t(get(2)));
		return std::string(got.begin(), got.end());
	}
};

/* What of a name a file name can hold: letters, digits, - and _ (the rest left out), at most 24 */
std::string file_safe(const std::string &name)
{
	std::string out;
	for (const char each : name)
		if ((each >= 'A' && each <= 'Z') || (each >= 'a' && each <= 'z') || (each >= '0' && each <= '9') || each == '-'
			|| each == '_')
			out += each;
		else if ((each == ' ' || each == '.') && !out.empty() && out.back() != '-')
			out += '-';    /* (a dot too: a model's name, 261230.ryu-ryu.film.v9, kept readable) */
	return out.substr(0, 40);
}

std::filesystem::path utf8_path(const std::string &name)
{
	return std::filesystem::path(reinterpret_cast<const char8_t *>(name.c_str()));
}

std::string utf8_name(const std::filesystem::path &path)
{
	const std::u8string name = path.u8string();
	return std::string(name.begin(), name.end());
}

} // namespace

std::string replay_name(const replay_data &replay, int side)
{
	return replay.names[side].empty() ? (side ? "P2" : "P1") : replay.names[side];
}

bool replay_save(const replay_data &replay, const std::string &folder, std::string &path, std::string &problem)
{
	std::vector<uint8_t> out(magic, magic + sizeof(magic));
	put(out, replay.version, 2);
	put(out, replay.game_id, 4);
	put_text(out, replay.build);
	put(out, replay.options, 4);
	put(out, replay.flags, 1);
	put(out, uint32_t(replay.preroll), 4);
	put(out, replay.made, 8);
	for (int side = 0; side < 2; side++)
		put_text(out, replay.names[side]);
	for (int side = 0; side < 2; side++)
	{
		put(out, replay.colours[side].size(), 4);
		out.insert(out.end(), replay.colours[side].begin(), replay.colours[side].end());
	}
	put(out, uint32_t(replay.frames()), 4);
	out.insert(out.end(), replay.inputs.begin(), replay.inputs.begin() + long(size_t(replay.frames()) * 4u));
	put(out, replay.hashes.size(), 4);
	for (const auto &[frame, hash] : replay.hashes)
	{
		put(out, uint32_t(frame), 4);
		put(out, hash, 8);
	}
	if (!replay.record.empty())
	{
		out.insert(out.end(), record_magic, record_magic + sizeof(record_magic));
		put(out, record_version, 2);
		put(out, std::min<size_t>(replay.record.size(), 0xFFFF), 2);
		size_t count = 0;
		for (const auto &[name, value] : replay.record)
		{
			if (count++ == 0xFFFF)
				break;
			put_text(out, name);
			put_text(out, value);
		}
	}

	std::error_code error;
	std::filesystem::create_directories(utf8_path(folder), error);
	const std::time_t made = std::time_t(replay.made);
	std::tm local{};
#ifdef _WIN32
	localtime_s(&local, &made);
#else
	localtime_r(&made, &local);
#endif
	char stamp[32];
	std::strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", &local);
	std::string base = std::string(stamp) + "_" + file_safe(replay_name(replay, 0)) + "_vs_"
		+ file_safe(replay_name(replay, 1));
	std::filesystem::path file = utf8_path(folder) / utf8_path(base + REPLAY_EXTENSION);
	for (int again = 2; std::filesystem::exists(file, error) && again < 100; again++)
		file = utf8_path(folder) / utf8_path(base + "_" + std::to_string(again) + REPLAY_EXTENSION);
	std::ofstream stream(file, std::ios::binary);
	stream.write(reinterpret_cast<const char *>(out.data()), std::streamsize(out.size()));
	if (!stream)
	{
		problem = utf8_name(file) + " cannot be written";
		return false;
	}
	path = utf8_name(file);
	return true;
}

bool replay_load(const std::string &path, replay_data &replay, std::string &problem)
{
	std::ifstream stream(utf8_path(path), std::ios::binary);
	if (!stream)
	{
		problem = "cannot be read";
		return false;
	}
	const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
	if (bytes.size() < sizeof(magic) + 2 || std::memcmp(bytes.data(), magic, sizeof(magic)) != 0)
	{
		problem = "not a replay";
		return false;
	}
	reader in{ bytes, sizeof(magic) };
	const uint16_t made_as = uint16_t(in.get(2));
	if (made_as < 1 || made_as > version)
	{
		problem = "a replay of another version";
		return false;
	}
	replay = replay_data();
	replay.version = made_as;
	replay.game_id = uint32_t(in.get(4));
	replay.build = in.text();
	replay.options = uint32_t(in.get(4));
	replay.flags = uint8_t(in.get(1));
	replay.preroll = int32_t(uint32_t(in.get(4)));
	replay.made = in.get(8);
	for (int side = 0; side < 2; side++)
		replay.names[side] = in.text();
	for (int side = 0; side < 2; side++)
		replay.colours[side] = in.block(size_t(in.get(4)));
	const uint32_t frames = uint32_t(in.get(4));
	replay.inputs = in.block(size_t(frames) * 4u);
	const uint32_t hashes = uint32_t(in.get(4));
	for (uint32_t index = 0; index < hashes && !in.bad; index++)
	{
		const int32_t frame = int32_t(uint32_t(in.get(4)));
		replay.hashes[frame] = in.get(8);
	}
	if (in.bad || replay.preroll < 0)
	{
		problem = "cut short";
		return false;
	}
	/* (the record, where there is one: a block cut short, or of a later version, is left out, the match still played) */
	if (bytes.size() - in.at >= sizeof(record_magic) + 4
		&& std::memcmp(bytes.data() + in.at, record_magic, sizeof(record_magic)) == 0)
	{
		in.at += sizeof(record_magic);
		if (in.get(2) == record_version)
		{
			std::map<std::string, std::string> record;
			const uint16_t count = uint16_t(in.get(2));
			for (uint16_t index = 0; index < count && !in.bad; index++)
			{
				std::string name = in.text();
				record[name] = in.text();
			}
			if (!in.bad)
				replay.record = std::move(record);
		}
	}
	return true;
}

std::vector<replay_entry> replay_list(const std::string &folder)
{
	std::vector<replay_entry> out;
	std::error_code error;
	for (std::filesystem::directory_iterator it(utf8_path(folder), error), end; !error && it != end;
		it.increment(error))
	{
		if (!it->is_regular_file(error) || it->path().extension() != REPLAY_EXTENSION)
			continue;
		replay_data replay;
		std::string problem;
		if (!replay_load(utf8_name(it->path()), replay, problem))
			continue;
		replay_entry entry;
		entry.path = utf8_name(it->path());
		entry.names[0] = replay_name(replay, 0);
		entry.names[1] = replay_name(replay, 1);
		entry.frames = replay.frames();
		entry.made = replay.made;
		out.push_back(entry);
	}
	std::sort(out.begin(), out.end(), [](const replay_entry &a, const replay_entry &b) {
		return a.made != b.made ? a.made > b.made : a.path > b.path;
	});
	return out;
}
