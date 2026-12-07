/**
 *    Name:        room_protocol.h
 *    Description: the room's datagrams, over the game's socket: joining with the room's secret, the member list
 *                 (roster), introductions and the probes that test each pair's direct path, the winner-stays
 *                 matches, the players' confirmed inputs streamed to the host and fed to spectators, results
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    Every datagram: the magic ("S2NR": a socket shared with the session's "S2NP" and STUN tells them apart by it),
 *    the version, the kind, the kind's fields (little-endian; a text is a length byte and its bytes, a list a count
 *    byte and its items), then an 8-byte tag: SipHash-2-4 of everything before it under the room's secret (the
 *    invite code's 16 bytes). decode refuses a datagram whose tag is wrong (so no one without the code can join,
 *    speak for a member or the host), that is short, long, over a limit, of another version or no kind. Beyond the
 *    tag, what a member sends the host carries the member's token (the host's random 64 bits, given to it alone in
 *    the welcome), and what the host sends a member that member's token, so a member cannot speak for another or for
 *    the host either; a pair's probes carry the pair's key (the host's, sent to those two alone).
 *    docs/netplay-rooms.md lists the kinds and their fields.
 */
#ifndef NETPLAY_ROOM_PROTOCOL_H
#define NETPLAY_ROOM_PROTOCOL_H

#include "netplay/attachment.h"
#include "netplay/siphash.h"
#include "netplay/types.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace netplay::rooms
{

constexpr uint32_t magic = 0x524E3253u;    // "S2NR"
constexpr uint8_t version = 2;
constexpr size_t max_members = 8;          // the host and seven
constexpr size_t max_name = 24;
constexpr size_t max_address = 64;
constexpr size_t max_candidates = 8;
constexpr size_t max_stream_frames = 120;  // a stream or feed datagram's frames (2 s of play)
constexpr size_t max_frame_bytes = 16;
constexpr size_t max_checksums = 8;
constexpr size_t max_text = 160;
constexpr uint8_t no_member = 0xFF;

enum class kind : uint8_t
{
	join = 1,          // member -> host candidates: nonce, game_id, flags, nat, input_delay, name, candidates
	welcome = 2,       // host: nonce, member (the joiner's id), token, options, name (the host's)
	refuse = 3,        // host: nonce, reason (refusal)
	heartbeat = 4,     // member: member, token
	roster = 5,        // host, every second and on a change: token, revision, champion, match_id (running, 0: none),
	                   // members, queue, pairs
	leave = 6,         // member: member, token
	closed = 7,        // host: token, reason (close_reason)
	introduce = 8,     // host, to both members of a pair at once: token, other, pair_key, candidates (the other's)
	probe = 9,         // member -> member: pair_key, member (sender), other (receiver), probe_nonce
	probe_reply = 10,  // member -> member: pair_key, member, other, probe_nonce
	pair_report = 11,  // member: member, token, other, reason (pair_state: direct or failed), rtt_ms, via
	match_start = 12,  // host -> both players: token, match_id, side, other (the opponent), options,
	                   // checksum_interval, candidates (the opponent's)
	match_ack = 13,    // player: member, token, match_id
	match_watch = 14,  // host -> every other member: token, match_id, players, options, checksum_interval
	stream = 15,       // player: member, token, match_id, start, frame_bytes, inputs, checksums
	stream_ack = 16,   // host: token, match_id, inputs_through, checksums_through
	feed = 17,         // host -> spectator: token, match_id, start, frame_bytes, inputs, checksums
	feed_ack = 18,     // spectator: member, token, match_id, inputs_through, checksums_through
	match_result = 19, // player: member, token, match_id, reason (outcome), frames, checksum
	match_end = 20,    // host: token, match_id, winner, loser, reason (outcome), frames (the last frame played)
	notice = 21,       // host: token, reason (notice_code), member, other, text
	desync_report = 22, // spectator: member, token, match_id, frames (the frame that differed)
	attachment = 23,   // a chunk of a member's attachment (attachment.h): member -> host its own, host -> member
	                   // another's: member (the sender), token, other (whose), total, offset, blob
	attachment_ack = 24 // member, token, other (whose), offset (the bytes the receiver has)
};

enum class refusal : uint8_t
{
	none = 0,
	full = 1,
	wrong_game = 2,
	closed = 3,
	banned = 4
};

enum class close_reason : uint8_t
{
	host_left = 0,
	kicked = 1
};

// How a member reaches the internet, as its discovery found (said in the reason a pair cannot connect)
enum class nat_kind : uint8_t
{
	unknown = 0,
	open = 1,         // a public address of its own
	mapped = 2,       // the router forwards its port (UPnP, NAT-PMP, PCP)
	cone = 3,         // the same mapping toward every destination (STUN, two servers)
	symmetric = 4     // a mapping per destination
};

enum class pair_state : uint8_t
{
	unknown = 0,      // not introduced yet
	probing = 1,
	direct = 2,       // a probe went both ways: the two can play
	failed = 3,       // no direct path: the two cannot play each other
	self = 4
};

enum class outcome : uint8_t
{
	side0_won = 0,
	side1_won = 1,
	opponent_left = 2,    // (a player's report: the other went; the sender wins)
	desync = 3,           // the two games went out of step: no winner
	no_connection = 4,    // the session never connected: no winner, the pair marked failed
	aborted = 5           // ended otherwise (the host's): no winner
};

enum class notice_code : uint8_t
{
	pair_skipped = 0,     // member and other cannot play each other: skipped in the queue
	champion_steps_down = 1,
	desync = 2,           // a spectator's (or the players') games went out of step
	info = 3
};

enum member_flags : uint8_t
{
	flag_spectator_only = 1,
	flag_host = 2,
	flag_playing = 4
};

struct member_entry
{
	uint8_t id = 0;
	uint8_t flags = 0;
	uint8_t nat = 0;
	uint16_t wins = 0;
	std::string name;
};

struct message
{
	kind type = kind::heartbeat;
	uint8_t member = no_member;            // the sender (member -> host), or the joiner's id (welcome), or a subject
	uint64_t token = 0;
	uint64_t nonce = 0;                    // join, welcome, refuse
	uint32_t game_id = 0;
	uint8_t flags = 0, nat = 0, input_delay = 0;
	std::string name;
	std::vector<std::string> candidates;
	uint8_t reason = 0;
	uint32_t options = 0;
	// roster
	uint32_t revision = 0;
	uint8_t champion = no_member;
	std::vector<member_entry> members;
	std::vector<uint8_t> queue;
	std::vector<uint8_t> pairs;            // pair_state of each pair of 'members' in order: (0,1), (0,2) .. (n-2,n-1)
	// introduce, probes, reports
	uint8_t other = no_member;
	uint64_t pair_key = 0;
	uint32_t probe_nonce = 0;
	uint16_t rtt_ms = 0;
	std::string via;
	// matches
	uint32_t match_id = 0;
	uint8_t side = 0;
	uint8_t players[2] = { no_member, no_member };
	uint8_t checksum_interval = 0;
	frame start = 0;
	uint8_t frame_bytes = 0;
	std::vector<uint8_t> inputs;           // count x frame_bytes
	std::vector<std::pair<frame, uint64_t>> checksums;
	frame inputs_through = no_frame, checksums_through = no_frame;
	frame frames = 0;
	uint64_t checksum = 0;
	uint8_t winner = no_member, loser = no_member;
	std::string text;
	// attachment
	uint32_t total = 0, offset = 0;
	std::vector<uint8_t> blob;
};

std::vector<uint8_t> encode(const message &sent, const hash_key &key);
std::optional<message> decode(std::span<const uint8_t> datagram, const hash_key &key);

// True when the datagram is one of this protocol's (its magic), whatever else it holds
bool is_room(std::span<const uint8_t> datagram);

// Words for the player
const char *refusal_text(refusal value);
const char *nat_kind_name(nat_kind value);
const char *pair_state_name(pair_state value);
const char *outcome_text(outcome value);

} // namespace netplay::rooms

#endif
