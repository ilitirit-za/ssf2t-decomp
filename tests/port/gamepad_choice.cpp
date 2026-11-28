/**
 *    Name:        gamepad_choice.cpp
 *    Description: test of the game controller each player takes (ports/sdl2/controls.h): chosen by what it is, so
 *                 the same one after the controllers are found in another order or one is plugged in again, and
 *                 Auto passing over one the other player has chosen
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    Two of SDL's virtual controllers told apart by their USB ids (a fightstick and a gamepad). Needs no ROM set
 *    and no window. Exits 1 at any failure.
 */
#include "controls.h"
#include "settings.h"

#include <SDL.h>

#include <cstdio>
#include <cstring>

static int failures;

static void expect(bool ok, const char *what)
{
	std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	failures += !ok;
}

static void pump(void)
{
	SDL_Event event;

	while (SDL_PollEvent(&event))
		controls_event(&event);
}

/* A virtual game controller with these USB ids: its device index */
static int attach(Uint16 vendor, Uint16 product, const char *name)
{
	SDL_VirtualJoystickDesc desc;

	SDL_zero(desc);
	desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
	desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
	desc.naxes = SDL_CONTROLLER_AXIS_MAX;
	desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
	desc.vendor_id = vendor;
	desc.product_id = product;
	desc.name = name;
	return SDL_JoystickAttachVirtualEx(&desc);
}

/* The name of the controller a player takes, "" for none */
static const char *taken(int player)
{
	const int index = controls_player_pad_index(player);

	return index >= 0 ? controls_pad_name(index) : "";
}

int main(int, char **)
{
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	/* (only these two: a controller plugged into the machine running the test is not the test's) */
	SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0x1111/0x0001,0x2222/0x0002");
	if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0)
	{
		std::printf("%s\n", SDL_GetError());
		return 2;
	}
	settings_defaults(&port_settings);
	attach(0x1111, 0x0001, "Gamepad");
	attach(0x2222, 0x0002, "Fightstick");
	controls_open();
	pump();
	expect(controls_pad_count() == 2, "two controllers");
	expect(!strcmp(taken(0), "Gamepad") && !strcmp(taken(1), "Fightstick"), "Auto: player 1 the first, player 2 the next");

	/* player 1 chooses the fightstick (the second found): player 2, on Auto, passes it over */
	port_settings.gamepad[0] = GAMEPAD_CHOSEN;
	controls_pad_id(1, port_settings.gamepad_id[0], sizeof(port_settings.gamepad_id[0]));
	expect(!strcmp(taken(0), "Fightstick"), "player 1 takes the chosen fightstick");
	expect(!strcmp(taken(1), "Gamepad"), "player 2 on Auto takes the other");

	/* the gamepad unplugged and plugged in again: now found after the fightstick */
	{
		SDL_JoystickID gamepad = -1;

		for (int device = 0; device < SDL_NumJoysticks(); device++)
			if (!strcmp(SDL_JoystickNameForIndex(device), "Gamepad"))
				gamepad = SDL_JoystickGetDeviceInstanceID(device);
		for (int device = 0; device < SDL_NumJoysticks(); device++)
			if (SDL_JoystickGetDeviceInstanceID(device) == gamepad)
				SDL_JoystickDetachVirtual(device);
		pump();
		expect(controls_pad_count() == 1 && !strcmp(taken(0), "Fightstick") && !strcmp(taken(1), ""),
			"the gamepad unplugged: player 1 keeps the fightstick, player 2 has none");
		attach(0x1111, 0x0001, "Gamepad");
		pump();
		expect(!strcmp(controls_pad_name(0), "Fightstick"), "plugged in again, the gamepad is found second");
		expect(!strcmp(taken(0), "Fightstick") && !strcmp(taken(1), "Gamepad"),
			"player 1 still the fightstick, player 2 the gamepad");
	}

	/* player 2 chooses the fightstick too: it is player 2's, and player 1 (chosen) has it no longer */
	port_settings.gamepad[1] = GAMEPAD_CHOSEN;
	controls_pad_id(controls_pad_find(port_settings.gamepad_id[0]), port_settings.gamepad_id[1],
		sizeof(port_settings.gamepad_id[1]));
	port_settings.gamepad[0] = GAMEPAD_AUTO;    /* (what the options screen does to the other's choice) */
	expect(!strcmp(taken(1), "Fightstick") && !strcmp(taken(0), "Gamepad"),
		"player 2 chooses the fightstick: player 1 on Auto takes the gamepad");

	/* the settings' file: the choice written and read back as the controller's id */
	{
		char id[GAMEPAD_ID_SIZE];

		std::strcpy(id, port_settings.gamepad_id[1]);
		expect(std::strchr(id, '/') != nullptr && controls_pad_find(id) == 0, "the id names the fightstick");
	}
	std::printf("%s\n", failures ? "FAILED" : "all passed");
	return failures != 0;
}
