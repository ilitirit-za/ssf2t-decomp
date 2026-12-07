/**
 *    Name:        room_protocol.cpp
 *    Description: the room's datagrams, encoded and decoded (netplay/room_protocol.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    One list of each kind's fields (fields(), below) serves both ways: an encoder and a decoder with the same
 *    operations walk it, so the two cannot disagree.
 */
#include "netplay/room_protocol.h"

#include "netplay/wire.h"

namespace netplay::rooms
{

namespace
{

constexpr size_t header_size = 6, tag_size = 8;

struct encoder
{
	wire::writer out;
	bool bad = false;
	void u8(uint8_t &value) { out.u8(value); }
	void u16(uint16_t &value) { out.u16(value); }
	void u32(uint32_t &value) { out.u32(value); }
	void u64(uint64_t &value) { out.u64(value); }
	void i32(int32_t &value) { out.u32(uint32_t(value)); }
	void text(std::string &value, size_t limit) { out.text(value, limit); }
	void texts(std::vector<std::string> &values, size_t count, size_t limit) { out.texts(values, count, limit); }
	void ids(std::vector<uint8_t> &values, size_t limit)
	{
		const size_t count = values.size() < limit ? values.size() : limit;
		out.u8(uint8_t(count));
		out.raw(std::span(values).first(count));
	}
	template <typename each_fn, typename T>
	void list(std::vector<T> &values, size_t limit, each_fn each)
	{
		const size_t count = values.size() < limit ? values.size() : limit;
		out.u8(uint8_t(count));
		for (size_t index = 0; index < count; index++)
			each(values[index]);
	}
	void inputs(std::vector<uint8_t> &values, uint8_t frame_bytes)
	{
		const size_t count = frame_bytes ? values.size() / frame_bytes : 0;
		out.u16(uint16_t(count));
		out.raw(std::span(values).first(count * frame_bytes));
	}
	void blob(std::vector<uint8_t> &values, size_t limit)
	{
		const size_t count = values.size() < limit ? values.size() : limit;
		out.u16(uint16_t(count));
		out.raw(std::span(values).first(count));
	}
};

struct decoder
{
	wire::reader in;
	bool &bad = in.bad;
	explicit decoder(std::span<const uint8_t> data) : in(data) {}
	void u8(uint8_t &value) { value = in.u8(); }
	void u16(uint16_t &value) { value = in.u16(); }
	void u32(uint32_t &value) { value = in.u32(); }
	void u64(uint64_t &value) { value = in.u64(); }
	void i32(int32_t &value) { value = int32_t(in.u32()); }
	void text(std::string &value, size_t limit) { value = in.text(limit); }
	void texts(std::vector<std::string> &values, size_t count, size_t limit) { values = in.texts(count, limit); }
	void ids(std::vector<uint8_t> &values, size_t limit)
	{
		const size_t count = in.u8();
		if (count > limit)
		{
			bad = true;
			return;
		}
		values.resize(count);
		in.raw(values);
	}
	template <typename each_fn, typename T>
	void list(std::vector<T> &values, size_t limit, each_fn each)
	{
		const size_t count = in.u8();
		if (count > limit)
		{
			bad = true;
			return;
		}
		values.resize(count);
		for (size_t index = 0; index < count && !bad; index++)
			each(values[index]);
	}
	void inputs(std::vector<uint8_t> &values, uint8_t frame_bytes)
	{
		const size_t count = in.u16();
		if (count > max_stream_frames || frame_bytes == 0 || frame_bytes > max_frame_bytes)
		{
			if (count != 0 || frame_bytes > max_frame_bytes)
				bad = true;
			values.clear();
			return;
		}
		values.resize(count * frame_bytes);
		in.raw(values);
	}
	void blob(std::vector<uint8_t> &values, size_t limit)
	{
		const size_t count = in.u16();
		if (count > limit)
		{
			bad = true;
			return;
		}
		values.resize(count);
		in.raw(values);
	}
};

template <typename io_t>
void fields(io_t &io, message &m)
{
	auto checksums = [&] {
		io.list(m.checksums, max_checksums, [&](std::pair<frame, uint64_t> &each) {
			io.i32(each.first);
			io.u64(each.second);
		});
	};
	switch (m.type)
	{
	case kind::join:
		io.u64(m.nonce);
		io.u32(m.game_id);
		io.u8(m.flags);
		io.u8(m.nat);
		io.u8(m.input_delay);
		io.text(m.name, max_name);
		io.texts(m.candidates, max_candidates, max_address);
		break;
	case kind::welcome:
		io.u64(m.nonce);
		io.u8(m.member);
		io.u64(m.token);
		io.u32(m.options);
		io.text(m.name, max_name);
		break;
	case kind::refuse:
		io.u64(m.nonce);
		io.u8(m.reason);
		break;
	case kind::heartbeat:
	case kind::leave:
		io.u8(m.member);
		io.u64(m.token);
		break;
	case kind::roster:
		io.u64(m.token);
		io.u32(m.revision);
		io.u8(m.champion);
		io.u32(m.match_id);
		io.list(m.members, max_members, [&](member_entry &each) {
			io.u8(each.id);
			io.u8(each.flags);
			io.u8(each.nat);
			io.u16(each.wins);
			io.text(each.name, max_name);
		});
		io.ids(m.queue, max_members);
		io.ids(m.pairs, max_members * (max_members - 1) / 2);
		break;
	case kind::closed:
		io.u64(m.token);
		io.u8(m.reason);
		break;
	case kind::introduce:
		io.u64(m.token);
		io.u8(m.other);
		io.u64(m.pair_key);
		io.texts(m.candidates, max_candidates, max_address);
		break;
	case kind::probe:
	case kind::probe_reply:
		io.u64(m.pair_key);
		io.u8(m.member);
		io.u8(m.other);
		io.u32(m.probe_nonce);
		break;
	case kind::pair_report:
		io.u8(m.member);
		io.u64(m.token);
		io.u8(m.other);
		io.u8(m.reason);
		io.u16(m.rtt_ms);
		io.text(m.via, max_address);
		break;
	case kind::match_start:
		io.u64(m.token);
		io.u32(m.match_id);
		io.u8(m.side);
		io.u8(m.other);
		io.u32(m.options);
		io.u8(m.checksum_interval);
		io.texts(m.candidates, max_candidates, max_address);
		break;
	case kind::match_ack:
		io.u8(m.member);
		io.u64(m.token);
		io.u32(m.match_id);
		break;
	case kind::match_watch:
		io.u64(m.token);
		io.u32(m.match_id);
		io.u8(m.players[0]);
		io.u8(m.players[1]);
		io.u32(m.options);
		io.u8(m.checksum_interval);
		break;
	case kind::stream:
	case kind::feed:
		if (m.type == kind::stream)
			io.u8(m.member);
		io.u64(m.token);
		io.u32(m.match_id);
		io.i32(m.start);
		io.u8(m.frame_bytes);
		io.inputs(m.inputs, m.frame_bytes);
		checksums();
		break;
	case kind::stream_ack:
		io.u64(m.token);
		io.u32(m.match_id);
		io.i32(m.inputs_through);
		io.i32(m.checksums_through);
		break;
	case kind::feed_ack:
		io.u8(m.member);
		io.u64(m.token);
		io.u32(m.match_id);
		io.i32(m.inputs_through);
		io.i32(m.checksums_through);
		break;
	case kind::match_result:
		io.u8(m.member);
		io.u64(m.token);
		io.u32(m.match_id);
		io.u8(m.reason);
		io.i32(m.frames);
		io.u64(m.checksum);
		break;
	case kind::match_end:
		io.u64(m.token);
		io.u32(m.match_id);
		io.u8(m.winner);
		io.u8(m.loser);
		io.u8(m.reason);
		io.i32(m.frames);
		break;
	case kind::notice:
		io.u64(m.token);
		io.u8(m.reason);
		io.u8(m.member);
		io.u8(m.other);
		io.text(m.text, max_text);
		break;
	case kind::desync_report:
		io.u8(m.member);
		io.u64(m.token);
		io.u32(m.match_id);
		io.i32(m.frames);
		break;
	case kind::attachment:
		io.u8(m.member);
		io.u64(m.token);
		io.u8(m.other);
		io.u32(m.total);
		io.u32(m.offset);
		io.blob(m.blob, attachment_chunk);
		break;
	case kind::attachment_ack:
		io.u8(m.member);
		io.u64(m.token);
		io.u8(m.other);
		io.u32(m.offset);
		break;
	default:
		io.bad = true;
		break;
	}
}

} // namespace

bool is_room(std::span<const uint8_t> datagram)
{
	return datagram.size() >= 4 && (uint32_t(datagram[0]) | uint32_t(datagram[1]) << 8 | uint32_t(datagram[2]) << 16
		| uint32_t(datagram[3]) << 24) == magic;
}

std::vector<uint8_t> encode(const message &sent, const hash_key &key)
{
	encoder io;
	io.out.u32(magic);
	io.out.u8(version);
	io.out.u8(uint8_t(sent.type));
	message copy = sent;
	fields(io, copy);
	io.out.u64(siphash24(key, io.out.out.data(), io.out.out.size()));
	return io.out.out;
}

std::optional<message> decode(std::span<const uint8_t> datagram, const hash_key &key)
{
	const uint8_t *data = datagram.data();
	const size_t size = datagram.size();
	if (size < header_size + tag_size || !is_room(datagram) || data[4] != version)
		return std::nullopt;
	const size_t body = size - tag_size;
	uint64_t tag = 0;
	for (int index = 7; index >= 0; index--)
		tag = tag << 8 | data[body + size_t(index)];
	if (siphash24(key, data, body) != tag)
		return std::nullopt;
	decoder io(datagram.first(body));
	io.in.at = header_size;
	message got;
	got.type = kind(data[5]);
	fields(io, got);
	if (io.bad || io.in.at != body)
		return std::nullopt;
	return got;
}

const char *refusal_text(refusal value)
{
	switch (value)
	{
	case refusal::none: return "ok";
	case refusal::full: return "the room is full";
	case refusal::wrong_game: return "the host runs another build of the game";
	case refusal::closed: return "the room has closed";
	case refusal::banned: return "the host has removed you from the room";
	}
	return "refused";
}

const char *nat_kind_name(nat_kind value)
{
	switch (value)
	{
	case nat_kind::unknown: return "unknown NAT";
	case nat_kind::open: return "open";
	case nat_kind::mapped: return "port mapped";
	case nat_kind::cone: return "cone NAT";
	case nat_kind::symmetric: return "symmetric NAT";
	}
	return "?";
}

const char *pair_state_name(pair_state value)
{
	switch (value)
	{
	case pair_state::unknown: return "unknown";
	case pair_state::probing: return "probing";
	case pair_state::direct: return "direct";
	case pair_state::failed: return "no direct path";
	case pair_state::self: return "self";
	}
	return "?";
}

const char *outcome_text(outcome value)
{
	switch (value)
	{
	case outcome::side0_won: return "player 1 won";
	case outcome::side1_won: return "player 2 won";
	case outcome::opponent_left: return "the opponent left";
	case outcome::desync: return "the games went out of step";
	case outcome::no_connection: return "the players could not connect";
	case outcome::aborted: return "the match was stopped";
	}
	return "?";
}

} // namespace netplay::rooms
