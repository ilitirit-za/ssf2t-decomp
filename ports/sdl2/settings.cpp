/**
 *    Name:        settings.c
 *    Description: the window port's settings: their defaults, their names, and settings.ini
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    08-12-2026
 *
 *    license:BSD-3-Clause
 *    The file is "name=value" lines: display, width, height, aspect (4:3, pixels, stretch or fill), integer_scale (on or off), sound
 *    (sequencer or timed), renderer (auto,
 *    vulkan or sdl), shader (sharp, nearest, scanlines, crt, jinc2,
 *    mmpx or tube), present (low_latency or vsync), menu_font
 *    (game or modern), stage_fixes (on or off), turbo (0-4),
 *    difficulty (1-8), timing (arcade or fixed), frame_delay (original or reduced), select_time (original or
 *    long), runahead (0, 1 or 2), ai_reaction_delay (0, 5, 10, 15 or 20 frames),
 *    replay_countdown (0-10 seconds), dsp (on or off), dsp_voices_off, dsp_pan_width,
 *    dsp_filter (on or off), dsp_echo_feedback,
 *    dsp_echo_length, dsp_wet, dsp_dry and dsp_volume (the DSP panel's, percentages), training_* (Training
 *    Mode's panel, one a value: training_health, training_meter, training_stage, training_music,
 *    training_position, training_dummy, training_guard, training_guard_style, training_damage,
 *    training_inputs, training_frames, training_boxes, training_state_slot, training_shortcuts and
 *    training_recording_slot), boot (skip or show),
 *    attract_sound (on or off), arcade_order
 *    (original or random), netplay_address, netplay_port, netplay_delay, netplay_mode (room, code or
 *    direct), update_check (on or off), update_checked (seconds since 1970), update_latest, shadow_profile, shadow_readout (on or off), shadow_reaction (frames), shadow_surprise (a chance in a hundred), netplay_name, netplay_room_port, netplay_port_mapping and netplay_stun (on or off), netplay_akuma
 *    (allowed or banned) (the Online screen's), and for each player N
 *    (1 or 2) pN.gamepad (auto, none, or the controller's SDL GUID and which of the controllers with it, from 0,
 *    "GUID/N"; a number, the plug-in order this once kept, reads as auto)
 *    and pN.ACTION.key / pN.ACTION.pad, a key by SDL's name for it and a game controller's input by SDL's
 *    (a button's, or an axis's with + or - for its half). A line the port does not know is passed over.
 */
#include "settings.h"

#include "game/audio_tweaks.h"

#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

settings port_settings;

static const char *const action_names[ACTIONS] = {
	"Up", "Down", "Left", "Right",
	"Light Punch", "Medium Punch", "Heavy Punch", "Light Kick", "Medium Kick", "Heavy Kick",
	"Start", "Select (coin)"
};

/* the actions' names in the file */
static const char *const action_keys[ACTIONS] = {
	"up", "down", "left", "right", "lp", "mp", "hp", "lk", "mk", "hk", "start", "coin"
};

static const char *const display_names[DISPLAY_MODES] = { "Windowed", "Fullscreen", "Borderless" };
static const char *const display_keys[DISPLAY_MODES] = { "windowed", "fullscreen", "borderless" };
static const char *const aspect_names[ASPECTS] = { "4:3", "Square pixels", "16:9 stretched", "Fill" };
static const char *const aspect_keys[ASPECTS] = { "4:3", "pixels", "stretch", "fill" };
#define SOUND_BOARDS 2
static const char *const sound_names[SOUND_BOARDS] = { "Sequencer", "Z80 timing" };
static const char *const sound_keys[SOUND_BOARDS] = { "sequencer", "timed" };
static const char *const renderer_keys[DISPLAY_KINDS] = { "auto", "vulkan", "sdl" };
static const char *const shader_keys[DISPLAY_SHADERS] = { "sharp", "nearest", "scanlines", "crt", "jinc2", "mmpx",
	"tube" };
static const char *const present_keys[DISPLAY_PRESENTS] = { "low_latency", "vsync" };
static const char *const menu_font_keys[MENU_FONTS] = { "game", "modern" };
static const char *const menu_font_names[MENU_FONTS] = { "Game", "Modern" };
static const char *const turbo_names[TURBOS] = { "Turbo 0", "Turbo 1", "Turbo 2", "Turbo 3", "Free select" };
static const char *const difficulty_names[DIFFICULTIES] = {
	"1. Easiest", "2. Very easy", "3. Easy", "4. Medium", "5. Medium hard", "6. Hard", "7. Very hard", "8. Hardest"
};

/* The keyboard: player 1 on the arrows and the left of the letters, player 2 on the right of them; the
   gamepad: Street Fighter's six buttons on the face buttons, the shoulders and the triggers */
static const binding default_controls[PLAYERS][ACTIONS] = {
	{
		{ SDL_SCANCODE_UP, SDL_CONTROLLER_BUTTON_DPAD_UP },
		{ SDL_SCANCODE_DOWN, SDL_CONTROLLER_BUTTON_DPAD_DOWN },
		{ SDL_SCANCODE_LEFT, SDL_CONTROLLER_BUTTON_DPAD_LEFT },
		{ SDL_SCANCODE_RIGHT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT },
		{ SDL_SCANCODE_A, SDL_CONTROLLER_BUTTON_X },
		{ SDL_SCANCODE_S, SDL_CONTROLLER_BUTTON_Y },
		{ SDL_SCANCODE_D, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
		{ SDL_SCANCODE_Z, SDL_CONTROLLER_BUTTON_A },
		{ SDL_SCANCODE_X, SDL_CONTROLLER_BUTTON_B },
		{ SDL_SCANCODE_C, PAD_AXIS_HALF(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0) },
		{ SDL_SCANCODE_1, SDL_CONTROLLER_BUTTON_START },
		{ SDL_SCANCODE_5, SDL_CONTROLLER_BUTTON_BACK },
	},
	{
		{ SDL_SCANCODE_T, SDL_CONTROLLER_BUTTON_DPAD_UP },
		{ SDL_SCANCODE_G, SDL_CONTROLLER_BUTTON_DPAD_DOWN },
		{ SDL_SCANCODE_F, SDL_CONTROLLER_BUTTON_DPAD_LEFT },
		{ SDL_SCANCODE_H, SDL_CONTROLLER_BUTTON_DPAD_RIGHT },
		{ SDL_SCANCODE_U, SDL_CONTROLLER_BUTTON_X },
		{ SDL_SCANCODE_I, SDL_CONTROLLER_BUTTON_Y },
		{ SDL_SCANCODE_O, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
		{ SDL_SCANCODE_J, SDL_CONTROLLER_BUTTON_A },
		{ SDL_SCANCODE_K, SDL_CONTROLLER_BUTTON_B },
		{ SDL_SCANCODE_L, PAD_AXIS_HALF(SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 0) },
		{ SDL_SCANCODE_2, SDL_CONTROLLER_BUTTON_START },
		{ SDL_SCANCODE_6, SDL_CONTROLLER_BUTTON_BACK },
	},
};

void settings_default_controls(settings *into, int player)
{
	into->gamepad[player] = GAMEPAD_AUTO;
	into->gamepad_id[player][0] = 0;
	memcpy(into->bindings[player], default_controls[player], sizeof(default_controls[player]));
}

void settings_defaults(settings *into)
{
	memset(into, 0, sizeof(*into));
	into->display = DISPLAY_WINDOWED;
	into->aspect = ASPECT_4_3;
	into->sound = SOUND_SEQUENCER;
	into->renderer = DISPLAY_AUTO;
	into->shader = DISPLAY_SHARP;
	into->present = DISPLAY_LOW_LATENCY;
	into->menu_font = MENU_FONT_GAME;
	into->turbo = SETTINGS_TURBO_DEFAULT;
	into->difficulty = SETTINGS_DIFFICULTY_DEFAULT;
	into->arcade_timing = 1;
	into->reduced_frame_delay = 0;
	into->long_select_time = 0;
	into->runahead = 0;
	into->replay_countdown = 3;
	into->ai_reaction_delay = 0;
	{
		game_audio_tweaks none;    /* (the chip's own mixing: game/audio_tweaks.h) */

		game_audio_tweaks_none(&none);
		into->dsp_on = none.on;
		into->dsp_voices_off = none.voices_off;
		into->dsp_pan_width = none.pan_width;
		into->dsp_filter_off = none.filter_off;
		into->dsp_echo_feedback = none.echo_feedback;
		into->dsp_echo_length = none.echo_length;
		into->dsp_wet = none.wet;
		into->dsp_dry = none.dry;
		into->dsp_volume = none.volume;
	}
	training_options_default(&into->training);
	into->skip_boot = 1;
	into->attract_sound = 0;
	into->random_ladder = 0;
	into->netplay_port = 7000;
	into->netplay_delay = 2;
	into->netplay_mode = 0;
	into->update_check = 1;
	into->update_checked = 0;
	into->update_latest[0] = '\0';
	snprintf(into->shadow_profile, sizeof(into->shadow_profile), "default");
	into->shadow_readout = 0;
	into->shadow_reaction = 8;
	into->shadow_surprise = 20;
	into->netplay_name[0] = '\0';
	into->netplay_room_port = 47744;
	into->netplay_port_mapping = 1;
	into->netplay_stun = 1;
	into->netplay_akuma = 1;
	for (int player = 0; player < PLAYERS; player++)
		settings_default_controls(into, player);
}

const char *settings_action_name(int action)
{
	return action >= 0 && action < ACTIONS ? action_names[action] : "";
}

const char *settings_display_name(display_mode display)
{
	return display < DISPLAY_MODES ? display_names[display] : "";
}

const char *settings_aspect_name(aspect_kind aspect)
{
	return aspect < ASPECTS ? aspect_names[aspect] : "";
}

const char *settings_sound_name(sound_board_kind sound)
{
	return (int)sound < SOUND_BOARDS ? sound_names[sound] : "";
}

const char *settings_menu_font_name(menu_font_kind font)
{
	return font >= 0 && font < MENU_FONTS ? menu_font_names[font] : "";
}

const char *settings_turbo_name(int turbo)
{
	return turbo >= 0 && turbo < TURBOS ? turbo_names[turbo] : "";
}

const char *settings_timing_name(int arcade_timing)
{
	return arcade_timing ? "Arcade" : "Fixed";
}

uint32_t settings_host_options(void)
{
	return (uint32_t)port_settings.turbo | (uint32_t)port_settings.difficulty << 4
		| (uint32_t)(port_settings.arcade_timing != 0) << 8 | (uint32_t)(port_settings.reduced_frame_delay != 0) << 9
		| (uint32_t)(port_settings.long_select_time != 0) << 10 | (uint32_t)(port_settings.netplay_akuma == 0) << 11;
}

const char *settings_difficulty_name(int difficulty)
{
	return difficulty >= 0 && difficulty < DIFFICULTIES ? difficulty_names[difficulty] : "";
}

const char *settings_key_name(int key)
{
	const char *name = key != SDL_SCANCODE_UNKNOWN ? SDL_GetScancodeName((SDL_Scancode)key) : "";

	return name && *name ? name : "-";
}

const char *settings_pad_name(int pad)
{
	static const char *const buttons[SDL_CONTROLLER_BUTTON_MAX] = {
		"A", "B", "X", "Y", "Back", "Guide", "Start", "Left stick", "Right stick", "LB", "RB",
		"D-pad up", "D-pad down", "D-pad left", "D-pad right", "Misc", "Paddle 1", "Paddle 2", "Paddle 3",
		"Paddle 4", "Touchpad"
	};
	/* each axis's halves, negative then positive */
	static const char *const axes[SDL_CONTROLLER_AXIS_MAX][2] = {
		{ "Left stick left", "Left stick right" }, { "Left stick up", "Left stick down" },
		{ "Right stick left", "Right stick right" }, { "Right stick up", "Right stick down" },
		{ "LT", "LT" }, { "RT", "RT" }
	};

	if (pad == PAD_UNBOUND)
		return "-";
	if (pad & PAD_AXIS)
	{
		const int axis = (pad & ~PAD_AXIS) >> 1;

		return axis < SDL_CONTROLLER_AXIS_MAX ? axes[axis][!(pad & 1)] : "-";
	}
	return pad >= 0 && pad < SDL_CONTROLLER_BUTTON_MAX && buttons[pad] ? buttons[pad] : "-";
}

/* ---- the file ---- */

/* SDL's name of a game controller's input, as the file has it */
static void pad_text(int pad, char *text, size_t size)
{
	const char *name = NULL;

	if (pad == PAD_UNBOUND)
		name = NULL;
	else if (pad & PAD_AXIS)
	{
		name = SDL_GameControllerGetStringForAxis((SDL_GameControllerAxis)((pad & ~PAD_AXIS) >> 1));
		if (name)
		{
			snprintf(text, size, "%s%c", name, pad & 1 ? '-' : '+');
			return;
		}
	}
	else
		name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)pad);
	snprintf(text, size, "%s", name ? name : "");
}

static int pad_from_text(const char *text)
{
	const size_t length = strlen(text);

	if (!length)
		return PAD_UNBOUND;
	if (text[length - 1] == '+' || text[length - 1] == '-')
	{
		char axis_name[64];
		SDL_GameControllerAxis axis;

		snprintf(axis_name, sizeof(axis_name), "%.*s", (int)(length - 1), text);
		axis = SDL_GameControllerGetAxisFromString(axis_name);
		return axis == SDL_CONTROLLER_AXIS_INVALID ? PAD_UNBOUND : PAD_AXIS_HALF(axis, text[length - 1] == '-');
	}
	{
		const SDL_GameControllerButton button = SDL_GameControllerGetButtonFromString(text);

		return button == SDL_CONTROLLER_BUTTON_INVALID ? PAD_UNBOUND : (int)button;
	}
}

static int index_of(const char *const *names, int count, const char *value, int otherwise)
{
	for (int index = 0; index < count; index++)
		if (!strcmp(names[index], value))
			return index;
	return otherwise;
}

/* Training Mode's options by their names in the file (training.h): the panel keeps them in the settings */
static const struct
{
	const char *name;
	int training_options::*value;
} training_keys[] = {
	{ "training_health", &training_options::infinite_health },
	{ "training_meter", &training_options::infinite_meter },
	{ "training_stage", &training_options::stage },
	{ "training_music", &training_options::music },
	{ "training_position", &training_options::cornered },
	{ "training_dummy", &training_options::dummy_action },
	{ "training_guard", &training_options::guard_mode },
	{ "training_guard_style", &training_options::guard_style },
	{ "training_damage", &training_options::show_damage },
	{ "training_inputs", &training_options::show_inputs },
	{ "training_frames", &training_options::show_frames },
	{ "training_boxes", &training_options::show_boxes },
	{ "training_state_slot", &training_options::state_slot },
	{ "training_shortcuts", &training_options::state_shortcuts },
	{ "training_recording_slot", &training_options::recording_slot },
};
#define TRAINING_KEYS ((int)(sizeof(training_keys) / sizeof(training_keys[0])))

static void read_line(char *line)
{
	char *equals = strchr(line, '='), *name = line, *value, *end;
	int player;

	if (!equals)
		return;
	*equals = '\0';
	value = equals + 1;
	for (end = value + strlen(value); end > value && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' '); end--)
		end[-1] = '\0';
	if (!strcmp(name, "display"))
		port_settings.display = (display_mode)index_of(display_keys, DISPLAY_MODES, value, port_settings.display);
	else if (!strcmp(name, "width"))
		port_settings.width = SDL_max(0, atoi(value));
	else if (!strcmp(name, "height"))
		port_settings.height = SDL_max(0, atoi(value));
	else if (!strcmp(name, "aspect"))
		port_settings.aspect = (aspect_kind)index_of(aspect_keys, ASPECTS, value, port_settings.aspect);
	else if (!strcmp(name, "integer_scale"))
		port_settings.integer_scale = !strcmp(value, "on");
	else if (!strcmp(name, "sound"))
		port_settings.sound = (sound_board_kind)index_of(sound_keys, SOUND_BOARDS, value, port_settings.sound);
	else if (!strcmp(name, "renderer"))
		port_settings.renderer = (display_kind)index_of(renderer_keys, DISPLAY_KINDS, value, port_settings.renderer);
	else if (!strcmp(name, "shader"))
		port_settings.shader = (display_shader)index_of(shader_keys, DISPLAY_SHADERS, value, port_settings.shader);
	else if (!strcmp(name, "stage_fixes"))
		port_settings.stage_fixes = !strcmp(value, "on");
	else if (!strcmp(name, "menu_font"))
		port_settings.menu_font = (menu_font_kind)index_of(menu_font_keys, MENU_FONTS, value, port_settings.menu_font);
	else if (!strcmp(name, "present"))
		port_settings.present = (display_present_mode)index_of(present_keys, DISPLAY_PRESENTS, value,
			port_settings.present);
	else if (!strcmp(name, "turbo"))
		port_settings.turbo = atoi(value);
	else if (!strcmp(name, "netplay_address"))
		snprintf(port_settings.netplay_address, sizeof(port_settings.netplay_address), "%s", value);
	else if (!strcmp(name, "netplay_port"))
		port_settings.netplay_port = atoi(value);
	else if (!strcmp(name, "netplay_delay"))
		port_settings.netplay_delay = atoi(value);
	else if (!strcmp(name, "netplay_mode"))
		port_settings.netplay_mode = !strcmp(value, "code") ? 1 : !strcmp(value, "direct") ? 2 : 0;
	else if (!strcmp(name, "update_check"))
		port_settings.update_check = strcmp(value, "off") != 0;
	else if (!strcmp(name, "update_checked"))
		port_settings.update_checked = SDL_max(0LL, atoll(value));
	else if (!strcmp(name, "update_latest"))
		snprintf(port_settings.update_latest, sizeof(port_settings.update_latest), "%.20s", value);
	else if (!strcmp(name, "shadow_profile"))
		snprintf(port_settings.shadow_profile, sizeof(port_settings.shadow_profile), "%.31s", *value ? value : "default");
	else if (!strcmp(name, "shadow_readout"))
		port_settings.shadow_readout = !strcmp(value, "on");
	else if (!strcmp(name, "shadow_reaction"))
		port_settings.shadow_reaction = SDL_clamp(atoi(value), 0, 30);
	else if (!strcmp(name, "shadow_surprise"))
		port_settings.shadow_surprise = SDL_clamp(atoi(value), 0, 100);
	else if (!strcmp(name, "netplay_name"))
	{
		/* (Player was the name every settings file was given before a name could be left empty: nobody's own) */
		snprintf(port_settings.netplay_name, sizeof(port_settings.netplay_name), "%.24s",
			strcmp(value, "Player") ? value : "");
	}
	else if (!strcmp(name, "netplay_room_port"))
		port_settings.netplay_room_port = atoi(value);
	else if (!strcmp(name, "netplay_port_mapping"))
		port_settings.netplay_port_mapping = strcmp(value, "off") != 0;
	else if (!strcmp(name, "netplay_stun"))
		port_settings.netplay_stun = strcmp(value, "off") != 0;
	else if (!strcmp(name, "netplay_akuma"))
		port_settings.netplay_akuma = strcmp(value, "banned") != 0;
	else if (!strcmp(name, "boot"))
		port_settings.skip_boot = strcmp(value, "show") != 0;
	else if (!strcmp(name, "attract_sound"))
		port_settings.attract_sound = !strcmp(value, "on");
	else if (!strcmp(name, "arcade_order"))
		port_settings.random_ladder = !strcmp(value, "random");
	else if (!strcmp(name, "timing"))
		port_settings.arcade_timing = strcmp(value, "fixed") != 0;
	else if (!strcmp(name, "frame_delay"))
		port_settings.reduced_frame_delay = !strcmp(value, "reduced");
	else if (!strcmp(name, "select_time"))
		port_settings.long_select_time = !strcmp(value, "long");
	else if (!strcmp(name, "runahead"))
		port_settings.runahead = atoi(value);
	else if (!strcmp(name, "ai_reaction_delay"))
		port_settings.ai_reaction_delay = atoi(value);
	else if (!strcmp(name, "replay_countdown"))
		port_settings.replay_countdown = atoi(value);
	else if (!strcmp(name, "dsp"))
		port_settings.dsp_on = !strcmp(value, "on");
	else if (!strcmp(name, "dsp_voices_off"))
		port_settings.dsp_voices_off = (unsigned)strtoul(value, NULL, 0);
	else if (!strcmp(name, "dsp_pan_width"))
		port_settings.dsp_pan_width = atoi(value);
	else if (!strcmp(name, "dsp_filter"))
		port_settings.dsp_filter_off = strcmp(value, "on") != 0;
	else if (!strcmp(name, "dsp_echo_feedback"))
		port_settings.dsp_echo_feedback = atoi(value);
	else if (!strcmp(name, "dsp_echo_length"))
		port_settings.dsp_echo_length = atoi(value);
	else if (!strcmp(name, "dsp_wet"))
		port_settings.dsp_wet = atoi(value);
	else if (!strcmp(name, "dsp_dry"))
		port_settings.dsp_dry = atoi(value);
	else if (!strcmp(name, "dsp_volume"))
		port_settings.dsp_volume = atoi(value);
	else if (!strncmp(name, "training_", 9))
	{
		for (int key = 0; key < TRAINING_KEYS; key++)
			if (!strcmp(name, training_keys[key].name))
				port_settings.training.*training_keys[key].value = atoi(value);
	}
	else if (!strcmp(name, "difficulty"))
		port_settings.difficulty = atoi(value) - 1;    /* (the file has the service menu's 1-8) */
	else if (name[0] == 'p' && (name[1] == '1' || name[1] == '2') && name[2] == '.')
	{
		const char *field = name + 3, *dot;

		player = name[1] - '1';
		if (!strcmp(field, "gamepad"))
		{
			port_settings.gamepad[player] = GAMEPAD_AUTO;
			port_settings.gamepad_id[player][0] = 0;
			if (!strcmp(value, "none"))
				port_settings.gamepad[player] = GAMEPAD_NONE;
			else if (strchr(value, '/'))
			{
				port_settings.gamepad[player] = GAMEPAD_CHOSEN;
				SDL_strlcpy(port_settings.gamepad_id[player], value, sizeof(port_settings.gamepad_id[player]));
			}
			return;
		}
		if ((dot = strchr(field, '.')) == NULL)
			return;
		for (int action = 0; action < ACTIONS; action++)
			if ((size_t)(dot - field) == strlen(action_keys[action]) && !strncmp(field, action_keys[action], (size_t)(dot - field)))
			{
				if (!strcmp(dot + 1, "key"))
					port_settings.bindings[player][action].key = *value ? (int)SDL_GetScancodeFromName(value)
						: SDL_SCANCODE_UNKNOWN;
				else if (!strcmp(dot + 1, "pad"))
					port_settings.bindings[player][action].pad = pad_from_text(value);
			}
	}
}

bool settings_file_load(const char *path)
{
	FILE *file = fopen(path, "r");
	char line[256];

	if (!file)
		return false;
	while (fgets(line, sizeof(line), file))
		if (line[0] != '#')
			read_line(line);
	fclose(file);
	if (port_settings.display >= DISPLAY_MODES)
		port_settings.display = DISPLAY_WINDOWED;
	if (port_settings.aspect >= ASPECTS)
		port_settings.aspect = ASPECT_4_3;
	if ((int)port_settings.sound >= SOUND_BOARDS)
		port_settings.sound = SOUND_SEQUENCER;
	if (port_settings.turbo < 0 || port_settings.turbo >= TURBOS)
		port_settings.turbo = SETTINGS_TURBO_DEFAULT;
	if (port_settings.netplay_port <= 0 || port_settings.netplay_port > 65535)
		port_settings.netplay_port = 7000;
	if (port_settings.netplay_delay < 0 || port_settings.netplay_delay > 8)
		port_settings.netplay_delay = 2;
	if (port_settings.netplay_room_port <= 0 || port_settings.netplay_room_port > 65535)
		port_settings.netplay_room_port = 47744;
	if (port_settings.runahead < 0 || port_settings.runahead > 2)
		port_settings.runahead = 0;
	if (port_settings.ai_reaction_delay < 0 || port_settings.ai_reaction_delay > 20
		|| port_settings.ai_reaction_delay % 5 != 0)
		port_settings.ai_reaction_delay = 0;
	if (port_settings.replay_countdown < 0 || port_settings.replay_countdown > 10)
		port_settings.replay_countdown = 3;
	if (port_settings.difficulty < 0 || port_settings.difficulty >= DIFFICULTIES)
		port_settings.difficulty = SETTINGS_DIFFICULTY_DEFAULT;
	return true;
}

bool settings_file_save(const char *path)
{
	FILE *file = fopen(path, "w");

	if (!file)
		return false;
	fprintf(file, "# Super Street Fighter II Turbo's window: its settings (the options screen writes them)\n");
	fprintf(file, "display=%s\nwidth=%d\nheight=%d\naspect=%s\nsound=%s\n", display_keys[port_settings.display],
		port_settings.width, port_settings.height, aspect_keys[port_settings.aspect], sound_keys[port_settings.sound]);
	fprintf(file, "integer_scale=%s\n", port_settings.integer_scale ? "on" : "off");
	fprintf(file, "stage_fixes=%s\n", port_settings.stage_fixes ? "on" : "off");
	fprintf(file, "renderer=%s\nshader=%s\npresent=%s\nmenu_font=%s\n", renderer_keys[port_settings.renderer],
		shader_keys[port_settings.shader], present_keys[port_settings.present], menu_font_keys[port_settings.menu_font]);
	fprintf(file, "turbo=%d\ndifficulty=%d\ntiming=%s\nboot=%s\nattract_sound=%s\n", port_settings.turbo,
		port_settings.difficulty + 1, port_settings.arcade_timing ? "arcade" : "fixed",
		port_settings.skip_boot ? "skip" : "show", port_settings.attract_sound ? "on" : "off");
	fprintf(file, "arcade_order=%s\nframe_delay=%s\nrunahead=%d\nreplay_countdown=%d\nselect_time=%s\n",
		port_settings.random_ladder ? "random" : "original",
		port_settings.reduced_frame_delay ? "reduced" : "original", port_settings.runahead,
		port_settings.replay_countdown, port_settings.long_select_time ? "long" : "original");
	fprintf(file, "ai_reaction_delay=%d\n", port_settings.ai_reaction_delay);
	fprintf(file, "dsp=%s\ndsp_voices_off=%u\ndsp_pan_width=%d\ndsp_filter=%s\n",
		port_settings.dsp_on ? "on" : "off", port_settings.dsp_voices_off, port_settings.dsp_pan_width,
		port_settings.dsp_filter_off ? "off" : "on");
	fprintf(file, "dsp_echo_feedback=%d\ndsp_echo_length=%d\ndsp_wet=%d\ndsp_dry=%d\ndsp_volume=%d\n",
		port_settings.dsp_echo_feedback, port_settings.dsp_echo_length, port_settings.dsp_wet, port_settings.dsp_dry,
		port_settings.dsp_volume);
	for (int key = 0; key < TRAINING_KEYS; key++)
		fprintf(file, "%s=%d\n", training_keys[key].name, port_settings.training.*training_keys[key].value);
	fprintf(file, "netplay_address=%s\nnetplay_port=%d\nnetplay_delay=%d\n", port_settings.netplay_address,
		port_settings.netplay_port, port_settings.netplay_delay);
	fprintf(file, "update_check=%s\nupdate_checked=%lld\nupdate_latest=%s\n", port_settings.update_check ? "on" : "off",
		port_settings.update_checked, port_settings.update_latest);
	fprintf(file, "shadow_profile=%s\nshadow_readout=%s\n", port_settings.shadow_profile,
		port_settings.shadow_readout ? "on" : "off");
	fprintf(file, "shadow_reaction=%d\nshadow_surprise=%d\n", port_settings.shadow_reaction, port_settings.shadow_surprise);
	fprintf(file, "netplay_mode=%s\nnetplay_name=%s\nnetplay_room_port=%d\nnetplay_port_mapping=%s\nnetplay_stun=%s\n",
		port_settings.netplay_mode == 1 ? "code" : port_settings.netplay_mode == 2 ? "direct" : "room",
		port_settings.netplay_name, port_settings.netplay_room_port, port_settings.netplay_port_mapping ? "on" : "off",
		port_settings.netplay_stun ? "on" : "off");
	fprintf(file, "netplay_akuma=%s\n", port_settings.netplay_akuma ? "allowed" : "banned");
	for (int player = 0; player < PLAYERS; player++)
	{
		const int gamepad = port_settings.gamepad[player];

		fprintf(file, "p%d.gamepad=%s\n", player + 1, gamepad == GAMEPAD_CHOSEN ? port_settings.gamepad_id[player]
			: gamepad == GAMEPAD_NONE ? "none" : "auto");
		for (int action = 0; action < ACTIONS; action++)
		{
			const binding *bound = &port_settings.bindings[player][action];
			char pad[64];

			pad_text(bound->pad, pad, sizeof(pad));
			fprintf(file, "p%d.%s.key=%s\np%d.%s.pad=%s\n", player + 1, action_keys[action],
				bound->key != SDL_SCANCODE_UNKNOWN ? SDL_GetScancodeName((SDL_Scancode)bound->key) : "",
				player + 1, action_keys[action], pad);
		}
	}
	return fclose(file) == 0;
}
