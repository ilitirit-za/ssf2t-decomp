/**
 *    Name:        wire.h
 *    Description: the framing every datagram protocol of the library shares: little-endian integers, short texts
 *                 (a length byte), lists of texts (a count byte), byte strings (a 16-bit length), written into a
 *                 vector and read back with bounds checks
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    A reader never reads past its end: a read beyond it, a text over its limit or with a control character, sets
 *    'bad' and gives zero or empty; a decoder checks 'bad' (and that every byte was read) once at the end.
 */
#ifndef NETPLAY_WIRE_H
#define NETPLAY_WIRE_H

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace netplay::wire
{

struct writer
{
	std::vector<uint8_t> out;
	void u8(uint8_t value) { out.push_back(value); }
	void u16(uint16_t value) { u8(uint8_t(value)); u8(uint8_t(value >> 8)); }
	void u32(uint32_t value) { u16(uint16_t(value)); u16(uint16_t(value >> 16)); }
	void u64(uint64_t value) { u32(uint32_t(value)); u32(uint32_t(value >> 32)); }
	void raw(std::span<const uint8_t> data) { out.insert(out.end(), data.begin(), data.end()); }
	void text(const std::string &value, size_t limit)
	{
		const size_t length = value.size() < limit ? value.size() : limit;
		u8(uint8_t(length));
		out.insert(out.end(), value.begin(), value.begin() + long(length));
	}
	void texts(const std::vector<std::string> &values, size_t count_limit, size_t limit)
	{
		const size_t count = values.size() < count_limit ? values.size() : count_limit;
		u8(uint8_t(count));
		for (size_t index = 0; index < count; index++)
			text(values[index], limit);
	}
	void bytes(const std::vector<uint8_t> &value)
	{
		u16(uint16_t(value.size()));
		out.insert(out.end(), value.begin(), value.end());
	}
};

struct reader
{
	std::span<const uint8_t> data;
	size_t at = 0;
	bool bad = false;

	explicit reader(std::span<const uint8_t> data) : data(data) {}
	size_t left() const { return at <= data.size() ? data.size() - at : 0; }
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
	bool raw(std::span<uint8_t> into)
	{
		if (bad || at + into.size() > data.size())
		{
			bad = true;
			return false;
		}
		for (size_t index = 0; index < into.size(); index++)
			into[index] = data[at + index];
		at += into.size();
		return true;
	}
	std::string text(size_t limit)
	{
		const size_t length = u8();
		if (bad || length > limit || at + length > data.size())
		{
			bad = true;
			return {};
		}
		std::string got(reinterpret_cast<const char *>(data.data() + at), length);
		at += length;
		// (printable text only: a name is shown, an address parsed)
		for (const char each : got)
			if (static_cast<unsigned char>(each) < 0x20 || each == 0x7F)
				bad = true;
		return got;
	}
	std::vector<std::string> texts(size_t count_limit, size_t limit)
	{
		const size_t count = u8();
		std::vector<std::string> got;
		if (count > count_limit)
		{
			bad = true;
			return got;
		}
		for (size_t index = 0; index < count && !bad; index++)
			got.push_back(text(limit));
		return got;
	}
	std::vector<uint8_t> bytes(size_t limit)
	{
		const size_t length = u16();
		if (bad || length > limit || at + length > data.size())
		{
			bad = true;
			return {};
		}
		const auto bytes = data.subspan(at, length);
		std::vector<uint8_t> got(bytes.begin(), bytes.end());
		at += length;
		return got;
	}
};

} // namespace netplay::wire

#endif
