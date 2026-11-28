/**
 *    Name:        sockets.h
 *    Description: the few blocking socket operations port mapping needs, with timeouts, on BSD sockets or Winsock:
 *                 an IPv4 UDP socket, a TCP connection and listener, the interface address toward a host, the
 *                 default gateway, and name resolution
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    The game's own socket is netplay::udp_transport (never blocking); these are for the side work that may block,
 *    run on a thread of its own (port_mapping.h), and for the tests' fake routers. Addresses are "a.b.c.d:port".
 */
#ifndef NETPLAY_SOCKETS_H
#define NETPLAY_SOCKETS_H

#include "netplay/transport.h"

#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace netplay::net
{

using milliseconds = std::chrono::milliseconds;

// Winsock started (once; nothing elsewhere)
bool start();

class udp_socket
{
public:
	// Bound to 'ip' ("0.0.0.0": every interface) and 'port' (0: any free one); NULL when it cannot be
	static std::unique_ptr<udp_socket> open(const std::string &ip = "0.0.0.0", uint16_t port = 0);
	~udp_socket();
	udp_socket(const udp_socket &) = delete;
	udp_socket &operator=(const udp_socket &) = delete;

	uint16_t port() const { return bound_port; }
	bool send_to(const address &to, const uint8_t *data, size_t size);
	bool send_to(const address &to, const std::string &text)
	{
		return send_to(to, reinterpret_cast<const uint8_t *>(text.data()), text.size());
	}
	// The next datagram, waiting at most 'wait'
	bool receive(address &from, std::vector<uint8_t> &data, milliseconds wait);

private:
	udp_socket() = default;
	intptr_t handle = -1;
	uint16_t bound_port = 0;
};

class tcp_stream
{
public:
	// Connected to 'to' within 'timeout'; NULL otherwise
	static std::unique_ptr<tcp_stream> connect(const address &to, milliseconds timeout);
	~tcp_stream();
	tcp_stream(const tcp_stream &) = delete;
	tcp_stream &operator=(const tcp_stream &) = delete;

	bool send_all(const std::string &data, milliseconds timeout);
	// Some bytes appended to 'into', waiting at most 'wait': false on the end of the stream, an error or the timeout
	bool receive_some(std::string &into, milliseconds wait);
	bool closed() const { return ended; }

private:
	friend class tcp_listener;
	tcp_stream() = default;
	intptr_t handle = -1;
	bool ended = false;
};

class tcp_listener
{
public:
	static std::unique_ptr<tcp_listener> open(const std::string &ip, uint16_t port = 0);
	~tcp_listener();
	uint16_t port() const { return bound_port; }
	std::unique_ptr<tcp_stream> accept(milliseconds wait);

private:
	tcp_listener() = default;
	intptr_t handle = -1;
	uint16_t bound_port = 0;
};

// The address of this machine's interface that routes to 'ip' (no datagram is sent); empty when none
std::string local_address_toward(const std::string &ip);

// The IPv4 default gateway: /proc/net/route on Linux, the IP Helper's best route on Windows; empty when unknown
std::string default_gateway();
// (/proc/net/route's text: its default route's gateway, for the tests)
std::string parse_proc_net_route(const std::string &text);

// A "host:port" (a name or numbers) as numeric addresses, IPv4 first; it may block on DNS
std::vector<address> resolve(const std::string &host_port);

} // namespace netplay::net

#endif
