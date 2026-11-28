/**
 *    Name:        memory_transport.cpp
 *    Description: a network in memory for tests (netplay/memory_transport.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/memory_transport.h"

namespace netplay
{

class memory_endpoint final : public transport
{
public:
	memory_endpoint(memory_network &network, address name) : network(network), name(std::move(name)) {}
	void send(const address &to, const uint8_t *data, size_t size) override { network.post(name, to, data, size); }
	bool receive(address &from, std::vector<uint8_t> &data) override { return network.take(name, from, data); }

private:
	memory_network &network;
	address name;
};

std::unique_ptr<transport> memory_network::endpoint(const address &name)
{
	queues[name];
	return std::make_unique<memory_endpoint>(*this, name);
}

void memory_network::post(const address &from, const address &to, const uint8_t *data, size_t size)
{
	std::uniform_real_distribution<double> chance(0.0, 1.0);
	if (chance(random) < conditions_.loss)
	{
		lost_++;
		return;
	}
	const int copies = chance(random) < conditions_.duplicate ? 2 : 1;
	for (int copy = 0; copy < copies; copy++)
	{
		const long jitter = conditions_.jitter.count()
			? std::uniform_int_distribution<long>(0, conditions_.jitter.count())(random) : 0;
		const time_point due = now_ + conditions_.latency + std::chrono::milliseconds(jitter);
		queues[to].emplace(due, datagram{ due, order_++, from, std::vector<uint8_t>(data, data + size) });
	}
}

bool memory_network::take(const address &at, address &from, std::vector<uint8_t> &bytes)
{
	auto &queue = queues[at];
	if (queue.empty() || queue.begin()->first > now_)
		return false;
	from = queue.begin()->second.from;
	bytes = std::move(queue.begin()->second.bytes);
	queue.erase(queue.begin());
	delivered_++;
	return true;
}

} // namespace netplay
