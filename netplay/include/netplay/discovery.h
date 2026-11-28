/**
 *    Name:        discovery.h
 *    Description: this machine's addresses for a room, without a server of our own: the router's port mapping
 *                 first (PCP, NAT-PMP, UPnP-IGD), public STUN servers when there is none, and the LAN's addresses
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    Polled like the room, before it starts (a second or two at most; less when the router maps the port):
 *        discovery find(mux, socket.get(), config);
 *        while (!find.done()) find.poll(clock::now());
 *        find.result().candidates    // for room::host (the invite) or room::join
 *    The port mapping runs on a thread of its own (async_port_mapping), renewed while the discovery lives and deleted
 *    when it goes: keep it as long as the room. STUN goes over the game's socket (mux.stun()), only when the port is
 *    not mapped, and only if config::stun: it tells a third party (the STUN server's operator) this machine's address.
 *    Its server names are resolved on a thread too (DNS may block).
 */
#ifndef NETPLAY_DISCOVERY_H
#define NETPLAY_DISCOVERY_H

#include "netplay/mux_transport.h"
#include "netplay/port_mapping.h"
#include "netplay/room_protocol.h"
#include "netplay/stun.h"
#include "netplay/udp_transport.h"

#include <future>
#include <memory>
#include <string>
#include <vector>

namespace netplay
{

struct discovery_config
{
	bool port_mapping = true;
	bool stun = true;
	bool lan = true;
	std::vector<std::string> stun_servers = { "stun.l.google.com:19302", "stun.cloudflare.com:3478" };
	port_mapping_config mapping;           // (internal_port: the socket's, when 0)
	stun::client_config stun_config;
	std::vector<address> extra;            // given by hand (a known public address, a test's loopback)
};

struct discovery_result
{
	std::vector<address> candidates;       // the public ones first (the mapping's, STUN's), then the LAN's
	rooms::nat_kind nat = rooms::nat_kind::unknown;
	port_mapping_result mapping;
	address stun_mapped;
	stun::mapping_behaviour behaviour = stun::mapping_behaviour::unknown;
	std::vector<std::string> notes;        // what was tried and what came of it, for the log
};

class discovery
{
public:
	discovery(mux_transport &mux, udp_transport *socket, discovery_config config);
	~discovery();

	void poll(time_point now);
	bool done() const { return finished; }
	// What it is doing now (for a progress line): asking the router, asking STUN (or resolving its servers), done
	enum class stage { mapping, stun, done };
	stage now_doing() const
	{
		return state == phase::mapping ? stage::mapping : state == phase::done ? stage::done : stage::stun;
	}
	const discovery_result &result() const { return result_; }

private:
	void finish();

	mux_transport &mux;
	udp_transport *socket;
	discovery_config config;
	std::unique_ptr<async_port_mapping> mapping;
	std::future<std::vector<address>> resolving;
	std::unique_ptr<stun::client> stun_client;
	discovery_result result_;
	enum class phase { mapping, resolving, stun, done } state = phase::mapping;
	bool finished = false;
};

} // namespace netplay

#endif
