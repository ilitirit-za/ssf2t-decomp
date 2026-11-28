/**
 *    Name:        character_art.cpp
 *    Description: a character's pictures out of the game's own data (character_art.h)
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "character_art.h"

#include "game/data.h"

#include <algorithm>
#include <map>
#include <memory>
#include <set>

namespace
{

/* the characters' animation banks (anim_loader_<name>_data), the sixteen and Akuma, then the old versions' */
const uint32_t banks[ART_CHARACTERS] = { 0x10FF46, 0x1165F6, 0x11EA44, 0x128292, 0x130C14, 0x138BAC, 0x1423F4,
	0x14B750, 0x1531EC, 0x15B564, 0x1609CE, 0x167F22, 0x16EED0, 0x177946, 0x17E8F4, 0x186478, 0x18F402 };
const uint32_t old_banks[16] = { 0x1A7840, 0x1AD9D6, 0x1B523C, 0x1BDE2C, 0x1C5E42, 0x1CCB9E, 0x1D5A6A, 0x1DE46C,
	0x1E5166, 0x1ECD1A, 0x1F1F7C, 0x1F8A80, 0x1FF4A8, 0x207536, 0x20E258, 0x2156E6 };

#define FRAME_LOOKUP   0x0C74E4u    /* frame_lookup_data: a frame list's address for each 128 frame numbers */
#define BLOCK_TILES    0x0C7BEEu    /* emit_object_tiles_data: a block's tiles less one, by its size byte */
#define RECORD_SIZE    0x18u
#define CHAR_GUILE     3
#define CHAR_KEN       4
#define CHAR_ZANGIEF   6
#define CHAR_DICTATOR  8
#define CHAR_FEI       14
#define GROUPS_MOST    256
#define ANIMATIONS_MOST 128
#define RECORDS_MOST   96
#define TILES_MOST     256
#define TRANSPARENT    15

uint16_t data16(uint32_t address)
{
	address &= GAME_PROGRAM_SIZE - 1;
	return uint16_t(game_program[address] << 8 | game_program[(address + 1) & (GAME_PROGRAM_SIZE - 1)]);
}

uint32_t data32(uint32_t address)
{
	return uint32_t(data16(address)) << 16 | data16(address + 2);
}

/* (a PC-relative operand: as the board deciphers it) */
uint16_t program16(uint32_t address)
{
	address &= GAME_PROGRAM_SIZE - 1;
	return uint16_t(game_opcodes[address] << 8 | game_opcodes[(address + 1) & (GAME_PROGRAM_SIZE - 1)]);
}

uint32_t program32(uint32_t address)
{
	return uint32_t(program16(address)) << 16 | program16(address + 2);
}

bool in_program(uint32_t address)
{
	return address < GAME_PROGRAM_FILLED && !(address & 1);
}

/* A record that can be drawn: its sprite list in the program, a tile count that makes sense */
bool record_readable(uint32_t record)
{
	if (!in_program(record) || !in_program(data32(record + 4)))
		return false;
	const uint16_t count = data16(data32(record + 4)) & 0x7FFF;
	return count > 0 && count <= TILES_MOST;
}

struct bank_art
{
	bool walked = false;
	std::vector<std::vector<art_frame>> animations;
	std::vector<uint32_t> poses;
};

bank_art art[2][ART_CHARACTERS];

/* An animation from its first record: its records until one whose frame word has its sign set (empty: not one) */
std::vector<art_frame> walk_animation(uint32_t record)
{
	std::vector<art_frame> frames;

	for (int at = 0; at < RECORDS_MOST; at++, record += RECORD_SIZE)
	{
		const uint16_t duration = data16(record);
		if (!record_readable(record) || duration == 0 || duration > 0x400)
			return at ? frames : std::vector<art_frame>();
		frames.push_back({ record, duration });
		if (data16(record + 2) & 0x8000)
			break;
	}
	return frames;
}

void walk_bank(bank_art &into, uint32_t bank)
{
	std::vector<uint32_t> groups;
	std::set<uint32_t> first_records, poses;
	int lowest = 0x7FFF;

	into.walked = true;
	if (!game_program[0] && !game_program[1] && !game_program[2] && !game_program[3])
		return;    /* (no program yet) */
	for (int group = 0; group < GROUPS_MOST && 2 * group < lowest; group++)
	{
		const int16_t offset = int16_t(program16(bank + 2 * group));
		if (offset <= 0)
			continue;
		lowest = std::min<int>(lowest, offset);
		groups.push_back(bank + uint32_t(offset));
	}
	std::sort(groups.begin(), groups.end());
	groups.erase(std::unique(groups.begin(), groups.end()), groups.end());
	for (size_t index = 0; index < groups.size(); index++)
	{
		const uint32_t table = groups[index];
		const int count = index + 1 < groups.size() ? int(groups[index + 1] - table) / 2 : ANIMATIONS_MOST;
		for (int animation = 0; animation < std::min(count, ANIMATIONS_MOST); animation++)
		{
			const int16_t offset = int16_t(data16(table + 2 * animation));
			const uint32_t first = table + uint32_t(int32_t(offset));
			if (offset == 0 || !first_records.insert(first).second)
				continue;
			std::vector<art_frame> frames = walk_animation(first);
			if (frames.empty())
				continue;
			for (const art_frame &frame : frames)
				if (poses.insert(frame.record).second)
					into.poses.push_back(frame.record);
			into.animations.push_back(std::move(frames));
		}
	}
}

bank_art &bank_of(int character, bool old)
{
	static bank_art none;

	if (character < 0 || character >= ART_CHARACTERS || (old && character >= 16))
		return none;
	bank_art &it = art[old][character];
	if (!it.walked)
		walk_bank(it, old ? old_banks[character] : banks[character]);
	return it;
}

/* pal_pick: a tile's own palette (its word's low five bits) as player 1's */
uint8_t pick_palette(int character, uint16_t word)
{
	const uint8_t palette = word & 0x1F;

	switch (character)
	{
	case CHAR_ZANGIEF: case CHAR_GUILE:
		return palette == 0x0E ? 2 : 1;
	case CHAR_DICTATOR:
		return uint8_t((palette - 0x10 + 1) & 0x1F);
	case CHAR_KEN:
		return palette == 0x0E || palette == 0x0F ? palette : 1;
	case CHAR_FEI:
		return (palette & 0x0F) == 0x0F ? palette : 1;
	default:
		return 1;
	}
}

/* A sprite out (a tile or a block of them), placed from the frame's origin, flipped as its attributes say */
void put_sprite(std::vector<art_tile> &tiles, int x, int y, uint32_t code, uint16_t attributes)
{
	const bool flip_x = attributes & 0x20, flip_y = attributes & 0x40;
	const uint8_t palette = attributes & 0x1F;
	const int nx = (attributes & 0xFF00) ? ((attributes & 0x0F00) >> 8) + 1 : 1;
	const int ny = (attributes & 0xFF00) ? ((attributes & 0xF000) >> 12) + 1 : 1;

	/* (video.cpp's blocks: the codes 1 apart across and 16 apart down, flipped the other way round) */
	for (int row = 0; row < ny; row++)
	{
		const uint32_t code_y = 0x10 * uint32_t(flip_y ? ny - 1 - row : row);
		for (int column = 0; column < nx; column++)
		{
			uint32_t tile;
			if (flip_x)
				tile = code + uint32_t(nx - 1 - column) + code_y;
			else if (flip_y)
				tile = code + uint32_t(column) + code_y;
			else
				tile = (code & ~0xFu) + ((code + uint32_t(column)) & 0xF) + code_y;
			tiles.push_back({ x + column * 16, y + row * 16, tile, palette, flip_x, flip_y });
		}
	}
}

} // namespace

const std::vector<std::vector<art_frame>> &art_animations(int character, bool old)
{
	return bank_of(character, old).animations;
}

const std::vector<uint32_t> &art_poses(int character, bool old)
{
	return bank_of(character, old).poses;
}

bool art_frame_tiles(uint32_t record, int character, std::vector<art_tile> &tiles)
{
	tiles.clear();
	if (!record_readable(record))
		return false;
	uint32_t list = data32(record + 4);
	const uint16_t first = data16(list);
	const bool own_palette = first & 0x8000;
	int count = first & 0x7FFF;
	uint16_t base = data16(list + 2);
	const uint16_t frame_number = data16(list + 4);
	uint32_t at = list + 6;
	uint32_t bank = 0;

	if (data16(at) == 0x3FFF)
	{
		bank = 0x10000;
		at += 2;
	}
	const int dx = int16_t(data16(at)), dy = int16_t(data16(at + 2));
	at += 4;

	/* frame_lookup: the tiles' offsets, x then y, a pair a tile */
	const uint32_t frames = program32(FRAME_LOOKUP + ((frame_number & 0x7F80u) >> 5));
	uint32_t offsets = frames + uint32_t(int32_t(int16_t(data16(frames + (frame_number & 0x7Fu) * 2u))));
	if (!in_program(offsets))
		return false;

	/* the record's own flips (emitted_record_place), then those of the list's word; the player faces right */
	const uint8_t flips = data16(record + 0x12) & 3;
	int shift_y = 0;
	if (own_palette)
		base &= 0xE0;
	else
	{
		if (base & 0xFF00)
			count = 1;
		const uint8_t palette = base & 0x1F;
		base = uint16_t((base & ~0x1Fu) | (palette == 0x09 || palette == 0x0F ? palette : palette == 0x11 ? 6 : 1));
	}
	if (flips)
	{
		base ^= uint16_t(flips << 5);
		shift_y = data16(record + 0x14) >> 8;
	}

	/* the tiles from the origin as the game's not flipped way has them, then mirrored for the flipped ways */
	int offset_x = 0, offset_y = 0;
	for (int guard = 0; count > 0 && guard < 4 * TILES_MOST; guard++)
	{
		const uint16_t word = data16(at);
		uint16_t attributes = base;
		uint32_t code;

		if (word == 0)
		{
			at += own_palette ? 4 : 2;
			offsets += 4;
			continue;
		}
		if (word == 0xF200)
		{
			offset_x = int16_t(data16(at + 2));
			offset_y = int16_t(data16(at + 4));
			at += 6;
			continue;
		}
		if ((word & 0xFF00) == 0xFF00)
		{
			offsets += (word & 0xFF) * 4u;
			at += 2;
			continue;
		}
		const bool block = word == 0xF000;
		if (block)
		{
			const uint16_t size = data16(at + 2);
			attributes = uint16_t((attributes & 0xFF) | size);
			count -= game_program[BLOCK_TILES + (size >> 8)];
			at += 4;
		}
		code = data16(at) + bank;
		at += 2;
		if (own_palette)
		{
			uint16_t own = data16(at);
			own = uint16_t((own & ~0x1Fu) | pick_palette(character, own));
			attributes = uint16_t(own ^ attributes);
			at += 2;
		}
		const int fx = int16_t(data16(offsets)), fy = int16_t(data16(offsets + 2));
		const int width = (attributes & 0xFF00) ? (((attributes & 0x0F00) >> 8) + 1) * 16 : 16;
		const int height = (attributes & 0xFF00) ? (((attributes & 0xF000) >> 12) + 1) * 16 : 16;
		int x = -dx + fx + offset_x, y = dy + shift_y + fy + offset_y;
		if (attributes & 0x20)
			x = -x - width;
		if (attributes & 0x40)
			y = -y - height;
		put_sprite(tiles, x, y, code, attributes);
		if (block)
		{
			offsets += 4 + uint32_t(int32_t(int16_t(data16(at)))) * 4;
			at += 2;
		}
		else
			offsets += 4;
		offset_x = offset_y = 0;
		count--;
	}
	return !tiles.empty();
}

const uint8_t *art_tile_pixels(uint32_t code)
{
	/* (video.cpp's 16 x 16 tiles: four planes, rows of 64 bits) */
	static std::map<uint32_t, std::unique_ptr<uint8_t[]>> unpacked;
	const uint32_t count = uint32_t(uint64_t(GAME_GRAPHICS_SIZE) * 8 / (4 * 16 * 16));

	code %= count;
	std::unique_ptr<uint8_t[]> &pixels = unpacked[code];
	if (!pixels)
	{
		pixels = std::make_unique<uint8_t[]>(256);
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 16; x++)
			{
				const uint64_t at = uint64_t(code) * (4 * 16 * 16) + uint64_t(y) * 64 + uint32_t(x / 8) * 32
					+ uint32_t(x % 8);
				uint8_t pixel = 0;
				for (int plane = 0; plane < 4; plane++)
				{
					const uint64_t bit = at + uint32_t(24 - 8 * plane);
					if (game_graphics[bit / 8] & (0x80 >> (bit % 8)))
						pixel |= uint8_t(8 >> plane);
				}
				pixels[y * 16 + x] = pixel;
			}
	}
	return pixels.get();
}
