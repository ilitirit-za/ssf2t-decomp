/* Unit tests of STUN (netplay/stun.h) and discovery (netplay/discovery.h): RFC 5769's sample responses parsed (IPv4
   and IPv6, with the attributes around XOR-MAPPED-ADDRESS), requests and responses round trip, the client against
   fake servers on the in-memory network behind simulated NATs (a cone: one mapping, endpoint-independent; symmetric:
   one per server), a silent server, the mux routing STUN apart from the session, and discovery with STUN on and off
   (off: nothing goes to the servers) */
#define CHECK_MAIN
#include "check.h"

#include "netplay/discovery.h"
#include "netplay/memory_transport.h"
#include "netplay/mux_transport.h"
#include "netplay/nat_simulation.h"
#include "netplay/stun.h"

#include <thread>

using namespace netplay;
using namespace std::chrono_literals;

namespace
{

const stun::transaction sample_id = { 0xb7, 0xe7, 0xa7, 0x01, 0xbc, 0x34, 0xd6, 0x86, 0xfa, 0x87, 0xdf, 0xae };

// A STUN server on the in-memory network: answers binding requests with the address they came from
struct fake_stun
{
	fake_stun(memory_network &internet, const address &where) : end(internet.endpoint(where)) {}
	void poll()
	{
		address from;
		std::vector<uint8_t> data;
		while (end->receive(from, data))
		{
			requests++;
			if (const auto id = stun::parse_binding_request(data.data(), data.size()); id && !silent)
			{
				const auto reply = stun::binding_response(*id, from);
				end->send(from, reply.data(), reply.size());
			}
		}
	}
	std::unique_ptr<transport> end;
	bool silent = false;
	int requests = 0;
};

} // namespace

TEST(rfc5769_sample_responses_parse)
{
	const std::vector<uint8_t> v4 = { 0x01, 0x01, 0x00, 0x3c, 0x21, 0x12, 0xa4, 0x42, 0xb7, 0xe7, 0xa7, 0x01, 0xbc,
		0x34, 0xd6, 0x86, 0xfa, 0x87, 0xdf, 0xae, 0x80, 0x22, 0x00, 0x0b, 0x74, 0x65, 0x73, 0x74, 0x20, 0x76, 0x65,
		0x63, 0x74, 0x6f, 0x72, 0x20, 0x00, 0x20, 0x00, 0x08, 0x00, 0x01, 0xa1, 0x47, 0xe1, 0x12, 0xa6, 0x43, 0x00,
		0x08, 0x00, 0x14, 0x2b, 0x91, 0xf5, 0x99, 0xfd, 0x9e, 0x90, 0xc3, 0x8c, 0x74, 0x89, 0xf9, 0x2a, 0xf9, 0xba,
		0x53, 0xf0, 0x6b, 0xe7, 0xd7, 0x80, 0x28, 0x00, 0x04, 0xc0, 0x7d, 0x4c, 0x96 };
	CHECK(stun::is_stun(v4.data(), v4.size()));
	const auto seen = stun::parse_binding_response(v4.data(), v4.size(), sample_id);
	CHECK(seen && *seen == address("192.0.2.1:32853"));
	// IPv6 (RFC 5769 2.3's address attribute, with SOFTWARE before it)
	const std::vector<uint8_t> v6 = { 0x01, 0x01, 0x00, 0x28, 0x21, 0x12, 0xa4, 0x42, 0xb7, 0xe7, 0xa7, 0x01, 0xbc,
		0x34, 0xd6, 0x86, 0xfa, 0x87, 0xdf, 0xae, 0x80, 0x22, 0x00, 0x0b, 0x74, 0x65, 0x73, 0x74, 0x20, 0x76, 0x65,
		0x63, 0x74, 0x6f, 0x72, 0x20, 0x00, 0x20, 0x00, 0x14, 0x00, 0x02, 0xa1, 0x47, 0x01, 0x13, 0xa9, 0xfa, 0xa5,
		0xd3, 0xf1, 0x79, 0xbc, 0x25, 0xf4, 0xb5, 0xbe, 0xd2, 0xb9, 0xd9 };
	const auto seen6 = stun::parse_binding_response(v6.data(), v6.size(), sample_id);
	CHECK(seen6 && *seen6 == address("[2001:db8:1234:5678:11:2233:4455:6677]:32853"));
	// another transaction's, an error response, a truncated one: nothing
	stun::transaction other = sample_id;
	other[0] ^= 1;
	CHECK(!stun::parse_binding_response(v4.data(), v4.size(), other));
	std::vector<uint8_t> error = v4;
	error[1] = 0x11;
	CHECK(!stun::parse_binding_response(error.data(), error.size(), sample_id));
	CHECK(!stun::is_stun(v4.data(), v4.size() - 4));
}

TEST(requests_and_responses_round_trip)
{
	const auto request = stun::binding_request(sample_id);
	CHECK_EQ(request.size(), size_t(20));
	CHECK(stun::is_stun(request.data(), request.size()));
	CHECK(stun::parse_binding_request(request.data(), request.size()) == std::optional<stun::transaction>(sample_id));
	for (const char *where : { "203.0.113.5:40000", "[2001:db8::7]:1" })
	{
		const auto reply = stun::binding_response(sample_id, where);
		CHECK(stun::parse_binding_response(reply.data(), reply.size(), sample_id) == std::optional<address>(where));
	}
	// the mux: STUN to its side, the room's to its, everything else to the session
	CHECK(mux_transport::classify(request.data(), request.size()) == mux_transport::channel::stun);
	const uint8_t session_like[] = { 'S', '2', 'N', 'P', 2, 7, 0x21, 0x12, 0xA4, 0x42, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	CHECK(mux_transport::classify(session_like, sizeof(session_like)) == mux_transport::channel::session);
	const uint8_t room_like[] = { 'S', '2', 'N', 'R', 1, 4 };
	CHECK(mux_transport::classify(room_like, sizeof(room_like)) == mux_transport::channel::room);
}

TEST(client_tells_a_cone_from_a_symmetric_nat)
{
	for (const nat_type type : { nat_type::port_restricted_cone, nat_type::symmetric })
	{
		memory_network internet{ 11 };
		internet.set_conditions({ 20ms, 5ms, 0, 0 });
		simulated_nat nat(internet, { type, "203.0.113.5", 30s, false, 40000 });
		auto inside = nat.host("192.168.1.2:47744");
		mux_transport mux(*inside);
		fake_stun one(internet, "198.51.100.1:3478"), two(internet, "198.51.100.2:3478");
		stun::client client(mux.stun(), { "198.51.100.1:3478", "198.51.100.2:3478" });
		// (a session datagram arriving meanwhile stays on the session's side)
		auto stranger = internet.endpoint("198.51.100.9:1");
		time_point now{};
		for (int step = 0; step < 200 && !client.done(); step++)
		{
			now += 10ms;
			internet.set_time(now);
			one.poll();
			two.poll();
			client.poll(now);
		}
		CHECK(client.done());
		CHECK(client.answers()[0].second.compare(0, 12, "203.0.113.5:") == 0);
		CHECK(!client.answers()[1].second.empty());
		CHECK(client.behaviour() == (type == nat_type::symmetric ? stun::mapping_behaviour::endpoint_dependent
			: stun::mapping_behaviour::endpoint_independent));
		CHECK(now < time_point{} + 200ms);    // (answered: done at once)
	}
}

TEST(client_gives_up_on_a_silent_server)
{
	memory_network internet{ 12 };
	internet.set_conditions({ 20ms, 0ms, 0, 0 });
	auto end = internet.endpoint("198.51.100.20:5000");
	mux_transport mux(*end);
	fake_stun one(internet, "198.51.100.1:3478"), two(internet, "198.51.100.2:3478");
	two.silent = true;
	stun::client client(mux.stun(), { "198.51.100.1:3478", "198.51.100.2:3478" });
	time_point now{};
	for (int step = 0; step < 300 && !client.done(); step++)
	{
		now += 10ms;
		internet.set_time(now);
		one.poll();
		two.poll();
		client.poll(now);
	}
	CHECK(client.done());
	CHECK_EQ(client.mapped(), address("198.51.100.20:5000"));
	CHECK(client.behaviour() == stun::mapping_behaviour::unknown);
	CHECK_EQ(two.requests, 3);    // (sent at 0, 300 and 900 ms)
	CHECK(now >= time_point{} + 1500ms && now < time_point{} + 1600ms);
}

TEST(discovery_uses_stun_only_when_allowed)
{
	for (const bool allowed : { true, false })
	{
		memory_network internet{ 13 };
		internet.set_conditions({ 10ms, 0ms, 0, 0 });
		simulated_nat nat(internet, { nat_type::symmetric, "203.0.113.5", 30s, false, 40000 });
		auto inside = nat.host("192.168.1.2:47744");
		mux_transport mux(*inside);
		fake_stun one(internet, "198.51.100.1:3478"), two(internet, "198.51.100.2:3478");
		discovery_config config;
		config.port_mapping = false;
		config.stun = allowed;
		config.stun_servers = { "198.51.100.1:3478", "198.51.100.2:3478" };
		config.extra = { "192.168.1.2:47744" };
		discovery find(mux, nullptr, config);
		time_point now{};
		for (int step = 0; step < 3000 && !find.done(); step++)
		{
			now += 10ms;
			internet.set_time(now);
			one.poll();
			two.poll();
			find.poll(now);
			if (!find.done())
				std::this_thread::sleep_for(std::chrono::milliseconds(1));    // (the name thread)
		}
		CHECK(find.done());
		const discovery_result &got = find.result();
		for (const std::string &note : got.notes)
			std::printf("  %s\n", note.c_str());
		if (allowed)
		{
			CHECK(got.nat == rooms::nat_kind::symmetric);
			CHECK_EQ(got.candidates.size(), size_t(2));
			CHECK(got.candidates.size() == 2 && got.candidates[1].compare(0, 12, "203.0.113.5:") == 0);
		}
		else
		{
			CHECK_EQ(one.requests + two.requests, 0);    // (no third party told anything)
			CHECK(got.nat == rooms::nat_kind::unknown);
			CHECK_EQ(got.candidates.size(), size_t(1));
		}
	}
}
