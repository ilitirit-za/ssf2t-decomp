/**
 *    Name:        netplay_room_peer.cpp
 *    Description: integration test aid: the game as a member of a netplay room, headless: it hosts the room or joins
 *                 it by its invite code, plays the matches the host's queue gives it (its side's inputs from a control
 *                 script) and spectates the others; it writes the state hash of every frame of each match it played
 *                 or watched
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    Usage: netplay_room_peer --rom FOLDER --script FILE --frames N --out FOLDER --name NAME
 *           (--host-room [--rounds R] [--wait-members M] | --join-code CODE) [--code-file FILE] [--spectate]
 *           [--port PORT] [--delay D] [--timeout SECONDS] [--local] [--no-stun] [--no-port-mapping]
 *    Every match starts from the same state (the game's, saved once after it starts) and lasts N frames; a player's
 *    input at each of its frames is its side's in the script at that frame, played D frames later (the session's
 *    input delay), so every match is the game run alone with both sides' inputs D frames late (netplay_peer
 *    --reference). Each match's log is OUT/NAME_mID_player.txt or OUT/NAME_mID_spectator.txt: "FRAME HASH" for
 *    frames 0 .. N-1. The match's winner, the same on both sides, is the last frame's hash and the match's id, mixed.
 *    The host writes its invite code to --code-file (whole, then renamed); --join-code - reads it from there. The host
 *    holds the queue until --wait-members members are in (itself among them), ends the room after --rounds matches
 *    (and a few seconds for the spectators), and everyone exits when the room ends. --local: the only candidate is
 *    127.0.0.1 (no LAN address, nothing asked of the router or STUN). Exits 1 on a desync, a failed join or the
 *    timeout.
 */
#include "cps2/machine.h"
#include "cps2/pads.h"
#include "cps2/script.h"
#include "csound.h"
#include "game/data.h"
#include "game/frame.h"
#include "game/netplay_game.h"
#include "game/runner.h"
#include "game/state.h"
#include "game/video.h"
#include "sound/board.h"

#include "netplay/discovery.h"
#include "netplay/invite_code.h"
#include "netplay/mux_transport.h"
#include "netplay/room.h"
#include "netplay/session.h"
#include "netplay/spectator.h"
#include "netplay/udp_transport.h"

#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

namespace
{

constexpr uint32_t game_code = 0x53463254u;    // "SF2T"

void (*g_sound_reset)(bool) = nullptr;

void sound_sync()
{
	cs_run_until(cps2_board.cycles);
}

void sound_reset_at_once(bool held)
{
	g_sound_reset(held);
	if (!held && cs_run_ahead(8000000, GAME_SOUND_READY_ADDRESS, GAME_SOUND_READY_VALUE) >= 8000000)
		std::exit(3);
}

// both players' controls for every frame of the script, read once ahead (as netplay_peer does)
void script_pads(cps2_script *script, int frames, std::vector<uint16_t> pads[2])
{
	pads[0].assign(size_t(frames) + 1, 0);
	pads[1].assign(size_t(frames) + 1, 0);
	const uint16_t keep[3] = { cps2_board.in0, cps2_board.in1, cps2_board.in2 };
	cps2_board.in0 = cps2_board.in1 = cps2_board.in2 = CPS2_IN_IDLE;
	for (int frame = 0; frame <= frames; frame++)
	{
		cps2_script_apply(script, uint64_t(frame));
		for (int player = 0; player < 2; player++)
			pads[player][size_t(frame)] = cps2_pad_from_inputs(player, cps2_board.in0, cps2_board.in1, cps2_board.in2);
	}
	cps2_board.in0 = keep[0];
	cps2_board.in1 = keep[1];
	cps2_board.in2 = keep[2];
}

void write_log(const std::string &path, const ssf2t_netplay_game &game, int frames)
{
	FILE *out = std::fopen(path.c_str(), "w");
	for (int frame = 0; frame < frames && out; frame++)
	{
		const auto found = game.log.find(frame);
		std::fprintf(out, "%d %016" PRIx64 "\n", frame, found == game.log.end() ? 0 : found->second);
	}
	if (out)
		std::fclose(out);
}

} // namespace

int main(int argc, char **argv)
{
	std::string rom = "rom", script_path, out_dir = ".", name = "player", code_text, code_file;
	int frames = 600, delay = 2, port = 0, timeout = 300, rounds = 3, wait_members = 1;
	bool hosting = false, spectate = false, local = false, stun = true, port_mapping = true;
	for (int index = 1; index < argc; index++)
	{
		const std::string argument = argv[index];
		const bool has_value = index + 1 < argc;
		if (argument == "--rom" && has_value) rom = argv[++index];
		else if (argument == "--script" && has_value) script_path = argv[++index];
		else if (argument == "--frames" && has_value) frames = std::atoi(argv[++index]);
		else if (argument == "--out" && has_value) out_dir = argv[++index];
		else if (argument == "--name" && has_value) name = argv[++index];
		else if (argument == "--host-room") hosting = true;
		else if (argument == "--rounds" && has_value) rounds = std::atoi(argv[++index]);
		else if (argument == "--wait-members" && has_value) wait_members = std::atoi(argv[++index]);
		else if (argument == "--join-code" && has_value) code_text = argv[++index];
		else if (argument == "--code-file" && has_value) code_file = argv[++index];
		else if (argument == "--spectate") spectate = true;
		else if (argument == "--port" && has_value) port = std::atoi(argv[++index]);
		else if (argument == "--delay" && has_value) delay = std::atoi(argv[++index]);
		else if (argument == "--timeout" && has_value) timeout = std::atoi(argv[++index]);
		else if (argument == "--local") local = true;
		else if (argument == "--no-stun") stun = false;
		else if (argument == "--no-port-mapping") port_mapping = false;
		else
		{
			std::fprintf(stderr, "Usage: netplay_room_peer --rom FOLDER --script FILE --frames N --out FOLDER --name NAME "
				"(--host-room [--rounds R] [--wait-members M] | --join-code CODE) [--code-file FILE] [--spectate] "
				"[--port PORT] [--delay D] [--timeout SECONDS] [--local] [--no-stun] [--no-port-mapping]\n");
			return 1;
		}
	}
	if (!hosting && code_text.empty())
	{
		std::fprintf(stderr, "%s: --host-room or --join-code\n", name.c_str());
		return 1;
	}
	if (const char *problem = game_rom_set_load(rom.c_str()))
	{
		std::fprintf(stderr, "The ROM set in %s cannot be read: %s\n", rom.c_str(), problem);
		return 1;
	}
	char error[256];
	cps2_script *script = cps2_script_load(script_path.c_str(), error, sizeof(error));
	if (!script)
	{
		std::fprintf(stderr, "%s\n", error);
		return 1;
	}
	cps2_board.eeprom_instant = true;
	cps2_reset();
	cps2_state_hash_skip(GAME_STATE_SKIPS, GAME_STATE_SKIP_COUNT);
	cps2_state_hash_unread(game_state_unread);
	sound_board_choose(SOUND_SEQUENCER);
	cs_attach();
	cps2_board.sound_sync = sound_sync;
	g_sound_reset = cps2_board.sound_reset;
	cps2_board.sound_reset = sound_reset_at_once;
	video_attach();
	game_runner_start(1);
	if (!game_state_supported())
	{
		std::fprintf(stderr, "No save states on this platform\n");
		return 2;
	}
	ssf2t_netplay_game game;
	game.keep_log = true;
	std::vector<uint16_t> pads[2];
	script_pads(script, frames, pads);
	// every match starts here
	std::vector<uint8_t> initial;
	game.save(initial);

	std::string problem;
	// (no port given: the default one when free, for a stable router mapping)
	auto socket = port ? netplay::udp_transport::open(uint16_t(port), problem)
		: netplay::udp_transport::open_preferring(netplay::default_game_port, problem);
	if (!socket)
	{
		std::fprintf(stderr, "%s: %s\n", name.c_str(), problem.c_str());
		return 1;
	}
	netplay::mux_transport mux(*socket);
	netplay::discovery_config find_config;
	find_config.port_mapping = port_mapping;
	find_config.stun = stun;
	find_config.lan = !local;
	if (local)
		find_config.extra = { "127.0.0.1:" + std::to_string(socket->port()) };
	netplay::discovery find(mux, socket.get(), find_config);
	while (!find.done())
	{
		find.poll(netplay::clock::now());
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}
	for (const std::string &note : find.result().notes)
		std::fprintf(stderr, "%s: %s\n", name.c_str(), note.c_str());

	netplay::rooms::room_config config;
	config.name = name;
	config.game_id = game_code;
	config.input_delay = uint8_t(delay);
	config.input_size = ssf2t_netplay_game::input_size;
	config.spectator_only = spectate;
	config.nat = find.result().nat;
	std::unique_ptr<netplay::rooms::room> room;
	const auto started = std::chrono::steady_clock::now();
	auto timed_out = [&] { return std::chrono::steady_clock::now() - started > std::chrono::seconds(timeout); };
	if (hosting)
	{
		room = netplay::rooms::room::host(mux, config, find.result().candidates);
		room->hold_matches(wait_members > 1);
		const std::string code = room->invite_code();
		std::fprintf(stderr, "%s: hosting, invite code %s\n", name.c_str(), code.c_str());
		if (!code_file.empty())
		{
			const std::string partial = code_file + ".part";
			std::ofstream(partial) << code << "\n";
			std::remove(code_file.c_str());
			std::rename(partial.c_str(), code_file.c_str());
		}
	}
	else
	{
		while (code_text == "-")
		{
			std::ifstream in(code_file);
			std::string read;
			if (in >> read)
				code_text = read;
			else if (timed_out())
			{
				std::fprintf(stderr, "%s: no code in %s\n", name.c_str(), code_file.c_str());
				return 1;
			}
			else
				std::this_thread::sleep_for(std::chrono::milliseconds(20));
		}
		netplay::invite code;
		netplay::invite_problem why;
		if (!netplay::decode_invite(code_text, game_code, netplay::unix_now(), code, why))
		{
			std::fprintf(stderr, "%s: the code is refused: %s\n", name.c_str(), netplay::invite_problem_text(why));
			return 1;
		}
		room = netplay::rooms::room::join(mux, config, code, find.result().candidates);
	}

	const auto frame_time = std::chrono::microseconds(16767);
	auto next = std::chrono::steady_clock::now();
	std::unique_ptr<netplay::session> playing;
	std::unique_ptr<netplay::spectator_session> watching;
	netplay::rooms::match_info play_match, watch_match;
	bool reported = false, closed = false, joined = false;
	int status = 0, ended = 0, played = 0, watched = 0;
	auto connect_started = std::chrono::steady_clock::now();
	auto closing_at = std::chrono::steady_clock::time_point::max();
	auto closed_at = closing_at;
	using kind = netplay::rooms::room_event_kind;
	while (true)
	{
		const auto now = std::chrono::steady_clock::now();
		if (timed_out())
		{
			std::fprintf(stderr, "%s: timed out\n", name.c_str());
			status = 1;
			break;
		}
		room->poll(now);
		for (const netplay::rooms::room_event &got : room->take_events())
			switch (got.kind)
			{
			case kind::joined:
				joined = true;
				std::fprintf(stderr, "%s: in the room as member %d\n", name.c_str(), got.member);
				break;
			case kind::join_failed:
				std::fprintf(stderr, "%s: join failed: %s\n", name.c_str(), got.text.c_str());
				return 1;
			case kind::member_joined:
				std::fprintf(stderr, "%s: %s joined (member %d)\n", name.c_str(), got.name.c_str(), got.member);
				break;
			case kind::member_left:
				std::fprintf(stderr, "%s: %s left\n", name.c_str(), got.name.c_str());
				break;
			case kind::connectivity:
				std::fprintf(stderr, "%s: members %d and %d: %s\n", name.c_str(), got.member, got.other,
					netplay::rooms::pair_state_name(got.pair));
				break;
			case kind::notice:
				std::fprintf(stderr, "%s: notice: %s\n", name.c_str(), got.text.c_str());
				break;
			case kind::match_starting:
			{
				if (watching && !watching->finished())
				{
					std::fprintf(stderr, "%s: a match starts before the one watched has played out\n", name.c_str());
					status = 1;
				}
				watching.reset();
				play_match = got.match;
				game.load(initial);
				game.log.clear();
				playing = netplay::make_session(netplay::engine::rollback, play_match.setup, game,
					&room->session_transport(), play_match.remote);
				room->attach(playing.get());
				reported = false;
				connect_started = now;
				next = now;
				std::string list;
				for (const auto &each : play_match.remote.candidates)
					list += " " + each;
				std::fprintf(stderr, "%s: match %u starts: side %d against %s at%s\n", name.c_str(), play_match.id,
					play_match.side + 1, play_match.names[1 - play_match.side].c_str(), list.c_str());
				break;
			}
			case kind::spectating:
				if (playing)
					break;
				watch_match = got.match;
				game.load(initial);
				game.log.clear();
				watching = std::make_unique<netplay::spectator_session>(watch_match.setup, game);
				room->attach(watching.get());
				next = now;
				std::fprintf(stderr, "%s: watching match %u: %s against %s\n", name.c_str(), watch_match.id,
					watch_match.names[0].c_str(), watch_match.names[1].c_str());
				break;
			case kind::match_ended:
				ended++;
				std::fprintf(stderr, "%s: match %u ended: %s (winner %d)\n", name.c_str(), got.match.id, got.text.c_str(),
					got.member);
				if (playing && play_match.id == got.match.id)
				{
					playing->leave();
					playing.reset();
				}
				if (hosting && ended >= rounds && closing_at == std::chrono::steady_clock::time_point::max())
				{
					room->hold_matches(true);
					closing_at = now + std::chrono::seconds(4);
				}
				break;
			case kind::room_closed:
				std::fprintf(stderr, "%s: the room ended: %s\n", name.c_str(), got.text.c_str());
				closed = true;
				closed_at = now;
				break;
			default:
				break;
			}
		if (hosting && wait_members > 1 && room->members().size() >= size_t(wait_members))
		{
			room->hold_matches(false);
			wait_members = 1;
		}
		if (playing)
		{
			playing->poll(now);
			for (const netplay::event &got : playing->take_events())
			{
				if (got.kind == netplay::event_kind::connected)
					std::fprintf(stderr, "%s: connected for match %u\n", name.c_str(), play_match.id);
				if (got.kind == netplay::event_kind::desynchronized)
				{
					std::fprintf(stderr, "%s: desync in match %u at frame %d\n", name.c_str(), play_match.id, got.at);
					status = 1;
					room->report_problem(netplay::rooms::outcome::desync);
					reported = true;
				}
				if (got.kind == netplay::event_kind::disconnected && !reported)
				{
					room->report_problem(netplay::rooms::outcome::opponent_left);
					reported = true;
				}
			}
			const netplay::statistics stats = playing->stats();
			if (!reported && stats.current == 0 && now - connect_started > std::chrono::seconds(15))
			{
				room->report_problem(netplay::rooms::outcome::no_connection);
				reported = true;
			}
			if (!reported && stats.confirmed >= frames + delay + 1)
			{
				const int winner = int((game.log[frames - 1] ^ play_match.id) & 1);
				write_log(out_dir + "/" + name + "_m" + std::to_string(play_match.id) + "_player.txt", game, frames);
				played++;
				std::fprintf(stderr, "%s: match %u played: frames %d confirmed %d rollbacks %d (frames %d) rtt %.1f ms, "
					"side %d wins\n", name.c_str(), play_match.id, stats.current, stats.confirmed, stats.rollbacks,
					stats.frames_rolled_back, stats.round_trip_ms, winner + 1);
				room->report_result(winner, frames);
				reported = true;
			}
			if (!reported)
			{
				const uint16_t pad = pads[play_match.side][size_t(std::min(stats.current, frames))];
				const uint8_t input[2] = { uint8_t(pad), uint8_t(pad >> 8) };
				if (playing->advance(input) == netplay::advance_result::ran)
				{
					next += frame_time;
					std::this_thread::sleep_until(next);
					continue;
				}
			}
		}
		// (the room ended: a match being watched plays out what it has, a few seconds at most)
		if (closed && watching && !watching->finished() && now - closed_at > std::chrono::seconds(3))
		{
			std::fprintf(stderr, "%s: match %u cut short by the room's end\n", name.c_str(), watch_match.id);
			watching.reset();
		}
		if (watching && !watching->finished())
		{
			watching->advance(nullptr);
			for (const netplay::event &got : watching->take_events())
				if (got.kind == netplay::event_kind::desynchronized)
				{
					std::fprintf(stderr, "%s: spectator desync in match %u at frame %d\n", name.c_str(), watch_match.id,
						got.at);
					status = 1;
				}
			if (watching->finished())
			{
				write_log(out_dir + "/" + name + "_m" + std::to_string(watch_match.id) + "_spectator.txt", game, frames);
				watched++;
				std::fprintf(stderr, "%s: match %u watched to its end\n", name.c_str(), watch_match.id);
			}
			next += frame_time;
			std::this_thread::sleep_until(next);
			continue;
		}
		if (closed && !(watching && !watching->finished()))
			break;
		if (hosting && now >= closing_at)
		{
			room->leave();
			// (a moment for the members to be told)
			const auto until = now + std::chrono::milliseconds(300);
			while (std::chrono::steady_clock::now() < until)
			{
				room->poll(std::chrono::steady_clock::now());
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
			break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
		next = std::chrono::steady_clock::now();
	}
	if (!joined)
		status = 1;
	std::fprintf(stderr, "%s: played %d, watched %d, exit %d\n", name.c_str(), played, watched, status);
	cps2_script_free(script);
	return status;
}
