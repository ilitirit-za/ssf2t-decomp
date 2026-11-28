/**
 *    Name:        input_queue.cpp
 *    Description: one player's inputs by frame (netplay/input_queue.h)
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/input_queue.h"

#include <cstring>

namespace netplay
{

input_queue::input_queue(int input_size) : size(input_size), none(size_t(input_size), 0)
{
}

bool input_queue::confirm(frame at, const uint8_t *input)
{
	if (at <= confirmed_up_to)
		return true;    // (a repeat: the peer sends what it has not seen acknowledged again)
	if (at != confirmed_up_to + 1)
		return false;
	inputs[at].assign(input, input + size);
	confirmed_up_to = at;
	const auto guess = predicted.find(at);
	if (guess != predicted.end())
	{
		if (std::memcmp(guess->second.data(), input, size_t(size)) != 0 && (mispredicted == no_frame || at < mispredicted))
			mispredicted = at;
		predicted.erase(guess);
	}
	return true;
}

const uint8_t *input_queue::input_for(frame at)
{
	const auto known = inputs.find(at);
	if (known != inputs.end())
		return known->second.data();
	// the prediction: the last confirmed input, or none
	const std::vector<uint8_t> &guess = confirmed_up_to == no_frame ? none : inputs[confirmed_up_to];
	std::vector<uint8_t> &used = predicted[at];
	used = guess;
	return used.data();
}

const uint8_t *input_queue::confirmed(frame at) const
{
	const auto known = inputs.find(at);
	return known != inputs.end() ? known->second.data() : nullptr;
}

void input_queue::forget_before(frame at)
{
	// (the last confirmed input stays: it is the prediction)
	const frame keep = at < confirmed_up_to ? at : confirmed_up_to;
	inputs.erase(inputs.begin(), inputs.lower_bound(keep));
	predicted.erase(predicted.begin(), predicted.lower_bound(at));
}

} // namespace netplay
