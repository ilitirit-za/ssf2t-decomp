/* Unit tests of netplay::protocol: every kind of datagram survives encoding, and damaged ones are refused */
#define CHECK_MAIN
#include "check.h"

#include "netplay/protocol.h"

using namespace netplay::protocol;

static message round_trip(const message &sent, int input_size = 2)
{
	const std::vector<uint8_t> bytes = encode(sent);
	const auto got = decode(bytes.data(), bytes.size(), input_size);
	CHECK(got.has_value());
	return got.value_or(message{});
}

TEST(sync_request_round_trip)
{
	message sent;
	sent.type = kind::sync_request;
	sent.session = 0xDEADBEEF;
	sent.nonce = 42;
	sent.game_id = 0x5F2;
	sent.players = 2;
	sent.input_size = 2;
	sent.player = 1;
	const message got = round_trip(sent);
	CHECK(got.type == kind::sync_request);
	CHECK_EQ(got.session, 0xDEADBEEFu);
	CHECK_EQ(got.nonce, 42u);
	CHECK_EQ(got.game_id, 0x5F2u);
	CHECK_EQ(int(got.player), 1);
}

TEST(inputs_round_trip)
{
	message sent;
	sent.type = kind::inputs;
	sent.ack = -1;
	sent.start = 100;
	sent.sender_frame = 103;
	sent.advantage = -3;
	sent.input_size = 2;
	sent.input_bytes = { 1, 2, 3, 4, 5, 6 };
	const message got = round_trip(sent);
	CHECK_EQ(got.ack, -1);
	CHECK_EQ(got.start, 100);
	CHECK_EQ(got.sender_frame, 103);
	CHECK_EQ(int(got.advantage), -3);
	CHECK(got.input_bytes == sent.input_bytes);
}

TEST(checksum_and_quality_round_trip)
{
	message sum;
	sum.type = kind::checksum;
	sum.at = 330;
	sum.value = 0x0123456789ABCDEFull;
	const message got = round_trip(sum);
	CHECK_EQ(got.at, 330);
	CHECK_EQ(got.value, 0x0123456789ABCDEFull);
	message probe;
	probe.type = kind::quality;
	probe.timestamp = 123456789012ull;
	CHECK_EQ(round_trip(probe).timestamp, 123456789012ull);
}

TEST(damaged_datagrams_are_refused)
{
	message sent;
	sent.type = kind::checksum;
	std::vector<uint8_t> bytes = encode(sent);
	CHECK(!decode(bytes.data(), bytes.size() - 1, 2));            // short
	bytes.push_back(0);
	CHECK(!decode(bytes.data(), bytes.size(), 2));                // long
	bytes.pop_back();
	bytes[0] ^= 1;
	CHECK(!decode(bytes.data(), bytes.size(), 2));                // not ours
	bytes[0] ^= 1;
	bytes[4] = version + 1;
	CHECK(!decode(bytes.data(), bytes.size(), 2));                // another version
	bytes[4] = version;
	bytes[5] = 99;
	CHECK(!decode(bytes.data(), bytes.size(), 2));                // no such kind
}

TEST(inputs_of_another_size_are_refused)
{
	message sent;
	sent.type = kind::inputs;
	sent.input_size = 2;
	sent.input_bytes = { 1, 2 };
	const std::vector<uint8_t> bytes = encode(sent);
	CHECK(!decode(bytes.data(), bytes.size(), 4));
}
