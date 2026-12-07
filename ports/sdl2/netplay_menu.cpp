/**
 *    Name:        netplay_menu.c
 *    Description: the Online screen: host a room or join one with its invite code, or a direct match hosted on a
 *                 port or joined at an address; the name, the input delay and the room's network options
 *    Version:     0.2.0
 *    Created:     16-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    Rows: the mode (Host a room, Join with code, Direct (IP)); for a room the name shown in it, (joining) the invite
 *    code and whether to play or only watch, the input delay (frames, 0-8: more hides more of the network's delay, at
 *    the cost of that many frames' lag), the game's UDP port, whether to ask the router to open it (port mapping) and
 *    whether to ask public STUN servers for the public address; for Direct, Host or Join and the port to host on or
 *    the address to join ("host:port"), and the delay; Start; Back. Enter on a text edits it (the keyboard's text,
 *    Backspace, Enter again to keep it); Enter on the code opens the code screen (paste with Ctrl+V or its Paste row,
 *    or type it). The arrows, Enter and Escape move through it, or either player's game controller by its bindings
 *    (controls.h's menu actions). What it last had (but the code) is kept in settings.ini.
 */
#include "netplay_menu.h"

#include "controls.h"
#include "frontend.h"
#include "settings.h"

#include "game/assets.h"
#include "netplay/invite_code.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

/* "SF2T" (as main.cpp's), with what changed tables made of it: a code of another build is refused */
#define NETPLAY_GAME_ID (0x53463254u ^ game_assets_variant())

enum
{
	ROW_MODE, ROW_DIRECT, ROW_WHERE, ROW_NAME, ROW_CODE, ROW_ROLE, ROW_DELAY, ROW_AKUMA, ROW_ROOM_PORT, ROW_MAPPING,
	ROW_STUN, ROW_START, ROW_BACK, ROW_KINDS
};

static const SDL_Color white = { 255, 255, 255, 255 }, normal = { 200, 200, 200, 255 },
	chosen = { 255, 210, 40, 255 }, dim = { 110, 110, 110, 255 }, bad = { 255, 110, 90, 255 };

static int rows[ROW_KINDS], row_count, row;
static bool hosting = true, spectate, editing, leaving, starting, quitting;
static char text[128];               /* the field being edited, as it is */
static char code[NETPLAY_CODE_SIZE]; /* the invite code (not kept in the settings: it is the room's key) */
static const char *code_error;       /* why Start would not take it */

static void darkened(int *width, int *height)
{
	frontend_draw_game();
	display_output_size(width, height);
	{
		const SDL_Rect whole = { 0, 0, *width, *height };
		const SDL_Color shade = { 0, 0, 0, 190 };

		display_fill(whole, shade);
	}
}

void netplay_menu_show_status(const char *title, const char *line, const char *hint)
{
	int width = 0, height = 0, scale;

	darkened(&width, &height);
	if (frontend_font.sheet)
	{
		scale = SDL_max(1, height / 300);
		letters_draw(&frontend_title_font, title, height / 2 - 40 * scale, scale, white, width);
		letters_draw(&frontend_font, line, height / 2, scale, normal, width);
		if (hint)
			letters_draw(&frontend_font, hint, height / 2 + 40 * scale, scale, dim, width);
	}
	frontend_present_menu();
}

const char *netplay_code_problem(const char *given)
{
	netplay::invite got;
	netplay::invite_problem problem = netplay::invite_problem::none;

	if (!given[0])
		return "No code yet: paste the host's invite code";
	if (netplay::decode_invite(given, NETPLAY_GAME_ID, netplay::unix_now(), got, problem))
		return NULL;
	switch (problem)
	{
	case netplay::invite_problem::not_a_code: return "That is not an invite code (a code starts with ssf2t1:)";
	case netplay::invite_problem::malformed:
	case netplay::invite_problem::bad_checksum: return "The code is damaged or cut short: copy all of it again";
	case netplay::invite_problem::newer_version:
	case netplay::invite_problem::wrong_game: return "The code is from another build of the game: both need the same";
	case netplay::invite_problem::expired: return "The code has expired: ask the host for a new one";
	case netplay::invite_problem::no_candidates: return "The code has no address to reach the host at";
	default: return "The code is refused";
	}
}

/* ---- the code screen ---- */

/* The code's characters kept (printable, no spaces or line breaks), appended to 'into' */
static void add_code_text(char *into, int size, const char *added)
{
	size_t length = strlen(into);

	for (; *added && length + 1 < (size_t)size; added++)
		if (isgraph((unsigned char)*added))
		{
			into[length++] = *added;
			into[length] = '\0';
		}
}

/* 'text' drawn in lines that fit 'room' pixels (broken anywhere: a code has no spaces), centred; the lines drawn */
static int draw_broken(const char *source, int y, int scale, int line, int room, SDL_Color colour, int width)
{
	char piece[NETPLAY_CODE_SIZE];
	int lines = 0;

	while (*source)
	{
		int length = 0;

		piece[0] = '\0';
		while (source[length])
		{
			piece[length] = source[length];
			piece[length + 1] = '\0';
			if (letters_width(&frontend_font, piece, scale) > room && length > 0)
			{
				piece[length] = '\0';
				break;
			}
			length++;
		}
		letters_draw(&frontend_font, piece, y + lines * line, scale, colour, width);
		lines++;
		source += length;
	}
	return lines;
}

bool netplay_menu_code(char *given, int size, const char *problem)
{
	enum { CODE_PASTE, CODE_CLEAR, CODE_JOIN, CODE_BACK, CODE_ROWS };
	static const char *const names[CODE_ROWS] = { "Paste from the clipboard", "Clear", "Join", "Back" };
	int at = CODE_PASTE;
	bool done = false, back = false;
	const char *shown_problem = problem;
	Uint32 pasted_at = 0;

	if (!frontend_font.sheet)
		return false;
	controls_menu_reset();
	SDL_StartTextInput();
	while (!done && !back && !quitting)
	{
		SDL_Event event;
		int width = 0, height = 0, scale, line, top, panel;
		int action = -1;

		darkened(&width, &height);
		scale = SDL_max(1, SDL_min(height / 600, width / 800));
		line = 20 * scale;
		panel = SDL_min(width - 32 * scale, 720 * scale);
		top = height / 6;
		letters_draw(&frontend_title_font, "INVITE CODE", top, scale, white, width);
		letters_draw(&frontend_font, "Paste the code the host gave you (Ctrl+V, or Paste below), or type it",
			top + 2 * line, scale, dim, width);
		{
			const int lines = given[0] ? draw_broken(given, top + 4 * line, scale, line, panel, chosen, width) : 1;

			if (!given[0])
				letters_draw(&frontend_font, "(none yet)", top + 4 * line, scale, dim, width);
			int y = top + (5 + SDL_max(lines, 3)) * line;
			if (shown_problem)
				letters_draw(&frontend_font, shown_problem, y, scale, bad, width);
			else if (given[0])
				letters_draw(&frontend_font, SDL_GetTicks() - pasted_at < 2500 && pasted_at ? "Pasted: the code is good"
					: "The code is good", y, scale, normal, width);
			y += 2 * line;
			for (int index = 0; index < CODE_ROWS; index++)
				letters_draw(&frontend_font, names[index], y + index * line, scale, index == at ? chosen : normal, width);
			letters_draw(&frontend_font, "Backspace deletes, Delete clears, Escape goes back", y + (CODE_ROWS + 1) * line,
				scale, dim, width);
		}
		frontend_present_menu();
		if (SDL_WaitEventTimeout(&event, 16))
			do
			{
				controls_event(&event);
				if (event.type == SDL_QUIT)
					quitting = true;
				else if (event.type == SDL_TEXTINPUT && !(SDL_GetModState() & KMOD_CTRL))
				{
					add_code_text(given, size, event.text.text);
					shown_problem = NULL;
				}
				else if (event.type == SDL_KEYDOWN)
				{
					const SDL_Keycode key = event.key.keysym.sym;
					const bool control = (event.key.keysym.mod & KMOD_CTRL) != 0;

					if ((control && key == SDLK_v) || key == SDLK_PASTE
						|| (key == SDLK_INSERT && (event.key.keysym.mod & KMOD_SHIFT)))
						action = CODE_PASTE;
					else if (key == SDLK_BACKSPACE && given[0])
					{
						given[strlen(given) - 1] = '\0';
						shown_problem = NULL;
					}
					else if (key == SDLK_DELETE)
						action = CODE_CLEAR;
					else if (key == SDLK_UP)
						at = (at + CODE_ROWS - 1) % CODE_ROWS;
					else if (key == SDLK_DOWN)
						at = (at + 1) % CODE_ROWS;
					else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && !event.key.repeat)
						action = at;
					else if (key == SDLK_ESCAPE)
						action = CODE_BACK;
				}
			} while (!quitting && SDL_PollEvent(&event));
		{
			const unsigned actions = controls_menu_actions();

			if (actions & MENU_UP)
				at = (at + CODE_ROWS - 1) % CODE_ROWS;
			if (actions & MENU_DOWN)
				at = (at + 1) % CODE_ROWS;
			if (actions & (MENU_CHOOSE | MENU_START))
				action = at;
			else if (actions & MENU_BACK)
				action = CODE_BACK;
		}
		switch (action)
		{
		case CODE_PASTE:
		{
			char *clip = SDL_HasClipboardText() ? SDL_GetClipboardText() : NULL;

			if (clip && clip[0])
			{
				given[0] = '\0';
				add_code_text(given, size, clip);
				shown_problem = netplay_code_problem(given);
				pasted_at = SDL_GetTicks();
			}
			else
				shown_problem = "The clipboard has no text: copy the code first";
			SDL_free(clip);
			break;
		}
		case CODE_CLEAR:
			given[0] = '\0';
			shown_problem = NULL;
			break;
		case CODE_JOIN:
			shown_problem = netplay_code_problem(given);
			done = shown_problem == NULL;
			break;
		case CODE_BACK:
			back = true;
			break;
		default:
			break;
		}
	}
	SDL_StopTextInput();
	return done;
}

/* ---- the Online screen ---- */

static void build_rows(void)
{
	const int mode = port_settings.netplay_mode;

	row_count = 0;
	rows[row_count++] = ROW_MODE;
	if (mode == 2)
	{
		rows[row_count++] = ROW_NAME;
		rows[row_count++] = ROW_DIRECT;
		rows[row_count++] = ROW_WHERE;
		rows[row_count++] = ROW_DELAY;
		if (hosting)
			rows[row_count++] = ROW_AKUMA;    /* (the host's: a joiner plays by it) */
	}
	else
	{
		rows[row_count++] = ROW_NAME;
		if (mode == 1)
		{
			rows[row_count++] = ROW_CODE;
			rows[row_count++] = ROW_ROLE;
		}
		rows[row_count++] = ROW_DELAY;
		if (mode == 0)
			rows[row_count++] = ROW_AKUMA;
		rows[row_count++] = ROW_ROOM_PORT;
		rows[row_count++] = ROW_MAPPING;
		rows[row_count++] = ROW_STUN;
	}
	rows[row_count++] = ROW_START;
	rows[row_count++] = ROW_BACK;
	if (row >= row_count)
		row = row_count - 1;
}

static int current(void)
{
	return rows[row];
}

static void keep_text(void)
{
	switch (current())
	{
	case ROW_WHERE:
		if (hosting)
		{
			const int port = atoi(text);

			if (port > 0 && port < 65536)
				port_settings.netplay_port = port;
		}
		else
			snprintf(port_settings.netplay_address, sizeof(port_settings.netplay_address), "%s", text);
		break;
	case ROW_NAME:
		if (text[0])
			snprintf(port_settings.netplay_name, sizeof(port_settings.netplay_name), "%.24s", text);
		break;
	case ROW_ROOM_PORT:
	{
		const int port = atoi(text);

		if (port > 0 && port < 65536)
			port_settings.netplay_room_port = port;
		break;
	}
	default:
		break;
	}
}

static void load_text(void)
{
	switch (current())
	{
	case ROW_WHERE:
		if (hosting)
			snprintf(text, sizeof(text), "%d", port_settings.netplay_port);
		else
			snprintf(text, sizeof(text), "%s", port_settings.netplay_address);
		break;
	case ROW_NAME:
		snprintf(text, sizeof(text), "%s", port_settings.netplay_name);
		break;
	case ROW_ROOM_PORT:
		snprintf(text, sizeof(text), "%d", port_settings.netplay_room_port);
		break;
	default:
		text[0] = '\0';
		break;
	}
}

static void step(int delta)
{
	switch (current())
	{
	case ROW_MODE:
		port_settings.netplay_mode = (port_settings.netplay_mode + delta + 3) % 3;
		code_error = NULL;
		build_rows();
		break;
	case ROW_DIRECT:
		hosting = !hosting;
		build_rows();
		break;
	case ROW_ROLE:
		spectate = !spectate;
		break;
	case ROW_DELAY:
		port_settings.netplay_delay = (port_settings.netplay_delay + delta + 9) % 9;
		break;
	case ROW_MAPPING:
		port_settings.netplay_port_mapping = !port_settings.netplay_port_mapping;
		break;
	case ROW_STUN:
		port_settings.netplay_stun = !port_settings.netplay_stun;
		break;
	case ROW_AKUMA:
		port_settings.netplay_akuma = !port_settings.netplay_akuma;
		break;
	default:
		break;
	}
}

static void choose(void)
{
	switch (current())
	{
	case ROW_WHERE: case ROW_NAME: case ROW_ROOM_PORT:
		editing = !editing;
		if (editing)
		{
			load_text();
			SDL_StartTextInput();
		}
		else
		{
			SDL_StopTextInput();
			keep_text();
		}
		break;
	case ROW_CODE:
		if (netplay_menu_code(code, sizeof(code), NULL))
			code_error = NULL;
		controls_menu_reset();
		break;
	case ROW_START:
		if (port_settings.netplay_mode == 2)
		{
			if (!hosting && !strchr(port_settings.netplay_address, ':'))
				break;    /* (an address has its port) */
		}
		else if (port_settings.netplay_mode == 1 && (code_error = netplay_code_problem(code)) != NULL)
		{
			/* (the code screen, with what is wrong) */
			if (!netplay_menu_code(code, sizeof(code), code_error))
			{
				controls_menu_reset();
				break;
			}
			code_error = NULL;
		}
		starting = true;
		break;
	case ROW_BACK:
		leaving = true;
		break;
	default:
		step(1);
		break;
	}
}

static void move(int delta)
{
	row = (row + row_count + delta) % row_count;
}

static void key_down(const SDL_KeyboardEvent *key)
{
	if (editing)
	{
		if (key->keysym.sym == SDLK_BACKSPACE && text[0])
			text[strlen(text) - 1] = '\0';
		else if (key->keysym.sym == SDLK_RETURN || key->keysym.sym == SDLK_KP_ENTER || key->keysym.sym == SDLK_ESCAPE)
			choose();
		return;
	}
	/* (the code pasted from anywhere on the screen, joining) */
	if (port_settings.netplay_mode == 1 && ((key->keysym.sym == SDLK_v && (key->keysym.mod & KMOD_CTRL))
		|| key->keysym.sym == SDLK_PASTE))
	{
		char *clip = SDL_GetClipboardText();

		if (clip && clip[0])
		{
			code[0] = '\0';
			add_code_text(code, sizeof(code), clip);
			code_error = netplay_code_problem(code);
		}
		SDL_free(clip);
		return;
	}
	switch (key->keysym.sym)
	{
	case SDLK_UP: move(-1); break;
	case SDLK_DOWN: move(1); break;
	case SDLK_LEFT: step(-1); break;
	case SDLK_RIGHT: step(1); break;
	case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: if (!key->repeat) choose(); break;
	case SDLK_ESCAPE: case SDLK_BACKSPACE: leaving = true; break;
	default: break;
	}
}

/* The game controllers' actions (controls.h: by each player's bindings, a fightstick's too); none while a text is
   typed */
static void menu_actions(void)
{
	unsigned actions;

	if (editing)
	{
		controls_menu_reset();
		return;
	}
	actions = controls_menu_actions();
	if (actions & MENU_UP)
		move(-1);
	if (actions & MENU_DOWN)
		move(1);
	if (actions & MENU_LEFT)
		step(-1);
	if (actions & MENU_RIGHT)
		step(1);
	if (actions & (MENU_CHOOSE | MENU_START))
		choose();
	else if (actions & MENU_BACK)
		leaving = true;
}

/* The code as a row shows it: its start and end, and its length */
static void code_summary(char *into, size_t size)
{
	const size_t length = strlen(code);

	if (!length)
		snprintf(into, size, "none: Enter, or Ctrl+V");
	else if (length <= 24)
		snprintf(into, size, "%s", code);
	else
		snprintf(into, size, "%.14s...%s", code, code + length - 6);
}

static const char *hint(void)
{
	switch (current())
	{
	case ROW_MODE:
		return port_settings.netplay_mode == 0 ? "A room of up to 8: share its invite code; winner stays, others watch"
			: port_settings.netplay_mode == 1 ? "Join a room with the invite code its host gave you"
			: "One match with one player, by IP address and port";
	case ROW_DIRECT: case ROW_WHERE:
		return editing ? "Type it, then Enter"
			: hosting ? "The other player joins your address and this port" : "The host's address and port";
	case ROW_NAME: return editing ? "Type it, then Enter (24 letters at most)"
		: "Your online name: shown to the others, and in the replays' file names";
	case ROW_CODE: return code_error ? code_error : "Enter to paste or type the code";
	case ROW_ROLE: return "A spectator only watches the matches";
	case ROW_DELAY: return "More delay, fewer rollbacks: 2 suits most connections";
	case ROW_AKUMA: return port_settings.netplay_akuma ? "Either player may choose Akuma"
		: "Neither player may choose Akuma (Left on Ryu, or the game's code)";
	case ROW_ROOM_PORT: return editing ? "Type it, then Enter" : "The UDP port to forward on your router, if you must";
	case ROW_MAPPING: return "Asks your router to open the port (UPnP, NAT-PMP, PCP)";
	case ROW_STUN: return "STUN tells a public server (Google, Cloudflare) your address";
	default:
		return port_settings.netplay_mode == 2 ? "Player 1's controls play; you are player 1 when hosting"
			: "Player 1's controls play";
	}
}

static void draw(void)
{
	static const char *const modes[3] = { "Host a room", "Join with code", "Direct (IP)" };
	char value[160];
	int width = 0, height = 0, scale, line, top, left, panel;

	darkened(&width, &height);
	scale = SDL_max(1, SDL_min(height / ((ROW_KINDS + 6) * 20), width / 560));
	line = 20 * scale;
	panel = SDL_min(width - 16 * scale, 520 * scale);
	left = (width - panel) / 2;
	top = (height - (row_count + 6) * line) / 2 + 2 * line;
	letters_draw(&frontend_title_font, "ONLINE", top - 2 * line, scale, white, width);
	for (int index = 0; index < row_count; index++)
	{
		const int kind = rows[index];
		const SDL_Color colour = index == row ? chosen : normal;
		const int y = top + index * line;
		const char *name = "";
		const bool edited = editing && index == row;

		value[0] = '\0';
		switch (kind)
		{
		case ROW_START: case ROW_BACK:
			letters_draw(&frontend_font, kind == ROW_START ? "Start" : "Back", y, scale, colour, width);
			continue;
		case ROW_MODE:
			name = "Mode";
			snprintf(value, sizeof(value), "%s", modes[port_settings.netplay_mode]);
			break;
		case ROW_DIRECT:
			name = "Direct";
			snprintf(value, sizeof(value), "%s", hosting ? "Host a match" : "Join a match");
			break;
		case ROW_WHERE:
			name = hosting ? "Port" : "Address";
			if (edited)
				snprintf(value, sizeof(value), "%s_", text);
			else if (hosting)
				snprintf(value, sizeof(value), "%d", port_settings.netplay_port);
			else
				snprintf(value, sizeof(value), "%s", port_settings.netplay_address[0] ? port_settings.netplay_address
					: "host:port");
			break;
		case ROW_NAME:
			name = "Name";
			snprintf(value, sizeof(value), edited ? "%s_" : "%s", edited ? text
				: port_settings.netplay_name[0] ? port_settings.netplay_name : "(none)");
			break;
		case ROW_CODE:
			name = "Invite code";
			code_summary(value, sizeof(value));
			break;
		case ROW_ROLE:
			name = "Join as";
			snprintf(value, sizeof(value), "%s", spectate ? "Spectator" : "Player");
			break;
		case ROW_DELAY:
			name = "Input delay";
			snprintf(value, sizeof(value), "%d frame%s", port_settings.netplay_delay,
				port_settings.netplay_delay == 1 ? "" : "s");
			break;
		case ROW_ROOM_PORT:
			name = "Port";
			if (edited)
				snprintf(value, sizeof(value), "%s_", text);
			else
				snprintf(value, sizeof(value), "%d", port_settings.netplay_room_port);
			break;
		case ROW_MAPPING:
			name = "Port mapping";
			snprintf(value, sizeof(value), "%s", port_settings.netplay_port_mapping ? "On" : "Off");
			break;
		case ROW_AKUMA:
			name = "Akuma";
			snprintf(value, sizeof(value), "%s", port_settings.netplay_akuma ? "Allowed" : "Not allowed");
			break;
		case ROW_STUN:
			name = "STUN";
			snprintf(value, sizeof(value), "%s", port_settings.netplay_stun ? "On" : "Off");
			break;
		default:
			break;
		}
		letters_draw_at(&frontend_font, name, left, y, scale, colour);
		letters_draw_at(&frontend_font, value, left + panel * 40 / 100, y, scale,
			kind == ROW_CODE && code_error && code[0] ? bad : colour);
	}
	letters_draw(&frontend_font, hint(), top + (row_count + 1) * line, scale,
		current() == ROW_CODE && code_error ? bad : dim, width);
	if (port_settings.netplay_mode != 2)
		letters_draw(&frontend_font, "Rooms: player 1's controls play; Ctrl+V pastes a code",
			top + (row_count + 2) * line, scale, dim, width);
	else
		letters_draw(&frontend_font, "Player 1's controls play; you are player 1 when hosting",
			top + (row_count + 2) * line, scale, dim, width);
	frontend_present_menu();
}

bool netplay_menu_run(netplay_request *request)
{
	if (!frontend_font.sheet)
		return false;
	row = 0;
	editing = leaving = starting = quitting = false;
	code_error = NULL;
	build_rows();
	controls_menu_reset();
	while (!leaving && !starting && !quitting)
	{
		SDL_Event event;

		draw();
		if (SDL_WaitEventTimeout(&event, 16))
			do
			{
				controls_event(&event);
				if (event.type == SDL_QUIT)
					quitting = true;
				else if (event.type == SDL_TEXTINPUT && editing
					&& strlen(text) + strlen(event.text.text) < sizeof(text) - 1
					&& (current() != ROW_NAME || strlen(text) + strlen(event.text.text) <= 24))
					strcat(text, event.text.text);
				else if (event.type == SDL_KEYDOWN)
					key_down(&event.key);
			} while (!leaving && !starting && !quitting && SDL_PollEvent(&event));
		if (!leaving && !starting && !quitting)
			menu_actions();
	}
	if (editing)
	{
		SDL_StopTextInput();
		keep_text();
	}
	frontend_save_settings();
	if (!starting)
		return false;
	request->kind = port_settings.netplay_mode == 0 ? NETPLAY_HOST_ROOM
		: port_settings.netplay_mode == 1 ? NETPLAY_JOIN_ROOM : NETPLAY_DIRECT;
	request->host = hosting;
	request->port = port_settings.netplay_port;
	request->delay = port_settings.netplay_delay;
	snprintf(request->address, sizeof(request->address), "%s", port_settings.netplay_address);
	snprintf(request->name, sizeof(request->name), "%s", port_settings.netplay_name);
	snprintf(request->code, sizeof(request->code), "%s", code);
	request->room_port = port_settings.netplay_room_port;
	request->port_mapping = port_settings.netplay_port_mapping != 0;
	request->stun = port_settings.netplay_stun != 0;
	request->spectate = spectate;
	return true;
}
