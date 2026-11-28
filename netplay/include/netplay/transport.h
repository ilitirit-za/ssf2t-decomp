/**
 *    Name:        transport.h
 *    Description: how a session reaches its peer: datagrams to and from an address, which may be lost, repeated or
 *                 come out of order (a UDP socket, an in-memory network for tests, a relay)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef NETPLAY_TRANSPORT_H
#define NETPLAY_TRANSPORT_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace netplay
{

// A peer's address as the transport names it ("192.168.1.5:7000" for UDP; any text for others)
using address = std::string;

class transport
{
public:
	virtual ~transport() = default;

	// Sends a datagram (it may never arrive)
	virtual void send(const address &to, const uint8_t *data, size_t size) = 0;

	// The next datagram that has arrived, without waiting: false when none has
	virtual bool receive(address &from, std::vector<uint8_t> &data) = 0;
};

} // namespace netplay

#endif
