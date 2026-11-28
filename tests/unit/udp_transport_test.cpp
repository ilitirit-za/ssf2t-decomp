/* Unit tests of netplay::udp_transport over the loopback interface: datagrams both ways, the sender's address as the
   receiver names it, IPv4 and IPv6 names, nothing waiting when nothing came, the socket's own address toward another */
#define CHECK_MAIN
#include "check.h"

#include "netplay/udp_transport.h"

#include <chrono>
#include <thread>

using namespace netplay;

static bool wait_for(transport &at, address &from, std::vector<uint8_t> &data)
{
	for (int tries = 0; tries < 200; tries++)
	{
		if (at.receive(from, data))
			return true;
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
	}
	return false;
}

TEST(datagrams_go_both_ways_on_loopback)
{
	std::string error;
	auto a = udp_transport::open(0, error), b = udp_transport::open(0, error);
	CHECK(a && b);
	if (!a || !b)
		return;
	const uint8_t hello[5] = { 'h', 'e', 'l', 'l', 'o' };
	a->send("127.0.0.1:" + std::to_string(b->port()), hello, sizeof(hello));
	address from;
	std::vector<uint8_t> got;
	CHECK(wait_for(*b, from, got));
	CHECK_EQ(got.size(), sizeof(hello));
	CHECK_EQ(from, "127.0.0.1:" + std::to_string(a->port()));
	b->send(from, got.data(), got.size());    // (the address it came from reaches its sender)
	CHECK(wait_for(*a, from, got));
}

TEST(a_host_name_and_ipv6_reach_the_socket)
{
	std::string error;
	auto a = udp_transport::open(0, error), b = udp_transport::open(0, error);
	if (!a || !b)
		return;
	const uint8_t one[1] = { 1 };
	a->send("localhost:" + std::to_string(b->port()), one, 1);
	address from;
	std::vector<uint8_t> got;
	CHECK(wait_for(*b, from, got));
	a->send("[::1]:" + std::to_string(b->port()), one, 1);
	CHECK(wait_for(*b, from, got));
}

TEST(nothing_waits_when_nothing_came)
{
	std::string error;
	auto a = udp_transport::open(0, error);
	CHECK(a != nullptr);
	address from;
	std::vector<uint8_t> got;
	CHECK(a && !a->receive(from, got));
}

TEST(a_taken_port_is_refused)
{
	std::string error;
	auto a = udp_transport::open(0, error);
	if (!a)
		return;
	auto b = udp_transport::open(a->port(), error);
	CHECK(b == nullptr);
	CHECK(!error.empty());
}

TEST(local_candidates_name_the_interface_toward_an_address_with_this_port)
{
	std::string error;
	auto a = udp_transport::open(0, error);
	if (!a)
		return;
	const std::vector<address> toward_loopback = a->local_candidates("127.0.0.1:9");
	CHECK_EQ(toward_loopback.size(), size_t(1));
	if (!toward_loopback.empty())
		CHECK_EQ(toward_loopback[0], "127.0.0.1:" + std::to_string(a->port()));
	CHECK(a->local_candidates("no port").empty());
}
