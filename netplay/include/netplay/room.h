/**
 *    Name:        room.h
 *    Description: a private room of up to eight players, owned by the host's game, without a server: members join
 *                 with the invite code, the host introduces each pair so they test a direct path, and runs a
 *                 winner-stays queue of one-against-one matches, played directly between the two players while
 *                 everyone else spectates from the confirmed inputs the host passes on
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    A room runs over the game's socket (a mux_transport: its room side for the room's datagrams, its session side for
 *    the matches) and is polled like a session:
 *        auto room = netplay::rooms::room::host(mux, config, discovered.candidates);   // room->invite_code()
 *        auto room = netplay::rooms::room::join(mux, config, invite, discovered.candidates);
 *        each frame: room->poll(now); for (auto &e : room->take_events()) ...
 *    The host's game is a member too (id 0): it plays and spectates as any other. What the events ask of the game:
 *    - match_starting: this side plays. Load the match's first state (the same on every member), make a session:
 *          make_session(engine::rollback, e.match.setup, game, &room->session_transport(), e.match.remote)
 *      and room->attach(session) (its confirmed frames go to the host for the spectators). When the match is decided
 *      room->report_result(winner side, frames played); when it cannot go on, room->report_problem(why). Then
 *      match_ended comes (detach and leave the session).
 *    - spectating: another pair plays. Load the first state, make a spectator_session(e.match.setup, game) and
 *      room->attach(spectator); advance it every frame. match_ended says its last frame (the room tells the spectator:
 *      it plays out the frames up to it, then finished()).
 *    - member_joined / member_left / connectivity / queue_changed / notice: the room's screen (members(),
 *      connectivity(), queue(), champion()).
 *    - room_closed (and join_failed): over, with the reason.
 *    The host decides everything; a member that hears nothing from the host for config::member_timeout takes the room
 *    for closed, and the host drops a member it has not heard from for as long (mid-match, the opponent wins).
 *    Rules (the host's): a member joins the queue's end; the champion (the last winner) keeps the seat and plays the
 *    first in the queue who can connect to it; a pair whose probes found no direct path is skipped, with a notice that
 *    says why; the loser goes to the queue's end. A member with spectator_only never plays.
 */
#ifndef NETPLAY_ROOM_H
#define NETPLAY_ROOM_H

#include "netplay/invite_code.h"
#include "netplay/mux_transport.h"
#include "netplay/room_protocol.h"
#include "netplay/session.h"
#include "netplay/spectator.h"

#include <chrono>
#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace netplay::rooms
{

using std::chrono::milliseconds;

struct room_config
{
	std::string name = "player";
	uint32_t game_id = 0;
	uint8_t input_delay = 2;               // this member's, for its matches
	int input_size = 2;                    // a player's input bytes a frame
	bool spectator_only = false;
	std::vector<uint8_t> attachment;       // this member's, passed to every other member (attachment.h)
	nat_kind nat = nat_kind::unknown;      // from discovery, shown in the reasons a pair cannot play
	// the host's
	uint32_t options = 0;                  // the game's options for every match
	uint8_t checksum_interval = 30;
	size_t capacity = max_members;         // members at most, the host among them
	std::chrono::seconds invite_lifetime{ 24 * 3600 };
	// timing
	milliseconds heartbeat{ 1000 };        // a member's heartbeat, the host's roster
	milliseconds member_timeout{ 6000 };   // nothing heard: the member (or the host) is gone
	milliseconds join_retry{ 250 };
	milliseconds join_timeout{ 10000 };
	milliseconds probe_interval{ 150 };
	milliseconds probe_window{ 6000 };     // a pair's probes without an answer this long: no direct path
	milliseconds pair_timeout{ 10000 };    // (the host's: a pair still unresolved this long after its introduction)
	milliseconds keep_alive{ 10000 };      // a direct pair's probe again, to keep the NATs' mappings open
	milliseconds intermission{ 2000 };     // between a match's end and the next one's start
	milliseconds match_ack_timeout{ 6000 };
	milliseconds result_wait{ 2000 };      // the host waits this long for the other player's result
	milliseconds stream_interval{ 50 };
};

struct member_view
{
	uint8_t id = no_member;
	std::string name;
	bool host = false, spectator_only = false, playing = false;
	nat_kind nat = nat_kind::unknown;
	uint16_t wins = 0;
};

enum class room_event_kind
{
	joined,           // this side is in the room: 'member' its id
	join_failed,      // 'text' why
	member_joined,    // 'member', 'name'
	member_left,      // 'member', 'name'
	connectivity,     // the pair 'member', 'other' is now 'pair'
	queue_changed,
	match_starting,   // this side plays: 'match'
	spectating,       // this side watches: 'match'
	match_ended,      // 'match' (its final_frame), 'member' the winner (no_member: none), 'other' the loser, 'text'
	notice,           // 'text' (a pairing skipped and why, a desync), 'member', 'other'
	room_closed       // 'text' why
};

struct match_info
{
	uint32_t id = 0;
	uint8_t players[2] = { no_member, no_member };
	std::string names[2];
	int side = -1;                // this side's (0 or 1), -1 for a spectator
	settings setup;               // for make_session (a player) or spectator_session (a spectator)
	peer remote;                  // a player's opponent: its candidates
	frame final_frame = no_frame; // (match_ended) the last frame played
};

struct room_event
{
	room_event_kind kind = room_event_kind::notice;
	uint8_t member = no_member, other = no_member;
	pair_state pair = pair_state::unknown;
	std::string name, text;
	match_info match;
};

class host_core;
class member_core;

class room
{
public:
	// A new room hosted on 'mux' ('candidates': the host's addresses for the invite, discovery's)
	static std::unique_ptr<room> host(mux_transport &mux, const room_config &config, std::vector<address> candidates);
	// The room of 'code' joined ('candidates': this member's own addresses, discovery's)
	static std::unique_ptr<room> join(mux_transport &mux, const room_config &config, const invite &code,
		std::vector<address> candidates);
	~room();

	void poll(time_point now);
	std::vector<room_event> take_events();

	bool is_host() const { return host_ != nullptr; }
	uint8_t self() const;
	bool closed() const;

	// The host's: the code to give the others (a new expiry each call), and the invite it holds
	std::string invite_code() const;
	const invite &invitation() const { return invitation_; }

	// The room as this side last heard it
	std::vector<member_view> members() const;
	pair_state connectivity(uint8_t a, uint8_t b) const;
	std::vector<uint8_t> queue() const;       // the challengers in order
	uint8_t champion() const;
	uint32_t current_match() const;           // the match being played (0: none)
	// A member's attachment (room_config::attachment, attachment.h): this member's own, or another's once the host
	// has passed all of it on; nullptr before
	const std::vector<uint8_t> *attachment_of(uint8_t member) const;
	// The round trip of this side's last answered probe to 'member' (ms; -1: no direct path known yet)
	int round_trip(uint8_t member) const;

	// The local match
	transport &session_transport() { return mux.session(); }
	void attach(session *playing);
	void report_result(int winner_side, frame frames);
	void report_problem(outcome why);
	void attach(spectator_session *watching);

	// The host's: no new match starts while held (the room's screen: "start when everyone is in")
	void hold_matches(bool held);
	// The host's: a member out (and not let back in from its address)
	void kick(uint8_t member);
	// A member leaves; the host ends the room for everyone
	void leave();

	// (for the tests) the host's view of a pair, and how many matches it has started
	pair_state host_pair(uint8_t a, uint8_t b) const;
	uint32_t matches_started() const;

private:
	room(mux_transport &mux, const room_config &config);
	void pump_local();

	mux_transport &mux;
	room_config config;
	invite invitation_;
	std::unique_ptr<host_core> host_;
	std::unique_ptr<member_core> member_;
	std::deque<message> to_host, to_member;    // (the host's game: between its host_core and its own member_core)
	std::vector<room_event> events;
	time_point now{};
	bool started_locally = false, host_closed = false;
};

} // namespace netplay::rooms

#endif
