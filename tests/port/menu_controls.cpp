/**
 *    Name:        menu_controls.cpp
 *    Description: test of the menus' actions from a game controller (ports/sdl2/controls.h): a virtual one of SDL's,
 *                 as player 1's, its lever in left-stick mode or on the D-pad as a fightstick sends it; choosing
 *                 and going back by the controller's own Cross (A) and Circle (B), whatever the bindings
 *    Version:     0.1.0
 *    Created:     17-11-2026
 *    Modified:    17-11-2026
 *
 *    license:BSD-3-Clause
 *    Needs no ROM set and no window. Exits 1 at any failure.
 */
#include "controls.h"
#include "settings.h"
#include <SDL.h>
#include <cstdio>
static int failures;
static void expect(bool ok, const char *what)
{
	std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	failures += !ok;
}
static unsigned step(SDL_Joystick *)
{
	SDL_Event e;
	while (SDL_PollEvent(&e))
		controls_event(&e);
	return controls_menu_actions();
}
int main(int, char **)
{
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) { std::printf("%s\n", SDL_GetError()); return 2; }
	settings_defaults(&port_settings);
	const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
	SDL_Joystick *j = SDL_JoystickOpen(index);
	controls_open();
	port_settings.gamepad[0] = GAMEPAD_CHOSEN;    /* (the virtual one: the last plugged in) */
	controls_pad_id(controls_pad_count() - 1, port_settings.gamepad_id[0], sizeof(port_settings.gamepad_id[0]));
	port_settings.gamepad[1] = GAMEPAD_NONE;
	{ SDL_Event e; while (SDL_PollEvent(&e)) controls_event(&e); }
	std::printf("pads %d, player 1's %s\n", controls_pad_count(), controls_player_pad(0) ? "set" : "none");
	controls_menu_reset();
	expect(step(j) == 0, "nothing at rest");
	SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_LEFTY, 32767);       // lever down (left-stick mode)
	expect(step(j) & MENU_DOWN, "lever down moves down");
	expect(step(j) == 0, "held: no repeat at once");
	SDL_Delay(450);
	expect(step(j) & MENU_DOWN, "held: repeats");
	SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_LEFTY, 0);
	step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_DPAD_UP, 1);     // lever up (D-pad mode)
	expect(step(j) & MENU_UP, "D-pad up moves up");
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_DPAD_UP, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_X, 1);            // LP by default
	expect(!(step(j) & MENU_CHOOSE), "Light Punch (Square, X) does not choose");
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_X, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 1);            // LK by default
	expect(step(j) & MENU_CHOOSE, "Cross (A) chooses");
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_B, 1);            // MK by default
	expect(step(j) & MENU_BACK, "Circle (B) goes back");
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_B, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_START, 1);
	controls_menu_reset();                                                  // a menu opened with Start held
	expect(!(step(j) & MENU_START), "Start held as the menu opens does not count");
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_START, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_START, 1);
	expect(step(j) & MENU_START, "Start pressed again counts");
	// rebinding player 1's buttons (a stick laid out its own way): the menus keep to the controller's own buttons
	port_settings.bindings[0][ACTION_LP].pad = SDL_CONTROLLER_BUTTON_A;
	port_settings.bindings[0][ACTION_LK].pad = SDL_CONTROLLER_BUTTON_LEFTSHOULDER;
	port_settings.bindings[0][ACTION_MK].pad = SDL_CONTROLLER_BUTTON_X;
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_START, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 1);
	expect(!(step(j) & MENU_CHOOSE), "a rebound Light Kick does not choose");
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 1);
	expect(step(j) & MENU_CHOOSE, "Cross (A) still chooses, Light Punch bound to it");
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 0); step(j);
	SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_B, 1);
	expect(step(j) & MENU_BACK, "Circle (B) still goes back, Medium Kick bound elsewhere");
	std::printf("%s\n", failures ? "FAILED" : "all passed");
	return failures != 0;
}
