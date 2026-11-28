/**
 *    Name:        siphash.cpp
 *    Description: SipHash-2-4 and random bytes (netplay/siphash.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/siphash.h"

#include <random>

namespace netplay
{

namespace
{

uint64_t rotate(uint64_t value, int bits)
{
	return value << bits | value >> (64 - bits);
}

uint64_t little_u64(const uint8_t *bytes)
{
	uint64_t value = 0;
	for (int index = 7; index >= 0; index--)
		value = value << 8 | bytes[index];
	return value;
}

struct state
{
	uint64_t v0, v1, v2, v3;
	void round()
	{
		v0 += v1;
		v1 = rotate(v1, 13);
		v1 ^= v0;
		v0 = rotate(v0, 32);
		v2 += v3;
		v3 = rotate(v3, 16);
		v3 ^= v2;
		v0 += v3;
		v3 = rotate(v3, 21);
		v3 ^= v0;
		v2 += v1;
		v1 = rotate(v1, 17);
		v1 ^= v2;
		v2 = rotate(v2, 32);
	}
	void absorb(uint64_t word)
	{
		v3 ^= word;
		round();
		round();
		v0 ^= word;
	}
};

} // namespace

uint64_t siphash24(const hash_key &key, const uint8_t *data, size_t size)
{
	const uint64_t k0 = little_u64(key.data()), k1 = little_u64(key.data() + 8);
	state s{ k0 ^ 0x736f6d6570736575ull, k1 ^ 0x646f72616e646f6dull, k0 ^ 0x6c7967656e657261ull,
		k1 ^ 0x7465646279746573ull };
	const size_t whole = size / 8 * 8;
	for (size_t at = 0; at < whole; at += 8)
		s.absorb(little_u64(data + at));
	uint64_t last = uint64_t(size & 0xFF) << 56;
	for (size_t index = 0; index < size - whole; index++)
		last |= uint64_t(data[whole + index]) << (8 * index);
	s.absorb(last);
	s.v2 ^= 0xFF;
	for (int index = 0; index < 4; index++)
		s.round();
	return s.v0 ^ s.v1 ^ s.v2 ^ s.v3;
}

void random_bytes(uint8_t *into, size_t count)
{
	std::random_device device;
	for (size_t at = 0; at < count; at += 4)
	{
		const uint32_t word = device();
		for (size_t index = 0; index < 4 && at + index < count; index++)
			into[at + index] = uint8_t(word >> (8 * index));
	}
}

uint64_t random_u64()
{
	uint8_t bytes[8];
	random_bytes(bytes, sizeof(bytes));
	return little_u64(bytes);
}

} // namespace netplay
