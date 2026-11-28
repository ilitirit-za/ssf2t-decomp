/**
 *    Name:        discovery.cpp
 *    Description: this machine's addresses for a room (netplay/discovery.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/discovery.h"

#include "netplay/endpoint.h"
#include "netplay/sockets.h"

#include <algorithm>

namespace netplay
{

namespace
{

void add_unique(std::vector<address> &list, const address &each)
{
	if (!each.empty() && std::find(list.begin(), list.end(), each) == list.end())
		list.push_back(each);
}

} // namespace

discovery::discovery(mux_transport &mux, udp_transport *socket, discovery_config given)
	: mux(mux), socket(socket), config(std::move(given))
{
	if (!config.mapping.internal_port && socket)
		config.mapping.internal_port = socket->port();
	if (config.port_mapping && config.mapping.internal_port)
		mapping = std::make_unique<async_port_mapping>(config.mapping);
	else
	{
		result_.notes.push_back("port mapping: off");
		state = phase::resolving;
	}
}

discovery::~discovery()
{
	if (resolving.valid())
		resolving.wait();
}

void discovery::poll(time_point now)
{
	if (finished)
		return;
	if (state == phase::mapping)
	{
		if (!mapping->done())
			return;
		result_.mapping = mapping->result();
		if (result_.mapping.mapped)
		{
			result_.notes.push_back(std::string("port mapping: ") + mapping_protocol_name(result_.mapping.protocol)
				+ " mapped external port " + std::to_string(result_.mapping.external_port)
				+ (result_.mapping.external.empty() ? "" : " (" + result_.mapping.external + ")"));
			finish();
			return;
		}
		result_.notes.push_back("port mapping: none (" + result_.mapping.problem + ")");
		state = phase::resolving;
	}
	if (state == phase::resolving)
	{
		if (!config.stun || config.stun_servers.empty())
		{
			result_.notes.push_back("STUN: off");
			finish();
			return;
		}
		if (!resolving.valid())
		{
			const std::vector<std::string> names = config.stun_servers;
			resolving = std::async(std::launch::async, [names] {
				std::vector<address> found;
				for (const std::string &each : names)
				{
					// (numbers need no lookup; a name, its first IPv4 address, else its first)
					if (parse_endpoint(each))
					{
						found.push_back(each);
						continue;
					}
					const std::vector<address> numbers = net::resolve(each);
					if (!numbers.empty())
						found.push_back(numbers.front());
				}
				return found;
			});
		}
		if (resolving.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
			return;
		const std::vector<address> servers = resolving.get();
		if (servers.empty())
		{
			result_.notes.push_back("STUN: no server name resolved");
			finish();
			return;
		}
		stun_client = std::make_unique<stun::client>(mux.stun(), servers, config.stun_config);
		state = phase::stun;
	}
	if (state == phase::stun)
	{
		stun_client->poll(now);
		if (!stun_client->done())
			return;
		result_.stun_mapped = stun_client->mapped();
		result_.behaviour = stun_client->behaviour();
		std::string seen;
		for (const auto &[server, mapped] : stun_client->answers())
			seen += " " + server + "=" + (mapped.empty() ? "-" : mapped);
		result_.notes.push_back("STUN:" + seen + ", mapping " + stun::mapping_behaviour_name(result_.behaviour));
		finish();
	}
}

void discovery::finish()
{
	state = phase::done;
	finished = true;
	std::vector<address> lan;
	if (config.lan && socket)
		for (const char *toward : { "8.8.8.8:53", "[2001:4860:4860::8888]:53" })
			for (const address &each : socket->local_candidates(toward))
				add_unique(lan, each);
	std::vector<address> &list = result_.candidates;
	for (const address &each : config.extra)
		add_unique(list, each);
	if (result_.mapping.mapped)
	{
		result_.nat = rooms::nat_kind::mapped;
		if (!result_.mapping.external.empty())
			add_unique(list, result_.mapping.external);
	}
	if (!result_.stun_mapped.empty())
	{
		add_unique(list, result_.stun_mapped);
		if (std::find(lan.begin(), lan.end(), result_.stun_mapped) != lan.end())
			result_.nat = rooms::nat_kind::open;
		else if (result_.behaviour == stun::mapping_behaviour::endpoint_independent)
			result_.nat = rooms::nat_kind::cone;
		else if (result_.behaviour == stun::mapping_behaviour::endpoint_dependent)
			result_.nat = rooms::nat_kind::symmetric;
	}
	for (const address &each : lan)
		add_unique(list, each);
}

} // namespace netplay
