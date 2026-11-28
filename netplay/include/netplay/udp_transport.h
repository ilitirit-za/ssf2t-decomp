/**
 *    Name:        udp_transport.h
 *    Description: datagrams over a UDP socket (IPv4 and IPv6), not blocking; addresses as "host:port" ("[v6]:port")
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef NETPLAY_UDP_TRANSPORT_H
#define NETPLAY_UDP_TRANSPORT_H

#include "netplay/transport.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>

namespace netplay
{

class udp_transport final : public transport
{
public:
	// A socket on 'port' (0: any free one), every interface; NULL with 'error' said when it cannot be had
	static std::unique_ptr<udp_transport> open(uint16_t port, std::string &error);
	// 'preferred' when it is free (a room's game: default_game_port, port_mapping.h, so the router's mapping is the
	// same from one game to the next), any free one otherwise
	static std::unique_ptr<udp_transport> open_preferring(uint16_t preferred, std::string &error);
	~udp_transport() override;

	uint16_t port() const { return bound_port; }

	// This socket's own addresses as another on the network would reach it: the address of the interface that
	// routes toward 'toward' (the internet, say), with this socket's port; empty when there is none
	// (no datagram is sent to find it)
	std::vector<address> local_candidates(const address &toward) const;

	void send(const address &to, const uint8_t *data, size_t size) override;
	bool receive(address &from, std::vector<uint8_t> &data) override;

private:
	udp_transport() = default;
	intptr_t handle = -1;
	uint16_t bound_port = 0;
	struct resolved;
	std::map<address, std::shared_ptr<resolved>> known;    // the addresses sent to, looked up once
};

} // namespace netplay

#endif
