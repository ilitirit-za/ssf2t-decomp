/**
 *    Name:        spectator.h
 *    Description: the spectator's engine: the game run from the players' confirmed inputs alone, a buffer behind
 *                 them, never predicting; their checksums compared with its own
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    The room feeds it (feed(): every player's input for frames in order; feed_checksum(): the players' checksum of a
 *    frame); advance() runs a frame once config::buffer frames are waiting (so a late datagram does not stall the
 *    picture), and two a call while more than twice that wait (catching up); with none waiting it stalls. finish()
 *    says the match's last frame: the frames up to it play out, then finished(). The state after each frame that is a
 *    multiple of settings::checksum_interval is checked against the players' (a desynchronized event when it
 *    differs). The game must be at the match's first frame's state when the spectator starts (the port loads it, as
 *    the players do); joining a match under way is not possible (a state transfer would be needed).
 */
#ifndef NETPLAY_SPECTATOR_H
#define NETPLAY_SPECTATOR_H

#include "netplay/session.h"

#include <map>

namespace netplay
{

struct spectator_config
{
	int buffer = 15;    // frames behind the players' confirmed frames the picture runs (a quarter of a second)
};

class spectator_session final : public session
{
public:
	spectator_session(const settings &setup, game &played, spectator_config config = {});

	void poll(time_point) override {}
	// The input is ignored: the frame runs on the players' inputs, when they are in
	advance_result advance(const uint8_t *ignored) override;
	std::vector<event> take_events() override;
	statistics stats() const override;
	uint32_t options() const override { return setup.options; }
	void leave() override { gone = true; }

	// Every player's inputs for 'count' frames from 'first' (players x input_size bytes each); frames already fed are
	// ignored, a gap refused (false)
	bool feed(frame first, const uint8_t *inputs, size_t count);
	void feed_checksum(frame at, uint64_t value);
	// The match's last frame is 'last' (it ends after it)
	void finish(frame last);

	frame received() const { return fed_up_to; }
	bool finished() const { return final_frame != no_frame && current > final_frame; }
	bool desynchronized() const { return desync; }

private:
	void run_one();

	settings setup;
	game &played;
	spectator_config config;
	size_t frame_bytes;
	std::map<frame, std::vector<uint8_t>> waiting;    // inputs fed, not yet run
	std::map<frame, uint64_t> theirs, mine;           // checksums, until compared
	frame current = 0, fed_up_to = no_frame, final_frame = no_frame;
	bool started = false, gone = false, desync = false;
	statistics counters;
	std::vector<event> events;
};

} // namespace netplay

#endif
