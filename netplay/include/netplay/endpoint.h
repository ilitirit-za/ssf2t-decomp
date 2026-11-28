/**
 *    Name:        endpoint.h
 *    Description: numeric IP endpoints as bytes: "1.2.3.4:5" and "[2001:db8::1]:5" parsed and written back, what
 *                 kind of address one is (private, loopback, link-local), without the system's socket library
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    An invite code carries its candidates as bytes, and the room tells LAN addresses from public ones: both need the
 *    numbers of an address, never a host name (a name is not an endpoint here: parse refuses it).
 */
#ifndef NETPLAY_ENDPOINT_H
#define NETPLAY_ENDPOINT_H

#include "netplay/transport.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace netplay
{

struct endpoint
{
	bool v6 = false;
	std::array<uint8_t, 16> ip{};    // IPv4: the first four bytes
	uint16_t port = 0;

	bool operator==(const endpoint &other) const { return v6 == other.v6 && ip == other.ip && port == other.port; }
};

// "a.b.c.d:port" or "[v6]:port" (an IPv4-mapped IPv6 address is taken as IPv4); nothing for anything else
std::optional<endpoint> parse_endpoint(const address &text);
// An IP address alone ("a.b.c.d", "v6"), port 0
std::optional<endpoint> parse_ip(const std::string &text);

// As udp_transport names it: "a.b.c.d:port", "[v6]:port" (v6 compressed, lower case)
address to_text(const endpoint &where);
std::string ip_text(const endpoint &where);

// RFC 1918, carrier-grade NAT (100.64/10), loopback, link-local, IPv6 unique-local and link-local: an address that
// means something only on its own network
bool is_private(const endpoint &where);
bool is_private_address(const address &where);
bool is_loopback(const endpoint &where);
bool is_unspecified(const endpoint &where);

} // namespace netplay

#endif
