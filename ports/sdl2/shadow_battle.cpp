/**
 *    Name:        shadow_battle.cpp
 *    Description: the Shadow Battle screen (shadow_battle.h)
 *    Version:     0.1.0
 *    Created:     10-12-2026
 *    Modified:    10-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "shadow_battle.h"

#include "controls.h"
#include "display.h"
#include "frontend.h"
#include "letters.h"
#include "neural.h"
#include "shadow.h"

#include <SDL.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace
{

const SDL_Color white = { 255, 255, 255, 255 }, normal = { 200, 200, 200, 255 }, chosen_colour = { 255, 210, 40, 255 },
	dim = { 110, 110, 110, 255 };
constexpr int ROWS_SHOWN = 10;

/* the characters as the game numbers them (shadow.cpp's character_names, in the names a person knows) */
const char *const character_shown[] = { "RYU", "E.HONDA", "BLANKA", "GUILE", "KEN", "CHUN-LI", "ZANGIEF", "DHALSIM",
	"M.BISON", "SAGAT", "BALROG", "VEGA", "CAMMY", "T.HAWK", "FEI LONG", "DEE JAY" };
constexpr int CHARACTERS_SHOWN = int(sizeof(character_shown) / sizeof(character_shown[0]));

std::vector<shadow_model_item> models;    /* every model there is, the fullest first */
std::vector<int> mine;                    /* the characters there is a fight for, as side_code packs them */
std::vector<int> fights;                  /* while one is chosen: the models of fights with it, into 'models' */
std::vector<std::pair<int, int>> pairs;   /* two Shadows that each have a model against the other, into 'models' */
/* the neural Ryu's networks there are and load (neural.h), a row each, first */
std::vector<std::string> networks;
int row, top;
/* which list is up: the characters to play, the fights with one of them, or two Shadows to set against each other */
enum { CHOOSING_MINE, CHOOSING_FIGHT, CHOOSING_PAIR } showing;

/* A side of a model as it is shown: "RYU", "RYU (OLD)", "AKUMA" */
std::string side_shown(int character, int old, int akuma)
{
	if (akuma)
		return "AKUMA";
	const std::string name = character >= 0 && character < CHARACTERS_SHOWN ? character_shown[character] : "?";
	return old ? name + " (OLD)" : name;
}

/* The two sides of a model as one word, so that the characters to play can be counted by it */
std::string against_shown(const shadow_model_item &model)
{
	return side_shown(model.against, model.against_old, model.against_akuma);
}

/* A side packed as one number, so that the lists can be of ints: the character, its version */
int side_code(int character, int old, int akuma)
{
	return character | (old ? 1 << 8 : 0) | (akuma ? 1 << 9 : 0);
}

bool same_side(const shadow_model_item &model, bool against, int code)
{
	const int character = against ? model.against : model.character;
	const int old = against ? model.against_old : model.old;
	const int akuma = against ? model.against_akuma : model.akuma;

	return side_code(character, old, akuma) == code;
}

/* Every two models that are the two halves of one fight: each was learnt against the other's character, so both
   Shadows know the fight they are in. The fuller of the two leading, and the thinner of a pair deciding its
   place, so that the fights with play behind both sides come first. */
void gather_pairs()
{
	pairs.clear();
	for (int one = 0; one < int(models.size()); one++)
		for (int two = one + 1; two < int(models.size()); two++)
		{
			const shadow_model_item &first = models[size_t(one)], &second = models[size_t(two)];

			if (!same_side(first, true, side_code(second.character, second.old, second.akuma))
				|| !same_side(second, true, side_code(first.character, first.old, first.akuma)))
				continue;
			pairs.push_back({ one, two });
		}
	std::sort(pairs.begin(), pairs.end(), [](const std::pair<int, int> &one, const std::pair<int, int> &two) {
		return SDL_min(models[size_t(one.first)].chunks, models[size_t(one.second)].chunks)
			> SDL_min(models[size_t(two.first)].chunks, models[size_t(two.second)].chunks);
	});
}

void gather()
{
	char problem[512];

	char names[16][64];
	const int count = neural_networks(names, 16);
	networks.clear();
	for (int index = 0; index < count; index++)
	{
		neural_choose(names[index]);
		if (neural_load(NULL, problem, int(sizeof(problem))))
			networks.push_back(names[index]);
	}
	neural_choose(NULL);
	models.resize(SHADOW_MODELS_MOST);
	models.resize(size_t(shadow_models(models.data(), SHADOW_MODELS_MOST)));
	gather_pairs();
	/* (the characters to play: every one some model was learnt against, in the order the game numbers them) */
	mine.clear();
	for (int character = 0; character < CHARACTERS_SHOWN; character++)
		for (int old = 0; old < 2; old++)
			for (int akuma = 0; akuma < 2; akuma++)
			{
				if (akuma && (old || character))
					continue;    /* (Akuma is one of his own, and has no old version) */
				const std::string wanted = side_shown(character, old, akuma);
				for (const shadow_model_item &model : models)
					if (against_shown(model) == wanted)
					{
						mine.push_back(side_code(character, old, akuma));
						break;
					}
			}
}

/* The fights there are with the character chosen (its row of 'mine'), the fullest model first */
void gather_fights(int which)
{
	const int character = which & 0xFF, old = (which >> 8) & 1, akuma = (which >> 9) & 1;
	const std::string wanted = side_shown(character, old, akuma);

	fights.clear();
	for (int index = 0; index < int(models.size()); index++)
		if (against_shown(models[size_t(index)]) == wanted)
			fights.push_back(index);
}

/* "RYU (RETROGAMEMANIA)  14581 situations" */
std::string fight_line(const shadow_model_item &model)
{
	char text[128];

	SDL_snprintf(text, sizeof(text), "%s (%s)  %d situations",
		side_shown(model.character, model.old, model.akuma).c_str(), model.profile, model.chunks);
	return text;
}

/* "RYU  7 to fight" */
std::string mine_line(int which)
{
	char text[128];
	int count = 0;

	for (const shadow_model_item &model : models)
		if (against_shown(model) == side_shown(which & 0xFF, (which >> 8) & 1, (which >> 9) & 1))
			count++;
	SDL_snprintf(text, sizeof(text), "%s  %d to fight",
		side_shown(which & 0xFF, (which >> 8) & 1, (which >> 9) & 1).c_str(), count);
	return text;
}

/* "RETROGAMEMANIA RYU  vs  KEITO_SHIROP ZANGIEF  4254 situations each at least" */
std::string pair_line(const std::pair<int, int> &pair)
{
	const shadow_model_item &one = models[size_t(pair.first)], &two = models[size_t(pair.second)];
	char text[160];

	SDL_snprintf(text, sizeof(text), "%s %s  vs  %s %s  %d situations each at least", one.profile,
		side_shown(one.character, one.old, one.akuma).c_str(), two.profile,
		side_shown(two.character, two.old, two.akuma).c_str(), SDL_min(one.chunks, two.chunks));
	return text;
}

/* The first screen's rows are the characters to play and, last, the way to the Shadow against Shadow list */
int rows()
{
	if (showing == CHOOSING_FIGHT)
		return int(fights.size());
	if (showing == CHOOSING_PAIR)
		return int(pairs.size());
	return int(networks.size()) + int(mine.size()) + (pairs.empty() ? 0 : 1);
}

/* The first screen's rows: the neural Ryu (where there is one), the characters, the Shadow against Shadow list */
bool on_neural_row(int index)
{
	return showing == CHOOSING_MINE && index >= 0 && index < int(networks.size());
}

int mine_at(int index)
{
	return index - int(networks.size());
}

bool on_pairs_row(int index)
{
	return showing == CHOOSING_MINE && !pairs.empty() && mine_at(index) == int(mine.size());
}

void draw()
{
	int width = 0, height = 0;
	frontend_draw_game();
	display_output_size(&width, &height);
	display_fill(SDL_Rect{ 0, 0, width, height }, SDL_Color{ 0, 0, 0, 190 });
	const int scale = SDL_max(1, SDL_min(height / ((ROWS_SHOWN + 7) * 20), width / 640));
	const int line = 20 * scale, first = (height - (ROWS_SHOWN + 5) * line) / 2 + 2 * line;
	letters_draw(&frontend_title_font, "AI BATTLE", first - 2 * line, scale, white, width);
	if (!rows())
		letters_draw(&frontend_font, "No Shadow has been learnt yet: play, or copy a profile into the shadow folder",
			first, scale, normal, width);
	for (int index = top; index < rows() && index < top + ROWS_SHOWN; index++)
	{
		const std::string text = showing == CHOOSING_FIGHT ? fight_line(models[size_t(fights[size_t(index)])])
			: showing == CHOOSING_PAIR ? pair_line(pairs[size_t(index)])
			: on_pairs_row(index) ? "SHADOW VS SHADOW  watch two of them fight"
			: on_neural_row(index) ? (networks[size_t(index)] == "ryu_vs_ryu" ? std::string("NEURAL AI  Ryu against your Ryu")
				: "NEURAL AI  " + networks[size_t(index)])
			: mine_line(mine[size_t(mine_at(index))]);

		letters_draw(&frontend_font, text.c_str(), first + (index - top) * line, scale,
			index == row ? chosen_colour : normal, width);
	}
	const char *hint = !rows() ? "Escape goes back"
		: showing == CHOOSING_FIGHT ? "Enter fights it, Escape goes back to the characters"
		: showing == CHOOSING_PAIR ? "Enter sets them fighting, Escape goes back"
		: "Enter chooses, Escape goes back";
	letters_draw(&frontend_font, hint, first + (ROWS_SHOWN + 1) * line, scale, dim, width);
	letters_draw(&frontend_font, showing == CHOOSING_FIGHT
		? "The Shadow plays the character shown, as that profile learnt it against yours"
		: on_neural_row(row)
		? "A network taught by playing itself, Ryu against Ryu, and nothing else"
		: showing == CHOOSING_PAIR
		? "Each one has a model of this very fight: neither is playing an opponent it has not met"
		: "The character you play: the fights are the Shadows learnt against it",
		first + (ROWS_SHOWN + 2) * line, scale, dim, width);
	frontend_present_menu();
}

void move(int delta)
{
	if (!rows())
		return;
	/* (the step taken within the list's length first: a page of ten over a list of three would otherwise leave
	   a negative row, C++ keeping the sign of what is divided, and the drawing index past the list's start) */
	row = (row + rows() + delta % rows()) % rows();
	if (row < top)
		top = row;
	else if (row >= top + ROWS_SHOWN)
		top = row - ROWS_SHOWN + 1;
}

/* Enter: the character chosen, then the fight (true: the battle is in force and VS Mode is to start) */
bool choose()
{
	if (!rows())
		return false;
	if (showing == CHOOSING_MINE)
	{
		if (on_neural_row(row))
		{
			neural_choose(networks[size_t(row)].c_str());
			shadow_force_neural_battle();
			return true;
		}
		if (on_pairs_row(row))
			showing = CHOOSING_PAIR;
		else
		{
			gather_fights(mine[size_t(mine_at(row))]);
			showing = CHOOSING_FIGHT;
		}
		row = top = 0;
		return false;
	}
	if (showing == CHOOSING_PAIR)
	{
		/* (the fuller model takes player 2, as a person's fight gives it that side) */
		const std::pair<int, int> &pair = pairs[size_t(row)];

		shadow_force_battle(&models[size_t(pair.first)], &models[size_t(pair.second)]);
		return true;
	}
	shadow_force_battle(&models[size_t(fights[size_t(row)])], NULL);
	return true;
}

/* Escape: back to the characters, or out of the screen (true: out) */
bool back()
{
	if (showing == CHOOSING_MINE)
		return true;
	showing = CHOOSING_MINE;
	row = top = 0;
	return false;
}

} // namespace

bool shadow_battle_run(void)
{
	if (!frontend_font.sheet)
		return false;
	gather();
	row = top = 0;
	showing = CHOOSING_MINE;
	controls_menu_reset();
	bool leaving = false, fighting = false;
	while (!leaving && !fighting)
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
					if (key == SDLK_UP)
						move(-1);
					else if (key == SDLK_DOWN)
						move(1);
					else if (key == SDLK_PAGEUP)
						move(-ROWS_SHOWN);
					else if (key == SDLK_PAGEDOWN)
						move(ROWS_SHOWN);
					else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) && !event.key.repeat)
						fighting = choose();
					else if (key == SDLK_ESCAPE || key == SDLK_BACKSPACE)
						leaving = back();
				}
			} while (!leaving && !fighting && SDL_PollEvent(&event));
		if (leaving || fighting)
			break;
		const unsigned actions = controls_menu_actions();
		if (actions & MENU_UP)
			move(-1);
		if (actions & MENU_DOWN)
			move(1);
		if (actions & (MENU_CHOOSE | MENU_START))
			fighting = choose();
		else if (actions & MENU_BACK)
			leaving = back();
	}
	if (!fighting)
		shadow_force_battle(NULL, NULL);
	return fighting;
}
