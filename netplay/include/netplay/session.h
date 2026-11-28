/**
 *    Name:        session.h
 *    Description: the netplay engine as the port uses it, whichever engine it is: each frame the local player's input
 *                 in, and the game run (and, after a misprediction, run again from a saved state) through its
 *                 netplay::game
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    A port's frame:
 *        session->poll(now);                          // the network: inputs, acknowledgements, timing
 *        for (event e : session->take_events()) ...   // connected, interrupted, desynchronized ...
 *        if (session->advance(local_input) == advance_result::ran) show the frame
 *    advance runs the game's frames itself: any it must run again first (a rollback), then this one; it does nothing
 *    (stalled) while the session connects, while the peer is too far behind, or to let a peer that is behind catch up.
 *    make_session (below) chooses the engine: this library's rollback engine, a test of the game's determinism, or
 *    another library's behind the same interface.
 */
#ifndef NETPLAY_SESSION_H
#define NETPLAY_SESSION_H

#include "netplay/game.h"
#include "netplay/transport.h"
#include "netplay/types.h"

#include <memory>
#include <vector>

namespace netplay
{

// A match's frames as they become final, for spectators: every player's input for each frame from 'first' (players
// x input_size bytes a frame, player 0 first), and the checksums of the state after some of them
struct confirmed_frames
{
	frame first = no_frame;
	std::vector<uint8_t> inputs;
	std::vector<std::pair<frame, uint64_t>> checksums;
};

enum class advance_result
{
	ran,        // the frame ran (after any rollback): the game's state is the new frame's
	stalled     // nothing ran this time: connecting, waiting for the peer, or slowing down to stay in step
};

class session
{
public:
	virtual ~session() = default;

	// Sends and receives what is due at 'now'
	virtual void poll(time_point now) = 0;

	// The local player's input for the frame (settings::input_size bytes): runs the game a frame when it can
	virtual advance_result advance(const uint8_t *local_input) = 0;

	// What happened since the last call
	virtual std::vector<event> take_events() = 0;

	virtual statistics stats() const = 0;

	// The game's options for the session, once connected: player 0's settings::options (the host's)
	virtual uint32_t options() const = 0;

	// Leaves the session, telling the peer
	virtual void leave() = 0;

	// The peer's attachment (attachment.h), once all of it has come; nullptr before, or when the engine has none
	virtual const std::vector<uint8_t> *peer_attachment() const { return nullptr; }

	// The frames confirmed (and checksums made final) since the last call, appended to 'into' (its 'first' set when it
	// was empty): false when there are none, or the engine does not say
	virtual bool take_confirmed(confirmed_frames &into)
	{
		(void)into;
		return false;
	}
};

enum class engine
{
	rollback,     // this library's: one against one over a transport, with prediction and rollback
	sync_test,    // no network: every frame rolled back and run again, the checksums compared (a determinism test)
	local         // no network, no rollback: advance takes every player's input, player 0 first (the same port code offline)
};

// A peer of the rollback engine: where it is. 'where' alone is a direct join (or, empty, a host that waits for
// whoever connects); with 'candidates' too (a room's match: where the peer's probes answered from, the address the
// room's host saw it at, the peer's own ones), the handshake's requests go to every one of them at once, and the
// session settles on the first address the peer's handshake comes from (each side's requests open its NAT to the
// other's: simultaneous hole punching)
struct peer
{
	address where;
	std::vector<address> candidates;
};

// A session of the engine chosen; for the rollback engine, 'remote' is the other player's peer
std::unique_ptr<session> make_session(engine kind, const settings &setup, game &played, transport *network,
	const peer &remote);

} // namespace netplay

#endif
