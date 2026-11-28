/**
 *    Name:        siphash.h
 *    Description: SipHash-2-4 (Aumasson and Bernstein): a keyed 64-bit hash, the room's datagram tags and the invite
 *                 code's checksum; and random bytes for keys and nonces
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    Written here from the paper (no library): the key is 16 bytes, read as two little-endian 64-bit words.
 */
#ifndef NETPLAY_SIPHASH_H
#define NETPLAY_SIPHASH_H

#include <array>
#include <cstddef>
#include <cstdint>

namespace netplay
{

using hash_key = std::array<uint8_t, 16>;

uint64_t siphash24(const hash_key &key, const uint8_t *data, size_t size);

// Bytes from the system's random source (std::random_device), for secrets
void random_bytes(uint8_t *into, size_t count);
uint64_t random_u64();

} // namespace netplay

#endif
