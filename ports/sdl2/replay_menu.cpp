/**
 *    Name:        replay_menu.cpp
 *    Description: the Replays screen (replay_menu.h)
 *    Version:     0.1.0
 *    Created:     07-12-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "replay_menu.h"

#include "controls.h"
#include "display.h"
#include "frontend.h"
#include "letters.h"
#include "replay.h"

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <system_error>
#include <vector>

namespace
{

const SDL_Color white = { 255, 255, 255, 255 }, normal = { 200, 200, 200, 255 }, chosen_colour = { 255, 210, 40, 255 },
	dim = { 110, 110, 110, 255 }, bad = { 255, 110, 90, 255 };
constexpr int ROWS_SHOWN = 10;

std::vector<replay_entry> entries;
int row, top;
bool asking;    // Delete pressed: asked again

/* "2026-12-07 14:05  Ryu vs Ken  1:23" */
std::string line_of(const replay_entry &entry)
{
	const std::time_t made = std::time_t(entry.made);
	std::tm local{};
#ifdef _WIN32
	localtime_s(&local, &made);
#else
	localtime_r(&made, &local);
#endif
	char stamp[32], length[16];
	std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M", &local);
	const int seconds = int(entry.frames / 60);    // (the board's 59.64 a second: near enough for a length)
	std::snprintf(length, sizeof(length), "%d:%02d", seconds / 60, seconds % 60);
	return std::string(stamp) + "  " + entry.names[0].substr(0, 16) + " vs " + entry.names[1].substr(0, 16) + "  "
		+ length;
}

void draw()
{
	int width = 0, height = 0;
	frontend_draw_game();
	display_output_size(&width, &height);
	display_fill(SDL_Rect{ 0, 0, width, height }, SDL_Color{ 0, 0, 0, 190 });
	const int scale = SDL_max(1, SDL_min(height / ((ROWS_SHOWN + 7) * 20), width / 640));
	const int line = 20 * scale, first = (height - (ROWS_SHOWN + 5) * line) / 2 + 2 * line;
	letters_draw(&frontend_title_font, "REPLAYS", first - 2 * line, scale, white, width);
	if (entries.empty())
		letters_draw(&frontend_font, "No replays yet: netplay matches are kept here as they end", first, scale, normal,
			width);
	for (int index = top; index < int(entries.size()) && index < top + ROWS_SHOWN; index++)
		letters_draw(&frontend_font, line_of(entries[size_t(index)]).c_str(), first + (index - top) * line, scale,
			index == row ? chosen_colour : normal, width);
	const char *hint = asking ? "Delete this replay? Delete again deletes it, anything else keeps it"
		: entries.empty() ? "Escape goes back" : "Enter watches, Delete deletes, Escape goes back";
	letters_draw(&frontend_font, hint, first + (ROWS_SHOWN + 1) * line, scale, asking ? bad : dim, width);
	letters_draw(&frontend_font, "Watching: Space pauses, Tab held runs fast, Escape stops",
		first + (ROWS_SHOWN + 2) * line, scale, dim, width);
	frontend_present_menu();
}

void move(int delta)
{
	if (entries.empty())
		return;
	row = (row + int(entries.size()) + delta) % int(entries.size());
	if (row < top)
		top = row;
	else if (row >= top + ROWS_SHOWN)
		top = row - ROWS_SHOWN + 1;
}

void delete_chosen()
{
	if (entries.empty())
		return;
	std::error_code error;
	std::filesystem::remove(std::filesystem::path(reinterpret_cast<const char8_t *>(entries[size_t(row)].path.c_str())),
		error);
	entries.erase(entries.begin() + row);
	if (row >= int(entries.size()))
		row = SDL_max(0, int(entries.size()) - 1);
	if (top > row)
		top = row;
}

} // namespace

bool replay_menu_run(const std::string &folder, std::string &chosen)
{
	if (!frontend_font.sheet)
		return false;
	entries = replay_list(folder);
	row = top = 0;
	asking = false;
	controls_menu_reset();
	bool leaving = false, watching = false;
	while (!leaving && !watching)
	{
		SDL_Event event;
		draw();
		if (SDL_WaitEventTimeout(&event, 16))
			do
			{
				controls_event(&event);
				if (event.type == SDL_QUIT)
					leaving = true;
				else if (event.type == SDL_KEYDOWN)
				{
					const SDL_Keycode key = event.key.keysym.sym;
					if (asking)
					{
						asking = false;
						if (key == SDLK_DELETE)
							delete_chosen();
						continue;
					}
					if (key == SDLK_UP)
						move(-1);
					else if (key == SDLK_DOWN)
						move(1);
					else if (key == SDLK_PAGEUP)
						move(-ROWS_SHOWN);
					else if (key == SDLK_PAGEDOWN)
						move(ROWS_SHOWN);
					else if (key == SDLK_DELETE && !entries.empty())
						asking = true;
					else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) && !event.key.repeat
						&& !entries.empty())
						watching = true;
					else if (key == SDLK_ESCAPE || key == SDLK_BACKSPACE)
						leaving = true;
				}
			} while (!leaving && !watching && SDL_PollEvent(&event));
		if (leaving || watching)
			break;
		const unsigned actions = controls_menu_actions();
		if (actions & MENU_UP)
			move(-1);
		if (actions & MENU_DOWN)
			move(1);
		if ((actions & (MENU_CHOOSE | MENU_START)) && !entries.empty())
			watching = true;
		else if (actions & MENU_BACK)
			leaving = true;
	}
	if (watching)
		chosen = entries[size_t(row)].path;
	return watching;
}
