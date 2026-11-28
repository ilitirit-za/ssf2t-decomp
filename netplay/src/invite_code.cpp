/**
 *    Name:        invite_code.cpp
 *    Description: a room's invite code written and read (netplay/invite_code.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/invite_code.h"

#include "netplay/endpoint.h"
#include "netplay/wire.h"

#include <cctype>
#include <chrono>

namespace netplay
{

namespace
{

constexpr const char *alphabet = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
const hash_key checksum_key = { 's', 's', 'f', '2', 't', ' ', 'i', 'n', 'v', 'i', 't', 'e', ' ', 'v', '1', '!' };

int base32_value(char each)
{
	const char upper = char(std::toupper(static_cast<unsigned char>(each)));
	if (upper == 'O')
		return 0;
	if (upper == 'I' || upper == 'L')
		return 1;
	for (int index = 0; index < 32; index++)
		if (alphabet[index] == upper)
			return index;
	return -1;
}

} // namespace

const char *invite_problem_text(invite_problem problem)
{
	switch (problem)
	{
	case invite_problem::none: return "ok";
	case invite_problem::not_a_code: return "not an invite code (it should start with ssf2t1:)";
	case invite_problem::malformed: return "the code is damaged (a character missing or wrong)";
	case invite_problem::bad_checksum: return "the code is mistyped or cut short";
	case invite_problem::newer_version: return "the code is from a newer version of the game";
	case invite_problem::wrong_game: return "the code is from another build of the game: both must run the same one";
	case invite_problem::expired: return "the code has expired: ask the host for a new one";
	case invite_problem::no_candidates: return "the code has no address to reach the host at";
	}
	return "?";
}

std::string base32_encode(const std::vector<uint8_t> &bytes)
{
	std::string out;
	uint32_t buffer = 0;
	int bits = 0;
	for (const uint8_t each : bytes)
	{
		buffer = buffer << 8 | each;
		bits += 8;
		while (bits >= 5)
		{
			out += alphabet[(buffer >> (bits - 5)) & 31];
			bits -= 5;
		}
	}
	if (bits > 0)
		out += alphabet[(buffer << (5 - bits)) & 31];
	return out;
}

bool base32_decode(const std::string &text, std::vector<uint8_t> &bytes)
{
	bytes.clear();
	uint32_t buffer = 0;
	int bits = 0;
	for (const char each : text)
	{
		if (each == '-' || std::isspace(static_cast<unsigned char>(each)))
			continue;
		const int value = base32_value(each);
		if (value < 0)
			return false;
		buffer = buffer << 5 | uint32_t(value);
		bits += 5;
		if (bits >= 8)
		{
			bytes.push_back(uint8_t(buffer >> (bits - 8)));
			bits -= 8;
		}
	}
	// (the last character's spare bits must be zero: anything else is not what encode wrote)
	return bits < 5 && (buffer & ((1u << bits) - 1)) == 0;
}

std::string encode_invite(const invite &made)
{
	wire::writer out;
	out.u8(invite_version);
	out.u32(made.game_id);
	out.raw(made.secret.data(), made.secret.size());
	out.u32(uint32_t(made.expires));
	out.u8(0);
	std::vector<endpoint> kept;
	for (const address &each : made.candidates)
	{
		const auto parsed = parse_endpoint(each);
		if (parsed && kept.size() < invite_max_candidates)
			kept.push_back(*parsed);
	}
	out.u8(uint8_t(kept.size()));
	for (const endpoint &each : kept)
	{
		out.u8(each.v6 ? 6 : 4);
		out.raw(each.ip.data(), each.v6 ? 16 : 4);
		out.u16(each.port);
	}
	out.u32(uint32_t(siphash24(checksum_key, out.out.data(), out.out.size())));
	return std::string(invite_prefix) + base32_encode(out.out);
}

bool decode_invite(const std::string &text, uint32_t game_id, uint64_t now_unix, invite &got, invite_problem &problem)
{
	got = {};
	// the prefix, in either case, anywhere (a pasted line may have words before it)
	std::string lower;
	for (const char each : text)
		lower += char(std::tolower(static_cast<unsigned char>(each)));
	const size_t start = lower.find(invite_prefix);
	if (start == std::string::npos)
	{
		problem = invite_problem::not_a_code;
		return false;
	}
	std::vector<uint8_t> bytes;
	if (!base32_decode(text.substr(start + std::string(invite_prefix).size()), bytes) || bytes.size() < 27 + 4)
	{
		problem = invite_problem::malformed;
		return false;
	}
	const size_t body = bytes.size() - 4;
	const uint32_t checksum = uint32_t(bytes[body]) | uint32_t(bytes[body + 1]) << 8 | uint32_t(bytes[body + 2]) << 16
		| uint32_t(bytes[body + 3]) << 24;
	if (uint32_t(siphash24(checksum_key, bytes.data(), body)) != checksum)
	{
		problem = invite_problem::bad_checksum;
		return false;
	}
	wire::reader in(bytes.data(), body);
	const uint8_t version = in.u8();
	if (version > invite_version)
	{
		problem = invite_problem::newer_version;
		return false;
	}
	got.game_id = in.u32();
	in.raw(got.secret.data(), got.secret.size());
	got.expires = in.u32();
	in.u8();    // (flags)
	const uint8_t count = in.u8();
	if (count > invite_max_candidates)
		in.bad = true;
	for (uint8_t index = 0; index < count && !in.bad; index++)
	{
		endpoint each;
		const uint8_t family = in.u8();
		if (family != 4 && family != 6)
		{
			in.bad = true;
			break;
		}
		each.v6 = family == 6;
		in.raw(each.ip.data(), each.v6 ? 16 : 4);
		each.port = in.u16();
		got.candidates.push_back(to_text(each));
	}
	if (in.bad || in.at != body || version == 0)
	{
		problem = invite_problem::malformed;
		return false;
	}
	if (got.game_id != game_id)
	{
		problem = invite_problem::wrong_game;
		return false;
	}
	if (got.expires && now_unix > got.expires)
	{
		problem = invite_problem::expired;
		return false;
	}
	if (got.candidates.empty())
	{
		problem = invite_problem::no_candidates;
		return false;
	}
	problem = invite_problem::none;
	return true;
}

uint64_t unix_now()
{
	return uint64_t(std::chrono::duration_cast<std::chrono::seconds>(
		std::chrono::system_clock::now().time_since_epoch()).count());
}

} // namespace netplay
