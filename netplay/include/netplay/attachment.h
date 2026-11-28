/**
 *    Name:        attachment.h
 *    Description: a peer's attachment: a few kilobytes a game sends alongside the match (the port's colour sets),
 *                 in chunks sent again until acknowledged, put together in order on the other side
 *    Version:     0.1.0
 *    Created:     25-11-2026
 *    Modified:    25-11-2026
 *
 *    license:BSD-3-Clause
 *    The rollback session sends its settings::attachment to the peer (protocol.h's attachment and attachment_ack),
 *    and a room sends each member's room_config::attachment through the host to every other member
 *    (room_protocol.h's). The bytes are the game's: this library neither reads them nor waits for them; the match
 *    runs as they come, and an empty attachment is sent too (so that the other side knows there is nothing).
 */
#ifndef NETPLAY_ATTACHMENT_H
#define NETPLAY_ATTACHMENT_H

#include "netplay/types.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace netplay
{

constexpr size_t max_attachment = 16384;      // bytes at most (more is cut)
constexpr size_t attachment_chunk = 1000;     // bytes a datagram
constexpr int attachment_window = 4;          // chunks past the acknowledged sent at once
constexpr auto attachment_resend = std::chrono::milliseconds(150);

struct attachment_piece
{
	uint32_t total = 0, offset = 0;
	std::vector<uint8_t> bytes;
};

// The sending side: the chunks due (from the acknowledged on, a window of them, again after attachment_resend)
class attachment_sender
{
public:
	attachment_sender() = default;
	explicit attachment_sender(std::vector<uint8_t> bytes);

	std::vector<attachment_piece> due(time_point now);
	void acknowledged(uint32_t through);
	bool done() const { return finished; }

private:
	std::vector<uint8_t> data;
	uint32_t acked = 0;
	bool finished = false;
	time_point last{};
	bool sent_once = false;
};

// The receiving side: chunks taken in order (others dropped: they come again); 'through' the bytes it has, for the ack
class attachment_receiver
{
public:
	// false when the piece is refused (too big, or another total than the first piece's)
	bool take(const attachment_piece &piece);
	uint32_t through() const { return uint32_t(data.size()); }
	bool complete() const { return total_known && data.size() == total; }
	// the bytes, once complete; else nullptr
	const std::vector<uint8_t> *bytes() const { return complete() ? &data : nullptr; }

private:
	std::vector<uint8_t> data;
	uint32_t total = 0;
	bool total_known = false;
};

} // namespace netplay

#endif
