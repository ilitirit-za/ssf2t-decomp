/**
 *    Name:        input_queue.h
 *    Description: one player's inputs by frame: those known (confirmed), and for the frames past them the prediction
 *                 the game ran with, so that a confirmed input that differs from it says where to roll back to
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    The prediction for a frame past the last confirmed one is the last confirmed input (a player mostly holds what
 *    they held), or no input at all before the first.
 */
#ifndef NETPLAY_INPUT_QUEUE_H
#define NETPLAY_INPUT_QUEUE_H

#include "netplay/types.h"

#include <cstdint>
#include <map>
#include <vector>

namespace netplay
{

class input_queue
{
public:
	explicit input_queue(int input_size);

	int input_size() const { return size; }

	// The input for 'at' is known. Frames come in order, but a repeat is fine (ignored) and a gap is refused (false):
	// the confirmed frames are always 0 .. last_confirmed()
	bool confirm(frame at, const uint8_t *input);

	frame last_confirmed() const { return confirmed_up_to; }

	// The input to run 'at' with: the confirmed one, or the prediction (and then recorded as what 'at' ran with)
	const uint8_t *input_for(frame at);

	// Whether 'at' ran on a prediction that a confirmed input since proved wrong: the earliest such frame, or no_frame
	frame first_misprediction() const { return mispredicted; }
	void clear_misprediction() { mispredicted = no_frame; }

	// The confirmed input for 'at' (it must be confirmed)
	const uint8_t *confirmed(frame at) const;

	// Forgets the inputs before 'at' (nothing will roll back that far)
	void forget_before(frame at);

private:
	int size;
	frame confirmed_up_to = no_frame;
	frame mispredicted = no_frame;
	std::map<frame, std::vector<uint8_t>> inputs;      // the confirmed inputs
	std::map<frame, std::vector<uint8_t>> predicted;   // what frames past them ran with
	std::vector<uint8_t> none;
};

} // namespace netplay

#endif
