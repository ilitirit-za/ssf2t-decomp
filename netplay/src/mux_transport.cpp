/**
 *    Name:        mux_transport.cpp
 *    Description: one socket for the session, the room and STUN (netplay/mux_transport.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    07-12-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/mux_transport.h"

#include "netplay/room_protocol.h"
#include "netplay/stun.h"

namespace netplay
{

mux_transport::mux_transport(transport &inner, size_t queue_limit) : inner(inner), queue_limit(queue_limit) {}

mux_transport::channel mux_transport::classify(std::span<const uint8_t> datagram)
{
	if (rooms::is_room(datagram))
		return channel::room;
	if (stun::is_stun(datagram))
		return channel::stun;
	return channel::session;
}

void mux_transport::flush(channel which)
{
	pump();
	(which == channel::session ? session_queue : which == channel::room ? room_queue : stun_queue).clear();
}

void mux_transport::pump()
{
	address from;
	std::vector<uint8_t> data;
	while (inner.receive(from, data))
	{
		const channel kind = classify(data);
		queue &into = kind == channel::room ? room_queue : kind == channel::stun ? stun_queue : session_queue;
		if (into.size() >= queue_limit)
			into.pop_front();
		into.emplace_back(std::move(from), std::move(data));
		from.clear();
		data.clear();
	}
}

bool mux_transport::side::receive(address &from, std::vector<uint8_t> &data)
{
	owner.pump();
	if (mine.empty())
		return false;
	from = std::move(mine.front().first);
	data = std::move(mine.front().second);
	mine.pop_front();
	return true;
}

} // namespace netplay
