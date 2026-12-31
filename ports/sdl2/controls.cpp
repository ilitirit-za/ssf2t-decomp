/**
 *    Name:        controls.c
 *    Description: the players' controls on the board: the keyboard and the game controllers, as the settings
 *                 bind them, into the CPS2's inputs
 *    Version:     0.1.0
 *    Created:     07-11-2026
 *    Modified:    07-11-2026
 *
 *    license:BSD-3-Clause
 *    The board reads two players' sticks and six buttons each, the start buttons, the coins, the service coin and
 *    the test switch, every bit active low (cps2/machine.h, MAME's cps2_2p6b ports). A control is pressed when its
 *    key is, or its button or axis half on the player's game controller; the left stick moves as well as what the
 *    directions are bound to. A stick cannot be pushed both ways: left and right together, or up and down, are
 *    neither.
 */
#include "controls.h"

#include "settings.h"

#include "cps2/machine.h"
#include "cps2/pads.h"

#include <string.h>

#define STICK_DEAD_ZONE  12000    /* of 32767: the left stick moves from here */
#define AXIS_PRESSED     16384    /* an axis's half bound to a control presses it from halfway */

static SDL_GameController *pads[CONTROLS_PADS_MAX];
static int pad_count;

static void add_pad(int device)
{
	SDL_GameController *pad;
	SDL_JoystickID id;

	if (pad_count == CONTROLS_PADS_MAX || !SDL_IsGameController(device))
		return;
	id = SDL_JoystickGetDeviceInstanceID(device);
	for (int index = 0; index < pad_count; index++)
		if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[index])) == id)
			return;    /* (one SDL found at its start, and told of again) */
	if ((pad = SDL_GameControllerOpen(device)) != NULL)
		pads[pad_count++] = pad;
}

static void remove_pad(SDL_JoystickID id)
{
	for (int index = 0; index < pad_count; index++)
		if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[index])) == id)
		{
			SDL_GameControllerClose(pads[index]);
			memmove(&pads[index], &pads[index + 1], (size_t)(pad_count - index - 1) * sizeof(pads[0]));
			pad_count--;
			return;
		}
}

void controls_open(void)
{
	for (int device = 0; device < SDL_NumJoysticks(); device++)
		add_pad(device);
}

void controls_close(void)
{
	while (pad_count)
		SDL_GameControllerClose(pads[--pad_count]);
}

void controls_event(const SDL_Event *event)
{
	if (event->type == SDL_CONTROLLERDEVICEADDED)
		add_pad(event->cdevice.which);
	else if (event->type == SDL_CONTROLLERDEVICEREMOVED)
		remove_pad(event->cdevice.which);
}

int controls_pad_count(void)
{
	return pad_count;
}

const char *controls_pad_name(int index)
{
	const char *name = index >= 0 && index < pad_count ? SDL_GameControllerName(pads[index]) : NULL;

	return name ? name : "Game controller";
}

int controls_pad_index(SDL_JoystickID id)
{
	for (int index = 0; index < pad_count; index++)
		if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[index])) == id)
			return index;
	return -1;
}

void controls_pad_id(int index, char *into, size_t size)
{
	char guid[33] = "";
	int same = 0;

	if (index < 0 || index >= pad_count)
	{
		SDL_strlcpy(into, "", size);
		return;
	}
	SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(SDL_GameControllerGetJoystick(pads[index])), guid, sizeof(guid));
	for (int before = 0; before < index; before++)
	{
		char other[33];

		SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(SDL_GameControllerGetJoystick(pads[before])), other,
			sizeof(other));
		same += !strcmp(guid, other);
	}
	SDL_snprintf(into, size, "%s/%d", guid, same);
}

int controls_pad_find(const char *id)
{
	for (int index = 0; index < pad_count; index++)
	{
		char each[GAMEPAD_ID_SIZE];

		controls_pad_id(index, each, sizeof(each));
		if (!strcmp(each, id))
			return index;
	}
	return -1;
}

static int chosen_index(int player)
{
	return port_settings.gamepad[player] == GAMEPAD_CHOSEN ? controls_pad_find(port_settings.gamepad_id[player]) : -1;
}

int controls_player_pad_index(int player)
{
	const int taken = chosen_index(1 - player);
	int skip;

	if (port_settings.gamepad[player] == GAMEPAD_NONE)
		return -1;
	if (port_settings.gamepad[player] == GAMEPAD_CHOSEN)
		return chosen_index(player);
	/* Auto: the controllers the other has not chosen, in order */
	skip = player == 1 && port_settings.gamepad[0] == GAMEPAD_AUTO ? 1 : 0;
	for (int index = 0; index < pad_count; index++)
		if (index != taken && skip-- == 0)
			return index;
	return -1;
}

SDL_GameController *controls_player_pad(int player)
{
	const int index = controls_player_pad_index(player);

	return index >= 0 ? pads[index] : NULL;
}

static bool pad_pressed(SDL_GameController *pad, int input)
{
	if (!pad || input == PAD_UNBOUND)
		return false;
	if (input & PAD_AXIS)
	{
		const int value = SDL_GameControllerGetAxis(pad, (SDL_GameControllerAxis)((input & ~PAD_AXIS) >> 1));

		return (input & 1) ? value <= -AXIS_PRESSED : value >= AXIS_PRESSED;
	}
	return SDL_GameControllerGetButton(pad, (SDL_GameControllerButton)input) != 0;
}

/* Each of a player's controls, pressed or not */
static void read_player(int player, const Uint8 *keys, bool pressed[ACTIONS])
{
	SDL_GameController *pad = controls_player_pad(player);

	for (int action = 0; action < ACTIONS; action++)
	{
		const binding *bound = &port_settings.bindings[player][action];

		pressed[action] = (bound->key != SDL_SCANCODE_UNKNOWN && keys[bound->key]) || pad_pressed(pad, bound->pad);
	}
	if (pad)
	{
		const int x = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
		const int y = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);

		pressed[ACTION_LEFT] |= x <= -STICK_DEAD_ZONE;
		pressed[ACTION_RIGHT] |= x >= STICK_DEAD_ZONE;
		pressed[ACTION_UP] |= y <= -STICK_DEAD_ZONE;
		pressed[ACTION_DOWN] |= y >= STICK_DEAD_ZONE;
	}
	if (pressed[ACTION_LEFT] && pressed[ACTION_RIGHT])
		pressed[ACTION_LEFT] = pressed[ACTION_RIGHT] = false;
	if (pressed[ACTION_UP] && pressed[ACTION_DOWN])
		pressed[ACTION_UP] = pressed[ACTION_DOWN] = false;
}

uint16_t controls_pad(int player)
{
	static const uint16_t bits[ACTIONS] = {
		CPS2_PAD_UP, CPS2_PAD_DOWN, CPS2_PAD_LEFT, CPS2_PAD_RIGHT, CPS2_PAD_LP, CPS2_PAD_MP, CPS2_PAD_HP, CPS2_PAD_LK,
		CPS2_PAD_MK, CPS2_PAD_HK, CPS2_PAD_START, CPS2_PAD_COIN
	};
	bool pressed[ACTIONS];
	uint16_t pad = 0;

	read_player(player, SDL_GetKeyboardState(NULL), pressed);
	for (int action = 0; action < ACTIONS; action++)
		if (pressed[action])
			pad |= bits[action];
	return pad;
}

void controls_release(void)
{
	cps2_board.in0 = cps2_board.in1 = cps2_board.in2 = CPS2_IN_IDLE;
}

void controls_apply(void)
{
	/* each control's bit: IN0's stick and first three buttons (player 2's in the high byte), IN1's and IN2's
	   others */
	static const uint16_t stick[ACTION_HP + 1] = {
		CPS2_UP, CPS2_DOWN, CPS2_LEFT, CPS2_RIGHT, CPS2_BUTTON1, CPS2_BUTTON2, CPS2_BUTTON3
	};
	static const struct
	{
		uint8_t port;
		uint16_t bit;
	} others[PLAYERS][ACTIONS - ACTION_LK] = {
		{ { 1, CPS2_P1_BUTTON4 }, { 1, CPS2_P1_BUTTON5 }, { 1, CPS2_P1_BUTTON6 }, { 2, CPS2_START1 }, { 2, CPS2_COIN1 } },
		{ { 1, CPS2_P2_BUTTON4 }, { 1, CPS2_P2_BUTTON5 }, { 2, CPS2_P2_BUTTON6 }, { 2, CPS2_START2 }, { 2, CPS2_COIN2 } },
	};
	const Uint8 *keys = SDL_GetKeyboardState(NULL);
	uint16_t in[3] = { CPS2_IN_IDLE, CPS2_IN_IDLE, CPS2_IN_IDLE };

	for (int player = 0; player < PLAYERS; player++)
	{
		bool pressed[ACTIONS];

		read_player(player, keys, pressed);
		for (int action = 0; action <= ACTION_HP; action++)
			if (pressed[action])
				in[0] &= (uint16_t)~(stick[action] << (8 * player));
		for (int action = ACTION_LK; action < ACTIONS; action++)
			if (pressed[action])
				in[others[player][action - ACTION_LK].port] &= (uint16_t)~others[player][action - ACTION_LK].bit;
	}
	if (keys[SDL_SCANCODE_F2])
		in[2] &= (uint16_t)~CPS2_TEST;
	if (keys[SDL_SCANCODE_9])
		in[2] &= (uint16_t)~CPS2_SERVICE1;
	cps2_board.in0 = in[0];
	cps2_board.in1 = in[1];
	cps2_board.in2 = in[2];
}

/* ---- the menus' actions (controls.h) ---- */

#define MENU_REPEAT_DELAY 400u    /* ms a direction is held before it repeats */
#define MENU_REPEAT_EVERY 90u

static unsigned menu_held;          /* the actions held at the last call */
static Uint32 menu_repeat_at;      /* when a held direction repeats next */

/* The actions held now: both players' game controllers, without the keyboard */
static unsigned menu_held_now(void)
{
	static const Uint8 no_keys[SDL_NUM_SCANCODES] = { 0 };
	unsigned held = 0;

	for (int player = 0; player < PLAYERS; player++)
	{
		bool pressed[ACTIONS];

		if (!controls_player_pad(player))
			continue;
		read_player(player, no_keys, pressed);
		held |= (pressed[ACTION_UP] ? (unsigned)MENU_UP : 0u) | (pressed[ACTION_DOWN] ? (unsigned)MENU_DOWN : 0u)
			| (pressed[ACTION_LEFT] ? (unsigned)MENU_LEFT : 0u) | (pressed[ACTION_RIGHT] ? (unsigned)MENU_RIGHT : 0u)
			/* (choosing and going back by the controller's own buttons, whatever the game's bindings: the bottom
			   face button, Cross or A, chooses; the right one, Circle or B, goes back) */
			| (SDL_GameControllerGetButton(controls_player_pad(player), SDL_CONTROLLER_BUTTON_A) ? (unsigned)MENU_CHOOSE : 0u)
			| (SDL_GameControllerGetButton(controls_player_pad(player), SDL_CONTROLLER_BUTTON_B) ? (unsigned)MENU_BACK : 0u)
			| (pressed[ACTION_HP] || pressed[ACTION_HK] ? (unsigned)MENU_OTHER : 0u) | (pressed[ACTION_START] ? (unsigned)MENU_START : 0u)
			| (pressed[ACTION_HK] ? (unsigned)MENU_TAB_PREV : 0u) | (pressed[ACTION_HP] ? (unsigned)MENU_TAB_NEXT : 0u);
	}
	return held;
}

void controls_menu_reset(void)
{
	SDL_GameControllerUpdate();
	menu_held = menu_held_now();
	menu_repeat_at = SDL_GetTicks() + MENU_REPEAT_DELAY;
}

unsigned controls_menu_actions(void)
{
	const unsigned directions = MENU_UP | MENU_DOWN | MENU_LEFT | MENU_RIGHT;
	const Uint32 now = SDL_GetTicks();
	unsigned held, pressed;

	SDL_GameControllerUpdate();
	held = menu_held_now();
	pressed = held & ~menu_held;
	if (pressed & directions)
		menu_repeat_at = now + MENU_REPEAT_DELAY;
	else if ((held & directions) && (Sint32)(now - menu_repeat_at) >= 0)
	{
		/* (a direction held: it repeats) */
		pressed |= held & directions;
		menu_repeat_at = now + MENU_REPEAT_EVERY;
	}
	menu_held = held;
	return pressed;
}
