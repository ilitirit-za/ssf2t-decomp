/* Unit tests of the simulated NATs (netplay/nat_simulation.h): mapping, filtering, timeouts, hairpinning, and the
   forwarded port a router's port mapping makes */
#define CHECK_MAIN
#include "check.h"

#include "netplay/memory_transport.h"
#include "netplay/nat_simulation.h"

using namespace netplay;
using namespace std::chrono_literals;

namespace
{

std::vector<uint8_t> bytes_of(const std::string &text)
{
	return std::vector<uint8_t>(text.begin(), text.end());
}

// what an endpoint has received, as text
std::vector<std::pair<address, std::string>> drain(transport &end)
{
	std::vector<std::pair<address, std::string>> got;
	address from;
	std::vector<uint8_t> data;
	while (end.receive(from, data))
		got.emplace_back(from, std::string(data.begin(), data.end()));
	return got;
}

void say(transport &end, const address &to, const std::string &text)
{
	const auto data = bytes_of(text);
	end.send(to, data.data(), data.size());
}

} // namespace

// ---- the simulated NATs ----

TEST(nat_cones_map_one_port_and_filter_by_kind)
{
	for (const nat_type type : { nat_type::full_cone, nat_type::restricted_cone, nat_type::port_restricted_cone })
	{
		memory_network internet{ 1 };
		simulated_nat nat(internet, { type, "203.0.113.5", 30s, false, 40000 });
		auto inside = nat.host("192.168.1.2:5000");
		auto a = internet.endpoint("198.51.100.10:1"), a2 = internet.endpoint("198.51.100.10:2"),
			b = internet.endpoint("198.51.100.11:1");
		say(*inside, "198.51.100.10:1", "out");
		say(*inside, "198.51.100.12:9", "out2");    // (another destination: the same mapping for a cone)
		auto got = drain(*a);
		CHECK_EQ(got.size(), size_t(1));
		CHECK_EQ(got[0].first, address("203.0.113.5:40000"));
		CHECK_EQ(nat.mappings(), size_t(1));
		// the destination answers; another port of its host, another host
		say(*a, "203.0.113.5:40000", "reply");
		say(*a2, "203.0.113.5:40000", "same host, other port");
		say(*b, "203.0.113.5:40000", "stranger");
		got = drain(*inside);
		const size_t expected = type == nat_type::full_cone ? 3 : type == nat_type::restricted_cone ? 2 : 1;
		CHECK_EQ(got.size(), expected);
		CHECK_EQ(got[0].first, address("198.51.100.10:1"));
		CHECK_EQ(got[0].second, std::string("reply"));
		CHECK_EQ(nat.filtered(), uint64_t(3 - expected));
	}
}

TEST(nat_symmetric_maps_a_port_per_destination)
{
	memory_network internet{ 2 };
	simulated_nat nat(internet, { nat_type::symmetric, "203.0.113.5", 30s, false, 40000 });
	auto inside = nat.host("192.168.1.2:5000");
	auto a = internet.endpoint("198.51.100.10:1"), b = internet.endpoint("198.51.100.11:1");
	say(*inside, "198.51.100.10:1", "to a");
	say(*inside, "198.51.100.11:1", "to b");
	CHECK_EQ(nat.mappings(), size_t(2));
	const auto at_a = drain(*a), at_b = drain(*b);
	CHECK(at_a.size() == 1 && at_b.size() == 1);
	CHECK(at_a[0].first != at_b[0].first);
	CHECK_EQ(nat.mapped("192.168.1.2:5000", "198.51.100.11:1"), at_b[0].first);
	// b answering to the port a was sent from: not its mapping's destination
	say(*b, at_a[0].first, "wrong port");
	say(*b, at_b[0].first, "right port");
	const auto got = drain(*inside);
	CHECK_EQ(got.size(), size_t(1));
	CHECK_EQ(got[0].second, std::string("right port"));
}

TEST(nat_mappings_time_out_without_outbound_traffic)
{
	memory_network internet{ 3 };
	simulated_nat nat(internet, { nat_type::full_cone, "203.0.113.5", 2s, false, 40000 });
	auto inside = nat.host("192.168.1.2:5000");
	auto a = internet.endpoint("198.51.100.10:1");
	time_point now{};
	say(*inside, "198.51.100.10:1", "hello");
	const auto first = drain(*a);
	CHECK(first.size() == 1 && first[0].first == address("203.0.113.5:40000"));
	// inbound traffic does not keep it
	size_t got = 0;
	for (int step = 0; step < 3; step++)
	{
		now += 1s;
		internet.set_time(now);
		say(*a, "203.0.113.5:40000", "ping");
		got += drain(*inside).size();
	}
	CHECK_EQ(got, size_t(2));    // (the third came after the mapping had gone)
	CHECK_EQ(nat.expired(), uint64_t(1));
	// the next outbound datagram has a new port
	say(*inside, "198.51.100.10:1", "again");
	const auto again = drain(*a);
	CHECK(again.size() == 1 && again[0].first == address("203.0.113.5:40001"));
}

TEST(nat_hairpinning_on_demand)
{
	for (const bool hairpin : { false, true })
	{
		memory_network internet{ 4 };
		simulated_nat nat(internet, { nat_type::full_cone, "203.0.113.5", 30s, hairpin, 40000 });
		auto one = nat.host("192.168.1.2:5000"), two = nat.host("192.168.1.3:5000");
		auto outside = internet.endpoint("198.51.100.10:1");
		say(*one, "198.51.100.10:1", "map one");
		say(*two, "198.51.100.10:1", "map two");
		const auto seen = drain(*outside);
		CHECK_EQ(seen.size(), size_t(2));
		// two to one's public address: through the NAT only when it hairpins; to one's LAN address, always
		say(*two, seen[0].first, "hairpinned");
		say(*two, "192.168.1.2:5000", "over the LAN");
		const auto got = drain(*one);
		CHECK_EQ(got.size(), size_t(hairpin ? 2 : 1));
		if (hairpin && got.size() == 2)
		{
			CHECK_EQ(got[0].first, seen[1].first);    // (as from two's public mapping)
			CHECK_EQ(got[1].first, address("192.168.1.3:5000"));
		}
	}
}

TEST(nat_forwarded_port_lets_anyone_in_and_carries_the_host_out)
{
	for (const nat_type type : { nat_type::port_restricted_cone, nat_type::symmetric })
	{
		memory_network internet{ 5 };
		simulated_nat nat(internet, { type, "203.0.113.5", 2s, false, 40000 });
		auto inside = nat.host("192.168.1.2:5000");
		CHECK_EQ(nat.forward(47744, "192.168.1.2:5000"), address("203.0.113.5:47744"));
		auto a = internet.endpoint("198.51.100.10:1"), b = internet.endpoint("198.51.100.11:1");
		// a stranger reaches it unasked
		say(*a, "203.0.113.5:47744", "hello");
		auto got = drain(*inside);
		CHECK(got.size() == 1 && got[0].second == "hello");
		// its datagrams to anyone leave from the forwarded port, even through a symmetric NAT
		say(*inside, "198.51.100.10:1", "to a");
		say(*inside, "198.51.100.11:1", "to b");
		const auto at_a = drain(*a), at_b = drain(*b);
		CHECK(at_a.size() == 1 && at_a[0].first == address("203.0.113.5:47744"));
		CHECK(at_b.size() == 1 && at_b[0].first == address("203.0.113.5:47744"));
		CHECK_EQ(nat.mapped("192.168.1.2:5000", "198.51.100.11:1"), address("203.0.113.5:47744"));
		// and it never expires
		internet.set_time(time_point{} + 60s);
		say(*b, "203.0.113.5:47744", "later");
		got = drain(*inside);
		CHECK(got.size() == 1 && got[0].second == "later");
	}
}
