/**
 *    Name:        game.h
 *    Description: what a session needs of the game: run a frame on given inputs, save and load its state, a
 *                 checksum of it
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    The game must be deterministic: the same state and inputs give the same next state on every peer.
 */
#ifndef NETPLAY_GAME_H
#define NETPLAY_GAME_H

#include "netplay/types.h"

#include <cstdint>
#include <vector>

namespace netplay
{

class game
{
public:
	virtual ~game() = default;

	// Runs one frame on every player's input, settings::input_size bytes each, player 0 first. 'replaying': the frame
	// is run again in a rollback (the game may leave out what only a shown frame needs: drawing, sound)
	virtual void advance(const uint8_t *inputs, bool replaying) = 0;

	// The state as it is now, into 'into' (resized to fit); and a state saved so, put back
	virtual void save(std::vector<uint8_t> &into) = 0;
	virtual void load(const std::vector<uint8_t> &from) = 0;

	// A checksum of the state as it is now, the same on every peer for the same state
	virtual uint64_t checksum() = 0;
};

} // namespace netplay

#endif
