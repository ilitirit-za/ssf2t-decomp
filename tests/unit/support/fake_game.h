/**
 *    Name:        fake_game.h
 *    Description: a small deterministic game for the netplay tests: its state the frame and a running hash of every
 *                 input it ran on, a log of its checksum after each frame (overwritten when a frame runs again), and
 *                 faults to switch on: a state that loads wrong, a frame that runs differently on one peer
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#ifndef TESTS_FAKE_GAME_H
#define TESTS_FAKE_GAME_H

#include "netplay/game.h"

#include <cstring>
#include <map>

struct fake_game final : netplay::game
{
	struct state_t
	{
		int32_t frame = 0;
		uint64_t hash = 0xCBF29CE484222325ull;
	} state;
	int players = 2, input_size = 2;
	std::map<int32_t, uint64_t> log;     // the checksum after each frame, as last run
	int32_t diverge_from = -1;           // from this frame on, every run differs (a nondeterministic peer)
	bool broken_load = false;            // load leaves the state as it is
	int replays = 0;

	fake_game(int players = 2, int input_size = 2) : players(players), input_size(input_size) {}

	void advance(const uint8_t *inputs, bool replaying) override
	{
		for (int index = 0; index < players * input_size; index++)
			state.hash = (state.hash ^ inputs[index]) * 0x100000001B3ull;
		state.hash = (state.hash ^ uint64_t(state.frame)) * 0x100000001B3ull;
		if (diverge_from >= 0 && state.frame >= diverge_from)
			state.hash ^= 0x5A5A;
		log[state.frame] = state.hash;
		state.frame++;
		replays += replaying ? 1 : 0;
	}
	void save(std::vector<uint8_t> &into) override
	{
		into.resize(sizeof(state));
		std::memcpy(into.data(), &state, sizeof(state));
	}
	void load(const std::vector<uint8_t> &from) override
	{
		if (!broken_load)
			std::memcpy(&state, from.data(), sizeof(state));
	}
	uint64_t checksum() override { return state.hash; }
};

#endif
