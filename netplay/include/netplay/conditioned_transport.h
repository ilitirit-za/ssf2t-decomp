/**
 *    Name:        conditioned_transport.h
 *    Description: a transport that sends through another after a latency with jitter, losing and repeating some
 *                 datagrams by a seeded random number generator: a bad network on demand, for tests and for trying
 *                 the engine out on a good one
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    Datagrams wait in the wrapper until they are due: poll() sends those that are (a session's poll does not know of
 *    it, so the port calls it as often).
 */
#ifndef NETPLAY_CONDITIONED_TRANSPORT_H
#define NETPLAY_CONDITIONED_TRANSPORT_H

#include "netplay/memory_transport.h"
#include "netplay/transport.h"

#include <map>
#include <random>

namespace netplay
{

class conditioned_transport final : public transport
{
public:
	conditioned_transport(transport &inner, const link_conditions &conditions, uint32_t seed = 1)
		: inner(inner), conditions(conditions), random(seed) {}

	void send(const address &to, const uint8_t *data, size_t size) override
	{
		std::uniform_real_distribution<double> chance(0.0, 1.0);
		if (chance(random) < conditions.loss)
			return;
		const int copies = chance(random) < conditions.duplicate ? 2 : 1;
		for (int copy = 0; copy < copies; copy++)
		{
			const long jitter = conditions.jitter.count()
				? std::uniform_int_distribution<long>(0, conditions.jitter.count())(random) : 0;
			waiting.emplace(clock::now() + conditions.latency + std::chrono::milliseconds(jitter),
				std::make_pair(to, std::vector<uint8_t>(data, data + size)));
		}
		poll();
	}
	bool receive(address &from, std::vector<uint8_t> &data) override
	{
		poll();
		return inner.receive(from, data);
	}
	void poll()
	{
		const time_point now = clock::now();
		while (!waiting.empty() && waiting.begin()->first <= now)
		{
			const auto &[to, bytes] = waiting.begin()->second;
			inner.send(to, bytes.data(), bytes.size());
			waiting.erase(waiting.begin());
		}
	}

private:
	transport &inner;
	link_conditions conditions;
	std::mt19937 random;
	std::multimap<time_point, std::pair<address, std::vector<uint8_t>>> waiting;
};

} // namespace netplay

#endif
