/**
 *    Name:        protocol.h
 *    Description: the rollback engine's datagrams: the handshake, inputs with their acknowledgement and the sender's
 *                 frame (for time sync), round-trip probes, state checksums, keep-alives, leaving, and the
 *                 peer's attachment in chunks (attachment.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    Every datagram starts with a magic number, the protocol's version, its kind and the sender's session id (a
 *    number each peer draws at random when it starts: a datagram of an earlier session is ignored). The rest is the
 *    kind's fields, little-endian; decode refuses a datagram that is short, long, of another version or no kind.
 */
#ifndef NETPLAY_PROTOCOL_H
#define NETPLAY_PROTOCOL_H

#include "netplay/types.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace netplay::protocol
{

constexpr uint32_t magic = 0x504E3253u;    // "S2NP"
constexpr uint8_t version = 3;
constexpr int max_inputs_per_datagram = 64;

enum class kind : uint8_t
{
	sync_request = 1,
	sync_reply = 2,
	inputs = 3,
	quality = 4,
	quality_reply = 5,
	checksum = 6,
	keep_alive = 7,
	leave = 8,
	attachment = 9,        // a chunk of the sender's attachment: total, offset, bytes
	attachment_ack = 10    // the receiver has the sender's attachment up to offset
};

struct message
{
	kind type = kind::keep_alive;
	uint32_t session = 0;
	// sync_request / sync_reply (a reply carries the replier's options too: the handshake may end on replies alone)
	uint32_t nonce = 0;
	uint32_t game_id = 0;
	uint32_t options = 0;
	uint8_t players = 0, input_size = 0, player = 0;
	// inputs: the sender's own inputs for start .. start + count - 1, the last of the receiver's it has (ack), its
	// current frame and how far it runs ahead of the receiver as it sees it
	frame ack = no_frame;
	frame start = 0;
	frame sender_frame = 0;
	int8_t advantage = 0;
	std::vector<uint8_t> input_bytes;    // count x input_size
	// quality / quality_reply: the sender's clock when it sent the probe, in microseconds
	uint64_t timestamp = 0;
	// checksum
	frame at = 0;
	uint64_t value = 0;
	// attachment / attachment_ack
	uint32_t total = 0, offset = 0;
	std::vector<uint8_t> blob;
};

std::vector<uint8_t> encode(const message &sent);

// The message in a datagram; 'input_size' is the session's (an inputs message's inputs are that many bytes each)
std::optional<message> decode(std::span<const uint8_t> datagram, int input_size);

} // namespace netplay::protocol

#endif
