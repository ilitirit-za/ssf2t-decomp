/**
 *    Name:        types.h
 *    Description: what every part of the netplay library shares: frames, players, a session's settings, its
 *                 statistics and the events it reports
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    The library knows nothing of the game: a game is a netplay::game (game.h), its inputs a few bytes a player a
 *    frame, its state bytes it saves and loads. Nor of the network: a netplay::transport (transport.h) sends and
 *    receives datagrams. A netplay::session (session.h) is the engine between them, and can be swapped for another.
 */
#ifndef NETPLAY_TYPES_H
#define NETPLAY_TYPES_H

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace netplay
{

using frame = int32_t;                  // the game's frames, from 0
constexpr frame no_frame = -1;
using clock = std::chrono::steady_clock;
using time_point = clock::time_point;
using duration = clock::duration;

// A session's settings: the same on every peer (the handshake checks the ones that must agree)
struct settings
{
	int players = 2;                     // (two for now: the rollback session plays one against one)
	int local_player = 0;                // which of them this peer plays
	int input_size = 2;                  // bytes of a player's input a frame
	int input_delay = 2;                 // frames a local input waits before it plays (hides that much latency)
	int max_prediction = 8;              // frames the game may run ahead of a peer's last input before it stalls
	int checksum_interval = 30;          // frames between the state checksums the peers compare
	uint32_t game_id = 0;                // the game and its version: peers of different games do not connect
	uint32_t options = 0;                // the game's options as this peer would have them: player 0's are the
	                                     // session's (session::options), sent in the handshake
	std::vector<uint8_t> attachment;     // this peer's attachment (attachment.h: the game's bytes, sent to the peer)
	std::chrono::milliseconds disconnect_timeout{ 5000 };    // nothing heard for this long: the peer is gone
	std::chrono::milliseconds interrupt_timeout{ 750 };      // and for this long: the connection is interrupted
};

struct statistics
{
	frame current = 0;                   // the next frame to run
	frame confirmed = no_frame;          // the last frame every player's input is known for
	int rollbacks = 0;                   // rollbacks so far
	int frames_rolled_back = 0;          // frames run again in them
	int stalls = 0;                      // frames the session would not run (too far ahead, or still connecting)
	double round_trip_ms = 0;            // the latest round trip to the peer
	double round_trip_average_ms = 0;    // and over the last round_trip_samples (at most 100 kept)
	double round_trip_max_ms = 0;
	int round_trip_samples = 0;
	int frame_advantage = 0;             // how many frames this peer runs ahead of the other
	uint64_t packets_sent = 0, packets_received = 0;
};

enum class event_kind
{
	connected,          // the handshake is done: the session runs
	interrupted,        // nothing heard from the peer for a while
	resumed,            // heard again
	disconnected,       // nothing heard for too long, or the peer left
	desynchronized,     // the peers' checksums of a confirmed frame differ
	time_sync           // this peer is ahead: the session will wait 'frames' frames, spread out
};

struct event
{
	event_kind kind;
	frame at = no_frame;
	int frames = 0;
	std::string detail;
};

} // namespace netplay

#endif
