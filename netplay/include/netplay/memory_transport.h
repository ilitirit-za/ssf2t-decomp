/**
 *    Name:        memory_transport.h
 *    Description: a network in memory for tests: endpoints by name, datagrams delivered after a latency with jitter,
 *                 or lost, repeated or reordered, by a seeded random number generator and a clock the test moves
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef NETPLAY_MEMORY_TRANSPORT_H
#define NETPLAY_MEMORY_TRANSPORT_H

#include "netplay/transport.h"
#include "netplay/types.h"

#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <random>

namespace netplay
{

struct link_conditions
{
	std::chrono::milliseconds latency{ 0 };    // one way
	std::chrono::milliseconds jitter{ 0 };     // added at random, 0 .. jitter
	double loss = 0;                           // the chance a datagram is lost
	double duplicate = 0;                      // the chance it arrives twice
};

class memory_network
{
public:
	explicit memory_network(uint32_t seed = 1) : random(seed) {}

	// The conditions every datagram meets (from now on)
	void set_conditions(const link_conditions &conditions) { conditions_ = conditions; }

	// The test's clock: datagrams due by then can be received
	void set_time(time_point now) { now_ = now; }
	time_point time() const { return now_; }

	// An endpoint of the network, by its address
	std::unique_ptr<transport> endpoint(const address &name);

	uint64_t delivered() const { return delivered_; }
	uint64_t lost() const { return lost_; }

private:
	struct datagram
	{
		time_point due;
		uint64_t order;
		address from;
		std::vector<uint8_t> bytes;
	};
	friend class memory_endpoint;
	void post(const address &from, const address &to, const uint8_t *data, size_t size);
	bool take(const address &at, address &from, std::vector<uint8_t> &bytes);

	std::mt19937 random;
	link_conditions conditions_;
	time_point now_{};
	uint64_t order_ = 0, delivered_ = 0, lost_ = 0;
	std::map<address, std::multimap<time_point, datagram>> queues;
};

} // namespace netplay

#endif
