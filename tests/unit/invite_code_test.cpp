/* Unit tests of invite codes (netplay/invite_code.h) and what they stand on: SipHash-2-4 against the paper's vector,
   numeric endpoints (IPv4, IPv6, mapped), Crockford base32; a code's round trip with IPv4 and IPv6 candidates, and
   every way a code is refused (not a code, damaged, mistyped, cut short, a newer version, another build, expired, no
   address) */
#define CHECK_MAIN
#include "check.h"

#include "netplay/endpoint.h"
#include "netplay/invite_code.h"
#include "netplay/siphash.h"

using namespace netplay;

namespace
{

constexpr uint32_t game_code = 0x53463254u;

invite sample()
{
	invite made;
	made.game_id = game_code;
	for (size_t index = 0; index < made.secret.size(); index++)
		made.secret[index] = uint8_t(0xA0 + index);
	made.expires = 2000000000;
	made.candidates = { "203.0.113.5:47744", "[2001:db8::5]:47744", "192.168.1.20:47744" };
	return made;
}

} // namespace

TEST(siphash_matches_the_papers_vector)
{
	hash_key key;
	for (size_t index = 0; index < key.size(); index++)
		key[index] = uint8_t(index);
	uint8_t message[15];
	for (size_t index = 0; index < sizeof(message); index++)
		message[index] = uint8_t(index);
	CHECK_EQ(siphash24(key, message, sizeof(message)), uint64_t(0xa129ca6149be45e5ull));
	// (the empty message, from the reference implementation's table)
	CHECK_EQ(siphash24(key, message, 0), uint64_t(0x726fdb47dd0e0e31ull));
}

TEST(endpoints_parse_and_print)
{
	const auto four = parse_endpoint("192.168.1.5:7000");
	CHECK(four && !four->v6 && four->port == 7000 && four->ip[3] == 5);
	CHECK_EQ(to_text(*four), address("192.168.1.5:7000"));
	const auto six = parse_endpoint("[2001:DB8:0:0:1::5]:47744");
	CHECK(six && six->v6);
	CHECK_EQ(to_text(*six), address("[2001:db8::1:0:0:5]:47744"));
	CHECK_EQ(to_text(*parse_endpoint("[::1]:9")), address("[::1]:9"));
	CHECK_EQ(to_text(*parse_endpoint("[::ffff:10.0.0.1]:9")), address("10.0.0.1:9"));    // (mapped: IPv4)
	CHECK_EQ(to_text(*parse_endpoint("[fe80::1%eth0]:9")), address("[fe80::1]:9"));
	for (const char *bad : { "example.org:7000", "1.2.3:4", "1.2.3.4", "1.2.3.256:1", "1.2.3.4:70000", "[1::2::3]:4",
			 "[::1]", "::1:5", "1.2.3.4:", "[1:2:3:4:5:6:7:8:9]:1" })
	{
		CHECK(!parse_endpoint(bad));
		if (parse_endpoint(bad))
			std::fprintf(stderr, "  parsed: %s\n", bad);
	}
	CHECK(is_private_address("10.1.2.3:1") && is_private_address("172.20.0.1:1") && is_private_address("192.168.0.1:1"));
	CHECK(is_private_address("100.64.0.1:1") && is_private_address("127.0.0.1:1") && is_private_address("[fd00::1]:1"));
	CHECK(is_private_address("[fe80::1]:1") && is_private_address("[::1]:1"));
	CHECK(!is_private_address("8.8.8.8:1") && !is_private_address("172.32.0.1:1") && !is_private_address("[2001:db8::1]:1"));
}

TEST(base32_round_trip_and_lenient_reading)
{
	for (size_t length = 0; length < 40; length++)
	{
		std::vector<uint8_t> bytes(length);
		for (size_t index = 0; index < length; index++)
			bytes[index] = uint8_t(index * 37 + length);
		std::vector<uint8_t> back;
		CHECK(base32_decode(base32_encode(bytes), back));
		CHECK(back == bytes);
	}
	std::vector<uint8_t> a, b;
	CHECK(base32_decode("01-23 abcd", a));
	CHECK(base32_decode("Ol23ABCD", b));    // (O is 0, I and L are 1, either case)
	CHECK(a == b);
	CHECK(!base32_decode("ABCU", a));            // (U is not Crockford's)
}

TEST(invite_round_trip)
{
	const invite made = sample();
	const std::string code = encode_invite(made);
	CHECK(code.compare(0, 7, "ssf2t1:") == 0);
	invite got;
	invite_problem problem;
	CHECK(decode_invite(code, game_code, 1900000000, got, problem));
	CHECK(problem == invite_problem::none);
	CHECK(got.secret == made.secret);
	CHECK_EQ(got.expires, made.expires);
	CHECK(got.candidates == made.candidates);
	// pasted in lower case, with spaces, dashes, a line break and words before it
	std::string pasted = "join my room: ";
	for (size_t index = 0; index < code.size(); index++)
	{
		pasted += char(std::tolower(static_cast<unsigned char>(code[index])));
		if (index > 7 && index % 8 == 0)
			pasted += index % 16 ? "-" : "\n ";
	}
	CHECK(decode_invite(pasted, game_code, 1900000000, got, problem));
	CHECK(got.candidates == made.candidates);
	// at most eight candidates; a name is left out (only numbers)
	invite many = made;
	many.candidates = { "example.org:1" };
	for (int index = 0; index < 12; index++)
		many.candidates.push_back("10.0.0." + std::to_string(index) + ":1");
	CHECK(decode_invite(encode_invite(many), game_code, 0, got, problem));
	CHECK_EQ(got.candidates.size(), size_t(8));
	CHECK_EQ(got.candidates[0], address("10.0.0.0:1"));
	std::printf("a code with three candidates (two IPv4, one IPv6): %zu characters\n", code.size());
}

TEST(invites_are_refused_with_reasons)
{
	const invite made = sample();
	const std::string code = encode_invite(made);
	invite got;
	invite_problem problem = invite_problem::none;
	auto refused = [&](const std::string &text, uint32_t game, uint64_t now, invite_problem expected) {
		const bool accepted = decode_invite(text, game, now, got, problem);
		CHECK(!accepted);
		CHECK(problem == expected);
		if (problem != expected)
			std::fprintf(stderr, "  expected '%s', got '%s'\n", invite_problem_text(expected), invite_problem_text(problem));
	};
	refused("K7P2QX", game_code, 0, invite_problem::not_a_code);
	refused("ssf2t1:", game_code, 0, invite_problem::malformed);
	refused(code + "U", game_code, 0, invite_problem::malformed);    // (a character base32 lacks)
	// cut short: a checksum that fails, or bits left over that base32 never writes
	CHECK(!decode_invite(code.substr(0, code.size() - 8), game_code, 0, got, problem));
	CHECK(problem == invite_problem::bad_checksum || problem == invite_problem::malformed);
	CHECK(!decode_invite(code.substr(0, 40), game_code, 0, got, problem));
	std::string typo = code;
	typo[20] = typo[20] == 'A' ? 'B' : 'A';
	refused(typo, game_code, 0, invite_problem::bad_checksum);
	refused(code, game_code + 1, 0, invite_problem::wrong_game);
	refused(code, game_code, 2000000001, invite_problem::expired);
	invite empty = made;
	empty.candidates.clear();
	refused(encode_invite(empty), game_code, 0, invite_problem::no_candidates);
	// a code of a newer version: its version byte above ours (the checksum made right for it)
	std::vector<uint8_t> bytes;
	CHECK(base32_decode(code.substr(7), bytes));
	bytes[0] = invite_version + 1;
	const hash_key key = { 's', 's', 'f', '2', 't', ' ', 'i', 'n', 'v', 'i', 't', 'e', ' ', 'v', '1', '!' };
	const uint32_t sum = uint32_t(siphash24(key, bytes.data(), bytes.size() - 4));
	for (int index = 0; index < 4; index++)
		bytes[bytes.size() - 4 + size_t(index)] = uint8_t(sum >> (8 * index));
	refused(std::string(invite_prefix) + base32_encode(bytes), game_code, 0, invite_problem::newer_version);
	// every reason has words
	for (int each = 0; each <= int(invite_problem::no_candidates); each++)
		CHECK(std::string(invite_problem_text(invite_problem(each))).size() > 1);
}
