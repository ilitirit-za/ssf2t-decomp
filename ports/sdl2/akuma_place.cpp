/**
 *    Name:        akuma_place.cpp
 *    Description: Akuma's place on the character select screen (akuma_place.h)
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "akuma_place.h"

#include "akuma_choice.h"
#include "board_io.h"
#include "cps2/machine.h"
#include "game/data.h"
#include "game/select_place.h"
#include "game/video.h"

#include <algorithm>
#include <vector>

namespace
{

#define PORTRAIT_RECORD   0x03EA54u    /* select_portrait_draw_data_4: Akuma's portrait, the right side's, unmirrored */
#define PORTRAIT_PALETTES 0x036C48u    /* object_helpers_palette_bank_pick_data: its palettes (the right's, 16 on) */
#define PORTRAIT_PALETTE  16           /* the first of them: the right portrait's palettes are the second layer's 16-23 */
#define PLAYER_AKUMA      0x3BDu       /* u8: Akuma (char_akuma) */
#define PLACE_X           320          /* the place: its top left in the game's 384 x 224 */
#define PLACE_Y           192
#define PLACE_SIZE        32           /* with its border */
#define PICTURE_SIZE      (PLACE_SIZE - 2)
#define BORDER_RGB        0x0CCCu      /* the grid's border colour (red, green, blue: 0xCCCCCC) */
#define BACKDROP_RGB      0x058Cu      /* where the portrait is transparent: the grid's cells' blue (0x5588CC), as the
                                          screen's shows through his large portrait */
#define RAMP_STEPS        8            /* the shades from black to the backdrop, for the shrunk edges */

/* His name: the game has none for him (its strip for Akuma's colours is blank tiles), so it is made of its own
   letters, the small capitals of the other names: a and k from Blanka's, u from Ryu's, m from Cammy's */
#define NAME_STRIPS       0x03BDA2u    /* select_portrait_strip_by_char_data_2: each name's strip (0x10 bytes) */
#define NAME_PALETTE      0x0D         /* the strips' attributes: the objects' palette 13 */
#define NAME_Y            129          /* the names' top on the screen (the strips' y 0x6F) */
#define NAME_CENTRE_LEFT  49           /* the middle of a six-tile name on each side (the strips' x 1 and 287) */
#define NAME_CENTRE_RIGHT 335
#define CHAR_RYU_NAME     0
#define CHAR_BLANKA_NAME  2
#define CHAR_CAMMY_NAME   12
#define PLAYER_COLOUR     0x3B1u       /* u8: the colour (0xA and on: Akuma's, his portrait the silhouette) */
#define AKUMA_COLOUR      0xAu

/* The versus screen's names: each is an object of type 0x39 (objects/hud/hud_part_39.cpp) whose animation, by its
   player's character, is the name; for Akuma's colours it installs animation 8, which has none. The two slide in
   from the other side (object_methods::bar_side: 0xD0000 a frame, slower by 0x3800 each frame until it stops) and
   stop with their names centred at x 86 (player 1's) and 300 (player 2's), y 176, whatever the name */
#define RAM_SCENE_STEP    0xFF8000u    /* u16: 2 while the game is played (scene_step) */
#define RAM_SCENE_SUBSTEP 0xFF8004u    /* u16: 0 the choice, 4 in a match (scene_substep) */
#define SCENE_CHOICE      0
#define MATCH_VERSUS      0x04         /* curr_gamestate: the versus screen */
#define VS_CENTRE_LEFT    86
#define VS_CENTRE_RIGHT   300
#define VS_NAME_Y         176
#define VS_SLIDE_SPEED    0xD0000u
#define VS_SLIDE_SLOWING  0x3800u

/* where the grid has its border: two at each end of each row (a cursor on a cell covers its own; two cursors leave
   two of these) */
const int border_places[4][2] = { { 64, 176 }, { 64, 208 }, { 319, 176 }, { 319, 208 } };

typedef std::vector<std::vector<uint8_t>> glyph;    /* rows of 16, each pixel 0-15 (15 transparent) */
glyph name;                                          /* AKUMA, composed; empty until built */
bool built, name_built;
bool on_versus;          /* the last frame drawn was the versus screen's */
uint64_t versus_from;    /* the board's frame its first was */
uint8_t picture[PICTURE_SIZE][PICTURE_SIZE];    /* each an overlay colour: 1 on (0 the border's) */
uint16_t colours[VIDEO_OVERLAY_COLOURS];        /* their red, green and blue (the brightness the frame's) */
int colour_count;

uint16_t data16(uint32_t address)
{
	return uint16_t(game_program[address] << 8 | game_program[(address + 1) & (GAME_PROGRAM_SIZE - 1)]);
}

/* The portrait's pixels, red, green and blue each (0x1000 set: transparent), as the game would draw the record */
void portrait(std::vector<uint16_t> &pixels, int &width, int &height)
{
	const int columns = data16(PORTRAIT_RECORD), rows = data16(PORTRAIT_RECORD + 2);
	width = 16 * columns;
	height = 16 * rows;
	pixels.assign(size_t(width) * size_t(height), 0x1000u);
	uint32_t entry = PORTRAIT_RECORD + 6;
	for (int column = 0; column < columns; column++)
		for (int row = 0; row < rows; row++, entry += 4)
		{
			// (as tile_blit_words_offset_mirrored writes it: the code with 0x2000 added, then the attributes)
			const uint32_t code = uint32_t(data16(entry) + 0x2000u) & 0xFFFFu;
			const uint16_t attributes = data16(entry + 2);
			const uint8_t *tile = video_layer2_tile(code);
			const int palette = (attributes & 0x1F) - PORTRAIT_PALETTE;
			if (!tile || palette < 0 || palette >= 8)
				continue;
			for (int y = 0; y < 16; y++)
				for (int x = 0; x < 16; x++)
				{
					const int source_x = (attributes & 0x20) ? 15 - x : x, source_y = (attributes & 0x40) ? 15 - y : y;
					const uint8_t pixel = tile[source_y * 16 + source_x];
					if (pixel == 15)
						continue;
					pixels[size_t(row * 16 + y) * size_t(width) + size_t(column * 16 + x)] =
						data16(PORTRAIT_PALETTES + 2u * uint32_t(palette * 16 + pixel)) & 0x0FFFu;
				}
		}
}

/* The picture: the portrait's top square shrunk to PICTURE_SIZE by averaging (where it is transparent, the backdrop's
   colour), each pixel the nearest of the shades and its colours */
void build()
{
	std::vector<uint16_t> pixels;
	int width = 0, height = 0;
	portrait(pixels, width, height);
	built = true;
	colour_count = 1;
	colours[0] = BORDER_RGB;
	if (width == 0 || height == 0)
		return;
	// the shades from black to the backdrop (the silhouette's edges, shrunk), then the portrait's own colours, as
	// overlay colours 1 on
	std::vector<uint16_t> own;
	for (int step = 0; step <= RAMP_STEPS; step++)
		own.push_back(uint16_t(((((BACKDROP_RGB >> 8) & 15) * step / RAMP_STEPS) << 8)
			| ((((BACKDROP_RGB >> 4) & 15) * step / RAMP_STEPS) << 4) | ((BACKDROP_RGB & 15) * step / RAMP_STEPS)));
	for (uint16_t pixel : pixels)
		if (!(pixel & 0x1000u) && std::find(own.begin(), own.end(), pixel) == own.end())
			own.push_back(pixel);
	if (own.size() > size_t(VIDEO_OVERLAY_COLOURS - 1))
		own.resize(size_t(VIDEO_OVERLAY_COLOURS - 1));    // (the silhouette has far fewer)
	for (uint16_t each : own)
		colours[colour_count++] = each;
	const int side = width < height ? width : height;
	for (int y = 0; y < PICTURE_SIZE; y++)
		for (int x = 0; x < PICTURE_SIZE; x++)
		{
			int sum[3] = { 0, 0, 0 }, count = 0;
			for (int sy = y * side / PICTURE_SIZE; sy < (y + 1) * side / PICTURE_SIZE; sy++)
				for (int sx = x * side / PICTURE_SIZE; sx < (x + 1) * side / PICTURE_SIZE; sx++)
				{
					const uint16_t pixel = pixels[size_t(sy) * size_t(width) + size_t(sx)];
					const uint16_t rgb = (pixel & 0x1000u) ? BACKDROP_RGB : pixel;
					sum[0] += (rgb >> 8) & 15;
					sum[1] += (rgb >> 4) & 15;
					sum[2] += rgb & 15;
					count++;
				}
			int best = 1, best_distance = 1 << 30;
			for (int index = 1; index < colour_count && count; index++)
			{
				int distance = 0;
				for (int channel = 0; channel < 3; channel++)
				{
					const int own_value = (colours[index] >> (8 - 4 * channel)) & 15;
					const int difference = sum[channel] - own_value * count;
					distance += difference * difference;
				}
				if (distance < best_distance)
				{
					best_distance = distance;
					best = index;
				}
			}
			picture[y][x] = uint8_t(best);
		}
}

/* A name's strip as one picture: its tiles side by side (the record: attributes, then tiles to a 0) */
glyph strip(int character)
{
	glyph pixels(16);
	for (uint32_t at = NAME_STRIPS + 16u * uint32_t(character) + 2u; data16(at); at += 2u)
	{
		const uint8_t *tile = video_object_tile(data16(at));
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < 16; x++)
				pixels[size_t(y)].push_back(tile ? tile[y * 16 + x] : 15);
	}
	return pixels;
}

/* The cheapest way down the picture within columns [first, last], a column a row, moving at most one at a time,
   through its transparent and darkest pixels (the letters' outlines): where two kerned letters part */
std::vector<int> cut(const glyph &pixels, int first, int last)
{
	const int width = int(pixels[0].size());
	last = std::min(last, width - 1);
	auto cost = [&](int x, int y) { return pixels[size_t(y)][size_t(x)] == 15 ? 0 : 1 + pixels[size_t(y)][size_t(x)]; };
	std::vector<std::vector<int>> total(16, std::vector<int>(size_t(width), 1 << 30)), from(16, std::vector<int>(size_t(width)));
	for (int x = first; x <= last; x++)
		total[0][size_t(x)] = cost(x, 0);
	for (int y = 1; y < 16; y++)
		for (int x = first; x <= last; x++)
			for (int step = -1; step <= 1; step++)
			{
				const int before = x + step;
				if (before >= first && before <= last
					&& total[size_t(y - 1)][size_t(before)] + cost(x, y) < total[size_t(y)][size_t(x)])
				{
					total[size_t(y)][size_t(x)] = total[size_t(y - 1)][size_t(before)] + cost(x, y);
					from[size_t(y)][size_t(x)] = before;
				}
			}
	int x = first;
	for (int each = first; each <= last; each++)
		if (total[15][size_t(each)] < total[15][size_t(x)])
			x = each;
	std::vector<int> path(16);
	for (int y = 15; y >= 0; y--)
	{
		path[size_t(y)] = x;
		x = from[size_t(y)][size_t(x)];
	}
	return path;
}

/* A letter of a strip: between the cuts in the columns given (none: the strip's edge), its largest piece alone (what
   the cuts leave of its neighbours goes), its empty columns trimmed */
glyph letter(const glyph &pixels, int left_first, int left_last, int right_first, int right_last)
{
	const int width = int(pixels[0].size());
	const std::vector<int> left = left_first < 0 ? std::vector<int>(16, -1) : cut(pixels, left_first, left_last);
	const std::vector<int> right = right_first < 0 ? std::vector<int>(16, width) : cut(pixels, right_first, right_last);
	auto inside = [&](int x, int y) { return x > left[size_t(y)] && x < right[size_t(y)] && pixels[size_t(y)][size_t(x)] != 15; };
	std::vector<std::vector<int>> piece(16, std::vector<int>(size_t(width), 0));
	int pieces = 0, best = 0, best_size = 0;
	for (int y = 0; y < 16; y++)
		for (int x = 0; x < width; x++)
		{
			if (!inside(x, y) || piece[size_t(y)][size_t(x)])
				continue;
			int size = 0;
			std::vector<std::pair<int, int>> stack{ { x, y } };
			piece[size_t(y)][size_t(x)] = ++pieces;
			while (!stack.empty())
			{
				const auto [at_x, at_y] = stack.back();
				stack.pop_back();
				size++;
				for (int dy = -1; dy <= 1; dy++)
					for (int dx = -1; dx <= 1; dx++)
					{
						const int nx = at_x + dx, ny = at_y + dy;
						if (nx >= 0 && nx < width && ny >= 0 && ny < 16 && inside(nx, ny) && !piece[size_t(ny)][size_t(nx)])
						{
							piece[size_t(ny)][size_t(nx)] = pieces;
							stack.push_back({ nx, ny });
						}
					}
			}
			if (size > best_size)
			{
				best_size = size;
				best = pieces;
			}
		}
	int first = width, last = -1;
	for (int y = 0; y < 16; y++)
		for (int x = 0; x < width; x++)
			if (best && piece[size_t(y)][size_t(x)] == best)
			{
				first = std::min(first, x);
				last = std::max(last, x);
			}
	glyph out(16);
	for (int y = 0; y < 16; y++)
		for (int x = first; x <= last; x++)
			out[size_t(y)].push_back(piece[size_t(y)][size_t(x)] == best ? pixels[size_t(y)][size_t(x)] : 15);
	return out;
}

/* AKUMA: the letters one after another, each as close to the last as the font's own k and a in Blanka's name (2
   pixels in the row where they are nearest) */
void build_name()
{
	name_built = true;
	const glyph blanka = strip(CHAR_BLANKA_NAME), ryu = strip(CHAR_RYU_NAME), cammy = strip(CHAR_CAMMY_NAME);
	if (blanka[0].size() < 96 || ryu[0].size() < 48 || cammy[0].size() < 64)
		return;
	const glyph a = letter(blanka, 76, 80, -1, -1), k = letter(blanka, 60, 63, 76, 80), u = letter(ryu, 34, 44, -1, -1),
		m = letter(cammy, 26, 34, 42, 50);
	const glyph *letters[5] = { &a, &k, &u, &m, &a };
	const int gap = 2;
	std::vector<int> reach(16, -1000);    /* each row's rightmost pixel so far */
	std::vector<std::pair<const glyph *, int>> placed;
	int width = 0;
	for (const glyph *each : letters)
	{
		if ((*each)[0].empty())
			return;
		int offset = placed.empty() ? 0 : -1000;
		for (int y = 0; y < 16 && !placed.empty(); y++)
			for (int x = 0; x < int((*each)[0].size()); x++)
				if ((*each)[size_t(y)][size_t(x)] != 15)
				{
					offset = std::max(offset, reach[size_t(y)] + gap + 1 - x);
					break;
				}
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < int((*each)[0].size()); x++)
				if ((*each)[size_t(y)][size_t(x)] != 15)
					reach[size_t(y)] = std::max(reach[size_t(y)], offset + x);
		placed.push_back({ each, offset });
		width = std::max(width, offset + int((*each)[0].size()));
	}
	name.assign(16, std::vector<uint8_t>(size_t(width), 15));
	for (const auto &[each, offset] : placed)
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < int((*each)[0].size()); x++)
				if ((*each)[size_t(y)][size_t(x)] != 15)
					name[size_t(y)][size_t(offset + x)] = (*each)[size_t(y)][size_t(x)];
}

/* The grid's border colour, brightness and all, where the grid shows it (0 when it is not shown) */
uint16_t grid_border(void)
{
	for (const auto &place : border_places)
	{
		const uint16_t word = cps2_board.palette[video_overlay_entry(place[0], place[1]) % CPS2_PALETTE_ENTRIES];
		if ((word & 0x0FFFu) == BORDER_RGB)
			return word;
	}
	return 0;
}

/* The way a versus name has still to slide 'frames' after the screen began, as bar_side moves it */
int versus_slide_left(uint64_t frames)
{
	int total = 0, done = 0;
	uint32_t speed = VS_SLIDE_SPEED;
	for (uint64_t frame = 1; speed; frame++)
	{
		speed = speed > VS_SLIDE_SLOWING ? speed - VS_SLIDE_SLOWING : 0;
		total += int(speed >> 16);
		if (frame <= frames)
			done = total;
	}
	return total - done;
}

/* (the versus screen) his name where the game would have slid a name in, for each side in Akuma's colours */
void draw_versus(void)
{
	if (!on_versus)
		versus_from = cps2_board.frame;
	on_versus = true;
	const int left = versus_slide_left(cps2_board.frame - versus_from);
	for (int side = 0; side < 2 && !name.empty(); side++)
	{
		if (ram8(RAM_PLAYER(side) + PLAYER_COLOUR) < AKUMA_COLOUR)
			continue;
		const int width = int(name[0].size());
		/* (player 1's comes in from the right, player 2's from the left) */
		const int centre = side ? VS_CENTRE_RIGHT - left : VS_CENTRE_LEFT + left;
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < width; x++)
				if (name[size_t(y)][size_t(x)] != 15)
					video_overlay_put(centre - width / 2 + x, VS_NAME_Y + y,
						uint16_t(NAME_PALETTE * 16 + name[size_t(y)][size_t(x)]));
	}
}

/* (video.h's overlay) the place and the names, while the choice shows the grid; the versus screen's names */
void draw(void)
{
	const akuma_choice_state *rule = akuma_choice_current();
	if (rule && rule->banned)
		return;
	if (!name_built)
		build_name();
	if (ram16(RAM_SCENE_STEP) == 2 && ram16(RAM_SCENE_SUBSTEP) == 4 && ram16(RAM_CURR_GAMESTATE) == MATCH_VERSUS)
	{
		draw_versus();
		return;
	}
	on_versus = false;
	/* (the choice alone: the next fighter screen after a win shows the grid's border too, at a match's start) */
	if (ram16(RAM_SCENE_STEP) != 2 || ram16(RAM_SCENE_SUBSTEP) != SCENE_CHOICE)
		return;
	const uint16_t border = grid_border();
	if (!border)
		return;
	if (!built)
		build();
	for (int index = 0; index < colour_count; index++)
		video_overlay_colours[index] = uint16_t((border & 0xF000u) | colours[index]);
	for (int y = 0; y < PLACE_SIZE; y++)
		for (int x = 0; x < PLACE_SIZE; x++)
		{
			const bool edge = x == 0 || y == 0 || x == PLACE_SIZE - 1 || y == PLACE_SIZE - 1;
			video_overlay_put(PLACE_X + x, PLACE_Y + y,
				uint16_t(VIDEO_OVERLAY_ENTRY + (edge ? 0 : picture[y - 1][x - 1])));
		}
	/* his name under a side's portrait while it is his (Akuma's colours: the game's strip for them is blank), in the
	   names' own palette, so in their colours and their fades */
	for (int side = 0; side < 2 && !name.empty(); side++)
	{
		if (!(ram8(RAM_PLAYERS_IN_PLAY) & (1 << side)) || ram8(RAM_PLAYER(side) + PLAYER_COLOUR) < AKUMA_COLOUR)
			continue;
		const int width = int(name[0].size());
		const int left = (side ? NAME_CENTRE_RIGHT : NAME_CENTRE_LEFT) - width / 2;
		for (int y = 0; y < 16; y++)
			for (int x = 0; x < width; x++)
				if (name[size_t(y)][size_t(x)] != 15)
					video_overlay_put(left + x, NAME_Y + y, uint16_t(NAME_PALETTE * 16 + name[size_t(y)][size_t(x)]));
	}
}

/* (game/select_place.h) the side's cursor at the place: the rule has it there, or it has chosen Akuma */
bool cursor_there(int side)
{
	const akuma_choice_state *rule = akuma_choice_current();
	if (side < 0 || side > 1 || (rule && rule->banned))
		return false;
	return (rule && rule->phase[side] != AKUMA_CHOICE_NONE) || ram8(RAM_PLAYER(side) + PLAYER_AKUMA);
}

} // namespace

void akuma_place_enable(bool on)
{
	video_overlay_hook = on ? draw : nullptr;
	game_select_place_hook = on ? cursor_there : nullptr;
}
