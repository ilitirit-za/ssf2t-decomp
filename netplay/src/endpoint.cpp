/**
 *    Name:        endpoint.cpp
 *    Description: numeric IP endpoints parsed and written (netplay/endpoint.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/endpoint.h"

#include <cstdio>
#include <vector>

namespace netplay
{

namespace
{

bool parse_v4(const std::string &text, uint8_t out[4])
{
	int part = 0;
	size_t at = 0;
	while (part < 4)
	{
		if (at >= text.size() || text[at] < '0' || text[at] > '9')
			return false;
		unsigned value = 0;
		size_t digits = 0;
		while (at < text.size() && text[at] >= '0' && text[at] <= '9')
		{
			value = value * 10 + unsigned(text[at] - '0');
			if (++digits > 3 || value > 255)
				return false;
			at++;
		}
		out[part++] = uint8_t(value);
		if (part < 4)
		{
			if (at >= text.size() || text[at] != '.')
				return false;
			at++;
		}
	}
	return at == text.size();
}

int hex_digit(char each)
{
	if (each >= '0' && each <= '9')
		return each - '0';
	if (each >= 'a' && each <= 'f')
		return each - 'a' + 10;
	if (each >= 'A' && each <= 'F')
		return each - 'A' + 10;
	return -1;
}

bool parse_v6(std::string text, uint8_t out[16])
{
	// (a zone, "%eth0", is dropped: the bytes are the address)
	const size_t zone = text.find('%');
	if (zone != std::string::npos)
		text.resize(zone);
	std::vector<uint16_t> head, tail;
	bool gap = false;
	size_t at = 0;
	if (text.compare(0, 2, "::") == 0)
	{
		gap = true;
		at = 2;
	}
	while (at < text.size())
	{
		std::vector<uint16_t> &into = gap ? tail : head;
		// an IPv4 tail ("::ffff:1.2.3.4")
		const size_t next_colon = text.find(':', at);
		const std::string piece = text.substr(at, next_colon == std::string::npos ? std::string::npos : next_colon - at);
		if (piece.find('.') != std::string::npos)
		{
			uint8_t four[4];
			if (next_colon != std::string::npos || !parse_v4(piece, four))
				return false;
			into.push_back(uint16_t(four[0] << 8 | four[1]));
			into.push_back(uint16_t(four[2] << 8 | four[3]));
			at = text.size();
			break;
		}
		if (piece.empty() || piece.size() > 4)
			return false;
		unsigned value = 0;
		for (const char each : piece)
		{
			const int digit = hex_digit(each);
			if (digit < 0)
				return false;
			value = value << 4 | unsigned(digit);
		}
		into.push_back(uint16_t(value));
		if (next_colon == std::string::npos)
			break;
		at = next_colon + 1;
		if (at < text.size() && text[at] == ':')
		{
			if (gap)
				return false;
			gap = true;
			at++;
		}
		else if (at >= text.size())
			return false;    // (a trailing single colon)
	}
	const size_t groups = head.size() + tail.size();
	if ((gap && groups > 7) || (!gap && groups != 8))
		return false;
	std::vector<uint16_t> all = head;
	all.insert(all.end(), 8 - groups, 0);
	all.insert(all.end(), tail.begin(), tail.end());
	for (size_t index = 0; index < 8; index++)
	{
		out[index * 2] = uint8_t(all[index] >> 8);
		out[index * 2 + 1] = uint8_t(all[index]);
	}
	return true;
}

bool parse_port(const std::string &text, uint16_t &port)
{
	if (text.empty() || text.size() > 5)
		return false;
	unsigned value = 0;
	for (const char each : text)
	{
		if (each < '0' || each > '9')
			return false;
		value = value * 10 + unsigned(each - '0');
	}
	if (value > 65535)
		return false;
	port = uint16_t(value);
	return true;
}

// an IPv4-mapped IPv6 address as the IPv4 address it is
void unmap(endpoint &where)
{
	static const uint8_t mapped[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF };
	if (!where.v6)
		return;
	for (size_t index = 0; index < 12; index++)
		if (where.ip[index] != mapped[index])
			return;
	where.v6 = false;
	for (size_t index = 0; index < 4; index++)
		where.ip[index] = where.ip[12 + index];
	for (size_t index = 4; index < 16; index++)
		where.ip[index] = 0;
}

} // namespace

std::optional<endpoint> parse_ip(const std::string &text)
{
	endpoint made;
	if (parse_v4(text, made.ip.data()))
		return made;
	if (parse_v6(text, made.ip.data()))
	{
		made.v6 = true;
		unmap(made);
		return made;
	}
	return std::nullopt;
}

std::optional<endpoint> parse_endpoint(const address &text)
{
	std::string host, port;
	if (!text.empty() && text[0] == '[')
	{
		const size_t close = text.find(']');
		if (close == std::string::npos || close + 1 >= text.size() || text[close + 1] != ':')
			return std::nullopt;
		host = text.substr(1, close - 1);
		port = text.substr(close + 2);
		if (host.find(':') == std::string::npos)
			return std::nullopt;
	}
	else
	{
		const size_t colon = text.rfind(':');
		if (colon == std::string::npos || text.find(':') != colon)
			return std::nullopt;
		host = text.substr(0, colon);
		port = text.substr(colon + 1);
	}
	std::optional<endpoint> made = parse_ip(host);
	if (!made || !parse_port(port, made->port))
		return std::nullopt;
	return made;
}

std::string ip_text(const endpoint &where)
{
	char buffer[64];
	if (!where.v6)
	{
		std::snprintf(buffer, sizeof(buffer), "%u.%u.%u.%u", where.ip[0], where.ip[1], where.ip[2], where.ip[3]);
		return buffer;
	}
	uint16_t groups[8];
	for (size_t index = 0; index < 8; index++)
		groups[index] = uint16_t(where.ip[index * 2] << 8 | where.ip[index * 2 + 1]);
	// the longest run of zero groups (two or more) becomes "::"
	int best = -1, best_length = 0;
	for (int index = 0; index < 8;)
	{
		if (groups[index] != 0)
		{
			index++;
			continue;
		}
		int length = 0;
		while (index + length < 8 && groups[index + length] == 0)
			length++;
		if (length > best_length && length >= 2)
		{
			best = index;
			best_length = length;
		}
		index += length;
	}
	std::string out;
	for (int index = 0; index < 8; index++)
	{
		if (index == best)
		{
			out += "::";
			index += best_length - 1;
			continue;
		}
		if (!out.empty() && out.back() != ':')
			out += ':';
		std::snprintf(buffer, sizeof(buffer), "%x", groups[index]);
		out += buffer;
	}
	return out;
}

address to_text(const endpoint &where)
{
	const std::string ip = ip_text(where);
	return (where.v6 ? "[" + ip + "]" : ip) + ":" + std::to_string(where.port);
}

bool is_loopback(const endpoint &where)
{
	if (!where.v6)
		return where.ip[0] == 127;
	for (size_t index = 0; index < 15; index++)
		if (where.ip[index])
			return false;
	return where.ip[15] == 1;
}

bool is_unspecified(const endpoint &where)
{
	for (size_t index = 0; index < (where.v6 ? 16u : 4u); index++)
		if (where.ip[index])
			return false;
	return true;
}

bool is_private(const endpoint &where)
{
	const auto &ip = where.ip;
	if (is_loopback(where))
		return true;
	if (!where.v6)
		return ip[0] == 10 || (ip[0] == 172 && (ip[1] & 0xF0) == 16) || (ip[0] == 192 && ip[1] == 168)
			|| (ip[0] == 169 && ip[1] == 254) || (ip[0] == 100 && (ip[1] & 0xC0) == 64);
	return (ip[0] & 0xFE) == 0xFC || (ip[0] == 0xFE && (ip[1] & 0xC0) == 0x80);
}

bool is_private_address(const address &where)
{
	const auto parsed = parse_endpoint(where);
	return parsed && is_private(*parsed);
}

} // namespace netplay
