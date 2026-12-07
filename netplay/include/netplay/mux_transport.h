/**
 *    Name:        mux_transport.h
 *    Description: one socket for three users: the room's datagrams (the room magic, "S2NR"), STUN's (the magic
 *                 cookie 0x2112A442) and the session's (everything else), so all use the same port, and so the same
 *                 NAT mapping and router port mapping
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 *    Any side's receive reads everything that has arrived on the inner transport and queues each datagram for the
 *    side it is for (at most queue_limit each: beyond, the oldest go). Sends go straight through. flush() drops what
 *    is queued for a side (a new match's session starts with nothing of an earlier one's).
 */
#ifndef NETPLAY_MUX_TRANSPORT_H
#define NETPLAY_MUX_TRANSPORT_H

#include "netplay/transport.h"

#include <deque>
#include <span>
#include <utility>

namespace netplay
{

class mux_transport
{
public:
	explicit mux_transport(transport &inner, size_t queue_limit = 512);

	transport &session() { return session_side; }
	transport &room() { return room_side; }
	transport &stun() { return stun_side; }

	enum class channel { session, room, stun };
	static channel classify(std::span<const uint8_t> datagram);
	void flush(channel which);

private:
	using queue = std::deque<std::pair<address, std::vector<uint8_t>>>;
	class side final : public transport
	{
	public:
		side(mux_transport &owner, queue &mine) : owner(owner), mine(mine) {}
		void send(const address &to, const uint8_t *data, size_t size) override { owner.inner.send(to, data, size); }
		bool receive(address &from, std::vector<uint8_t> &data) override;

	private:
		mux_transport &owner;
		queue &mine;
	};
	void pump();

	transport &inner;
	size_t queue_limit;
	queue session_queue, room_queue, stun_queue;
	side session_side{ *this, session_queue }, room_side{ *this, room_queue }, stun_side{ *this, stun_queue };
};

} // namespace netplay

#endif
