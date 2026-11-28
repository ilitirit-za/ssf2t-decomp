/**
 *    Name:        nat_simulation.cpp
 *    Description: NATs on the in-memory network, for tests (netplay/nat_simulation.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/nat_simulation.h"

#include <cstdlib>

namespace netplay
{

namespace
{

std::string host_part(const address &where)
{
	const size_t colon = where.rfind(':');
	return colon == std::string::npos ? where : where.substr(0, colon);
}

int port_part(const address &where)
{
	const size_t colon = where.rfind(':');
	return colon == std::string::npos ? -1 : std::atoi(where.c_str() + colon + 1);
}

} // namespace

const char *nat_type_name(nat_type type)
{
	switch (type)
	{
	case nat_type::full_cone: return "full cone";
	case nat_type::restricted_cone: return "restricted cone";
	case nat_type::port_restricted_cone: return "port-restricted cone";
	case nat_type::symmetric: return "symmetric";
	}
	return "?";
}

class simulated_nat::lan_endpoint final : public transport
{
public:
	lan_endpoint(simulated_nat &nat, address name) : nat(nat), name(std::move(name)) {}
	void send(const address &to, const uint8_t *data, size_t size) override { nat.send_from(name, to, data, size); }
	bool receive(address &from, std::vector<uint8_t> &data) override { return nat.receive_for(name, from, data); }

private:
	simulated_nat &nat;
	address name;
};

simulated_nat::simulated_nat(memory_network &internet, const nat_config &config)
	: internet(internet), config_(config), next_port(config.first_port)
{
}

simulated_nat::~simulated_nat() = default;

std::unique_ptr<transport> simulated_nat::host(const address &lan_address)
{
	inboxes[lan_address];
	return std::make_unique<lan_endpoint>(*this, lan_address);
}

address simulated_nat::mapped(const address &lan_address, const address &destination) const
{
	const auto forwarded = forwards.find(lan_address);
	if (forwarded != forwards.end())
		return public_of(forwarded->second);
	const auto found = lookup.find({ lan_address, config_.type == nat_type::symmetric ? destination : address() });
	return found == lookup.end() ? address() : public_of(found->second);
}

address simulated_nat::forward(uint16_t public_port, const address &lan_address)
{
	mapping &made = mappings_[public_port];
	made.internal = lan_address;
	made.port = public_port;
	made.forwarded = true;
	made.outside = internet.endpoint(public_of(public_port));
	forwards[lan_address] = public_port;
	return public_of(public_port);
}

void simulated_nat::expire()
{
	const time_point now = internet.time();
	for (auto each = mappings_.begin(); each != mappings_.end();)
	{
		if (!each->second.forwarded && now - each->second.used > config_.mapping_timeout)
		{
			lookup.erase({ each->second.internal, each->second.destination });
			each = mappings_.erase(each);
			expired_++;
		}
		else
			++each;
	}
}

simulated_nat::mapping &simulated_nat::mapping_for(const address &internal, const address &destination)
{
	const auto forwarded = forwards.find(internal);
	if (forwarded != forwards.end())
		return mappings_[forwarded->second];
	const address keyed = config_.type == nat_type::symmetric ? destination : address();
	const auto found = lookup.find({ internal, keyed });
	if (found != lookup.end())
		return mappings_[found->second];
	const uint16_t port = next_port++;
	mapping &made = mappings_[port];
	made.internal = internal;
	made.destination = keyed;
	made.port = port;
	made.outside = internet.endpoint(public_of(port));
	lookup[{ internal, keyed }] = port;
	return made;
}

bool simulated_nat::admits(const mapping &each, const address &from) const
{
	if (each.forwarded)
		return true;
	switch (config_.type)
	{
	case nat_type::full_cone:
		return true;
	case nat_type::restricted_cone:
		return each.sent_to_hosts.count(host_part(from)) != 0;
	case nat_type::port_restricted_cone:
	case nat_type::symmetric:
		return each.sent_to.count(from) != 0;
	}
	return false;
}

void simulated_nat::send_from(const address &internal, const address &to, const uint8_t *data, size_t size)
{
	expire();
	// another host on the LAN (or this one): straight there
	const auto neighbour = inboxes.find(to);
	if (neighbour != inboxes.end())
	{
		neighbour->second.emplace_back(internal, std::vector<uint8_t>(data, data + size));
		return;
	}
	const bool hairpinned = host_part(to) == config_.public_host;
	if (hairpinned && !config_.hairpin)
		return;
	mapping &out = mapping_for(internal, to);
	out.sent_to.insert(to);
	out.sent_to_hosts.insert(host_part(to));
	out.used = internet.time();
	if (!hairpinned)
	{
		out.outside->send(to, data, size);
		return;
	}
	// back in through the NAT, as from the sender's mapping: filtered as anything from outside
	const int port = port_part(to);
	const auto target = port > 0 && port < 65536 ? mappings_.find(uint16_t(port)) : mappings_.end();
	if (target == mappings_.end())
		return;
	const address from = public_of(out.port);
	if (!admits(target->second, from))
	{
		filtered_++;
		return;
	}
	inboxes[target->second.internal].emplace_back(from, std::vector<uint8_t>(data, data + size));
}

void simulated_nat::pump()
{
	expire();
	address from;
	std::vector<uint8_t> data;
	for (auto &[port, each] : mappings_)
		while (each.outside->receive(from, data))
		{
			if (admits(each, from))
				inboxes[each.internal].emplace_back(from, data);
			else
				filtered_++;
		}
}

bool simulated_nat::receive_for(const address &internal, address &from, std::vector<uint8_t> &data)
{
	pump();
	auto &inbox = inboxes[internal];
	if (inbox.empty())
		return false;
	from = std::move(inbox.front().first);
	data = std::move(inbox.front().second);
	inbox.pop_front();
	return true;
}

} // namespace netplay
