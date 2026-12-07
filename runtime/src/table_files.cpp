/**
 *    Name:        table_files.cpp
 *    Description: the program's tables read back from their text files (game/table_files.h)
 *    Version:     0.1.0
 *    Created:     25-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "game/table_files.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{

std::string problem;

class reader
{
public:
	reader(const char *text, const char *where) : at(text), where(where) {}

	/* The next array: false at the end, or on an error (problem set) */
	bool next(std::string &comment, int &width, uint32_t &length, std::vector<int64_t> &values, int &line_of);

	const char *at;
	const char *where;
	int line = 1;

private:
	void skip_space(std::string *comment);
	bool word(const char *expected);
	bool identifier(std::string &out);
	bool number(int64_t &out);
	bool fail(const std::string &what);
};

bool reader::fail(const std::string &what)
{
	problem = std::string(where) + ":" + std::to_string(line) + ": " + what;
	return false;
}

/* Past spaces and comments; the last block comment's text into COMMENT */
void reader::skip_space(std::string *comment)
{
	for (;;)
	{
		if (*at == '\n')
			line++, at++;
		else if (std::isspace((unsigned char)*at))
			at++;
		else if (at[0] == '/' && at[1] == '*')
		{
			const char *end = std::strstr(at + 2, "*/");
			const char *stop = end ? end : at + std::strlen(at);
			if (comment)
				comment->assign(at + 2, stop);
			for (const char *c = at; c < stop; c++)
				line += *c == '\n';
			at = end ? end + 2 : stop;
		}
		else if (at[0] == '/' && at[1] == '/')
			while (*at && *at != '\n')
				at++;
		else
			return;
	}
}

bool reader::word(const char *expected)
{
	skip_space(nullptr);
	const size_t size = std::strlen(expected);
	if (std::strncmp(at, expected, size) != 0)
		return fail(std::string("'") + expected + "' expected");
	at += size;
	return true;
}

bool reader::identifier(std::string &out)
{
	skip_space(nullptr);
	const char *start = at;
	while (std::isalnum((unsigned char)*at) || *at == '_')
		at++;
	if (at == start)
		return fail("a name expected");
	out.assign(start, at);
	return true;
}

bool reader::number(int64_t &out)
{
	skip_space(nullptr);
	const bool negative = *at == '-';
	const char *digits = at + (negative ? 1 : 0);
	char *end = nullptr;
	const unsigned long long value = std::strtoull(digits, &end, 0);
	if (end == digits || std::isalnum((unsigned char)*end) || *end == '_')
		return fail("a number expected");
	at = end;
	out = negative ? -(int64_t)value : (int64_t)value;
	return true;
}

bool reader::next(std::string &comment, int &width, uint32_t &length, std::vector<int64_t> &values, int &line_of)
{
	for (;;)
	{
		skip_space(&comment);
		if (!*at)
			return false;
		if (std::strncmp(at, "const", 5) == 0 && !std::isalnum((unsigned char)at[5]) && at[5] != '_')
			break;
		return fail("'const uintN_t name[length] = { ... };' expected");
	}
	line_of = line;
	at += 5;
	std::string type, name;
	if (!identifier(type))
		return false;
	if (type == "uint8_t")
		width = 1;
	else if (type == "uint16_t")
		width = 2;
	else if (type == "uint32_t")
		width = 4;
	else
		return fail("the element is uint8_t, uint16_t or uint32_t, not " + type);
	int64_t declared;
	if (!identifier(name) || !word("[") || !number(declared) || !word("]") || !word("=") || !word("{"))
		return false;
	if (declared <= 0)
		return fail(name + ": a length of at least 1 expected");
	length = (uint32_t)declared;
	values.clear();
	for (;;)
	{
		skip_space(nullptr);
		if (*at == '}')
			break;
		int64_t value;
		if (!number(value))
			return false;
		const int64_t high = (int64_t)((1ull << (width * 8)) - 1u), low = -(int64_t)(1ull << (width * 8 - 1));
		if (value > high || value < low)
			return fail(name + ": " + std::to_string(value) + " does not fit a " + type);
		values.push_back(value);
		skip_space(nullptr);
		if (*at == ',')
			at++;
		else if (*at != '}')
			return fail(name + ": ',' or '}' expected");
	}
	at++;
	if (!word(";"))
		return false;
	if (values.size() != length)
		return fail(name + ": " + std::to_string(values.size()) + " values for a length of " + std::to_string(length));
	return true;
}

/* A path from a UTF-8 name, and a path's UTF-8 name (C++20 keeps UTF-8 in char8_t: the names here are char) */
std::filesystem::path utf8_path(const char *name)
{
	return std::filesystem::path(reinterpret_cast<const char8_t *>(name));
}

std::string utf8_name(const std::filesystem::path &path)
{
	const std::u8string name = path.u8string();
	return std::string(name.begin(), name.end());
}

} // namespace

extern "C" const char *game_table_text_apply(const char *text, const char *where, uint8_t *data, uint8_t *deciphered,
	uint32_t size, game_table_counts *counts)
{
	reader in(text, where);
	problem.clear();
	std::string comment;
	int width, line_of;
	uint32_t length;
	std::vector<int64_t> values;

	while (in.next(comment, width, length, values, line_of))
	{
		const size_t hex = comment.find("0x");
		if (hex == std::string::npos)
		{
			problem = std::string(where) + ":" + std::to_string(line_of) + ": no comment before the table with its address (0x...)";
			return problem.c_str();
		}
		const uint64_t address = std::strtoull(comment.c_str() + hex, nullptr, 16);
		if (address + (uint64_t)length * (uint64_t)width > size)
		{
			problem = std::string(where) + ":" + std::to_string(line_of) + ": the table runs past the program's end";
			return problem.c_str();
		}
		uint8_t *image = comment.find("PC-relative") != std::string::npos ? deciphered : data;
		uint8_t *place = image + address;
		for (int64_t value : values)
			for (int byte = width - 1; byte >= 0; byte--)
			{
				const uint8_t got = (uint8_t)((uint64_t)value >> (byte * 8));
				counts->changed += *place != got;
				*place++ = got;
			}
		counts->tables++;
		comment.clear();
	}
	return problem.empty() ? nullptr : problem.c_str();
}

extern "C" const char *game_table_folder_apply(const char *folder, uint8_t *data, uint8_t *deciphered, uint32_t size,
	game_table_counts *counts)
{
	namespace fs = std::filesystem;
	std::error_code error;
	problem.clear();
	if (!fs::is_directory(utf8_path(folder), error))
		return nullptr;
	std::vector<fs::path> files;
	for (fs::recursive_directory_iterator it(utf8_path(folder), error), end; !error && it != end; it.increment(error))
		if (it->is_regular_file(error) && it->path().extension() == ".h")
			files.push_back(it->path());
	if (error)
	{
		problem = std::string(folder) + ": " + error.message();
		return problem.c_str();
	}
	std::sort(files.begin(), files.end());
	for (const fs::path &file : files)
	{
		std::ifstream in(file, std::ios::binary);
		const std::string name = utf8_name(file);
		if (!in.is_open())
		{
			problem = name + " cannot be read";
			return problem.c_str();
		}
		std::stringstream text;
		text << in.rdbuf();
		if (const char *wrong = game_table_text_apply(text.str().c_str(), name.c_str(), data, deciphered, size, counts))
			return wrong;
	}
	return nullptr;
}
