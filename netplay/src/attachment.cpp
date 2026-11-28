/**
 *    Name:        attachment.cpp
 *    Description: a peer's attachment in chunks (netplay/attachment.h)
 *    Version:     0.1.0
 *    Created:     25-11-2026
 *    Modified:    25-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/attachment.h"

#include <algorithm>

namespace netplay
{

attachment_sender::attachment_sender(std::vector<uint8_t> bytes) : data(std::move(bytes))
{
	if (data.size() > max_attachment)
		data.resize(max_attachment);
}

std::vector<attachment_piece> attachment_sender::due(time_point now)
{
	std::vector<attachment_piece> pieces;
	if (finished || (sent_once && now - last < attachment_resend))
		return pieces;
	sent_once = true;
	last = now;
	uint32_t at = acked;
	for (int count = 0; count < attachment_window; count++)
	{
		attachment_piece piece;
		piece.total = uint32_t(data.size());
		piece.offset = at;
		const size_t size = std::min(attachment_chunk, data.size() - at);
		piece.bytes.assign(data.begin() + at, data.begin() + at + size);
		pieces.push_back(std::move(piece));
		at += uint32_t(size);
		if (at >= data.size())
			break;
	}
	return pieces;
}

void attachment_sender::acknowledged(uint32_t through)
{
	if (through > data.size() || through < acked)
		return;
	acked = through;
	if (acked == data.size())
		finished = true;
	sent_once = false;    // (the next window at once)
}

bool attachment_receiver::take(const attachment_piece &piece)
{
	if (piece.total > max_attachment || piece.bytes.size() > attachment_chunk
		|| piece.offset + piece.bytes.size() > piece.total)
		return false;
	if (total_known && piece.total != total)
		return false;
	total = piece.total;
	total_known = true;
	if (piece.offset == data.size())
		data.insert(data.end(), piece.bytes.begin(), piece.bytes.end());
	return true;
}

} // namespace netplay
