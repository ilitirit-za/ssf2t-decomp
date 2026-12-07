/**
 *    Name:        protocol.cpp
 *    Description: the rollback engine's datagrams, encoded and decoded (netplay/protocol.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/protocol.h"

namespace netplay::protocol
{

namespace
{

struct writer
{
	std::vector<uint8_t> out;
	void u8(uint8_t value) { out.push_back(value); }
	void u16(uint16_t value) { u8(uint8_t(value)); u8(uint8_t(value >> 8)); }
	void u32(uint32_t value) { u16(uint16_t(value)); u16(uint16_t(value >> 16)); }
	void u64(uint64_t value) { u32(uint32_t(value)); u32(uint32_t(value >> 32)); }
};

struct reader
{
	std::span<const uint8_t> data;
	size_t at = 0;
	bool bad = false;
	uint8_t u8()
	{
		if (at >= data.size())
		{
			bad = true;
			return 0;
		}
		return data[at++];
	}
	uint16_t u16() { const uint16_t low = u8(); return uint16_t(low | u8() << 8); }
	uint32_t u32() { const uint32_t low = u16(); return low | uint32_t(u16()) << 16; }
	uint64_t u64() { const uint64_t low = u32(); return low | uint64_t(u32()) << 32; }
};

} // namespace

std::vector<uint8_t> encode(const message &sent)
{
	writer out;
	out.u32(magic);
	out.u8(version);
	out.u8(uint8_t(sent.type));
	out.u32(sent.session);
	switch (sent.type)
	{
	case kind::sync_request:
		out.u32(sent.nonce);
		out.u32(sent.game_id);
		out.u32(sent.options);
		out.u8(sent.players);
		out.u8(sent.input_size);
		out.u8(sent.player);
		break;
	case kind::sync_reply:
		out.u32(sent.nonce);
		out.u32(sent.options);
		break;
	case kind::inputs:
	{
		const size_t each = sent.input_size ? sent.input_size : 1;
		out.u32(uint32_t(sent.ack));
		out.u32(uint32_t(sent.start));
		out.u32(uint32_t(sent.sender_frame));
		out.u8(uint8_t(sent.advantage));
		out.u8(sent.input_size);
		out.u16(uint16_t(sent.input_bytes.size() / each));
		out.out.insert(out.out.end(), sent.input_bytes.begin(), sent.input_bytes.end());
		break;
	}
	case kind::quality:
	case kind::quality_reply:
		out.u64(sent.timestamp);
		break;
	case kind::checksum:
		out.u32(uint32_t(sent.at));
		out.u64(sent.value);
		break;
	case kind::attachment:
		out.u32(sent.total);
		out.u32(sent.offset);
		out.u16(uint16_t(sent.blob.size()));
		out.out.insert(out.out.end(), sent.blob.begin(), sent.blob.end());
		break;
	case kind::attachment_ack:
		out.u32(sent.offset);
		break;
	case kind::keep_alive:
	case kind::leave:
		break;
	}
	return out.out;
}

std::optional<message> decode(std::span<const uint8_t> datagram, int input_size)
{
	reader in{ datagram };
	message got;
	if (in.u32() != magic || in.u8() != version || in.bad)
		return std::nullopt;
	got.type = kind(in.u8());
	got.session = in.u32();
	switch (got.type)
	{
	case kind::sync_request:
		got.nonce = in.u32();
		got.game_id = in.u32();
		got.options = in.u32();
		got.players = in.u8();
		got.input_size = in.u8();
		got.player = in.u8();
		break;
	case kind::sync_reply:
		got.nonce = in.u32();
		got.options = in.u32();
		break;
	case kind::inputs:
	{
		got.ack = frame(in.u32());
		got.start = frame(in.u32());
		got.sender_frame = frame(in.u32());
		got.advantage = int8_t(in.u8());
		got.input_size = in.u8();
		const uint16_t count = in.u16();
		if (in.bad || got.input_size != input_size || count > max_inputs_per_datagram || got.start < 0)
			return std::nullopt;
		const size_t bytes = size_t(count) * size_t(input_size);
		if (in.at + bytes > datagram.size())
			return std::nullopt;
		const auto inputs = datagram.subspan(in.at, bytes);
		got.input_bytes.assign(inputs.begin(), inputs.end());
		in.at += bytes;
		break;
	}
	case kind::quality:
	case kind::quality_reply:
		got.timestamp = in.u64();
		break;
	case kind::checksum:
		got.at = frame(in.u32());
		got.value = in.u64();
		break;
	case kind::attachment:
	{
		got.total = in.u32();
		got.offset = in.u32();
		const uint16_t bytes = in.u16();
		if (in.bad || in.at + bytes > datagram.size())
			return std::nullopt;
		const auto blob = datagram.subspan(in.at, bytes);
		got.blob.assign(blob.begin(), blob.end());
		in.at += bytes;
		break;
	}
	case kind::attachment_ack:
		got.offset = in.u32();
		break;
	case kind::keep_alive:
	case kind::leave:
		break;
	default:
		return std::nullopt;
	}
	if (in.bad || in.at != datagram.size())
		return std::nullopt;
	return got;
}

} // namespace netplay::protocol
