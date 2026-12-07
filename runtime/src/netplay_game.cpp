/**
 *    Name:        netplay_game.cpp
 *    Description: the game as the netplay library sees it (game/netplay_game.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "game/netplay_game.h"

#include "cps2/machine.h"
#include "cps2/pads.h"
#include "game/runner.h"
#include "game/state.h"

#include <cstring>

void ssf2t_netplay_game::advance(const uint8_t *inputs, bool)
{
	const uint16_t pads[2] = { uint16_t(inputs[0] | inputs[1] << 8), uint16_t(inputs[2] | inputs[3] << 8) };
	game_inputs board;
	cps2_inputs_from_pads(pads, &board.in0, &board.in1, &board.in2);
	if (input_log && frame >= 0)
	{
		const size_t at = size_t(frame) * 2u * input_size;
		if (input_log->size() < at + 2u * input_size)
			input_log->resize(at + 2u * input_size);
		std::memcpy(input_log->data() + at, inputs, 2u * input_size);
	}
	if (before_frame)
		before_frame(board);
	game_runner_frame(&board);
	if (hash_log && frame >= 0 && frame % replay_hash_interval == 0)
		(*hash_log)[frame] = cps2_state_hash();
	if (keep_log)
		log[frame] = checksum();
	frame++;
}

// (the game's state, then the port's, then the frame counter)
void ssf2t_netplay_game::save(std::vector<uint8_t> &into)
{
	const size_t game_size = game_state_save(nullptr, 0);
	into.resize(game_size + port_state_size + sizeof(frame));
	game_state_save(into.data(), game_size);
	if (port_state_size)
		std::memcpy(into.data() + game_size, port_state, port_state_size);
	std::memcpy(into.data() + into.size() - sizeof(frame), &frame, sizeof(frame));
}

void ssf2t_netplay_game::load(const std::vector<uint8_t> &from)
{
	game_state_load(from.data());
	if (port_state_size)
		std::memcpy(port_state, from.data() + from.size() - sizeof(frame) - port_state_size, port_state_size);
	std::memcpy(&frame, from.data() + from.size() - sizeof(frame), sizeof(frame));
}

uint64_t ssf2t_netplay_game::checksum()
{
	uint64_t hash = cps2_state_hash();
	const uint8_t *bytes = static_cast<const uint8_t *>(port_state);

	for (size_t at = 0; at < port_state_size; at++)
		hash = (hash ^ bytes[at]) * 0x100000001B3ull;    // (FNV-1a over the port's bytes)
	return hash;
}
