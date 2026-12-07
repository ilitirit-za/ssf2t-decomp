/**
 *    Name:        netplay_game.h
 *    Description: the game as the netplay library sees it (netplay::game): a frame run on the two players' inputs, its
 *                 state saved and loaded (game/state.h), its checksum the state hash the checkers compare
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    A player's input is their controls' word (cps2/pads.h), two bytes, low first. The board is set up as for any run
 *    (the ROM set, cps2_reset, the sequencer attached, game_runner_start) before the first frame. before_frame is the
 *    port's own deterministic work at a frame's start (the settings it writes into the work RAM: the same on every
 *    peer, from the game's state alone: it may change the frame's inputs too, the joins a mode presses for the players);
 *    a frame run again in a rollback runs it again. What the port keeps of its own between frames is port_state, saved
 *    and loaded with the game.
 */
#ifndef GAME_NETPLAY_GAME_H
#define GAME_NETPLAY_GAME_H

#include "game/runner.h"
#include "netplay/game.h"

#include <cstdint>
#include <functional>
#include <map>

class ssf2t_netplay_game final : public netplay::game
{
public:
	void advance(const uint8_t *inputs, bool replaying) override;
	void save(std::vector<uint8_t> &into) override;
	void load(const std::vector<uint8_t> &from) override;
	uint64_t checksum() override;

	// The port's own work at a frame's start, on the board's inputs the frame runs with: it may write the work RAM and
	// change the inputs, from the game's state alone (the same on every peer, and again in a rollback)
	std::function<void(game_inputs &)> before_frame;
	// The port's own state beside the game's (what its rules keep from frame to frame): saved and loaded with the
	// game's, so that a rollback finds it as the frame had it, and in the checksum
	void *port_state = nullptr;
	size_t port_state_size = 0;

	// A recording of the frames (a replay's): every frame's inputs as last run, players x input_size bytes at the frame's
	// place (a frame run again in a rollback writes its inputs again, so what is kept of the confirmed frames is final),
	// and the board's state hash after every frame that is a multiple of replay_hash_interval. Kept when set
	std::vector<uint8_t> *input_log = nullptr;
	std::map<int32_t, uint64_t> *hash_log = nullptr;
	static constexpr int32_t replay_hash_interval = 60;

	// (a test aid) the checksum after each frame as last run, kept when asked
	bool keep_log = false;
	std::map<int32_t, uint64_t> log;
	int32_t frame = 0;    // the next frame, by the session's count

	static constexpr int input_size = 2;
};

#endif
