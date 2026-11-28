/* Unit tests of netplay::memory_network, the tests' own network: latency, loss, duplicates */
#define CHECK_MAIN
#include "check.h"

#include "netplay/memory_transport.h"

using namespace netplay;
using namespace std::chrono_literals;

TEST(delivers_after_the_latency)
{
	memory_network network;
	network.set_conditions({ 50ms, 0ms, 0, 0 });
	auto a = network.endpoint("a"), b = network.endpoint("b");
	const time_point start{};
	network.set_time(start);
	const uint8_t data[3] = { 7, 8, 9 };
	a->send("b", data, 3);
	address from;
	std::vector<uint8_t> got;
	network.set_time(start + 49ms);
	CHECK(!b->receive(from, got));
	network.set_time(start + 50ms);
	CHECK(b->receive(from, got));
	CHECK_EQ(from, std::string("a"));
	CHECK_EQ(got.size(), size_t(3));
}

TEST(loses_about_the_share_asked)
{
	memory_network network(7);
	network.set_conditions({ 0ms, 0ms, 0.25, 0 });
	auto a = network.endpoint("a"), b = network.endpoint("b");
	const uint8_t data[1] = { 1 };
	for (int index = 0; index < 4000; index++)
		a->send("b", data, 1);
	CHECK(network.lost() > 800 && network.lost() < 1200);
}

TEST(repeats_datagrams)
{
	memory_network network(3);
	network.set_conditions({ 0ms, 0ms, 0, 1.0 });
	auto a = network.endpoint("a"), b = network.endpoint("b");
	const uint8_t data[1] = { 1 };
	a->send("b", data, 1);
	address from;
	std::vector<uint8_t> got;
	CHECK(b->receive(from, got));
	CHECK(b->receive(from, got));
	CHECK(!b->receive(from, got));
}
