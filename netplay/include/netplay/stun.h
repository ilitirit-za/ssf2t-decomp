/**
 *    Name:        stun.h
 *    Description: a STUN client (RFC 5389 / 8489 binding requests) over the game's own socket: the address its NAT
 *                 maps it to as public STUN servers see it, and from two servers whether that mapping is the same
 *                 for every destination (a cone) or not (symmetric)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    The client sends through mux_transport::stun() (the game's socket, so the mapping found is the game's), to each
 *    server at once, again at 300 and 900 ms, and gives up on a server at config::timeout (1.5 s). A reply is matched
 *    by its transaction id, whatever address it comes from. Servers are numeric addresses: a name is resolved
 *    beforehand (net::resolve, which may block, off the game's thread). STUN asks a third party: discovery_config
 *    lets the player turn it off.
 *    Messages: a 20-byte header (type, length, the magic cookie 0x2112A442, a 12-byte transaction id) and attributes
 *    (type, length, value padded to 4 bytes); the reply's XOR-MAPPED-ADDRESS (or the older MAPPED-ADDRESS) is read.
 */
#ifndef NETPLAY_STUN_H
#define NETPLAY_STUN_H

#include "netplay/transport.h"
#include "netplay/types.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace netplay::stun
{

constexpr uint32_t magic_cookie = 0x2112A442u;
using transaction = std::array<uint8_t, 12>;

// Whether a datagram is a STUN message (the cookie at bytes 4..7, the first two bits zero)
bool is_stun(std::span<const uint8_t> datagram);

std::vector<uint8_t> binding_request(const transaction &id);
// A binding success response's mapped address ("a.b.c.d:port" / "[v6]:port") for the transaction 'id'; nothing for
// anything else (another transaction, an error response, no address)
std::optional<address> parse_binding_response(std::span<const uint8_t> datagram, const transaction &id);
// (for fake servers) a binding success response with XOR-MAPPED-ADDRESS for 'mapped'
std::vector<uint8_t> binding_response(const transaction &id, const address &mapped);
// (for fake servers) the transaction of a binding request, when it is one
std::optional<transaction> parse_binding_request(std::span<const uint8_t> datagram);

enum class mapping_behaviour
{
	unknown,                 // fewer than two servers answered
	endpoint_independent,    // two servers saw the same address: a cone (hole punching works with most peers)
	endpoint_dependent       // they saw different ones: symmetric (a direct path only to open or cone peers)
};

const char *mapping_behaviour_name(mapping_behaviour behaviour);

struct client_config
{
	std::chrono::milliseconds timeout{ 1500 };
};

class client
{
public:
	client(transport &channel, std::vector<address> servers, client_config config = {});

	void poll(time_point now);
	bool done() const { return finished; }

	// Each server's view: its address and what it saw (empty: no answer)
	const std::vector<std::pair<address, address>> &answers() const { return answers_; }
	// The first address seen, and the behaviour once done
	address mapped() const;
	mapping_behaviour behaviour() const;

private:
	struct pending
	{
		address server;
		transaction id{};
		int sends = 0;
		bool answered = false;
	};
	transport &channel;
	client_config config;
	std::vector<pending> asked;
	std::vector<std::pair<address, address>> answers_;
	time_point started{};
	bool begun = false, finished = false;
};

} // namespace netplay::stun

#endif
