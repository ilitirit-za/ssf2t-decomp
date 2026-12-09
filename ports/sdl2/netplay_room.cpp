/**
 *    Name:        netplay_room.cpp
 *    Description: the window's netplay room (netplay_room.h): hosting (the router's port mapping, STUN, the invite
 *                 code to copy) or joining by code, the room's screen, and its matches played or spectated
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    The flow: the game's UDP socket (the room's port, another when it is taken) shared by the room, STUN and the
 *    matches (mux_transport); discovery (a progress line: the router, then STUN; the result: mapped, STUN only or LAN
 *    only, with a warning when nobody outside the network can join); then the room (netplay/room.h) and its screen:
 *    the code (the host's, wrapped to fit, C or its row copies it to the clipboard), the members (role, state, the
 *    round trip of this window's probes to each, how many of the others each can play, wins), the winner-stays queue
 *    and the notices (pairs skipped and why), and the host's controls (start or hold the matches, kick, end the room)
 *    or a member's Leave.
 *    A match: every window of the room starts it from the same state, the board from its power-on with a blank EEPROM
 *    run alone to the players' character choice (both in, no demo) with the host's options, made once and loaded at
 *    every match's start (as netplay_room_peer does). A player runs the rollback session against the opponent the
 *    room gives; the others run a spectator session on the confirmed inputs the host passes on. The frames' own rules
 *    are the online match's (match_rules.h) and, the room's, the match's result: in the frame that shows the last
 *    round's result (gamestate 0x0E, both players in, a player at two rounds won, as match_rules decides a match) the
 *    side with two rounds is the winner (both: a draw, no result). It is kept beside the rules' state in the frames'
 *    own state, so a rollback finds it as the frame had it; once the session has confirmed every frame up to it, the
 *    window reports it (room::report_result) and goes back to the room's screen when the host has decided the match.
 */
#include "netplay_room.h"

#include "board_io.h"
#include "colours.h"
#include "palette_choice.h"
#include "replay.h"
#include "akuma_choice.h"
#include "controls.h"
#include "frontend.h"
#include "match_rules.h"
#include "modes.h"
#include "settings.h"

#include "cps2/pads.h"
#include "game/assets.h"
#include "game/netplay_game.h"
#include "game/runner.h"
#include "game/video.h"
#include "netplay/discovery.h"
#include "netplay/invite_code.h"
#include "netplay/mux_transport.h"
#include "netplay/room.h"
#include "netplay/session.h"
#include "netplay/spectator.h"
#include "netplay/udp_transport.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

netplay_room_aids netplay_room_test;

namespace
{

// "SF2T": the build's game (main.cpp's NETPLAY_GAME_ID), with what changed tables made of it (game/assets.h)
uint32_t game_code() { return MATCH_RULES_GAME_ID(0x53463254u ^ game_assets_variant()); }
constexpr uint32_t player_rounds_won = 0x390u, player_life = 0x2Au;
constexpr uint16_t gamestate_fight = 0x0A, gamestate_result = 0x0E;
constexpr size_t name_shown = 16;              // a name's letters on the room's screen

using netplay::rooms::member_view;
using netplay::rooms::pair_state;
using netplay::rooms::room_event;
using netplay::rooms::room_event_kind;
using clock_type = std::chrono::steady_clock;

const SDL_Color white = { 255, 255, 255, 255 }, normal = { 200, 200, 200, 255 }, chosen = { 255, 210, 40, 255 },
	dim = { 120, 120, 120, 255 }, good = { 120, 230, 120, 255 }, warn = { 255, 200, 80, 255 },
	bad = { 255, 110, 90, 255 };

// The frames' own state beside the game's (saved and loaded with it, in its checksum): the online match's rules, the
// players' custom colour steps on the select screen, and the room's result of the match. Zeroed whole first (padding
// too: it is in the checksum)
struct match_state
{
	match_rules_state rules;
	palette_choice_state palettes;
	akuma_choice_state akuma;
	uint8_t decided;          // a player at two rounds in the result's frame
	uint8_t winner;           // the side with two rounds (2: both, a draw)
	uint8_t spare[2];
	int32_t decided_frame;    // the frames played when it was seen (the session's count)
};

std::string shortened(const std::string &name)
{
	return name.size() > name_shown ? name.substr(0, name_shown - 1) + "." : name;
}

// Words of 'text' in lines that fit 'room' pixels
std::vector<std::string> wrapped(const std::string &text, int scale, int room)
{
	std::vector<std::string> lines;
	std::string line;
	size_t at = 0;

	while (at < text.size())
	{
		size_t end = text.find(' ', at);
		if (end == std::string::npos)
			end = text.size();
		const std::string word = text.substr(at, end - at);
		const std::string tried = line.empty() ? word : line + " " + word;
		if (!line.empty() && letters_width(&frontend_font, tried.c_str(), scale) > room)
		{
			lines.push_back(line);
			line = word;
		}
		else
			line = tried;
		at = end + 1;
	}
	if (!line.empty())
		lines.push_back(line);
	return lines;
}

// 'text' broken anywhere into lines that fit 'room' pixels (a code: no spaces)
std::vector<std::string> broken(const std::string &text, int scale, int room)
{
	std::vector<std::string> lines;
	std::string line;

	for (char each : text)
	{
		const std::string tried = line + each;
		if (!line.empty() && letters_width(&frontend_font, tried.c_str(), scale) > room)
		{
			lines.push_back(line);
			line = std::string(1, each);
		}
		else
			line = tried;
	}
	if (!line.empty())
		lines.push_back(line);
	return lines;
}

// The darkened last frame, its size
void darkened(int *width, int *height, int alpha = 200)
{
	frontend_draw_game();
	display_output_size(width, height);
	const SDL_Rect whole = { 0, 0, *width, *height };
	const SDL_Color shade = { 0, 0, 0, uint8_t(alpha) };
	display_fill(whole, shade);
}

std::string port_of(const std::string &address)
{
	const size_t colon = address.rfind(':');
	return colon == std::string::npos ? std::string() : address.substr(colon + 1);
}

class room_run
{
public:
	explicit room_run(const netplay_request &request) : request(request), aids(netplay_room_test)
	{
		std::memset(&state, 0, sizeof(state));
		game.port_state = &state;
		game.port_state_size = sizeof(state);
		game.before_frame = [this](game_inputs &inputs) { before_frame(inputs); };
	}

	bool run();

private:
	// ---- the parts ----
	bool open_and_discover();
	bool start_room();
	bool wait_for_code();
	bool wait_until_joined();
	void room_screen_step();
	void play(const netplay::rooms::match_info &match);
	void watch(const netplay::rooms::match_info &match);
	void end_room();

	// ---- the room's events and state ----
	void poll_room();
	void handle(const room_event &got);
	void note(const std::string &text);
	std::string name_of(uint8_t member) const;
	void host_rules(clock_type::time_point now);

	// ---- the frames ----
	void before_frame(game_inputs &inputs);
	const std::vector<uint8_t> &start_state(uint32_t options);
	uint16_t test_pad(int side);

	// ---- drawing ----
	void draw_room();
	void message(const std::string &title, const std::string &text, const std::string &hint);
	void status(const std::string &title, const std::string &line, const std::string &hint);
	void summarise_discovery();
	void key(SDL_Keycode key);
	void act();
	std::vector<member_view> others() const;

	const netplay_request &request;
	const netplay_room_aids &aids;
	std::unique_ptr<netplay::udp_transport> socket;
	std::unique_ptr<netplay::mux_transport> mux;
	std::unique_ptr<netplay::discovery> find;
	std::unique_ptr<netplay::rooms::room> room;
	netplay::invite invitation;
	std::string code;                       // the host's invite code

	ssf2t_netplay_game game;
	match_state state;
	int turbo = 0, difficulty = 0;
	std::map<uint32_t, std::vector<uint8_t>> starts;    // the matches' first state, by the host's options
	std::map<uint32_t, int32_t> prerolls;               // the frames run to it from the power-on (a replay's)
	bool hash_before_frame = false;         // (spectating) the picture's hash at the frame's start

	std::optional<netplay::rooms::match_info> pending_play, pending_watch;
	uint32_t ended_match = 0;               // the last match_ended's id
	bool quit = false, over = false, ended_here = false, joined = false;
	std::string over_title, over_text;
	clock_type::time_point over_at{}, closing_at = clock_type::time_point::max();
	int matches_ended = 0, wait_members = 0;
	bool held = true;

	std::string connection_line[2];         // what discovery found, for the screen
	SDL_Color connection_colour = normal;
	std::deque<std::string> notices;        // the latest last
	std::string last_result;
	std::map<uint8_t, std::string> names;   // every member's name seen (one who left keeps it for the results)

	int focus = 0, kick_at = 0;
	bool confirming = false;
	Uint32 copied_at = 0;
	std::string copy_problem;
};

room_run *active;    // (for the frame wait's callback)

// ---- the frames ----

void room_run::before_frame(game_inputs &inputs)
{
	if (hash_before_frame && aids.picture_hash_at && uint64_t(game.frame) == aids.picture_hash_at)
		std::fprintf(stderr, "netplay: picture at %" PRIu64 " %016" PRIx64 "\n", aids.picture_hash_at,
			video_frame_hash());
	modes_apply_game_settings(turbo, difficulty);
	// the match's result, as the rules see a match decided (before they start the next one)
	if (!state.decided && ram16(RAM_CURR_GAMESTATE) == gamestate_result && ram8(RAM_PLAYERS_IN_PLAY) == 3
		&& state.rules.chosen)
	{
		const bool first = ram8(RAM_PLAYER(0) + player_rounds_won) >= 2, second = ram8(RAM_PLAYER(1) + player_rounds_won) >= 2;
		if (first || second)
		{
			state.decided = 1;
			state.winner = first && second ? 2 : first ? 0 : 1;
			state.decided_frame = game.frame;
		}
	}
	palette_choice_frame(&state.palettes, &inputs);
	akuma_choice_frame(&state.akuma, &inputs);
	match_rules_frame(&state.rules, &inputs);
	modes_versus_joins(&inputs.in2);
	// (the test aid's fight: player 2's life at its last point now and then, so that rounds end quickly)
	if (aids.test_fight && ram16(RAM_CURR_GAMESTATE) == gamestate_fight && cps2_board.frame % 120 == 0)
		set_ram16(RAM_PLAYER(1) + player_life, 0xFFFF);
}

// The matches' first state for the host's options: the board from its power-on, run alone (undrawn) to the players'
// own character choice, both in, no attract demo (the room kept alive meanwhile)
const std::vector<uint8_t> &room_run::start_state(uint32_t options)
{
	turbo = int(options & 0xF);
	difficulty = int(options >> 4 & 0xF);
	const auto found = starts.find(options);
	if (found != starts.end())
		return found->second;
	status("ONLINE", "Starting the match", "");
	frontend_online_power_on(options);
	std::memset(&state, 0, sizeof(state));
	match_rules_start(&state.rules, MATCH_RULES_REVISION);
	state.akuma.banned = uint8_t(options >> 11 & 1u);    // (the host's Akuma, kept in the matches' first state)
	game.frame = 0;
	const uint8_t none[4] = { 0, 0, 0, 0 };
	game_runner_drawing(0);
	int32_t &preroll = prerolls[options];
	preroll = 0;
	for (int frame = 0; frame < 4000 && !(ram8(RAM_SELECT_STATE) == 2 && ram8(RAM_PLAYERS_IN_PLAY) == 3
		&& ram8(RAM_DEMO_INPUT_MODE) == 0); frame++)
	{
		game.advance(none, false);
		preroll++;
		if (frame % 8 == 0)
			room->poll(clock_type::now());
	}
	game_runner_drawing(1);
	game.frame = 0;
	std::fprintf(stderr, "netplay: room: the matches start with players in play %u, demo %u, select %u\n",
		ram8(RAM_PLAYERS_IN_PLAY), ram8(RAM_DEMO_INPUT_MODE), ram8(RAM_SELECT_STATE));
	std::vector<uint8_t> &made = starts[options];
	game.save(made);
	return made;
}

// (the test aid) a player's controls from the game's state alone: the joins, the choice, player 1 walking in punching;
// none in the frames before the picture's hash (so that the frame shown then is not a mispredicted one)
uint16_t room_run::test_pad(int side)
{
	const int32_t frame = game.frame;
	const int64_t hashed = int64_t(aids.picture_hash_at);
	if (hashed && frame + 60 >= hashed && frame <= hashed + 2)
		return 0;
	if (ram8(RAM_PLAYERS_IN_PLAY) != 3 || ram8(RAM_DEMO_INPUT_MODE))
		return frame % 16 < 6 ? CPS2_PAD_START : 0;
	if (ram8(RAM_SELECT_STATE) == 2 && frame % 30 < 4)
		return CPS2_PAD_LP;
	if (ram16(RAM_CURR_GAMESTATE) == gamestate_fight && side == 0)
		return uint16_t(CPS2_PAD_RIGHT | (frame % 25 < 4 ? CPS2_PAD_HP : 0));
	return 0;
}

// ---- the room's events ----

void room_run::note(const std::string &text)
{
	std::fprintf(stderr, "netplay: room: %s\n", text.c_str());
	notices.push_back(text);
	while (notices.size() > 3)
		notices.pop_front();
}

std::string room_run::name_of(uint8_t member) const
{
	const auto found = names.find(member);
	return found == names.end() ? "member " + std::to_string(member) : found->second;
}

void room_run::poll_room()
{
	const auto now = clock_type::now();
	room->poll(now);
	for (const member_view &each : room->members())
		names[each.id] = each.name;
	for (const room_event &got : room->take_events())
		handle(got);
	host_rules(now);
}

void room_run::handle(const room_event &got)
{
	switch (got.kind)
	{
	case room_event_kind::joined:
		joined = true;
		std::fprintf(stderr, "netplay: room: in the room as member %d\n", got.member);
		break;
	case room_event_kind::join_failed:
	{
		over = true;
		over_at = clock_type::now();
		over_title = "COULD NOT JOIN";
		over_text = got.text;
		// (the host unreachable: what the host can do about it)
		if (got.text.find("did not answer") != std::string::npos)
		{
			const std::string port = invitation.candidates.empty() ? "" : port_of(invitation.candidates.front());
			over_text = "The host did not answer. Ask the host to turn on UPnP or NAT-PMP on their router, or to "
				"forward UDP port " + (port.empty() ? std::string("47744") : port) + " to their machine; or the room "
				"may have closed.";
		}
		std::fprintf(stderr, "netplay: room: join failed: %s\n", got.text.c_str());
		break;
	}
	case room_event_kind::member_joined:
		names[got.member] = got.name;
		note(got.name + " joined");
		break;
	case room_event_kind::member_left:
		note(got.name + " left");
		break;
	case room_event_kind::connectivity:
		if (got.pair == pair_state::failed)
			note(name_of(got.member) + " and " + name_of(got.other) + " have no direct path");
		break;
	case room_event_kind::match_starting:
		pending_play = got.match;
		pending_watch.reset();
		break;
	case room_event_kind::spectating:
		if (!pending_play)
			pending_watch = got.match;
		break;
	case room_event_kind::match_ended:
	{
		matches_ended++;
		ended_match = got.match.id;
		if (got.member != netplay::rooms::no_member)
			last_result = "Match " + std::to_string(got.match.id) + ": " + name_of(got.member) + " beat "
				+ name_of(got.other);
		else
			last_result = "Match " + std::to_string(got.match.id) + ": no result (" + got.text + ")";
		std::fprintf(stderr, "netplay: room: match %u ended: %s (winner %s)\n", got.match.id, got.text.c_str(),
			got.member == netplay::rooms::no_member ? "none" : name_of(got.member).c_str());
		break;
	}
	case room_event_kind::notice:
		note(got.text);
		break;
	case room_event_kind::room_closed:
		over = true;
		over_at = clock_type::now();
		over_text = got.text;
		over_title = got.text.find("removed") != std::string::npos ? "REMOVED FROM THE ROOM" : "THE ROOM HAS ENDED";
		std::fprintf(stderr, "netplay: room: the room ended: %s\n", got.text.c_str());
		break;
	default:
		break;
	}
}

// (the host's test aids) the matches let go once enough are in; the room ended after enough matches
void room_run::host_rules(clock_type::time_point now)
{
	if (!room->is_host() || over)
		return;
	if (wait_members > 0 && room->members().size() >= size_t(wait_members))
	{
		wait_members = 0;
		held = false;
		room->hold_matches(false);
		std::fprintf(stderr, "netplay: room: %d members in: the matches start\n", aids.wait_members);
	}
	if (aids.matches > 0 && matches_ended >= aids.matches && closing_at == clock_type::time_point::max())
	{
		held = true;
		room->hold_matches(true);
		closing_at = now + std::chrono::seconds(4);    // (the spectators play the last match out)
	}
	if (now >= closing_at && !pending_play && !pending_watch)
	{
		ended_here = true;
		over = true;
		over_at = now;
		over_title = "THE ROOM HAS ENDED";
		over_text = "You ended the room";
	}
}

// ---- opening ----

void room_run::status(const std::string &title, const std::string &line, const std::string &hint)
{
	netplay_menu_show_status(title.c_str(), line.c_str(), hint.empty() ? NULL : hint.c_str());
}

bool room_run::open_and_discover()
{
	std::string problem;
	socket = netplay::udp_transport::open_preferring(uint16_t(request.room_port), problem);
	if (!socket)
	{
		message("ONLINE", "The game's UDP socket cannot be opened: " + problem, "Any key goes back to the menu");
		return false;
	}
	if (socket->port() != request.room_port)
		note("Port " + std::to_string(request.room_port) + " is taken: this game uses " + std::to_string(socket->port()));
	mux = std::make_unique<netplay::mux_transport>(*socket);
	netplay::discovery_config config;
	config.port_mapping = request.port_mapping && !aids.local;
	config.stun = request.stun && !aids.local;
	config.lan = !aids.local;
	if (aids.local)
		config.extra = { "127.0.0.1:" + std::to_string(socket->port()) };
	find = std::make_unique<netplay::discovery>(*mux, socket.get(), config);
	const std::string title = request.kind == NETPLAY_HOST_ROOM ? "HOSTING A ROOM" : "JOINING A ROOM";
	controls_menu_reset();
	while (!find->done())
	{
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit = true;
			if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
				return false;
		}
		if (controls_menu_actions() & MENU_BACK)
			return false;
		find->poll(netplay::clock::now());
		const auto doing = find->now_doing();
		status(title, doing == netplay::discovery::stage::mapping ? "Opening a port on your router..."
			: "Asking a STUN server for your public address...", "Escape cancels");
		SDL_Delay(16);
	}
	for (const std::string &each : find->result().notes)
		std::fprintf(stderr, "netplay: room: %s\n", each.c_str());
	summarise_discovery();
	return true;
}

// What discovery found, in two lines for the room's screen, and how far the room can be reached
void room_run::summarise_discovery()
{
	const netplay::discovery_result &found = find->result();
	const std::string port = std::to_string(socket->port());
	const bool hosting = request.kind == NETPLAY_HOST_ROOM;
	const std::string advice = "enable UPnP or NAT-PMP on your router, or forward UDP port " + port + " to this machine";
	connection_line[1].clear();
	if (aids.local)
	{
		connection_line[0] = "This machine only (127.0.0.1:" + port + ")";
		connection_colour = warn;
	}
	else if (found.mapping.mapped)
	{
		connection_line[0] = std::string("Port mapped by your router (") + netplay::mapping_protocol_name(found.mapping.protocol)
			+ "): " + (found.mapping.external.empty() ? "external port " + std::to_string(found.mapping.external_port)
				: found.mapping.external);
		connection_line[1] = hosting ? "Players anywhere can join" : "Other players can reach you";
		connection_colour = good;
	}
	else if (found.nat == netplay::rooms::nat_kind::open)
	{
		connection_line[0] = "A public address: " + found.stun_mapped;
		connection_line[1] = hosting ? "Players anywhere can join" : "Other players can reach you";
		connection_colour = good;
	}
	else if (!found.stun_mapped.empty())
	{
		const bool symmetric = found.nat == netplay::rooms::nat_kind::symmetric;
		connection_line[0] = "STUN only (no port mapping): " + found.stun_mapped
			+ (symmetric ? " behind a symmetric NAT" : " behind a NAT");
		connection_line[1] = (hosting ? "Players outside your network may not get in: " : "Some players may not reach "
			"you: ") + advice;
		connection_colour = symmetric ? bad : warn;
	}
	else
	{
		connection_line[0] = std::string("LAN only (no port mapping") + (request.stun ? ", no STUN answer)" : ", STUN off)");
		connection_line[1] = (hosting ? "Nobody outside your network can join: " : "Players outside your network may not "
			"reach you: ") + advice;
		connection_colour = bad;
	}
	std::fprintf(stderr, "netplay: room: %s. %s\n", connection_line[0].c_str(), connection_line[1].c_str());
}

bool room_run::wait_for_code()
{
	// (--join-code -: the host writes its code into --code-file)
	std::string text = request.code;
	const auto started = clock_type::now();
	while (text == "-")
	{
		std::ifstream in(aids.code_file ? aids.code_file : "");
		std::string read;
		if (in >> read)
			text = read;
		else if (clock_type::now() - started > std::chrono::seconds(60))
		{
			message("COULD NOT JOIN", "No invite code in the code file", "Any key goes back to the menu");
			return false;
		}
		else
		{
			status("JOINING A ROOM", "Waiting for the invite code", "");
			SDL_Delay(20);
		}
	}
	netplay::invite_problem why = netplay::invite_problem::none;
	if (!netplay::decode_invite(text, game_code(), netplay::unix_now(), invitation, why))
	{
		const char *problem = netplay_code_problem(text.c_str());
		message("COULD NOT JOIN", problem ? problem : netplay::invite_problem_text(why), "Any key goes back to the menu");
		return false;
	}
	return true;
}

bool room_run::start_room()
{
	const netplay::discovery_result &found = find->result();
	netplay::rooms::room_config config;
	config.name = request.name[0] ? request.name : "Player";
	config.game_id = game_code();
	config.input_delay = uint8_t(std::clamp(request.delay, 0, 8));
	config.input_size = ssf2t_netplay_game::input_size;
	config.spectator_only = request.kind == NETPLAY_JOIN_ROOM && request.spectate;
	config.attachment = colours_encode();    // (this player's colour sets, for the others' pictures)
	config.nat = found.nat;
	if (request.kind == NETPLAY_HOST_ROOM)
	{
		if (found.candidates.empty())
		{
			message("ONLINE", "This machine has no address to put in an invite code (no network?)",
				"Any key goes back to the menu");
			return false;
		}
		// (the game's options for every match: the host's, as a direct match has them)
		config.options = settings_host_options();
		room = netplay::rooms::room::host(*mux, config, found.candidates);
		wait_members = aids.wait_members;
		held = true;
		room->hold_matches(true);
		code = room->invite_code();
		std::fprintf(stderr, "netplay: room: hosting, invite code %s\n", code.c_str());
		if (aids.code_file)
		{
			const std::string partial = std::string(aids.code_file) + ".part";
			std::ofstream(partial) << code << "\n";
			std::remove(aids.code_file);
			std::rename(partial.c_str(), aids.code_file);
		}
		return true;
	}
	room = netplay::rooms::room::join(*mux, config, invitation, found.candidates);
	return wait_until_joined();
}

bool room_run::wait_until_joined()
{
	const std::string where = invitation.candidates.empty() ? "" : invitation.candidates.front();
	controls_menu_reset();
	while (!joined && !over && !quit)
	{
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit = true;
			if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
				return false;
		}
		if (controls_menu_actions() & MENU_BACK)
			return false;
		poll_room();
		status("JOINING A ROOM", "Joining the room at " + where + "...", "Escape cancels");
		SDL_Delay(16);
	}
	return joined;
}

// ---- messages ----

// A message over the darkened frame until a key or a button (the room kept alive meanwhile, if there is one)
void room_run::message(const std::string &title, const std::string &text, const std::string &hint)
{
	std::fprintf(stderr, "netplay: %s\n", text.c_str());
	if (!frontend_font.sheet)
		return;
	std::string shown = text;    // (the library's reasons start in lower case)
	if (!shown.empty())
		shown[0] = char(std::toupper((unsigned char)shown[0]));
	controls_menu_reset();
	const Uint32 until = SDL_GetTicks() + 60000;
	while (SDL_GetTicks() < until && !quit)
	{
		int width = 0, height = 0;
		darkened(&width, &height);
		const int scale = std::max(1, std::min(height / 600, width / 800)), line = 20 * scale;
		const std::vector<std::string> lines = wrapped(shown, scale, std::min(width - 32 * scale, 700 * scale));
		int y = height / 2 - int(lines.size() + 3) * line / 2;
		letters_draw(&frontend_title_font, title.c_str(), y, scale, white, width);
		y += 2 * line;
		for (const std::string &each : lines)
		{
			letters_draw(&frontend_font, each.c_str(), y, scale, normal, width);
			y += line;
		}
		letters_draw(&frontend_font, hint.c_str(), y + line, scale, dim, width);
		frontend_present_menu();
		if (controls_menu_actions())
			return;
		SDL_Event event;
		if (SDL_WaitEventTimeout(&event, 16))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit = true;
			if (event.type == SDL_KEYDOWN || event.type == SDL_CONTROLLERBUTTONDOWN)
				return;
		}
		if (room && !room->closed())
			poll_room();
	}
}

// ---- the room's screen ----

std::vector<member_view> room_run::others() const
{
	std::vector<member_view> list;
	for (const member_view &each : room->members())
		if (each.id != room->self())
			list.push_back(each);
	return list;
}

void room_run::act()
{
	const bool hosting = room->is_host();
	if (confirming)
	{
		confirming = false;
		ended_here = true;
		over = true;
		over_at = clock_type::now();
		over_title = "THE ROOM HAS ENDED";
		over_text = hosting ? "You ended the room" : "You left the room";
		return;
	}
	if (!hosting)
	{
		confirming = true;    // (Leave)
		return;
	}
	switch (focus)
	{
	case 0:
		held = !held;
		room->hold_matches(held);
		wait_members = 0;
		note(held ? "Matches held: none starts after the one playing" : "Matches start when players are ready");
		break;
	case 1:
	{
		const std::vector<member_view> list = others();
		if (!list.empty())
		{
			const member_view &out = list[size_t(kick_at) % list.size()];
			room->kick(out.id);
			note(out.name + " was removed from the room");
		}
		break;
	}
	case 2:
		if (SDL_SetClipboardText(code.c_str()) == 0)
		{
			copied_at = SDL_GetTicks();
			copy_problem.clear();
		}
		else
			copy_problem = std::string("The code cannot be copied: ") + SDL_GetError();
		break;
	default:
		confirming = true;    // (End the room)
		break;
	}
}

void room_run::key(SDL_Keycode pressed)
{
	const int rows = room->is_host() ? 4 : 1;
	if (confirming)
	{
		if (pressed == SDLK_RETURN || pressed == SDLK_KP_ENTER || pressed == SDLK_SPACE)
			act();
		else if (pressed == SDLK_ESCAPE || pressed == SDLK_BACKSPACE)
			confirming = false;
		return;
	}
	switch (pressed)
	{
	case SDLK_UP: focus = (focus + rows - 1) % rows; break;
	case SDLK_DOWN: focus = (focus + 1) % rows; break;
	case SDLK_LEFT: kick_at = std::max(0, kick_at - 1); break;
	case SDLK_RIGHT: kick_at++; break;
	case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: act(); break;
	case SDLK_c:
		if (room->is_host())
		{
			const int keep = focus;
			focus = 2;
			act();
			focus = keep;
		}
		break;
	case SDLK_ESCAPE: confirming = true; break;
	default: break;
	}
}

void room_run::room_screen_step()
{
	SDL_Event event;
	if (SDL_WaitEventTimeout(&event, 16))
		do
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit = true;
			else if (frontend_online_window_key(&event))
				continue;
			else if (event.type == SDL_KEYDOWN && !event.key.repeat)
				key(event.key.keysym.sym);
		} while (!quit && SDL_PollEvent(&event));
	const unsigned actions = controls_menu_actions();
	if (actions & MENU_UP)
		key(SDLK_UP);
	if (actions & MENU_DOWN)
		key(SDLK_DOWN);
	if (actions & MENU_LEFT)
		key(SDLK_LEFT);
	if (actions & MENU_RIGHT)
		key(SDLK_RIGHT);
	if (actions & (MENU_CHOOSE | MENU_START))
		key(SDLK_RETURN);
	else if (actions & MENU_BACK)
		key(SDLK_ESCAPE);
	poll_room();
	if (!over)
		draw_room();
}

void room_run::draw_room()
{
	int width = 0, height = 0;
	darkened(&width, &height, 215);
	const int scale = std::max(1, std::min(height / 600, width / 800)), line = 18 * scale;
	const int panel = std::min(width - 24 * scale, 780 * scale), left = (width - panel) / 2;
	const bool hosting = room->is_host();
	const uint8_t self = room->self();
	const std::vector<member_view> members = room->members();
	const uint8_t champion = room->champion();
	const std::vector<uint8_t> queue = room->queue();
	const uint32_t current = room->current_match();
	int y = 8 * scale;
	auto text_at = [&](const std::string &text, int x, SDL_Color colour) {
		letters_draw_at(&frontend_font, text.c_str(), x, y, scale, colour);
	};
	auto centred = [&](const std::string &text, SDL_Color colour) {
		letters_draw(&frontend_font, text.c_str(), y, scale, colour, width);
		y += line;
	};

	letters_draw(&frontend_title_font, "ROOM", y, scale, white, width);
	y += line + line / 2;
	std::string host_name;
	for (const member_view &each : members)
		if (each.host)
			host_name = each.name;
	centred(hosting ? "You host this room as " + std::string(request.name) + " (UDP port " + std::to_string(socket->port())
		+ ")" : (host_name.empty() ? std::string("In the room") : "In " + host_name + "'s room") + " as "
		+ request.name + (request.spectate ? ", spectating" : ""), normal);
	for (const std::string &each : connection_line)
		if (!each.empty())
			for (const std::string &piece : wrapped(each, scale, panel))
				centred(piece, connection_colour);

	// the invite code
	if (hosting)
	{
		y += line / 3;
		const bool copied = copied_at && SDL_GetTicks() - copied_at < 3000;
		centred(!copy_problem.empty() ? copy_problem : copied ? "Copied to the clipboard: paste it to the others"
			: "Invite code (C copies it): give it to the players you invite", !copy_problem.empty() ? bad
			: copied ? good : dim);
		for (const std::string &piece : broken(code, scale, panel))
			centred(piece, chosen);
	}

	// the members
	y += line / 2;
	const int columns[6] = { left, left + panel * 27 / 100, left + panel * 41 / 100, left + panel * 58 / 100,
		left + panel * 74 / 100, left + panel * 90 / 100 };
	const char *const headings[6] = { "Name", "Role", "State", "Ping", "Can play", "Wins" };
	for (int column = 0; column < 6; column++)
		text_at(headings[column], columns[column], dim);
	y += line;
	int eligible = 0;
	for (const member_view &each : members)
		eligible += each.spectator_only ? 0 : 1;
	for (const member_view &each : members)
	{
		const SDL_Color colour = each.id == self ? white : normal;
		std::string state;
		if (each.playing)
			state = "Playing";
		else if (each.id == champion && !each.spectator_only)
			state = "Champion";
		else
		{
			// (the next pair: the champion and the first in the queue, or the queue's first two)
			const auto place = std::find(queue.begin(), queue.end(), each.id);
			const long next_ones = champion != netplay::rooms::no_member ? 1 : 2;
			if (place != queue.end())
				state = place - queue.begin() < next_ones ? "Next"
					: "Queue " + std::to_string(place - queue.begin() - next_ones + 1);
		}
		std::string ping;
		if (each.id == self)
			ping = "(you)";
		else
		{
			const pair_state pair = room->connectivity(self, each.id);
			const int rtt = room->round_trip(each.id);
			ping = pair == pair_state::failed ? "no path" : rtt >= 0 ? std::to_string(rtt) + " ms"
				: pair == pair_state::direct ? "direct" : "probing";
		}
		std::string can = "-";
		if (!each.spectator_only)
		{
			int reach = 0;
			for (const member_view &other : members)
				if (other.id != each.id && !other.spectator_only
					&& room->connectivity(each.id, other.id) == pair_state::direct)
					reach++;
			can = std::to_string(reach) + " of " + std::to_string(std::max(0, eligible - 1));
		}
		text_at(shortened(each.name), columns[0], colour);
		text_at(each.host ? "Host" : each.spectator_only ? "Spectator" : "Player", columns[1], colour);
		text_at(state, columns[2], each.playing ? chosen : colour);
		text_at(ping, columns[3], ping == "no path" ? bad : colour);
		text_at(can, columns[4], colour);
		text_at(std::to_string(each.wins), columns[5], colour);
		y += line;
	}

	// the queue
	y += line / 2;
	bool playing_now = false;
	for (const member_view &each : members)
		playing_now |= each.playing;
	std::string now_line;
	if (current && playing_now)
	{
		std::vector<std::string> players;
		for (const member_view &each : members)
			if (each.playing)
				players.push_back(each.name);
		now_line = "Match " + std::to_string(current) + " being played: " + players.front()
			+ (players.size() > 1 ? " vs " + players[1] : std::string());
	}
	else if (held && hosting)
		now_line = "Matches held: Start matches when everyone is in";
	else if (held || (eligible < 2))
		now_line = eligible < 2 ? "Waiting for a second player" : "Waiting for the host to start the matches";
	else
		now_line = "The next match starts soon";
	centred(now_line, current && playing_now ? chosen : normal);
	// the winner-stays order: the champion against the first challenger who can play it, then the rest
	std::string order;
	size_t waiting_from = 0;
	if (champion != netplay::rooms::no_member && !queue.empty())
	{
		order = "Next: " + shortened(name_of(champion)) + " (champion) vs " + shortened(name_of(queue[0]));
		waiting_from = 1;
	}
	else if (champion != netplay::rooms::no_member)
		order = "Champion: " + shortened(name_of(champion)) + ", no challenger yet";
	else if (queue.size() >= 2)
	{
		order = "Next: " + shortened(name_of(queue[0])) + " vs " + shortened(name_of(queue[1]));
		waiting_from = 2;
	}
	else
		order = "No pair to play yet";
	if (queue.size() > waiting_from)
	{
		order += waiting_from ? "   Then:" : "   Waiting:";
		for (size_t index = waiting_from; index < queue.size(); index++)
			order += (index > waiting_from ? ", " : " ") + shortened(name_of(queue[index]));
	}
	centred(order, normal);
	if (current && playing_now)
	{
		// (on this screen during a match: joined after it started, or stopped watching it)
		bool mine = false;
		for (const member_view &each : members)
			mine |= each.playing && each.id == self;
		if (!mine)
			centred("Match in progress: you will watch the next one", warn);
	}
	if (!last_result.empty())
		centred(last_result, good);
	for (const std::string &each : notices)
		for (const std::string &piece : wrapped(each, scale, panel))
			centred(piece, dim);

	// the controls
	y = std::max(y + line / 2, height - (hosting ? 6 : 3) * line - 4 * scale);
	if (confirming)
	{
		centred(hosting ? "End the room for everyone?" : "Leave the room?", warn);
		centred("Enter: yes    Escape: no", normal);
	}
	else if (hosting)
	{
		const std::vector<member_view> list = others();
		if (!list.empty())
			kick_at = std::min(kick_at, int(list.size()) - 1);
		const std::string rows[4] = { held ? "Start matches (start when ready)" : "Hold matches",
			list.empty() ? std::string("Kick: nobody else is in")
				: "Kick: " + shortened(list[size_t(kick_at)].name) + (list.size() > 1 ? "  (Left/Right: another)" : ""),
			"Copy the invite code", "End the room" };
		for (int index = 0; index < 4; index++)
			centred(rows[index], index == focus ? chosen : normal);
	}
	else
		centred("Leave the room", chosen);
	letters_draw(&frontend_font, hosting ? "Up/Down choose, Enter does it, Left/Right the member to kick, C copies the code"
		: "Enter or Escape leaves", height - line - 2 * scale, scale, dim, width);
	frontend_present_menu();
}

// ---- a match played ----

void room_run::play(const netplay::rooms::match_info &match)
{
	pending_play.reset();
	const std::vector<uint8_t> &first = start_state(match.setup.options);
	colours_choice_state(&state.palettes);
	akuma_choice_use(&state.akuma);
	game.load(first);
	hash_before_frame = false;
	const match_rules_hooked rules_hooked(&state.rules);    // (its rules at every step: match_rules.h)
	// (the match kept as a replay: the frames before it, then every frame's inputs and a hash now and then)
	replay_data replay;
	replay.options = match.setup.options;
	replay.preroll = prerolls[match.setup.options];
	replay.flags = aids.test_fight ? REPLAY_FLAG_TEST_FIGHT : 0;
	game.input_log = &replay.inputs;
	game.hash_log = &replay.hashes;
	netplay::settings setup = match.setup;
	setup.attachment = colours_encode();    // (this player's colour sets, straight to the opponent too)
	auto session = netplay::make_session(netplay::engine::rollback, setup, game, &room->session_transport(),
		match.remote);
	room->attach(session.get());
	const std::string opponent = match.names[1 - match.side];
	std::fprintf(stderr, "netplay: room: match %u starts: side %d against %s\n", match.id, match.side + 1,
		opponent.c_str());
	bool connected = false, reported = false, ended = false, leaving = false;
	std::string top, problem;
	const auto started = clock_type::now();
	auto reported_at = started;
	static netplay::session *polled;
	polled = session.get();
	active = this;
	controls_menu_reset();
	while (!ended && !quit && !leaving)
	{
		if (connected)
			frontend_online_wait([] {
				active->room->poll(clock_type::now());
				polled->poll(clock_type::now());
			});
		else
			SDL_Delay(16);
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit = true;
			else if (frontend_online_window_key(&event))
				continue;
			else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
				leaving = true;
		}
		const auto now = clock_type::now();
		poll_room();
		if (ended_match == match.id || over)
			ended = true;
		session->poll(now);
		for (const netplay::event &got : session->take_events())
		{
			if (got.kind == netplay::event_kind::connected && !connected)
			{
				connected = true;
				std::fprintf(stderr, "netplay: room: connected for match %u\n", match.id);
			}
			else if (got.kind == netplay::event_kind::disconnected && !reported)
			{
				room->report_problem(netplay::rooms::outcome::opponent_left);
				reported = true;
				reported_at = now;
				problem = opponent + " is gone: the match is yours";
			}
			else if (got.kind == netplay::event_kind::desynchronized && !reported)
			{
				room->report_problem(netplay::rooms::outcome::desync);
				reported = true;
				reported_at = now;
				problem = "The two games went out of step: the match ends without a result";
			}
		}
		if (!connected && !reported && now - started > std::chrono::seconds(15))
		{
			room->report_problem(netplay::rooms::outcome::no_connection);
			reported = true;
			reported_at = now;
			problem = "No connection to " + opponent + ": the pair is marked as unplayable";
		}
		if (ended)
			break;
		if (!connected)
		{
			status("MATCH " + std::to_string(match.id), "Connecting to " + opponent + "...", "Escape leaves the match");
			continue;
		}
		const netplay::statistics stats = session->stats();
		char bottom[96];
		if (stats.round_trip_samples)
			std::snprintf(bottom, sizeof(bottom), "vs %s  %dms", shortened(opponent).c_str(), int(stats.round_trip_ms + 0.5));
		else
			std::snprintf(bottom, sizeof(bottom), "vs %s  --ms", shortened(opponent).c_str());
		if (reported)
		{
			frontend_online_show_still(top.c_str(), bottom);
			// (the host's decision lost: back to the room after a while)
			if (now - reported_at > std::chrono::seconds(12))
				break;
			continue;
		}
		// (each side in its player's colours: the opponent's from the session, else as the host passed them on)
		colours_side_local(match.side, 0);
		colours_side_from(1 - match.side, session->peer_attachment() ? session->peer_attachment()
			: room->attachment_of(match.players[1 - match.side]));
		const uint16_t pad = aids.test_fight ? test_pad(match.side) : controls_pad(0);
		const uint8_t input[2] = { uint8_t(pad), uint8_t(pad >> 8) };
		if (session->advance(input) != netplay::advance_result::ran)
			continue;
		const netplay::statistics after = session->stats();
		frontend_online_show(top.c_str(), bottom, &state.rules);
		if (aids.picture_hash_at && uint64_t(after.current) == aids.picture_hash_at)
			std::fprintf(stderr, "netplay: picture at %" PRIu64 " %016" PRIx64 "\n", aids.picture_hash_at,
				video_frame_hash());
		// the match decided, every frame up to it confirmed: the result to the host
		if (state.decided && after.confirmed >= state.decided_frame - 1)
		{
			std::fprintf(stderr, "netplay: room: match %u decided at frame %d: %s\n", match.id, state.decided_frame,
				state.winner == 2 ? "a draw" : state.winner == 0 ? "side 1 wins" : "side 2 wins");
			if (state.winner == 2)
			{
				room->report_problem(netplay::rooms::outcome::aborted);
				top = "A draw: no result";
			}
			else
			{
				room->report_result(state.winner, state.decided_frame);
				top = match.names[state.winner] + " wins";
			}
			reported = true;
			reported_at = now;
		}
	}
	if (leaving && !reported)
		room->report_problem(netplay::rooms::outcome::aborted);
	{
		const netplay::statistics stats = session->stats();
		std::fprintf(stderr, "netplay: room: match %u: frames %d, confirmed %d, rollbacks %d (%d frames), round trip "
			"%.1f ms\n", match.id, stats.current, stats.confirmed, stats.rollbacks, stats.frames_rolled_back,
			stats.round_trip_ms);
	}
	{
		// the replay: the frames every player's input is known for
		const int32_t confirmed = session->stats().confirmed;
		game.input_log = nullptr;
		game.hash_log = nullptr;
		const size_t frames = confirmed >= 0 ? size_t(confirmed) + 1 : 0;
		if (replay.inputs.size() > frames * 4)
			replay.inputs.resize(frames * 4);
		for (auto at = replay.hashes.begin(); at != replay.hashes.end();)
			at = at->first > confirmed ? replay.hashes.erase(at) : std::next(at);
		for (int side = 0; side < 2; side++)
			replay.names[side] = side == match.side ? std::string(request.name) : match.names[side];
		replay.colours[match.side] = colours_encode();
		if (const std::vector<uint8_t> *peer = session->peer_attachment() ? session->peer_attachment()
			: room->attachment_of(match.players[1 - match.side]))
			replay.colours[1 - match.side] = *peer;
		frontend_save_replay(replay);
	}
	room->attach(static_cast<netplay::session *>(nullptr));
	session->leave();
	session.reset();
	if (!problem.empty() && !over && !quit && !aids.matches)
		message("MATCH " + std::to_string(match.id), problem, "Any key goes back to the room");
}

// ---- a match watched ----

void room_run::watch(const netplay::rooms::match_info &match)
{
	pending_watch.reset();
	const std::vector<uint8_t> &first = start_state(match.setup.options);
	colours_choice_state(&state.palettes);
	akuma_choice_use(&state.akuma);
	game.load(first);
	const match_rules_hooked rules_hooked(&state.rules);    // (its rules at every step: match_rules.h)
	auto watching = std::make_unique<netplay::spectator_session>(match.setup, game);
	room->attach(watching.get());
	hash_before_frame = true;
	const std::string top = "Spectating: " + shortened(match.names[0]) + " vs " + shortened(match.names[1]);
	std::fprintf(stderr, "netplay: room: watching match %u: %s against %s\n", match.id, match.names[0].c_str(),
		match.names[1].c_str());
	std::string problem;
	bool leaving = false, started = false;
	active = this;
	while (!quit && !leaving && !pending_play)
	{
		frontend_online_wait([] { active->room->poll(clock_type::now()); });
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			controls_event(&event);
			if (event.type == SDL_QUIT)
				quit = true;
			else if (frontend_online_window_key(&event))
				continue;
			else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
				leaving = true;
		}
		poll_room();
		// (the room over: what is in plays out, a few seconds at most)
		if (over && clock_type::now() - over_at > std::chrono::seconds(3))
			break;
		for (int side = 0; side < 2; side++)
			colours_side_from(side, room->attachment_of(match.players[side]));
		const bool ran = watching->advance(nullptr) == netplay::advance_result::ran;
		for (const netplay::event &got : watching->take_events())
			if (got.kind == netplay::event_kind::desynchronized)
			{
				problem = "This window's game went out of step with the players' at frame " + std::to_string(got.at)
					+ " (the host is told)";
				leaving = true;
			}
		const netplay::frame waiting = watching->received() - watching->stats().current + 1;
		char bottom[64];
		if (ran)
		{
			started = true;
			std::snprintf(bottom, sizeof(bottom), "buffer %d frame%s", int(waiting), waiting == 1 ? "" : "s");
			frontend_online_show(top.c_str(), bottom, &state.rules);
		}
		else
		{
			std::snprintf(bottom, sizeof(bottom), started ? "waiting for the players' frames" : "buffering (%d)",
				int(std::max<netplay::frame>(waiting, 0)));
			if (started)
				frontend_online_show_still(top.c_str(), bottom);
			else
				status("SPECTATING", top.substr(12), bottom);
		}
		if (watching->finished())
		{
			std::fprintf(stderr, "netplay: room: match %u watched to its end\n", match.id);
			break;
		}
	}
	hash_before_frame = false;
	room->attach(static_cast<netplay::spectator_session *>(nullptr));
	watching.reset();
	if (!problem.empty() && !over && !quit && !aids.matches)
		message("SPECTATING", problem, "Any key goes back to the room");
}

// ---- the whole ----

void room_run::end_room()
{
	if (room && !room->closed())
	{
		room->leave();
		// (a moment for the others to be told)
		const auto until = clock_type::now() + std::chrono::milliseconds(300);
		while (clock_type::now() < until)
		{
			room->poll(clock_type::now());
			SDL_Delay(10);
		}
	}
	room.reset();
	find.reset();
	mux.reset();
	socket.reset();
}

bool room_run::run()
{
	frontend_online_begin();
	// (a joiner's code checked first: nothing asked of the router for a code that cannot be used)
	if ((request.kind != NETPLAY_JOIN_ROOM || wait_for_code()) && open_and_discover() && !quit && start_room() && !quit)
	{
		while (!quit && !over)
		{
			if (pending_play)
			{
				const netplay::rooms::match_info match = *pending_play;
				play(match);
			}
			else if (pending_watch)
			{
				const netplay::rooms::match_info match = *pending_watch;
				watch(match);
			}
			else
				room_screen_step();
		}
		if (over && !quit && !aids.matches && !ended_here)
			message(over_title, over_text, "Any key goes back to the menu");
	}
	else if (over && !quit && !aids.matches)
		message(over_title, over_text, "Any key goes back to the menu");
	if (aids.matches)
		quit = true;    // (a test's window: done)
	end_room();
	frontend_online_end();
	return !quit;
}

} // namespace

bool netplay_room_run(const netplay_request *request)
{
	room_run run(*request);
	return run.run();
}
