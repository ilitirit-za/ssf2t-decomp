/**
 *    Name:        stun.cpp
 *    Description: STUN binding requests and responses, and the client (netplay/stun.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/stun.h"

#include "netplay/endpoint.h"
#include "netplay/siphash.h"

#include <algorithm>
#include <cstring>

namespace netplay::stun
{

namespace
{

constexpr uint16_t binding_request_type = 0x0001;
constexpr uint16_t binding_success_type = 0x0101;
constexpr uint16_t mapped_address_attribute = 0x0001;
constexpr uint16_t xor_mapped_address_attribute = 0x0020;

uint16_t get16(const uint8_t *at) { return uint16_t(at[0] << 8 | at[1]); }
uint32_t get32(const uint8_t *at) { return uint32_t(get16(at)) << 16 | get16(at + 2); }
void put16(std::vector<uint8_t> &out, uint16_t value)
{
	out.push_back(uint8_t(value >> 8));
	out.push_back(uint8_t(value));
}
void put32(std::vector<uint8_t> &out, uint32_t value)
{
	put16(out, uint16_t(value >> 16));
	put16(out, uint16_t(value));
}

std::vector<uint8_t> header(uint16_t type, uint16_t length, const transaction &id)
{
	std::vector<uint8_t> out;
	put16(out, type);
	put16(out, length);
	put32(out, magic_cookie);
	out.insert(out.end(), id.begin(), id.end());
	return out;
}

} // namespace

bool is_stun(std::span<const uint8_t> datagram)
{
	const uint8_t *data = datagram.data();
	const size_t size = datagram.size();
	return size >= 20 && (data[0] & 0xC0) == 0 && get32(data + 4) == magic_cookie && get16(data + 2) % 4 == 0
		&& size_t(get16(data + 2)) + 20 == size;
}

std::vector<uint8_t> binding_request(const transaction &id)
{
	return header(binding_request_type, 0, id);
}

std::optional<transaction> parse_binding_request(std::span<const uint8_t> datagram)
{
	if (!is_stun(datagram) || get16(datagram.data()) != binding_request_type)
		return std::nullopt;
	transaction id;
	std::ranges::copy(datagram.subspan(8, 12), id.begin());
	return id;
}

std::vector<uint8_t> binding_response(const transaction &id, const address &mapped)
{
	const auto where = parse_endpoint(mapped);
	const uint16_t value_length = where && where->v6 ? 20 : 8;
	std::vector<uint8_t> out = header(binding_success_type, uint16_t(4 + value_length), id);
	put16(out, xor_mapped_address_attribute);
	put16(out, value_length);
	out.push_back(0);
	out.push_back(where && where->v6 ? 2 : 1);
	put16(out, uint16_t((where ? where->port : 0) ^ (magic_cookie >> 16)));
	uint8_t mask[16];
	for (int index = 0; index < 4; index++)
		mask[index] = uint8_t(magic_cookie >> (24 - 8 * index));
	std::memcpy(mask + 4, id.data(), 12);
	for (int index = 0; index < (where && where->v6 ? 16 : 4); index++)
		out.push_back(uint8_t((where ? where->ip[size_t(index)] : 0) ^ mask[index]));
	return out;
}

std::optional<address> parse_binding_response(std::span<const uint8_t> datagram, const transaction &id)
{
	if (!is_stun(datagram) || get16(datagram.data()) != binding_success_type
		|| !std::ranges::equal(datagram.subspan(8, 12), id))
		return std::nullopt;
	const uint8_t *data = datagram.data();
	const size_t size = datagram.size();
	std::optional<address> plain;
	size_t at = 20;
	while (at + 4 <= size)
	{
		const uint16_t type = get16(data + at), length = get16(data + at + 2);
		const size_t value = at + 4;
		if (value + length > size)
			break;
		if ((type == xor_mapped_address_attribute || type == mapped_address_attribute) && length >= 8)
		{
			const bool xored = type == xor_mapped_address_attribute;
			const uint8_t family = data[value + 1];
			endpoint where;
			where.v6 = family == 2;
			if ((family == 1 && length >= 8) || (family == 2 && length >= 20))
			{
				uint8_t mask[16];
				for (int index = 0; index < 4; index++)
					mask[index] = uint8_t(magic_cookie >> (24 - 8 * index));
				std::memcpy(mask + 4, id.data(), 12);
				where.port = uint16_t(get16(data + value + 2) ^ (xored ? magic_cookie >> 16 : 0));
				for (int index = 0; index < (where.v6 ? 16 : 4); index++)
					where.ip[size_t(index)] = uint8_t(data[value + 4 + size_t(index)] ^ (xored ? mask[index] : 0));
				if (xored)
					return to_text(where);
				plain = to_text(where);
			}
		}
		at = value + (size_t(length) + 3) / 4 * 4;
	}
	return plain;
}

const char *mapping_behaviour_name(mapping_behaviour behaviour)
{
	switch (behaviour)
	{
	case mapping_behaviour::unknown: return "unknown";
	case mapping_behaviour::endpoint_independent: return "endpoint-independent (cone)";
	case mapping_behaviour::endpoint_dependent: return "endpoint-dependent (symmetric)";
	}
	return "?";
}

client::client(transport &channel, std::vector<address> servers, client_config config)
	: channel(channel), config(config)
{
	for (address &each : servers)
	{
		pending made;
		made.server = std::move(each);
		random_bytes(made.id.data(), made.id.size());
		asked.push_back(made);
		answers_.emplace_back(asked.back().server, address());
	}
	finished = asked.empty();
}

void client::poll(time_point now)
{
	if (finished)
		return;
	if (!begun)
	{
		begun = true;
		started = now;
	}
	address from;
	std::vector<uint8_t> data;
	while (channel.receive(from, data))
		for (size_t index = 0; index < asked.size(); index++)
		{
			pending &each = asked[index];
			if (each.answered)
				continue;
			if (const auto seen = parse_binding_response(data, each.id))
			{
				each.answered = true;
				answers_[index].second = *seen;
			}
		}
	const auto elapsed = now - started;
	const std::chrono::milliseconds sends[] = { std::chrono::milliseconds(0), std::chrono::milliseconds(300),
		std::chrono::milliseconds(900) };
	bool waiting = false;
	for (pending &each : asked)
	{
		if (each.answered)
			continue;
		waiting = true;
		if (each.sends < 3 && elapsed >= sends[each.sends])
		{
			const auto request = binding_request(each.id);
			channel.send(each.server, request.data(), request.size());
			each.sends++;
		}
	}
	if (!waiting || elapsed >= config.timeout)
		finished = true;
}

address client::mapped() const
{
	for (const auto &[server, seen] : answers_)
		if (!seen.empty())
			return seen;
	return {};
}

mapping_behaviour client::behaviour() const
{
	// (two servers of different hosts: the same server's two ports would tell nothing new for a cone that filters)
	std::vector<std::pair<std::string, address>> seen;
	for (const auto &[server, mapped] : answers_)
		if (!mapped.empty())
			seen.emplace_back(server.substr(0, server.rfind(':')), mapped);
	for (size_t a = 0; a < seen.size(); a++)
		for (size_t b = a + 1; b < seen.size(); b++)
			if (seen[a].first != seen[b].first)
			{
				const bool same_family = (seen[a].second[0] == '[') == (seen[b].second[0] == '[');
				if (!same_family)
					continue;
				return seen[a].second == seen[b].second ? mapping_behaviour::endpoint_independent
					: mapping_behaviour::endpoint_dependent;
			}
	return mapping_behaviour::unknown;
}

} // namespace netplay::stun
