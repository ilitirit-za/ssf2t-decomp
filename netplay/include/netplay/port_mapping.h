/**
 *    Name:        port_mapping.h
 *    Description: asking the home router to forward the game's UDP port: PCP and NAT-PMP (UDP to the gateway, port
 *                 5351) and UPnP-IGD (SSDP discovery, the device's description over HTTP, SOAP AddPortMapping /
 *                 GetExternalIPAddress / DeletePortMapping), with the external address it gives; renewed before it
 *                 expires and deleted when done
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    A mapped port is reachable from anyone outside: a host whose router maps it can be joined from any NAT, and a
 *    member whose router maps it can play anyone. port_mapper::map() is blocking and tries everything at once: a PCP
 *    MAP request and NAT-PMP's (both to the gateway) and SSDP's M-SEARCH (to 239.255.255.250:1900) go out together,
 *    retried at 0, 250 and 600 ms; the first PCP or NAT-PMP success wins; failing both, the first IGD that answered
 *    SSDP is asked over HTTP (each step at most config::http_timeout). A router with none of these costs
 *    config::discovery_timeout (1 s); one whose IGD answers SSDP but not HTTP, about 2 s more at worst.
 *    The external port asked for is config::external_port (the internal one when 0); a router that gives another (or,
 *    for UPnP, refuses a taken one: the next few are tried) says which. async_port_mapping runs it on a thread of its
 *    own, renews at half the lifetime, and deletes the mapping when destroyed (or release()).
 */
#ifndef NETPLAY_PORT_MAPPING_H
#define NETPLAY_PORT_MAPPING_H

#include "netplay/transport.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

namespace netplay
{

constexpr uint16_t default_game_port = 47744;    // the port tried first: the same mapping from one session to the next

enum class mapping_protocol
{
	none,
	pcp,
	nat_pmp,
	upnp
};

const char *mapping_protocol_name(mapping_protocol protocol);

struct port_mapping_config
{
	uint16_t internal_port = 0;                  // the game's socket's
	uint16_t external_port = 0;                  // asked for (0: the internal port)
	std::string gateway;                         // the router (empty: the default gateway)
	uint16_t gateway_port = 5351;                // PCP and NAT-PMP's
	std::string internal_client;                 // this machine's address toward the router (empty: found)
	address ssdp = "239.255.255.250:1900";       // where M-SEARCH goes (a test's fake IGD: its own address)
	uint32_t lifetime_seconds = 3600;            // asked for; the router may give less
	std::chrono::milliseconds discovery_timeout{ 1000 };    // PCP, NAT-PMP and SSDP together
	std::chrono::milliseconds http_timeout{ 1000 };         // each UPnP HTTP request
	bool pcp = true, nat_pmp = true, upnp = true;
	std::string description = "ssf2t netplay";
};

struct port_mapping_result
{
	bool mapped = false;
	mapping_protocol protocol = mapping_protocol::none;
	address external;                 // "a.b.c.d:port" (the external IP may be empty if the router did not say)
	uint16_t external_port = 0;
	uint32_t lifetime_seconds = 0;    // 0 with UPnP: until deleted
	std::string problem;              // why not (each protocol's reason), when not mapped
	// (what deleting and renewing need)
	std::string control_url, service_type;
	uint8_t pcp_nonce[12] = {};
};

class port_mapper
{
public:
	explicit port_mapper(port_mapping_config config);

	// Maps (blocking: see above)
	port_mapping_result map();
	// The same mapping again (before it expires): by the protocol that made it
	port_mapping_result renew(const port_mapping_result &held);
	// Deleted (blocking, at most about a second)
	bool unmap(const port_mapping_result &held);

	const port_mapping_config &config() const { return config_; }

private:
	port_mapping_result upnp_map(const std::string &location, std::string &problem);
	port_mapping_config config_;
};

// The mapping on a thread of its own: map at once, renew at half the lifetime, delete when destroyed
class async_port_mapping
{
public:
	explicit async_port_mapping(port_mapping_config config);
	~async_port_mapping();

	bool done() const { return finished.load(); }
	port_mapping_result result() const;
	// Deleted now (blocking), the thread stopped
	void release();

private:
	void run();

	port_mapper mapper;
	mutable std::mutex lock;
	std::condition_variable wake;
	bool stopping = false;
	std::atomic<bool> finished{ false };
	port_mapping_result held;
	std::thread worker;
};

// (for the tests) the parts of UPnP that are text: an SSDP reply's LOCATION, a device description's WAN connection
// service (its type and absolute control URL), a SOAP reply's value or error code
std::string ssdp_location(const std::string &reply);
bool find_wan_service(const std::string &description, const std::string &location, std::string &service_type,
	std::string &control_url);
std::string xml_value(const std::string &xml, const std::string &tag);

} // namespace netplay

#endif
