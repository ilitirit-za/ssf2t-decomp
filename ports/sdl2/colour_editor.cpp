/**
 *    Name:        colour_editor.cpp
 *    Description: the colour editor (colour_editor.h)
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 *    The screen is laid out on a page of 1280 x 720 scaled to the picture: the characters down the left; the
 *    character's colours (the buttons it is chosen with) across the top, and its custom colours' row under them (the
 *    one shown, New: a copy of the colours shown, Rename, Delete); the character drawn large below them, with
 *    its animation's controls under it; on the right the five palettes of sixteen, the colour chosen (the game's and
 *    the set's side by side), its red, green and blue as sixteen steps each, and the editor's buttons.
 *    The character is drawn as runs of rectangles, a run a row of pixels of one colour, so a change shows at once
 *    with nothing to make again; the colour chosen blinks for a moment after it is chosen. A colour is shown at full
 *    brightness (the game's records leave the brightness to the fades). The palettes past the character's five
 *    (a few frames use the game's own) are drawn as the board has them now, and cannot be chosen.
 *    Changes are kept for each character until saved (Save, or Ctrl+S: every character changed, each its own file)
 *    or let go; leaving with changes asks which.
 */
#include "colour_editor.h"

#include "character_art.h"
#include "colours.h"
#include "controls.h"
#include "display.h"
#include "frontend.h"
#include "letters.h"

#include "cps2/machine.h"

#include <SDL.h>

#include <algorithm>
#include <string>
#include <vector>

#include <ctype.h>
#include <stdio.h>
#include <string.h>

namespace
{

/* ---- the page ---- */

#define PAGE_WIDTH   1280
#define PAGE_HEIGHT  720
#define CANVAS       240     /* the character's square, in the game's pixels */
#define ANCHOR_Y     216     /* where the character stands in it */
#define TICK_MS      16.67
#define BLINK_MS     900     /* the colour chosen blinks this long after it is chosen */
#define BLINK_PERIOD 150
#define STATUS_MS    4000

const char *const character_names[COLOURS_CHARACTERS] = { "Ryu", "E. Honda", "Blanka", "Guile", "Ken", "Chun-Li",
	"Zangief", "Dhalsim", "M. Bison", "Sagat", "Balrog", "Vega", "Cammy", "T. Hawk", "Fei Long", "Dee Jay", "Akuma" };
const char *const colour_names[COLOURS_INDICES] = { "LP", "MP", "HP", "LK", "MK", "HK", "Start", "Hold", "Old 1",
	"Old 2", "CPU 1", "CPU 2" };
const char *const colour_words[COLOURS_INDICES] = { "Light Punch", "Medium Punch", "Heavy Punch", "Light Kick",
	"Medium Kick", "Heavy Kick", "Start", "a button held", "the old version (1)", "the old version (2)",
	"the computer's (1)", "the computer's (2)" };

const SDL_Color white = { 255, 255, 255, 255 }, normal = { 200, 200, 200, 255 }, dim = { 110, 110, 120, 255 },
	chosen = { 255, 210, 40, 255 }, panel = { 34, 34, 44, 255 }, button_face = { 52, 52, 66, 255 },
	button_hot = { 74, 74, 96, 255 }, focus_frame = { 255, 210, 40, 255 }, backdrop = { 18, 18, 24, 255 };
const SDL_Color backgrounds[3] = { { 40, 40, 48, 255 }, { 150, 150, 160, 255 }, { 70, 110, 90, 255 } };

enum focus_kind
{
	FOCUS_CHARACTERS, FOCUS_COLOURS, FOCUS_CUSTOMS, FOCUS_SWATCHES, FOCUS_SLIDERS, FOCUS_POSE, FOCUS_BUTTONS, FOCUSES
};

enum action_kind
{
	DO_GAME_COLOUR, DO_RESET_ALL, DO_UNDO, DO_REDO, DO_COPY, DO_PASTE, DO_SAVE, DO_BACK,
	DO_ANIM_PREV, DO_FRAME_PREV, DO_PLAY, DO_FRAME_NEXT, DO_ANIM_NEXT, DO_FIND, DO_COMPARE,
	DO_ACTIONS
};

const char *const action_names[DO_ACTIONS] = { "Revert", "Reset", "Undo", "Redo", "Copy", "Paste", "Save",
	"Back", "<<", "<", "Play", ">", ">>", "Find", "Compare" };
/* (the names as the sizes of the buttons under the character are worked out: Play's longest, Pause) */
const char *const pose_names[DO_ACTIONS] = { "", "", "", "", "", "", "", "", "<<", "<", "Pause", ">", ">>", "Find",
	"Compare" };
#define BUTTON_ACTIONS 8    /* DO_GAME_COLOUR to DO_BACK: the right side's; the rest under the character */

/* the custom colours' row: the one shown (the previous, the next), and a new one, its name, its removal */
enum custom_part
{
	CUSTOM_PREV, CUSTOM_NAME, CUSTOM_NEXT, CUSTOM_NEW, CUSTOM_RENAME, CUSTOM_DELETE, CUSTOM_PARTS
};
const char *const custom_names[CUSTOM_PARTS] = { "<", "", ">", "New", "Rename", "Delete" };

enum ask_kind
{
	ASK_LEAVE, ASK_DELETE
};

struct edit
{
	int character, colour, palette, entry;
	uint16_t before, after;
};

/* the editor's state */
int character, colour, palette, entry;
int animation, frame;
bool playing, comparing;
double play_ms;
int frame_ticks_left;
Uint32 last_ms;
int focus = FOCUS_SWATCHES, channel, button = DO_SAVE, pose_button = DO_PLAY;
std::vector<edit> undos, redos;
int clipboard = -1;
bool dirty[COLOURS_CHARACTERS];
Uint32 blink_from;
int background;
char status[160];
Uint32 status_ms;
bool leaving, quitting;
bool asking;              /* leaving with changes: Save, Discard or Cancel; or a custom colour's removal */
int answer, ask_kind;
bool naming;              /* a custom colour's name being typed */
std::string name_typed;
int custom_shown, custom_part = CUSTOM_NAME;
bool dragging;            /* a slider held down by the mouse */
int hover_palette = -1, hover_entry = -1;

/* the character as drawn: its pixels' palettes and entries, for the pointer */
uint16_t canvas[CANVAS][CANVAS];    /* board palette << 4 | entry, 0xFFFF none */
int canvas_shift_x, canvas_shift_y;
SDL_Rect view = { 0, 0, CANVAS, CANVAS };    /* the part of the canvas shown: the animation's extent */
bool used[COLOURS_PALETTES][COLOURS_ENTRIES];

/* the page's scale into the picture */
float scale_f = 1;
int text_scale = 1, out_width, out_height, offset_x, offset_y;

SDL_Rect page_rect(int x, int y, int w, int h)
{
	const SDL_Rect r = { offset_x + int(x * scale_f), offset_y + int(y * scale_f), int((x + w) * scale_f) - int(x
		* scale_f), int((y + h) * scale_f) - int(y * scale_f) };
	return r;
}

bool inside(SDL_Rect r, int x, int y)
{
	return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

void lay_out(void)
{
	display_output_size(&out_width, &out_height);
	scale_f = std::min(out_width / float(PAGE_WIDTH), out_height / float(PAGE_HEIGHT));
	offset_x = (out_width - int(PAGE_WIDTH * scale_f)) / 2;
	offset_y = (out_height - int(PAGE_HEIGHT * scale_f)) / 2;
	text_scale = std::max(1, int(scale_f * 1.6f + 0.5f));
}

/* ---- the places of things, on the page ---- */

SDL_Rect character_row(int index) { return page_rect(24, 116 + index * 28, 200, 26); }
SDL_Rect colour_button(int index)
{
	/* (the six buttons' narrower than the rest, whose names are longer) */
	return index < 6 ? page_rect(248 + index * 64, 72, 62, 32) : page_rect(632 + (index - 6) * 104, 72, 102, 32);
}
SDL_Rect custom_rect(int part)
{
	static const int lefts[CUSTOM_PARTS] = { 340, 380, 712, 752, 880, 1008 },
		widths[CUSTOM_PARTS] = { 36, 328, 36, 120, 120, 120 };
	return page_rect(lefts[part], 114, widths[part], 32);
}
SDL_Rect preview_rect(void) { return page_rect(248, 156, 480, 440); }
SDL_Rect swatch_rect(int row, int column) { return page_rect(776 + column * 30, 156 + row * 36, 28, 28); }
SDL_Rect compare_rect(int which) { return page_rect(752 + which * 124, 380, 116, 40); }
SDL_Rect slider_cell(int which, int value) { return page_rect(800 + value * 24, 432 + which * 34, 24, 28); }
SDL_Rect action_rect(int action)
{
	if (action < BUTTON_ACTIONS)
		return page_rect(752 + (action % 4) * 128, 544 + (action / 4) * 38, 120, 32);
	static const int lefts[] = { 248, 296, 344, 424, 472, 520, 596 }, widths[] = { 44, 44, 76, 44, 44, 72, 132 };
	const int at = action - DO_ANIM_PREV;
	return page_rect(lefts[at], 606, widths[at], 32);
}

/* ---- the colours ---- */

uint32_t rgb_of(uint16_t word)
{
	return uint32_t(((word >> 8) & 15) * 0x11) << 16 | uint32_t(((word >> 4) & 15) * 0x11) << 8
		| uint32_t((word & 15) * 0x11);
}

SDL_Color colour_of(uint32_t rgb)
{
	const SDL_Color c = { Uint8(rgb >> 16), Uint8(rgb >> 8), Uint8(rgb), 255 };
	return c;
}

int rows_of(void)
{
	return colours_rows(character, colour);
}

uint16_t game_rgb(int row, int index)
{
	return uint16_t(colours_game(character, colour, row, index) & 0x0FFF);
}

/* The set's colour of the entry, or the game's where the set keeps it */
uint16_t shown_rgb(int row, int index)
{
	const uint16_t rgb = colours_get(character, colour, row, index);
	return rgb == COLOURS_KEEP ? game_rgb(row, index) : rgb;
}

bool changed(int row, int index)
{
	return colours_get(character, colour, row, index) != COLOURS_KEEP;
}

bool colour_changed(int which)
{
	for (int row = 0; row < COLOURS_PALETTES; row++)
		for (int index = 0; index < COLOURS_ENTRIES; index++)
			if (colours_get(character, which, row, index) != COLOURS_KEEP)
				return true;
	return false;
}

void say(const char *text)
{
	snprintf(status, sizeof(status), "%s", text);
	status_ms = SDL_GetTicks();
}

/* The entry's colour as the set's, its game's colour letting the set's go; an undo step */
void put_colour(int row, int index, uint16_t rgb, bool undoable)
{
	const uint16_t before = shown_rgb(row, index);

	if (row >= rows_of() || rgb == before)
		return;
	colours_set(character, colour, row, index, rgb == game_rgb(row, index) ? COLOURS_KEEP : rgb);
	dirty[character] = true;
	if (undoable)
	{
		undos.push_back({ character, colour, row, index, before, rgb });
		redos.clear();
	}
}

void choose_entry(int row, int index)
{
	if (row < 0 || row >= std::max(1, rows_of()))
		return;
	palette = row;
	entry = (index + COLOURS_ENTRIES) % COLOURS_ENTRIES;
	blink_from = SDL_GetTicks();
}

/* ---- the character and its animations ---- */

bool editing_custom(void)
{
	return colour >= COLOURS_INDICES;
}

bool old_art(void)
{
	const int base = colours_slot_base(character, colour);
	return (base == 8 || base == 9) && character < 16;
}

const std::vector<std::vector<art_frame>> &animations(void)
{
	return art_animations(character, old_art());
}

uint32_t record_shown(void)
{
	const auto &all = animations();
	if (all.empty())
		return 0;
	const auto &frames = all[size_t(animation) % all.size()];
	return frames[size_t(frame) % frames.size()].record;
}

void start_frame(void)
{
	const auto &all = animations();
	frame_ticks_left = all.empty() ? 1 : all[size_t(animation) % all.size()][size_t(frame) %
		all[size_t(animation) % all.size()].size()].duration;
	play_ms = 0;
}

void step_animation(int step)
{
	const int count = int(animations().size());
	if (!count)
		return;
	animation = ((animation + step) % count + count) % count;
	frame = 0;
	start_frame();
}

void step_frame(int step)
{
	const auto &all = animations();
	if (all.empty())
		return;
	const int count = int(all[size_t(animation) % all.size()].size());
	frame += step;
	if (frame >= count)
	{
		if (playing)
			frame = 0;
		else
		{
			step_animation(1);
			return;
		}
	}
	else if (frame < 0)
	{
		step_animation(-1);
		frame = int(all[size_t(animation) % all.size()].size()) - 1;
	}
	start_frame();
}

/* The frame's pixels into the canvas, the animation placed so that all of its frames fit where they can */
void draw_canvas(uint32_t record)
{
	static std::vector<art_tile> tiles;
	static int placed_character = -1, placed_animation = -1;
	static bool placed_old;

	for (auto &row : canvas)
		for (uint16_t &pixel : row)
			pixel = 0xFFFF;
	memset(used, 0, sizeof(used));
	if (placed_character != character || placed_animation != animation || placed_old != old_art())
	{
		/* (the animation's extent, to keep it still in the square as it plays) */
		int left = 0, right = 0, top = 0, bottom = 0;
		const auto &all = animations();
		if (!all.empty())
			for (const art_frame &each : all[size_t(animation) % all.size()])
				if (art_frame_tiles(each.record, character, tiles))
					for (const art_tile &tile : tiles)
					{
						left = std::min(left, tile.x);
						right = std::max(right, tile.x + 16);
						top = std::min(top, tile.y);
						bottom = std::max(bottom, tile.y + 16);
					}
		canvas_shift_x = CANVAS / 2;
		if (right - left <= CANVAS)
			canvas_shift_x = std::clamp(canvas_shift_x, -left, CANVAS - right);
		canvas_shift_y = ANCHOR_Y;
		if (bottom - top <= CANVAS)
			canvas_shift_y = std::clamp(canvas_shift_y, -top, CANVAS - bottom);
		/* (shown square, a margin round it, never less than half the canvas: a small frame is not blown up) */
		const int size = std::clamp(std::max(right - left, bottom - top) + 24, CANVAS / 2, CANVAS);
		view.w = view.h = size;
		view.x = std::clamp(canvas_shift_x + (left + right) / 2 - size / 2, 0, CANVAS - size);
		view.y = std::clamp(canvas_shift_y + (top + bottom) / 2 - size / 2, 0, CANVAS - size);
		placed_character = character;
		placed_animation = animation;
		placed_old = old_art();
	}
	if (!record || !art_frame_tiles(record, character, tiles))
		return;
	for (size_t index = tiles.size(); index-- > 0;)
	{
		const art_tile &tile = tiles[index];
		const uint8_t *pixels = art_tile_pixels(tile.code);
		for (int y = 0; y < 16; y++)
		{
			const int at_y = canvas_shift_y + tile.y + y;
			if (at_y < 0 || at_y >= CANVAS)
				continue;
			for (int x = 0; x < 16; x++)
			{
				const int at_x = canvas_shift_x + tile.x + x;
				const uint8_t pixel = pixels[(tile.flip_y ? 15 - y : y) * 16 + (tile.flip_x ? 15 - x : x)];
				if (pixel == 15 || at_x < 0 || at_x >= CANVAS)
					continue;
				canvas[at_y][at_x] = uint16_t(tile.palette << 4 | pixel);
			}
		}
	}
	for (auto &row : canvas)
		for (uint16_t pixel : row)
			if (pixel != 0xFFFF && (pixel >> 4) >= 1 && (pixel >> 4) <= COLOURS_PALETTES)
				used[(pixel >> 4) - 1][pixel & 15] = true;
}

/* The canvas's colours as they are drawn, by its pixels' values: the set's colours (or the game's, comparing), the
   chosen one blinking */
uint32_t drawn_rgb[32 * 16];

void make_drawn_colours(bool blink_on)
{
	for (int board = 0; board < 32; board++)
		for (int index = 0; index < 16; index++)
		{
			uint32_t &rgb = drawn_rgb[board * 16 + index];
			const int row = board - 1;
			if (board < 1 || board > COLOURS_PALETTES)
				rgb = rgb_of(uint16_t(cps2_board.palette[board * 16 + index] & 0x0FFF));
			else if (blink_on && row == palette && index == entry)
				rgb = 0xFFFFFF ^ rgb_of(shown_rgb(row, index));
			else
				rgb = rgb_of(comparing ? game_rgb(row, index) : shown_rgb(row, index));
		}
}

/* The next frame (from the one after this) that uses the colour chosen */
void find_colour(void)
{
	static std::vector<art_tile> tiles;
	const auto &all = animations();
	size_t total = 0, at = 0;

	for (size_t a = 0; a < all.size(); a++)
	{
		if (a < size_t(animation))
			at += all[a].size();
		total += all[a].size();
	}
	at += size_t(frame);
	for (size_t step = 1; step <= total; step++)
	{
		size_t index = (at + step) % total, a = 0;
		while (index >= all[a].size())
			index -= all[a++].size();
		if (!art_frame_tiles(all[a][index].record, character, tiles))
			continue;
		for (const art_tile &tile : tiles)
		{
			if (tile.palette != palette + 1)
				continue;
			const uint8_t *pixels = art_tile_pixels(tile.code);
			for (int p = 0; p < 256; p++)
				if (pixels[p] == entry)
				{
					animation = int(a);
					frame = int(index);
					playing = false;
					start_frame();
					return;
				}
		}
	}
	say("No frame of this character uses that colour");
}

/* ---- the choices ---- */

void choose_character(int which)
{
	character = (which + COLOURS_CHARACTERS) % COLOURS_CHARACTERS;
	custom_shown = 0;
	if (editing_custom() || colours_rows(character, colour) <= 0)
		colour = 0;
	animation = frame = 0;
	start_frame();
	choose_entry(std::min(palette, std::max(0, rows_of() - 1)), entry);
}

/* A colour index to edit (one the character has: past those it has not, by 'step') */
void choose_colour(int which, int step = 1)
{
	const bool was_old = old_art();
	for (int tries = 0; tries < COLOURS_INDICES; tries++, which += step)
	{
		const int index = (which % COLOURS_INDICES + COLOURS_INDICES) % COLOURS_INDICES;
		if (colours_rows(character, index) > 0)
		{
			colour = index;
			break;
		}
	}
	if (was_old != old_art())
	{
		animation = frame = 0;
		start_frame();
	}
	choose_entry(std::min(palette, std::max(0, rows_of() - 1)), entry);
}

/* The next or the previous colour index (from a custom colour: the first or the last) */
void step_colour(int step)
{
	choose_colour(editing_custom() ? (step > 0 ? 0 : COLOURS_INDICES - 1) : colour + step, step);
}

/* A custom colour of the character's to edit (the one shown in the row) */
void choose_custom(int index)
{
	const int count = colours_custom_count(character);
	if (!count)
	{
		say("No custom colours yet: New makes one of the colours shown");
		return;
	}
	const bool was_old = old_art();
	custom_shown = (index % count + count) % count;
	colour = COLOURS_INDICES + custom_shown;
	if (was_old != old_art())
	{
		animation = frame = 0;
		start_frame();
	}
	choose_entry(std::min(palette, std::max(0, rows_of() - 1)), entry);
}

/* The undo steps of the character's custom colours let go (their places in the list move as they change) */
void forget_custom_steps(void)
{
	for (std::vector<edit> *steps : { &undos, &redos })
		steps->erase(std::remove_if(steps->begin(), steps->end(), [](const edit &step) {
			return step.character == character && step.colour >= COLOURS_INDICES;
		}), steps->end());
}

void start_naming(void)
{
	if (!editing_custom())
	{
		say("Choose a custom colour first (New makes one)");
		return;
	}
	naming = true;
	name_typed = colours_custom_name(character, colour - COLOURS_INDICES);
	SDL_StartTextInput();
}

void finish_naming(bool keep)
{
	if (keep)
	{
		const int index = colours_custom_rename(character, colour - COLOURS_INDICES, name_typed.c_str());
		if (index < 0)
		{
			say("That name cannot be used: another has it, or it has other than letters, digits, spaces, - and _");
			return;
		}
		forget_custom_steps();
		dirty[character] = true;
		choose_custom(index);
	}
	naming = false;
	SDL_StopTextInput();
}

void custom_act(int part)
{
	switch (part)
	{
	case CUSTOM_PREV: choose_custom(custom_shown - 1); break;
	case CUSTOM_NAME: choose_custom(custom_shown); break;
	case CUSTOM_NEXT: choose_custom(custom_shown + 1); break;
	case CUSTOM_NEW:
	{
		const int index = colours_custom_add(character, colour);
		if (index < 0)
			return;
		forget_custom_steps();
		dirty[character] = true;
		choose_custom(index);
		char line[96];
		snprintf(line, sizeof(line), "%s: a copy of the colours shown (Rename names it)",
			colours_custom_name(character, index));
		say(line);
		break;
	}
	case CUSTOM_RENAME: start_naming(); break;
	case CUSTOM_DELETE:
		if (!editing_custom())
			say("Choose a custom colour first");
		else
		{
			asking = true;
			ask_kind = ASK_DELETE;
			answer = 1;
		}
		break;
	default:
		break;
	}
}

void set_channel(int which, int value)
{
	const uint16_t rgb = shown_rgb(palette, entry);
	const int shift = 8 - 4 * which;
	value = std::clamp(value, 0, 15);
	put_colour(palette, entry, uint16_t((rgb & ~(15 << shift)) | (value << shift)), true);
}

int channel_value(int which)
{
	return (shown_rgb(palette, entry) >> (8 - 4 * which)) & 15;
}

void undo(bool back)
{
	std::vector<edit> &from = back ? undos : redos, &to = back ? redos : undos;
	if (from.empty())
	{
		say(back ? "Nothing to undo" : "Nothing to redo");
		return;
	}
	const edit step = from.back();
	from.pop_back();
	if (character != step.character)
		choose_character(step.character);
	if (colour != step.colour)
	{
		if (step.colour >= COLOURS_INDICES)
			choose_custom(step.colour - COLOURS_INDICES);
		else
			choose_colour(step.colour);
	}
	put_colour(step.palette, step.entry, back ? step.before : step.after, false);
	choose_entry(step.palette, step.entry);
	to.push_back(step);
}

bool any_dirty(void)
{
	for (bool each : dirty)
		if (each)
			return true;
	return false;
}

void save_all(void)
{
	int saved = 0, failed = 0;
	for (int index = 0; index < COLOURS_CHARACTERS; index++)
		if (dirty[index])
		{
			if (colours_save(index))
			{
				dirty[index] = false;
				saved++;
			}
			else
				failed++;
		}
	char line[160];
	if (failed)
		snprintf(line, sizeof(line), "%d file%s could not be written (the assets' palettes folder)", failed,
			failed == 1 ? "" : "s");
	else if (saved)
		snprintf(line, sizeof(line), "Saved %d character%s to the assets' palettes folder", saved, saved == 1 ? "" : "s");
	else
		snprintf(line, sizeof(line), "Nothing to save");
	say(line);
}

void discard_all(void)
{
	for (int index = 0; index < COLOURS_CHARACTERS; index++)
		if (dirty[index])
		{
			colours_revert(index);
			dirty[index] = false;
		}
	undos.clear();
	redos.clear();
}

void ask_to_leave(void)
{
	if (any_dirty())
	{
		asking = true;
		ask_kind = ASK_LEAVE;
		answer = 0;
	}
	else
		leaving = true;
}

void act(int action)
{
	switch (action)
	{
	case DO_GAME_COLOUR:
		put_colour(palette, entry, game_rgb(palette, entry), true);
		say("The game's own colour put back");
		break;
	case DO_RESET_ALL:
		for (int row = 0; row < rows_of(); row++)
			for (int index = 0; index < COLOURS_ENTRIES; index++)
				put_colour(row, index, game_rgb(row, index), true);
		say("This colour is the game's again (Undo brings the changes back)");
		break;
	case DO_UNDO: undo(true); break;
	case DO_REDO: undo(false); break;
	case DO_COPY:
		clipboard = shown_rgb(palette, entry);
		say("Colour copied");
		break;
	case DO_PASTE:
		if (clipboard >= 0)
			put_colour(palette, entry, uint16_t(clipboard), true);
		else
			say("Nothing copied yet");
		break;
	case DO_SAVE: save_all(); break;
	case DO_BACK: ask_to_leave(); break;
	case DO_ANIM_PREV: playing = false; step_animation(-1); break;
	case DO_FRAME_PREV: playing = false; step_frame(-1); break;
	case DO_PLAY:
		playing = !playing;
		last_ms = SDL_GetTicks();
		play_ms = 0;
		break;
	case DO_FRAME_NEXT: playing = false; step_frame(1); break;
	case DO_ANIM_NEXT: playing = false; step_animation(1); break;
	case DO_FIND: find_colour(); break;
	case DO_COMPARE: comparing = !comparing; break;
	default: break;
	}
}

/* ---- the controls ---- */

void move_focus(int step)
{
	focus = (focus + step + FOCUSES) % FOCUSES;
}

/* A direction, on the part with the focus */
void direction(int dx, int dy)
{
	switch (focus)
	{
	case FOCUS_CHARACTERS:
		if (dy)
			choose_character(character + dy);
		else if (dx > 0)
			focus = FOCUS_COLOURS;
		break;
	case FOCUS_COLOURS:
		if (dx)
			step_colour(dx);
		else if (dy > 0)
			focus = FOCUS_CUSTOMS;
		break;
	case FOCUS_CUSTOMS:
		if (dx)
			custom_part = (custom_part + dx + CUSTOM_PARTS) % CUSTOM_PARTS;
		else if (dy < 0)
			focus = FOCUS_COLOURS;
		else
			focus = FOCUS_SWATCHES;
		break;
	case FOCUS_SWATCHES:
		if (dy < 0 && palette == 0)
			focus = FOCUS_CUSTOMS;
		else if (dy > 0 && palette >= rows_of() - 1)
			focus = FOCUS_SLIDERS;
		else
			choose_entry(palette + dy, entry + dx);
		break;
	case FOCUS_SLIDERS:
		if (dx)
			set_channel(channel, channel_value(channel) + dx);
		else if (dy < 0 && channel == 0)
			focus = FOCUS_SWATCHES;
		else if (dy > 0 && channel == 2)
			focus = FOCUS_BUTTONS;
		else
			channel = std::clamp(channel + dy, 0, 2);
		break;
	case FOCUS_POSE:
		if (dx)
			pose_button = DO_ANIM_PREV + (pose_button - DO_ANIM_PREV + dx + 7) % 7;
		else if (dy < 0)
			focus = FOCUS_CHARACTERS;
		break;
	case FOCUS_BUTTONS:
		if (dx)
			button = (button + dx + BUTTON_ACTIONS) % BUTTON_ACTIONS;
		else if (dy < 0 && button < 4)
			focus = FOCUS_SLIDERS;
		else if (dy)
			button = (button + 4) % BUTTON_ACTIONS;
		break;
	default:
		break;
	}
}

void choose_here(void)
{
	if (focus == FOCUS_SWATCHES)
		focus = FOCUS_SLIDERS;
	else if (focus == FOCUS_BUTTONS)
		act(button);
	else if (focus == FOCUS_POSE)
		act(pose_button);
	else if (focus == FOCUS_CUSTOMS)
		custom_act(custom_part);
	else if (focus == FOCUS_CHARACTERS || focus == FOCUS_COLOURS)
		focus = FOCUS_SWATCHES;
}

void go_back(void)
{
	if (focus == FOCUS_SLIDERS)
		focus = FOCUS_SWATCHES;
	else
		ask_to_leave();
}

int answers(void)
{
	return ask_kind == ASK_DELETE ? 2 : 3;
}

void answer_question(int which)
{
	asking = false;
	if (ask_kind == ASK_DELETE)
	{
		if (which == 0)
		{
			colours_custom_remove(character, colour - COLOURS_INDICES);
			forget_custom_steps();
			dirty[character] = true;
			colour = 0;
			custom_shown = 0;
			choose_entry(std::min(palette, std::max(0, rows_of() - 1)), entry);
			say("The custom colour is gone (its file with Save)");
		}
		return;
	}
	if (which == 0)
	{
		save_all();
		if (!any_dirty())
			leaving = true;
	}
	else if (which == 1)
	{
		discard_all();
		leaving = true;
	}
}

SDL_Rect question_button(int which) { return page_rect((answers() == 2 ? 510 : 440) + which * 140, 384, 120, 36); }

void key_down(const SDL_KeyboardEvent *key)
{
	const SDL_Keycode code = key->keysym.sym;
	const bool ctrl = key->keysym.mod & KMOD_CTRL, shift = key->keysym.mod & KMOD_SHIFT;

	if (code == SDLK_F11 || (code == SDLK_RETURN && (key->keysym.mod & KMOD_ALT)))
	{
		frontend_toggle_full_screen();
		return;
	}
	if (asking)
	{
		if (code == SDLK_LEFT || (code == SDLK_TAB && shift))
			answer = (answer + answers() - 1) % answers();
		else if (code == SDLK_RIGHT || code == SDLK_TAB)
			answer = (answer + 1) % answers();
		else if (code == SDLK_RETURN || code == SDLK_KP_ENTER || code == SDLK_SPACE)
			answer_question(answer);
		else if (code == SDLK_ESCAPE)
			asking = false;
		return;
	}
	if (naming)
	{
		if (code == SDLK_BACKSPACE && !name_typed.empty())
			name_typed.pop_back();
		else if (code == SDLK_RETURN || code == SDLK_KP_ENTER)
			finish_naming(true);
		else if (code == SDLK_ESCAPE)
			finish_naming(false);
		return;
	}
	if (ctrl)
	{
		switch (code)
		{
		case SDLK_z: act(shift ? DO_REDO : DO_UNDO); return;
		case SDLK_y: act(DO_REDO); return;
		case SDLK_c: act(DO_COPY); return;
		case SDLK_v: act(DO_PASTE); return;
		case SDLK_s: act(DO_SAVE); return;
		default: return;
		}
	}
	switch (code)
	{
	case SDLK_UP: direction(0, -1); break;
	case SDLK_DOWN: direction(0, 1); break;
	case SDLK_LEFT: direction(-1, 0); break;
	case SDLK_RIGHT: direction(1, 0); break;
	case SDLK_TAB: move_focus(shift ? -1 : 1); break;
	case SDLK_RETURN: case SDLK_KP_ENTER:
		if (!key->repeat)
			choose_here();
		break;
	case SDLK_ESCAPE: case SDLK_BACKSPACE:
		if (!key->repeat)
			go_back();
		break;
	case SDLK_PAGEUP: choose_character(character - 1); break;
	case SDLK_PAGEDOWN: choose_character(character + 1); break;
	case SDLK_HOME: step_colour(-1); break;
	case SDLK_END: step_colour(1); break;
	case SDLK_INSERT: custom_act(CUSTOM_NEW); break;
	case SDLK_F2: custom_act(CUSTOM_RENAME); break;
	case SDLK_SPACE: if (!key->repeat) act(DO_PLAY); break;
	case SDLK_LEFTBRACKET: act(DO_FRAME_PREV); break;
	case SDLK_RIGHTBRACKET: act(DO_FRAME_NEXT); break;
	case SDLK_COMMA: act(DO_ANIM_PREV); break;
	case SDLK_PERIOD: act(DO_ANIM_NEXT); break;
	case SDLK_DELETE: act(DO_GAME_COLOUR); break;
	case SDLK_n: act(DO_FIND); break;
	case SDLK_c: if (!key->repeat) act(DO_COMPARE); break;
	case SDLK_b: background = (background + 1) % 3; break;
	case SDLK_r: set_channel(0, channel_value(0) + (shift ? -1 : 1)); break;
	case SDLK_g: set_channel(1, channel_value(1) + (shift ? -1 : 1)); break;
	case SDLK_u: set_channel(2, channel_value(2) + (shift ? -1 : 1)); break;
	default: break;
	}
}

void menu_actions(void)
{
	const unsigned actions = controls_menu_actions();

	if (naming)
		return;
	if (asking)
	{
		if (actions & MENU_LEFT)
			answer = (answer + answers() - 1) % answers();
		if (actions & MENU_RIGHT)
			answer = (answer + 1) % answers();
		if (actions & MENU_CHOOSE)
			answer_question(answer);
		else if (actions & MENU_BACK)
			asking = false;
		return;
	}
	if (actions & MENU_UP)
		direction(0, -1);
	if (actions & MENU_DOWN)
		direction(0, 1);
	if (actions & MENU_LEFT)
		direction(-1, 0);
	if (actions & MENU_RIGHT)
		direction(1, 0);
	if (actions & MENU_TAB_NEXT)
		move_focus(1);
	else if (actions & MENU_TAB_PREV)
		move_focus(-1);
	if (actions & MENU_CHOOSE)
		choose_here();
	else if (actions & MENU_BACK)
		go_back();
	else if (actions & MENU_START)
		act(DO_PLAY);
}

/* The pointer in the picture's pixels */
void pointer_at(int window_x, int window_y, int *x, int *y)
{
	int width = 1, height = 1;
	SDL_GetWindowSize(frontend_window, &width, &height);
	*x = int(int64_t(window_x) * out_width / std::max(1, width));
	*y = int(int64_t(window_y) * out_height / std::max(1, height));
}

/* The canvas's pixel under the pointer (false: none) */
bool canvas_pixel(int x, int y, int *cx, int *cy)
{
	const SDL_Rect place = preview_rect();
	if (!inside(place, x, y))
		return false;
	*cx = view.x + (x - place.x) * view.w / place.w;
	*cy = view.y + (y - place.y) * view.h / place.h;
	return *cx >= 0 && *cy >= 0 && *cx < CANVAS && *cy < CANVAS;
}

bool slider_at(int x, int y, bool any_row)
{
	for (int which = 0; which < 3; which++)
		for (int value = 0; value < 16; value++)
		{
			SDL_Rect cell = slider_cell(which, value);
			if (any_row)
			{
				cell.y = slider_cell(channel, 0).y;
				if (value == 0)
					cell.x -= cell.w * 4;
				if (value == 15)
					cell.w *= 5;
			}
			if (inside(cell, x, y))
			{
				if (!any_row)
					channel = which;
				set_channel(channel, value);
				focus = FOCUS_SLIDERS;
				return true;
			}
		}
	return false;
}

void mouse_down(int x, int y)
{
	if (asking)
	{
		for (int which = 0; which < answers(); which++)
			if (inside(question_button(which), x, y))
				answer_question(which);
		return;
	}
	if (naming)
	{
		for (int which = 0; which < 2; which++)
			if (inside(page_rect(510 + which * 140, 384, 120, 36), x, y))
				finish_naming(which == 0);
		return;
	}
	for (int part = 0; part < CUSTOM_PARTS; part++)
		if (inside(custom_rect(part), x, y))
		{
			focus = FOCUS_CUSTOMS;
			custom_part = part;
			custom_act(part);
			return;
		}
	for (int index = 0; index < COLOURS_CHARACTERS; index++)
		if (inside(character_row(index), x, y))
		{
			focus = FOCUS_CHARACTERS;
			choose_character(index);
			return;
		}
	for (int index = 0; index < COLOURS_INDICES; index++)
		if (inside(colour_button(index), x, y))
		{
			focus = FOCUS_COLOURS;
			if (colours_rows(character, index) > 0)
				choose_colour(index);
			return;
		}
	for (int row = 0; row < rows_of(); row++)
		for (int index = 0; index < COLOURS_ENTRIES; index++)
			if (inside(swatch_rect(row, index), x, y))
			{
				focus = FOCUS_SWATCHES;
				choose_entry(row, index);
				return;
			}
	if (slider_at(x, y, false))
	{
		dragging = true;
		return;
	}
	for (int action = 0; action < DO_ACTIONS; action++)
		if (inside(action_rect(action), x, y))
		{
			if (action < BUTTON_ACTIONS)
			{
				focus = FOCUS_BUTTONS;
				button = action;
			}
			else
			{
				focus = FOCUS_POSE;
				pose_button = action;
			}
			act(action);
			return;
		}
	int cx, cy;
	if (canvas_pixel(x, y, &cx, &cy))
	{
		const uint16_t pixel = canvas[cy][cx];
		if (pixel != 0xFFFF && (pixel >> 4) >= 1 && (pixel >> 4) <= rows_of())
		{
			focus = FOCUS_SWATCHES;
			choose_entry((pixel >> 4) - 1, pixel & 15);
		}
		else if (pixel != 0xFFFF)
			say("That colour is one of the game's own palettes, not the character's");
	}
}

void mouse_moved(int x, int y)
{
	int cx, cy;

	hover_palette = hover_entry = -1;
	if (dragging)
	{
		slider_at(x, y, true);
		return;
	}
	if (canvas_pixel(x, y, &cx, &cy) && canvas[cy][cx] != 0xFFFF && (canvas[cy][cx] >> 4) >= 1
		&& (canvas[cy][cx] >> 4) <= rows_of())
	{
		hover_palette = (canvas[cy][cx] >> 4) - 1;
		hover_entry = canvas[cy][cx] & 15;
		return;
	}
	for (int row = 0; row < rows_of(); row++)
		for (int index = 0; index < COLOURS_ENTRIES; index++)
			if (inside(swatch_rect(row, index), x, y))
			{
				hover_palette = row;
				hover_entry = index;
				return;
			}
}

void mouse_wheel(int x, int y, int amount)
{
	if (inside(preview_rect(), x, y))
		act(amount > 0 ? DO_FRAME_PREV : DO_FRAME_NEXT);
	else
		for (int which = 0; which < 3; which++)
			if (inside(page_rect(752, 432 + which * 34, 504, 28), x, y))
				set_channel(which, channel_value(which) + (amount > 0 ? 1 : -1));
}

void handle(const SDL_Event *event)
{
	int x, y;

	controls_event(event);
	switch (event->type)
	{
	case SDL_QUIT:
		quitting = true;
		break;
	case SDL_KEYDOWN:
		key_down(&event->key);
		break;
	case SDL_TEXTINPUT:
		if (naming)
			for (const char *at = event->text.text; *at; at++)
				if (name_typed.size() < COLOURS_NAME_MOST && (isalnum((unsigned char)*at) || *at == ' ' || *at == '-'
					|| *at == '_'))
					name_typed += *at;
		break;
	case SDL_MOUSEBUTTONDOWN:
		if (event->button.button == SDL_BUTTON_LEFT)
		{
			pointer_at(event->button.x, event->button.y, &x, &y);
			mouse_down(x, y);
		}
		break;
	case SDL_MOUSEBUTTONUP:
		if (event->button.button == SDL_BUTTON_LEFT)
			dragging = false;
		break;
	case SDL_MOUSEMOTION:
		pointer_at(event->motion.x, event->motion.y, &x, &y);
		mouse_moved(x, y);
		break;
	case SDL_MOUSEWHEEL:
	{
		int window_x, window_y;
		SDL_GetMouseState(&window_x, &window_y);
		pointer_at(window_x, window_y, &x, &y);
		mouse_wheel(x, y, event->wheel.y);
		break;
	}
	default:
		break;
	}
}

/* ---- the drawing ---- */

/* A line in a box of the page: centred down it, from its left edge (8 in) or centred across it; smaller where it would
   not fit across */
void text_box(int x, int y, int w, int h, const char *line, SDL_Color colour, bool centred = false)
{
	const SDL_Rect place = page_rect(x, y, w, h);
	int size = text_scale, width = letters_width(&frontend_font, line, size);
	const int pad = centred ? 0 : int(8 * scale_f);

	while (size > 1 && width > place.w - pad)
		width = letters_width(&frontend_font, line, --size);
	letters_draw_at(&frontend_font, line, centred ? place.x + (place.w - width) / 2 : place.x + pad,
		place.y + (place.h - 16 * size) / 2, size, colour);
}

/* The letters' size at which a line fits across 'width' pixels */
int fitting(const char *line, int width)
{
	int size = text_scale;
	while (size > 1 && letters_width(&frontend_font, line, size) > width - 4)
		size--;
	return size;
}

/* A line centred in a rectangle of the picture (at 'size', else as large as fits) */
void text_in(SDL_Rect place, const char *line, SDL_Color colour, int size = 0)
{
	if (!size)
		size = fitting(line, place.w);
	const int width = letters_width(&frontend_font, line, size);
	letters_draw_at(&frontend_font, line, place.x + (place.w - width) / 2, place.y + (place.h - 16 * size) / 2, size,
		colour);
}

void frame_round(SDL_Rect r, int thickness, SDL_Color colour)
{
	const SDL_Rect sides[4] = { { r.x - thickness, r.y - thickness, r.w + 2 * thickness, thickness },
		{ r.x - thickness, r.y + r.h, r.w + 2 * thickness, thickness }, { r.x - thickness, r.y, thickness, r.h },
		{ r.x + r.w, r.y, thickness, r.h } };
	for (const SDL_Rect &side : sides)
		display_fill(side, colour);
}

int line_width(void)
{
	return std::max(1, int(2 * scale_f));
}

void draw_button(SDL_Rect place, const char *name, bool hot, bool usable, int size = 0)
{
	display_fill(place, hot ? button_hot : button_face);
	text_in(place, name, !usable ? dim : hot ? chosen : normal, size);
}

/* One size for a row of buttons: the largest at which all of their names fit */
int row_size(int first, int after, const char *const *names, SDL_Rect (*place)(int))
{
	int size = text_scale;
	for (int index = first; index < after; index++)
		size = std::min(size, fitting(names[index], place(index).w));
	return size;
}

void draw_characters(void)
{
	text_box(24, 76, 200, 32, "Character", dim);
	for (int index = 0; index < COLOURS_CHARACTERS; index++)
	{
		const SDL_Rect row = character_row(index);
		char line[48];
		if (index == character)
			display_fill(row, button_hot);
		snprintf(line, sizeof(line), "%s%s", character_names[index], dirty[index] ? " *" : "");
		text_box(24, 116 + index * 28, 200, 26, line, index == character ? chosen : normal);
	}
	if (focus == FOCUS_CHARACTERS)
		frame_round(character_row(character), line_width(), focus_frame);
}

void draw_colours(void)
{
	for (int index = 0; index < COLOURS_INDICES; index++)
	{
		const bool usable = colours_rows(character, index) > 0;
		char line[24];
		snprintf(line, sizeof(line), "%s%s", colour_names[index], usable && colour_changed(index) ? "*" : "");
		draw_button(colour_button(index), line, index == colour, usable,
			row_size(0, COLOURS_INDICES, colour_names, colour_button));
	}
	if (focus == FOCUS_COLOURS)
		frame_round(colour_button(editing_custom() ? 0 : colour), line_width(), focus_frame);
}

void draw_customs(void)
{
	const int count = colours_custom_count(character);
	char line[64];

	text_box(230, 114, 110, 32, "Custom", editing_custom() ? chosen : dim, true);
	if (count)
		snprintf(line, sizeof(line), "%s (%d of %d)", colours_custom_name(character, std::min(custom_shown, count - 1)),
			std::min(custom_shown, count - 1) + 1, count);
	else
		snprintf(line, sizeof(line), "None yet: New copies the colours shown");
	for (int part = 0; part < CUSTOM_PARTS; part++)
	{
		const bool hot = (focus == FOCUS_CUSTOMS && custom_part == part) || (part == CUSTOM_NAME && editing_custom());
		const bool usable = (part != CUSTOM_RENAME && part != CUSTOM_DELETE) || editing_custom();
		draw_button(custom_rect(part), part == CUSTOM_NAME ? line : custom_names[part], hot,
			usable && (count || part == CUSTOM_NEW || part == CUSTOM_NAME),
			part == CUSTOM_NAME ? 0 : row_size(CUSTOM_NEW, CUSTOM_PARTS, custom_names, custom_rect));
	}
	if (focus == FOCUS_CUSTOMS)
		frame_round(custom_rect(custom_part), line_width(), focus_frame);
}

void draw_naming(void)
{
	const SDL_Rect whole = { 0, 0, out_width, out_height };
	const SDL_Color shade = { 0, 0, 0, 170 }, field = { 12, 12, 18, 255 };
	static const char *const answers_shown[2] = { "OK", "Cancel" };

	display_fill(whole, shade);
	display_fill(page_rect(400, 270, 480, 170), panel);
	text_in(page_rect(400, 282, 480, 24), "The custom colour's name", white);
	display_fill(page_rect(430, 318, 420, 36), field);
	const std::string shown = name_typed + ((SDL_GetTicks() / 400) % 2 ? "_" : " ");
	text_box(430, 318, 420, 36, shown.c_str(), chosen);
	text_in(page_rect(410, 356, 460, 22), "Letters, digits, space, - and _", dim);
	for (int which = 0; which < 2; which++)
		draw_button(page_rect(510 + which * 140, 384, 120, 36), answers_shown[which], false, true);
}

void draw_preview(void)
{
	const SDL_Rect place = preview_rect();
	const Uint32 now = SDL_GetTicks();
	const bool blink_on = now - blink_from < BLINK_MS && ((now - blink_from) / BLINK_PERIOD) % 2 == 0;

	display_fill(place, backgrounds[background]);
	draw_canvas(record_shown());
	make_drawn_colours(blink_on);
	/* (a run a row of one colour; its right edge where the next pixel begins, so that runs meet whatever the scale) */
	for (int y = view.y; y < view.y + view.h; y++)
	{
		const int top = place.y + (y - view.y) * place.h / view.h, bottom = place.y + (y + 1 - view.y) * place.h
			/ view.h;
		for (int x = view.x; x < view.x + view.w;)
		{
			const uint16_t pixel = canvas[y][x];
			int end = x + 1;
			if (pixel == 0xFFFF)
			{
				x = end;
				continue;
			}
			const uint32_t rgb = drawn_rgb[pixel & 0x1FF];
			while (end < view.x + view.w && canvas[y][end] != 0xFFFF && drawn_rgb[canvas[y][end] & 0x1FF] == rgb)
				end++;
			const int left = place.x + (x - view.x) * place.w / view.w, right = place.x + (end - view.x) * place.w
				/ view.w;
			const SDL_Rect run = { left, top, right - left, bottom - top };
			display_fill(run, colour_of(rgb));
			x = end;
		}
	}
	if (comparing)
		text_in(page_rect(248, 160, 480, 24), "The game's colours (Compare)", white);
	if (animations().empty())
		text_in(place, "No frames", dim);

	for (int action = DO_ANIM_PREV; action < DO_ACTIONS; action++)
		draw_button(action_rect(action), action == DO_PLAY && playing ? "Pause" : action_names[action],
			(focus == FOCUS_POSE && pose_button == action) || (action == DO_COMPARE && comparing), true,
			row_size(DO_ANIM_PREV, DO_ACTIONS, pose_names, action_rect));
	if (focus == FOCUS_POSE)
		frame_round(action_rect(pose_button), line_width(), focus_frame);
	const auto &all = animations();
	if (!all.empty())
	{
		char line[96];
		const auto &frames = all[size_t(animation) % all.size()];
		snprintf(line, sizeof(line), "Animation %d of %zu, frame %d of %zu", animation + 1, all.size(),
			frame % int(frames.size()) + 1, frames.size());
		text_box(240, 644, 488, 28, line, normal);
	}
}

void draw_swatches(void)
{
	const int rows = rows_of();
	for (int row = 0; row < COLOURS_PALETTES; row++)
	{
		char label[4];
		snprintf(label, sizeof(label), "%d", row + 1);
		text_box(748, 156 + row * 36, 24, 28, label, row < rows ? (row == palette ? chosen : normal) : dim, true);
		for (int index = 0; index < COLOURS_ENTRIES; index++)
		{
			const SDL_Rect swatch = swatch_rect(row, index);
			if (row >= rows)
			{
				display_fill(swatch, panel);
				continue;
			}
			display_fill(swatch, colour_of(rgb_of(shown_rgb(row, index))));
			if (index == 15)
			{
				/* (entry 15 is never drawn: an object's transparent pixel) */
				const SDL_Rect cross = { swatch.x, swatch.y + swatch.h / 2 - 1, swatch.w, std::max(1, swatch.h / 10) };
				display_fill(cross, dim);
			}
			if (changed(row, index))
			{
				const int dot = std::max(3, swatch.w / 4);
				const SDL_Rect mark = { swatch.x + swatch.w - dot, swatch.y, dot, dot };
				display_fill(mark, white);
			}
			if (used[row][index])
			{
				const SDL_Rect bar = { swatch.x + 2, swatch.y + swatch.h + std::max(1, line_width() / 2),
					swatch.w - 4, std::max(2, line_width()) };
				display_fill(bar, normal);
			}
			if (row == hover_palette && index == hover_entry && !(row == palette && index == entry))
				frame_round(swatch, std::max(1, line_width() / 2), normal);
		}
	}
	if (rows > 0)
		frame_round(swatch_rect(palette, entry), line_width(), focus == FOCUS_SWATCHES ? focus_frame : white);
	text_box(744, 332, 512, 18, "A bar under a colour: in this frame. A white corner: changed.", dim);
}

void draw_chosen(void)
{
	char line[120];
	if (rows_of() <= 0)
		return;
	snprintf(line, sizeof(line), "Palette %d, colour %d%s", palette + 1, entry,
		entry == 15 ? " (never drawn)" : used[palette][entry] ? "" : " (not in this frame)");
	text_box(744, 352, 512, 24, line, normal);
	const uint16_t game = game_rgb(palette, entry), set = shown_rgb(palette, entry);
	display_fill(compare_rect(0), colour_of(rgb_of(game)));
	display_fill(compare_rect(1), colour_of(rgb_of(set)));
	snprintf(line, sizeof(line), "Game's %03X", game);
	text_box(1004, 380, 252, 20, line, dim);
	snprintf(line, sizeof(line), "Yours  %03X", set);
	text_box(1004, 400, 252, 20, line, set != game ? chosen : dim);

	static const char *const channel_names[3] = { "R", "G", "B" };
	for (int which = 0; which < 3; which++)
	{
		const int value = channel_value(which), shift = 8 - 4 * which;
		text_box(752, 432 + which * 34, 40, 28, channel_names[which],
			focus == FOCUS_SLIDERS && channel == which ? chosen : normal, true);
		for (int step = 0; step < 16; step++)
		{
			const uint16_t rgb = uint16_t((set & ~(15 << shift)) | (step << shift));
			SDL_Rect cell = slider_cell(which, step);
			cell.w -= 1;
			display_fill(cell, colour_of(rgb_of(rgb)));
		}
		frame_round(slider_cell(which, value), line_width(), focus == FOCUS_SLIDERS && channel == which
			? focus_frame : white);
		snprintf(line, sizeof(line), "%2d", value);
		text_box(1196, 432 + which * 34, 60, 28, line, normal, true);
	}
}

void draw_buttons(void)
{
	for (int action = 0; action < BUTTON_ACTIONS; action++)
	{
		const bool usable = (action != DO_UNDO || !undos.empty()) && (action != DO_REDO || !redos.empty())
			&& (action != DO_PASTE || clipboard >= 0) && (action != DO_SAVE || any_dirty());
		draw_button(action_rect(action), action_names[action], focus == FOCUS_BUTTONS && button == action, usable,
			row_size(0, BUTTON_ACTIONS, action_names, action_rect));
	}
	if (focus == FOCUS_BUTTONS)
		frame_round(action_rect(button), line_width(), focus_frame);
}

const char *hint(void)
{
	if (asking)
		return "Left and right choose, Enter answers, Escape goes back to the editor";
	switch (focus)
	{
	case FOCUS_CHARACTERS: return "Up and down choose the character (Page Up, Page Down anywhere); Tab moves on";
	case FOCUS_COLOURS: return "Left and right choose the colour (Home, End anywhere); Tab moves on";
	case FOCUS_CUSTOMS: return "Custom colours: chosen on the select screen with Select + Left/Right (Insert new, F2 name)";
	case FOCUS_SWATCHES: return "Arrows choose a colour, Enter changes it; click the character to pick one";
	case FOCUS_SLIDERS: return "Up and down choose red, green or blue, left and right change it; R G U (Shift: less)";
	case FOCUS_POSE: return "Space plays, [ ] step the frames, , . the animations, N finds the colour, C compares";
	default: return "Revert: the game's colour back; Reset: all of them; Ctrl+Z, Ctrl+Y, Ctrl+C, Ctrl+V, Ctrl+S";
	}
}

void draw_question(void)
{
	const SDL_Rect whole = { 0, 0, out_width, out_height };
	const SDL_Color shade = { 0, 0, 0, 170 };
	static const char *const leave_answers[3] = { "Save", "Discard", "Cancel" }, *const delete_answers[2] = {
		"Delete", "Cancel" };
	char line[96];

	display_fill(whole, shade);
	display_fill(page_rect(400, 300, 480, 140), panel);
	if (ask_kind == ASK_DELETE)
		snprintf(line, sizeof(line), "Delete the custom colour %s?", colours_custom_name(character,
			colour - COLOURS_INDICES));
	else
		snprintf(line, sizeof(line), "Save the changed colours before leaving?");
	text_in(page_rect(400, 320, 480, 24), line, white);
	for (int which = 0; which < answers(); which++)
	{
		draw_button(question_button(which), (ask_kind == ASK_DELETE ? delete_answers : leave_answers)[which],
			which == answer, true);
		if (which == answer)
			frame_round(question_button(which), line_width(), focus_frame);
	}
}

void draw(void)
{
	static const uint32_t black = 0;

	lay_out();
	display_game(&black, 1, 1, SDL_Rect{ 0, 0, out_width, out_height });
	display_fill(SDL_Rect{ 0, 0, out_width, out_height }, backdrop);
	letters_draw_at(&frontend_title_font, "COLOUR EDITOR", page_rect(24, 20, 0, 0).x, page_rect(24, 20, 0, 0).y,
		text_scale, white);
	{
		char line[160];
		if (editing_custom())
			snprintf(line, sizeof(line), "%s, custom colour %s", character_names[character],
				colours_custom_name(character, colour - COLOURS_INDICES));
		else
			snprintf(line, sizeof(line), "%s, %s", character_names[character], colour_words[colour]);
		const int width = letters_width(&frontend_font, line, text_scale);
		const SDL_Rect right = page_rect(1256, 26, 0, 0);
		letters_draw_at(&frontend_font, line, right.x - width, right.y, text_scale, chosen);
	}
	draw_characters();
	draw_colours();
	draw_customs();
	draw_preview();
	draw_swatches();
	draw_chosen();
	draw_buttons();
	if (status[0] && SDL_GetTicks() - status_ms < STATUS_MS)
		text_box(744, 618, 512, 26, status, chosen);
	text_box(16, 682, 1248, 28, hint(), dim);
	if (asking)
		draw_question();
	if (naming)
		draw_naming();
	frontend_present_menu();
}

/* The animation on, by the ticks of the time gone */
void play(void)
{
	const Uint32 now = SDL_GetTicks();
	if (!playing)
	{
		last_ms = now;
		return;
	}
	play_ms += now - last_ms;
	last_ms = now;
	for (int guard = 0; play_ms >= TICK_MS && guard < 60; guard++)
	{
		play_ms -= TICK_MS;
		if (--frame_ticks_left <= 0)
		{
			const double kept = play_ms;
			step_frame(1);
			play_ms = kept;
		}
	}
}

} // namespace

bool colour_editor_run(void)
{
	if (!frontend_font.sheet)
		return true;
	leaving = quitting = asking = dragging = false;
	playing = false;
	start_frame();
	choose_entry(std::min(palette, std::max(0, rows_of() - 1)), entry);
	controls_menu_reset();
	SDL_ShowCursor(SDL_ENABLE);
	while (!leaving && !quitting)
	{
		SDL_Event event;

		play();
		draw();
		if (SDL_WaitEventTimeout(&event, 10))
		{
			handle(&event);
			while (!leaving && !quitting && SDL_PollEvent(&event))
				handle(&event);
		}
		if (!leaving && !quitting)
			menu_actions();
	}
	SDL_ShowCursor(SDL_DISABLE);
	return !quitting;
}
