/**
 *    Name:        nat_simulation.h
 *    Description: NATs on the in-memory network, for tests: hosts on a LAN behind a router with a public address,
 *                 whose outbound datagrams get a mapped source port and whose inbound ones are let in or not by the
 *                 router's kind (full cone, restricted cone, port-restricted cone, symmetric), with mappings that time
 *                 out and hairpinning on demand
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    A simulated_nat sits on a memory_network (the "internet") at a public host ("203.0.113.5"); host(lan_address)
 *    is an endpoint behind it. A datagram from a host to an address outside goes out from the NAT's mapping for it:
 *    - mapping: one public port per host whatever it sends to (endpoint-independent: the cones), or one per host and
 *      destination (symmetric); a new port each time, never reused; a mapping not used outbound for
 *      config::mapping_timeout is gone (inbound traffic does not keep it);
 *    - filtering, of a datagram arriving at a mapping's port: full cone lets in anyone; restricted cone, a host the
 *      mapping has sent to (any port of it); port-restricted cone and symmetric, an address (host and port) it has
 *      sent to;
 *    - between hosts behind the same NAT: to another's LAN address, straight over the LAN; to the NAT's own public
 *      address, through the NAT (hairpinning) when config::hairpin, as from the sender's mapping, filtered as if from
 *      outside; else dropped.
 *    - a forwarded port (forward(): what a router's port mapping, UPnP or NAT-PMP or PCP, makes): a host's datagrams
 *      to anywhere leave from it, it never expires, and it lets in anyone.
 *    The LAN delivers at once; the internet with the memory_network's conditions and clock. Not modelled: port
 *    preservation, port prediction, ICMP, fragmentation.
 */
#ifndef NETPLAY_NAT_SIMULATION_H
#define NETPLAY_NAT_SIMULATION_H

#include "netplay/memory_transport.h"
#include "netplay/transport.h"

#include <deque>
#include <map>
#include <memory>
#include <set>
#include <string>

namespace netplay
{

enum class nat_type
{
	full_cone,               // endpoint-independent mapping and filtering
	restricted_cone,         // endpoint-independent mapping, address-dependent filtering
	port_restricted_cone,    // endpoint-independent mapping, address-and-port-dependent filtering
	symmetric                // a mapping per destination, address-and-port-dependent filtering
};

const char *nat_type_name(nat_type type);

struct nat_config
{
	nat_type type = nat_type::port_restricted_cone;
	std::string public_host = "203.0.113.5";
	std::chrono::milliseconds mapping_timeout{ 30000 };
	bool hairpin = false;
	uint16_t first_port = 40000;
};

class simulated_nat
{
public:
	simulated_nat(memory_network &internet, const nat_config &config);
	~simulated_nat();

	// An endpoint on the LAN behind this NAT ("192.168.1.2:5000")
	std::unique_ptr<transport> host(const address &lan_address);

	const nat_config &config() const { return config_; }
	size_t mappings() const { return mappings_.size(); }
	uint64_t filtered() const { return filtered_; }    // inbound datagrams the filter dropped
	uint64_t expired() const { return expired_; }      // mappings timed out

	// The public address a host's datagrams to 'destination' would leave from now (empty: no mapping yet)
	address mapped(const address &lan_address, const address &destination) const;

	// A port mapping, as a router makes on request: 'public_port' forwarded to 'lan_address' (its public address)
	address forward(uint16_t public_port, const address &lan_address);

private:
	class lan_endpoint;
	struct mapping
	{
		address internal, destination;    // destination: the symmetric NAT's mapping's one (empty for the cones)
		uint16_t port = 0;
		std::unique_ptr<transport> outside;
		std::set<address> sent_to;
		std::set<std::string> sent_to_hosts;
		time_point used{};
		bool forwarded = false;
	};
	using datagram = std::pair<address, std::vector<uint8_t>>;

	void send_from(const address &internal, const address &to, const uint8_t *data, size_t size);
	bool receive_for(const address &internal, address &from, std::vector<uint8_t> &data);
	mapping &mapping_for(const address &internal, const address &destination);
	bool admits(const mapping &each, const address &from) const;
	void expire();
	void pump();
	address public_of(uint16_t port) const { return config_.public_host + ":" + std::to_string(port); }

	memory_network &internet;
	nat_config config_;
	uint16_t next_port;
	std::map<uint16_t, mapping> mappings_;                       // by public port
	std::map<std::pair<address, address>, uint16_t> lookup;      // (internal, destination or "") -> port
	std::map<address, uint16_t> forwards;                        // internal -> its forwarded public port
	std::map<address, std::deque<datagram>> inboxes;            // by LAN address
	uint64_t filtered_ = 0, expired_ = 0;
};

} // namespace netplay

#endif
