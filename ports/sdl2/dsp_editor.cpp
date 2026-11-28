/**
 *    Name:        dsp_editor.cpp
 *    Description: the DSP panel (dsp_editor.h)
 *    Version:     0.1.0
 *    Created:     28-11-2026
 *    Modified:    28-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "dsp_editor.h"

#include "csound.h"
#include "display.h"
#include "frontend.h"
#include "game/audio_tweaks.h"
#include "letters.h"
#include "settings.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace
{

const SDL_Color panel = { 14, 14, 20, 255 }, edge = { 86, 86, 110, 255 }, white = { 240, 240, 245, 255 },
	dim = { 150, 150, 165, 255 }, chosen = { 255, 210, 40, 255 }, bar = { 60, 150, 240, 255 },
	bar_back = { 40, 40, 52, 255 }, meter = { 90, 220, 140, 255 }, muted = { 150, 54, 54, 255 },
	warn = { 255, 150, 60, 255 };

enum
{
	ROW_VOICES, ROW_PAN, ROW_FILTER, ROW_ECHO_FEEDBACK, ROW_ECHO_LENGTH, ROW_WET, ROW_DRY, ROW_VOLUME, ROWS
};

bool up;                   /* the panel is shown */
bool bypass;               /* the board's own sound, the settings left as they are */
bool online;               /* a netplay match: nothing of this reaches the chip */
int row;                   /* the row the keys work on */
int voice;                 /* the voice the voices' row works on */
int solo = -1;             /* the only voice heard, or -1 */
int level[GAME_AUDIO_VOICES];    /* the meters, falling a little a frame */
char said[64];             /* what the panel last did (saved, reset), shown for a while */
int said_frames;

/* Each row's value in the settings, or NULL for the ones of their own */
int *value_of(int which)
{
	switch (which)
	{
	case ROW_PAN:
		return &port_settings.dsp_pan_width;
	case ROW_ECHO_FEEDBACK:
		return &port_settings.dsp_echo_feedback;
	case ROW_ECHO_LENGTH:
		return &port_settings.dsp_echo_length;
	case ROW_WET:
		return &port_settings.dsp_wet;
	case ROW_DRY:
		return &port_settings.dsp_dry;
	case ROW_VOLUME:
		return &port_settings.dsp_volume;
	default:
		return NULL;
	}
}

const char *name_of(int which)
{
	switch (which)
	{
	case ROW_VOICES:
		return "Voices";
	case ROW_PAN:
		return "Pan width";
	case ROW_FILTER:
		return "Filter";
	case ROW_ECHO_FEEDBACK:
		return "Echo feedback";
	case ROW_ECHO_LENGTH:
		return "Echo length";
	case ROW_WET:
		return "Wet (filtered)";
	case ROW_DRY:
		return "Dry";
	default:
		return "Master";
	}
}

/* The lowest and highest a row's percentage goes */
void limits_of(int which, int *lowest, int *highest)
{
	*lowest = which == ROW_ECHO_LENGTH ? 10 : 0;
	*highest = 200;
}

void say(const char *what)
{
	snprintf(said, sizeof(said), "%s", what);
	said_frames = 180;
}

void step_row(int step)
{
	int *value = value_of(row), lowest, highest;

	if (row == ROW_VOICES)
	{
		voice = (voice + step + GAME_AUDIO_VOICES) % GAME_AUDIO_VOICES;
		return;
	}
	if (row == ROW_FILTER)
	{
		port_settings.dsp_filter_off = !port_settings.dsp_filter_off;
		return;
	}
	limits_of(row, &lowest, &highest);
	*value += step;
	if (*value < lowest)
		*value = lowest;
	if (*value > highest)
		*value = highest;
}

} // namespace

void dsp_editor_toggle(void)
{
	up = !up;
	if (up)
		said_frames = 0;
	else
		solo = -1;    /* (a solo is the panel's own: it does not outlast it) */
	dsp_editor_apply(online);
}

bool dsp_editor_open(void)
{
	return up;
}

void dsp_editor_apply(bool netplay_on)
{
	online = netplay_on;
	if (bypass || online)
	{
		game_audio_tweaks_none(&game_audio);
		return;
	}
	game_audio.on = port_settings.dsp_on;
	game_audio.voices_off = port_settings.dsp_voices_off;
	game_audio.solo = up ? solo : -1;
	game_audio.pan_width = port_settings.dsp_pan_width;
	game_audio.filter_off = port_settings.dsp_filter_off;
	game_audio.echo_feedback = port_settings.dsp_echo_feedback;
	game_audio.echo_length = port_settings.dsp_echo_length;
	game_audio.wet = port_settings.dsp_wet;
	game_audio.dry = port_settings.dsp_dry;
	game_audio.volume = port_settings.dsp_volume;
}

bool dsp_editor_key(const SDL_KeyboardEvent *key)
{
	const bool shift = (key->keysym.mod & KMOD_SHIFT) != 0;
	const int step = shift ? 1 : 5;

	if (!up)
		return false;
	switch (key->keysym.sym)
	{
	case SDLK_ESCAPE:
	case SDLK_F4:
		dsp_editor_toggle();
		return true;
	case SDLK_UP:
		row = (row + ROWS - 1) % ROWS;
		return true;
	case SDLK_DOWN:
		row = (row + 1) % ROWS;
		return true;
	case SDLK_LEFT:
		step_row(row == ROW_VOICES ? -1 : -step);
		break;
	case SDLK_RIGHT:
		step_row(row == ROW_VOICES ? 1 : step);
		break;
	case SDLK_m:
		port_settings.dsp_voices_off ^= 1u << voice;
		port_settings.dsp_on = 1;
		break;
	case SDLK_s:
		if (key->keysym.mod & KMOD_CTRL)
		{
			frontend_save_settings();
			say("saved to settings.ini");
			return true;
		}
		solo = solo == voice ? -1 : voice;
		port_settings.dsp_on = 1;
		break;
	case SDLK_a:
		port_settings.dsp_voices_off = 0u;
		solo = -1;
		break;
	case SDLK_TAB:
		bypass = !bypass;
		say(bypass ? "the board's own sound" : "your mixing again");
		break;
	case SDLK_r:
		{
			game_audio_tweaks none;

			game_audio_tweaks_none(&none);
			port_settings.dsp_voices_off = none.voices_off;
			port_settings.dsp_pan_width = none.pan_width;
			port_settings.dsp_filter_off = none.filter_off;
			port_settings.dsp_echo_feedback = none.echo_feedback;
			port_settings.dsp_echo_length = none.echo_length;
			port_settings.dsp_wet = none.wet;
			port_settings.dsp_dry = none.dry;
			port_settings.dsp_volume = none.volume;
			solo = -1;
			say("the board's mixing again");
		}
		break;
	case SDLK_RETURN:
		port_settings.dsp_on = !port_settings.dsp_on;
		break;
	default:
		return false;
	}
	if (row != ROW_VOICES && key->keysym.sym != SDLK_TAB && key->keysym.sym != SDLK_RETURN)
		port_settings.dsp_on = 1;    /* (turning a knob turns the mixing on) */
	dsp_editor_apply(online);
	return true;
}

void dsp_editor_draw(SDL_Rect place)
{
	int16_t peaks[GAME_AUDIO_VOICES];
	char line[96];

	cs_voice_peaks(peaks);    /* (taken every frame, so that the meters are of the frame just played) */
	for (int which = 0; which < GAME_AUDIO_VOICES; which++)
	{
		/* (the square root of the loudest: the quiet voices are worth seeing too) */
		const int now = (int)(sqrt((double)peaks[which] / 0x7FFF) * 100.0);

		level[which] = now > level[which] ? (now > 100 ? 100 : now) : level[which] - 4;
		if (level[which] < 0)
			level[which] = 0;
	}
	if (!up || !frontend_font.sheet)
		return;

	const int scale = place.h / 448 > 0 ? place.h / 448 : 1;
	const int line_h = 15 * scale;
	const SDL_Rect box = { place.x + place.w / 50, place.y + place.h / 2 - place.h / 25,
		place.w - place.w / 25, place.h / 2 };
	display_fill(box, panel);
	display_fill(SDL_Rect{ box.x, box.y, box.w, scale }, edge);
	display_fill(SDL_Rect{ box.x, box.y + box.h - scale, box.w, scale }, edge);

	const int left = box.x + box.w / 50, top = box.y + line_h / 2;
	const int value_x = box.x + box.w * 42 / 100, bar_x = box.x + box.w * 58 / 100;
	const int bar_w = box.w * 36 / 100;

	snprintf(line, sizeof(line), "DSP%s", port_settings.dsp_on && !bypass && !online ? "" : " (the board's own)");
	letters_draw_at(&frontend_title_font, line, left, top, scale, port_settings.dsp_on && !bypass && !online
		? chosen : dim);
	if (online)
		letters_draw_at(&frontend_font, "netplay: the game's own sound, so that both sides hear the same match",
			left + box.w / 4, top + scale, scale, warn);
	else if (said_frames > 0)
	{
		letters_draw_at(&frontend_font, said, left + box.w / 4, top + scale, scale, dim);
		said_frames--;
	}

	for (int which = 0; which < ROWS; which++)
	{
		const int y = top + (which + 2) * line_h;
		const bool here = which == row;

		letters_draw_at(&frontend_font, name_of(which), left, y, scale, here ? chosen : dim);
		if (which == ROW_VOICES)
		{
			/* the 19 voices: a meter each, the silenced ones red, the one the keys work on framed */
			const int cell = bar_w / GAME_AUDIO_VOICES, height = line_h - 2 * scale;

			for (int v = 0; v < GAME_AUDIO_VOICES; v++)
			{
				const bool off = solo >= 0 ? v != solo : (port_settings.dsp_voices_off >> v & 1u) != 0u;
				const int x = bar_x + v * cell, lit = level[v] * height / 100;
				const SDL_Rect cell_box = { x, y, cell - scale, height };

				display_fill(cell_box, off ? muted : bar_back);
				if (!off && lit > 0)
					display_fill(SDL_Rect{ x, y + height - lit, cell - scale, lit }, v == solo ? chosen : meter);
				if (v == voice && here)
				{
					display_fill(SDL_Rect{ x, y - scale, cell - scale, scale }, chosen);
					display_fill(SDL_Rect{ x, y + height, cell - scale, scale }, chosen);
				}
			}
			snprintf(line, sizeof(line), "%d of 19", voice + 1);
			letters_draw_at(&frontend_font, line, value_x, y, scale, here ? white : dim);
			continue;
		}
		if (which == ROW_FILTER)
		{
			letters_draw_at(&frontend_font, port_settings.dsp_filter_off ? "Off (flat)" : "On (the chip's)",
				value_x, y, scale, here ? white : dim);
			continue;
		}
		{
			const int percent = *value_of(which), lit = bar_w * (percent < 200 ? percent : 200) / 200;

			snprintf(line, sizeof(line), "%d%%", percent);
			letters_draw_at(&frontend_font, line, value_x, y, scale, here ? white : dim);
			display_fill(SDL_Rect{ bar_x, y + line_h / 4, bar_w, line_h / 2 }, bar_back);
			display_fill(SDL_Rect{ bar_x, y + line_h / 4, lit, line_h / 2 }, here ? chosen : bar);
			/* (where the board's own sits) */
			display_fill(SDL_Rect{ bar_x + bar_w / 2, y + line_h / 8, scale, line_h * 3 / 4 }, edge);
		}
	}
	/* (two lines of them: one would run off the narrow windows) */
	letters_draw_at(&frontend_font, "Up/Down a row, Left/Right change (Shift finer), Enter off and on",
		left, box.y + box.h - 2 * line_h, scale, dim);
	letters_draw_at(&frontend_font, "M mute, S solo, A all on, Tab the board's own, R reset, Ctrl+S save,"
		" F4 closes", left, box.y + box.h - line_h, scale, dim);
}
