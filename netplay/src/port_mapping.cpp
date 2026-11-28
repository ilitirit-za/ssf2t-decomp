/**
 *    Name:        port_mapping.cpp
 *    Description: PCP, NAT-PMP and UPnP-IGD port mapping (netplay/port_mapping.h)
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 *    PCP is RFC 6887 (a MAP request, version 2), NAT-PMP RFC 6886 (version 0: the external address and a UDP
 *    mapping), both big-endian on the wire. UPnP is the IGD's WANIPConnection (or WANPPPConnection) service, versions
 *    1 and 2, found by SSDP; HTTP/1.1 with "Connection: close", chunked replies understood.
 */
#include "netplay/port_mapping.h"

#include "netplay/endpoint.h"
#include "netplay/siphash.h"
#include "netplay/sockets.h"

#include <cctype>
#include <cstdio>
#include <cstring>

namespace netplay
{

namespace
{

using std::chrono::milliseconds;
using steady = std::chrono::steady_clock;

void put16(uint8_t *at, uint16_t value)
{
	at[0] = uint8_t(value >> 8);
	at[1] = uint8_t(value);
}
void put32(uint8_t *at, uint32_t value)
{
	put16(at, uint16_t(value >> 16));
	put16(at + 2, uint16_t(value));
}
uint16_t get16(const uint8_t *at) { return uint16_t(at[0] << 8 | at[1]); }
uint32_t get32(const uint8_t *at) { return uint32_t(get16(at)) << 16 | get16(at + 2); }

std::string lower(std::string text)
{
	for (char &each : text)
		each = char(std::tolower(static_cast<unsigned char>(each)));
	return text;
}

// ---- PCP and NAT-PMP ----

std::vector<uint8_t> pcp_request(const std::string &client_ip, const uint8_t nonce[12], uint16_t internal_port,
	uint16_t external_port, uint32_t lifetime)
{
	std::vector<uint8_t> out(60, 0);
	out[0] = 2;
	out[1] = 1;    // MAP
	put32(&out[4], lifetime);
	// the client's address, IPv4-mapped
	out[18] = out[19] = 0xFF;
	if (const auto parsed = parse_ip(client_ip); parsed && !parsed->v6)
		std::memcpy(&out[20], parsed->ip.data(), 4);
	std::memcpy(&out[24], nonce, 12);
	out[36] = 17;    // UDP
	put16(&out[40], internal_port);
	put16(&out[42], external_port);
	out[54] = out[55] = 0xFF;    // (no external address preferred: ::ffff:0.0.0.0)
	return out;
}

std::vector<uint8_t> nat_pmp_map_request(uint16_t internal_port, uint16_t external_port, uint32_t lifetime)
{
	std::vector<uint8_t> out(12, 0);
	out[1] = 1;    // map UDP
	put16(&out[4], internal_port);
	put16(&out[6], external_port);
	put32(&out[8], lifetime);
	return out;
}

const char *pcp_result_text(uint8_t code)
{
	switch (code)
	{
	case 1: return "unsupported version";
	case 2: return "not authorized";
	case 3: return "malformed request";
	case 4: return "unsupported opcode";
	case 7: return "network failure";
	case 8: return "no resources";
	case 9: return "unsupported protocol";
	case 11: return "cannot provide the external port";
	default: return "refused";
	}
}

// One round of PCP and/or NAT-PMP (and SSDP's search, for map): requests out at 0, 250 and 600 ms until answered or
// the deadline
struct round_outcome
{
	bool pcp_done = false, pcp_ok = false;
	bool pmp_done = false, pmp_ok = false;
	bool pmp_address_known = false;
	std::string pcp_problem, pmp_problem;
	uint16_t pcp_port = 0, pmp_port = 0;
	uint32_t pcp_lifetime = 0, pmp_lifetime = 0;
	std::string pcp_ip, pmp_ip;
	std::string location;    // an IGD's, from SSDP
};

std::string ssdp_search(const address &to, const char *target)
{
	return std::string("M-SEARCH * HTTP/1.1\r\nHOST: ") + to + "\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\nST: " + target
		+ "\r\n\r\n";
}

round_outcome pmp_round(const port_mapping_config &config, const std::string &gateway, const std::string &client_ip,
	uint16_t external_port, uint32_t lifetime, const uint8_t nonce[12], bool pcp, bool pmp, bool ssdp,
	milliseconds timeout)
{
	round_outcome got;
	got.pcp_done = !pcp;
	got.pmp_done = !pmp;
	auto socket = net::udp_socket::open();
	if (!socket)
	{
		got.pcp_problem = got.pmp_problem = "no UDP socket";
		got.pcp_done = got.pmp_done = true;
		return got;
	}
	const address router = gateway + ":" + std::to_string(config.gateway_port);
	const auto start = steady::now(), deadline = start + timeout;
	const milliseconds sends[] = { milliseconds(0), milliseconds(250), milliseconds(600) };
	size_t next_send = 0;
	steady::time_point location_at{};
	for (;;)
	{
		const auto now = steady::now();
		const bool mapped = got.pcp_ok || (got.pmp_ok && (got.pmp_address_known || now - start > milliseconds(800)));
		const bool all_done = got.pcp_done && got.pmp_done;
		if (mapped || now >= deadline)
			break;
		if (all_done && (!ssdp || !got.location.empty()))
			break;
		// (an IGD found: a little longer for PCP or NAT-PMP, then on to UPnP)
		if (!got.location.empty() && now - location_at > milliseconds(300) && !got.pmp_ok)
			break;
		if (next_send < 3 && now - start >= sends[next_send])
		{
			if (!gateway.empty())
			{
				if (!got.pcp_done)
				{
					const auto request = pcp_request(client_ip, nonce, config.internal_port, external_port, lifetime);
					socket->send_to(router, request.data(), request.size());
				}
				if (!got.pmp_done || (got.pmp_ok && !got.pmp_address_known))
				{
					const uint8_t ask_address[2] = { 0, 0 };
					socket->send_to(router, ask_address, sizeof(ask_address));
					if (!got.pmp_done)
					{
						const auto request = nat_pmp_map_request(config.internal_port, external_port, lifetime);
						socket->send_to(router, request.data(), request.size());
					}
				}
			}
			if (ssdp && got.location.empty())
				for (const char *target : { "urn:schemas-upnp-org:device:InternetGatewayDevice:1",
						 "urn:schemas-upnp-org:service:WANIPConnection:1",
						 "urn:schemas-upnp-org:service:WANPPPConnection:1" })
					socket->send_to(config.ssdp, ssdp_search(config.ssdp, target));
			next_send++;
		}
		auto until = deadline;
		if (next_send < 3)
			until = std::min(until, start + sends[next_send]);
		address from;
		std::vector<uint8_t> data;
		const auto wait = std::chrono::duration_cast<milliseconds>(until - steady::now());
		if (!socket->receive(from, data, std::max(wait, milliseconds(1))))
			continue;
		if (data.size() >= 5 && std::memcmp(data.data(), "HTTP/", 5) == 0)
		{
			const std::string reply(data.begin(), data.end());
			const std::string location = ssdp_location(reply);
			if (ssdp && got.location.empty() && !location.empty())
			{
				got.location = location;
				location_at = steady::now();
			}
			continue;
		}
		if (data.size() >= 4 && data[0] == 2 && data[1] == 0x81 && !got.pcp_done)
		{
			if (data.size() < 60 || std::memcmp(&data[24], nonce, 12) != 0)
				continue;
			got.pcp_done = true;
			if (data[3] != 0)
				got.pcp_problem = std::string("PCP: ") + pcp_result_text(data[3]);
			else
			{
				got.pcp_ok = true;
				got.pcp_lifetime = get32(&data[4]);
				got.pcp_port = get16(&data[42]);
				endpoint ip;
				std::memcpy(ip.ip.data(), &data[56], 4);
				if (!is_unspecified(ip))
					got.pcp_ip = ip_text(ip);
			}
			continue;
		}
		if (data.size() >= 4 && data[0] == 0)
		{
			const uint16_t result = get16(&data[2]);
			if (data[1] == 128 && data.size() >= 12 && result == 0)
			{
				endpoint ip;
				std::memcpy(ip.ip.data(), &data[8], 4);
				got.pmp_ip = ip_text(ip);
				got.pmp_address_known = true;
			}
			else if (data[1] == 129 && data.size() >= 16 && result == 0 && !got.pmp_done)
			{
				got.pmp_done = got.pmp_ok = true;
				got.pmp_port = get16(&data[10]);
				got.pmp_lifetime = get32(&data[12]);
			}
			else if (data[1] == 129 && result != 0 && !got.pmp_done)
			{
				// (a NAT-PMP-only router's answer to PCP is its "unsupported version"; to NAT-PMP, its refusal)
				if (data.size() >= 16)
				{
					got.pmp_done = true;
					got.pmp_problem = "NAT-PMP: refused (result " + std::to_string(result) + ")";
				}
				else if (!got.pcp_done)
				{
					got.pcp_done = true;
					got.pcp_problem = "PCP: not supported (NAT-PMP only)";
				}
			}
		}
	}
	if (!got.pcp_done)
		got.pcp_problem = gateway.empty() ? "PCP: no gateway" : "PCP: no answer from " + router;
	if (!got.pmp_done)
		got.pmp_problem = gateway.empty() ? "NAT-PMP: no gateway" : "NAT-PMP: no answer from " + router;
	return got;
}

// ---- HTTP and SOAP, for UPnP ----

struct url
{
	std::string host_port, path;
};

bool parse_url(const std::string &text, url &out)
{
	if (lower(text.substr(0, 7)) != "http://")
		return false;
	const size_t slash = text.find('/', 7);
	out.host_port = text.substr(7, slash == std::string::npos ? std::string::npos : slash - 7);
	out.path = slash == std::string::npos ? "/" : text.substr(slash);
	if (out.host_port.find(':') == std::string::npos)
		out.host_port += ":80";
	return !out.host_port.empty();
}

// An HTTP exchange: the status and the body (chunked replies joined); status 0 when there is no reply in time
int http_exchange(const url &where, const std::string &request, milliseconds timeout, std::string &body)
{
	body.clear();
	const auto deadline = steady::now() + timeout;
	auto remaining = [&] {
		return std::max(milliseconds(1), std::chrono::duration_cast<milliseconds>(deadline - steady::now()));
	};
	auto stream = net::tcp_stream::connect(where.host_port, remaining());
	if (!stream || !stream->send_all(request, remaining()))
		return 0;
	std::string reply;
	size_t header_end = std::string::npos;
	long content_length = -1;
	bool chunked = false;
	while (steady::now() < deadline)
	{
		if (!stream->receive_some(reply, remaining()))
			break;
		if (header_end == std::string::npos && (header_end = reply.find("\r\n\r\n")) != std::string::npos)
		{
			const std::string headers = lower(reply.substr(0, header_end));
			const size_t length_at = headers.find("\ncontent-length:");
			if (length_at != std::string::npos)
				content_length = std::atol(headers.c_str() + length_at + 16);
			chunked = headers.find("\ntransfer-encoding: chunked") != std::string::npos
				|| headers.find("\ntransfer-encoding:chunked") != std::string::npos;
		}
		if (header_end != std::string::npos && content_length >= 0 && !chunked
			&& reply.size() >= header_end + 4 + size_t(content_length))
			break;
		if (header_end != std::string::npos && chunked && reply.find("\r\n0\r\n", header_end) != std::string::npos)
			break;
	}
	if (header_end == std::string::npos || reply.compare(0, 5, "HTTP/") != 0)
		return 0;
	const size_t space = reply.find(' ');
	const int status = space == std::string::npos ? 0 : std::atoi(reply.c_str() + space + 1);
	std::string raw = reply.substr(header_end + 4);
	if (!chunked)
	{
		body = content_length >= 0 && raw.size() > size_t(content_length) ? raw.substr(0, size_t(content_length)) : raw;
		return status;
	}
	size_t at = 0;
	while (at < raw.size())
	{
		const size_t line_end = raw.find("\r\n", at);
		if (line_end == std::string::npos)
			break;
		const unsigned long size = std::strtoul(raw.substr(at, line_end - at).c_str(), nullptr, 16);
		if (size == 0 || line_end + 2 + size > raw.size())
			break;
		body += raw.substr(line_end + 2, size);
		at = line_end + 2 + size + 2;
	}
	return status;
}

int http_get(const std::string &location, milliseconds timeout, std::string &body)
{
	url where;
	if (!parse_url(location, where))
		return 0;
	return http_exchange(where, "GET " + where.path + " HTTP/1.1\r\nHost: " + where.host_port
		+ "\r\nConnection: close\r\nUser-Agent: ssf2t UPnP/1.1\r\n\r\n", timeout, body);
}

// A SOAP action: the HTTP status (200: done), the reply's body; the UPnP error code in 'error' when it has one
int soap(const std::string &control_url, const std::string &service, const std::string &action,
	const std::string &arguments, milliseconds timeout, std::string &body, int &error)
{
	url where;
	error = 0;
	if (!parse_url(control_url, where))
		return 0;
	const std::string envelope = "<?xml version=\"1.0\"?>\r\n<s:Envelope "
		"xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
		"s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + action + " xmlns:u=\"" + service
		+ "\">" + arguments + "</u:" + action + "></s:Body></s:Envelope>\r\n";
	const std::string request = "POST " + where.path + " HTTP/1.1\r\nHost: " + where.host_port
		+ "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + service + "#" + action
		+ "\"\r\nContent-Length: " + std::to_string(envelope.size()) + "\r\nConnection: close\r\n\r\n" + envelope;
	const int status = http_exchange(where, request, timeout, body);
	if (status != 200)
	{
		const std::string code = xml_value(body, "errorCode");
		error = code.empty() ? 0 : std::atoi(code.c_str());
	}
	return status;
}

std::string add_mapping_arguments(uint16_t external, uint16_t internal, const std::string &client,
	const std::string &description, uint32_t lease)
{
	return "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(external)
		+ "</NewExternalPort><NewProtocol>UDP</NewProtocol><NewInternalPort>" + std::to_string(internal)
		+ "</NewInternalPort><NewInternalClient>" + client + "</NewInternalClient><NewEnabled>1</NewEnabled>"
		+ "<NewPortMappingDescription>" + description + "</NewPortMappingDescription><NewLeaseDuration>"
		+ std::to_string(lease) + "</NewLeaseDuration>";
}

} // namespace

const char *mapping_protocol_name(mapping_protocol protocol)
{
	switch (protocol)
	{
	case mapping_protocol::none: return "none";
	case mapping_protocol::pcp: return "PCP";
	case mapping_protocol::nat_pmp: return "NAT-PMP";
	case mapping_protocol::upnp: return "UPnP";
	}
	return "?";
}

std::string ssdp_location(const std::string &reply)
{
	const std::string low = lower(reply);
	if (low.compare(0, 12, "http/1.1 200") != 0 && low.compare(0, 12, "http/1.0 200") != 0)
		return {};
	const size_t at = low.find("\nlocation:");
	if (at == std::string::npos)
		return {};
	size_t start = at + 10;
	while (start < reply.size() && reply[start] == ' ')
		start++;
	const size_t end = reply.find_first_of("\r\n", start);
	return reply.substr(start, end == std::string::npos ? std::string::npos : end - start);
}

std::string xml_value(const std::string &xml, const std::string &tag)
{
	// "<tag>" or "<prefix:tag>": the text up to the next '<'
	for (size_t at = xml.find(tag + ">"); at != std::string::npos; at = xml.find(tag + ">", at + 1))
	{
		if (at == 0)
			continue;
		const char before = xml[at - 1];
		size_t open = at - 1;
		if (before == ':')
		{
			while (open > 0 && xml[open] != '<' && xml[open] != '/')
				open--;
		}
		if (xml[open] != '<')
			continue;
		const size_t start = at + tag.size() + 1, end = xml.find('<', start);
		std::string value = xml.substr(start, end == std::string::npos ? std::string::npos : end - start);
		while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())))
			value.pop_back();
		size_t first = 0;
		while (first < value.size() && std::isspace(static_cast<unsigned char>(value[first])))
			first++;
		return value.substr(first);
	}
	return {};
}

bool find_wan_service(const std::string &description, const std::string &location, std::string &service_type,
	std::string &control_url)
{
	// the services in order; WANIPConnection preferred to WANPPPConnection
	std::string found_type, found_control;
	int found_rank = 0;
	for (size_t at = description.find("<service>"); at != std::string::npos; at = description.find("<service>", at + 1))
	{
		const size_t end = description.find("</service>", at);
		const std::string block = description.substr(at, end == std::string::npos ? std::string::npos : end - at);
		const std::string type = xml_value(block, "serviceType"), control = xml_value(block, "controlURL");
		const int rank = type.find(":WANIPConnection:") != std::string::npos ? 2
			: type.find(":WANPPPConnection:") != std::string::npos ? 1 : 0;
		if (rank > found_rank && !control.empty())
		{
			found_rank = rank;
			found_type = type;
			found_control = control;
		}
	}
	if (!found_rank)
		return false;
	service_type = found_type;
	if (lower(found_control.substr(0, 7)) == "http://")
	{
		control_url = found_control;
		return true;
	}
	// relative: to URLBase when the description has one, else to the description's own host
	std::string base = xml_value(description, "URLBase");
	url where;
	if (base.empty() || !parse_url(base, where))
	{
		if (!parse_url(location, where))
			return false;
	}
	control_url = "http://" + where.host_port + (found_control[0] == '/' ? "" : "/") + found_control;
	return true;
}

port_mapper::port_mapper(port_mapping_config config) : config_(std::move(config))
{
	if (!config_.external_port)
		config_.external_port = config_.internal_port;
}

port_mapping_result port_mapper::map()
{
	port_mapping_result result;
	const std::string gateway = config_.gateway.empty() ? net::default_gateway() : config_.gateway;
	std::string client = config_.internal_client;
	if (client.empty() && !gateway.empty())
		client = net::local_address_toward(gateway);
	random_bytes(result.pcp_nonce, sizeof(result.pcp_nonce));
	const round_outcome got = pmp_round(config_, gateway, client, config_.external_port, config_.lifetime_seconds,
		result.pcp_nonce, config_.pcp && !gateway.empty(), config_.nat_pmp && !gateway.empty(), config_.upnp,
		config_.discovery_timeout);
	if (got.pcp_ok)
	{
		result.mapped = true;
		result.protocol = mapping_protocol::pcp;
		result.external_port = got.pcp_port;
		result.lifetime_seconds = got.pcp_lifetime;
		result.external = got.pcp_ip.empty() ? std::string() : got.pcp_ip + ":" + std::to_string(got.pcp_port);
		return result;
	}
	if (got.pmp_ok)
	{
		result.mapped = true;
		result.protocol = mapping_protocol::nat_pmp;
		result.external_port = got.pmp_port;
		result.lifetime_seconds = got.pmp_lifetime;
		result.external = got.pmp_ip.empty() ? std::string() : got.pmp_ip + ":" + std::to_string(got.pmp_port);
		return result;
	}
	std::string problems;
	if (gateway.empty())
		problems = "no default gateway found";
	else
	{
		if (config_.pcp)
			problems = got.pcp_problem;
		if (config_.nat_pmp)
			problems += (problems.empty() ? "" : "; ") + got.pmp_problem;
	}
	if (config_.upnp)
	{
		if (got.location.empty())
			problems += (problems.empty() ? "" : "; ") + std::string("UPnP: no gateway answered the search");
		else
		{
			std::string upnp_problem;
			port_mapping_result upnp = upnp_map(got.location, upnp_problem);
			if (upnp.mapped)
				return upnp;
			problems += (problems.empty() ? "" : "; ") + upnp_problem;
		}
	}
	result.problem = problems;
	return result;
}

port_mapping_result port_mapper::upnp_map(const std::string &location, std::string &problem)
{
	port_mapping_result result;
	std::string description;
	const int status = http_get(location, config_.http_timeout, description);
	if (status != 200)
	{
		problem = "UPnP: the gateway's description at " + location + " did not come ("
			+ (status ? "HTTP " + std::to_string(status) : std::string("no answer")) + ")";
		return result;
	}
	if (!find_wan_service(description, location, result.service_type, result.control_url))
	{
		problem = "UPnP: the gateway has no WAN connection service";
		return result;
	}
	url control;
	parse_url(result.control_url, control);
	std::string client = config_.internal_client;
	if (client.empty())
		client = net::local_address_toward(control.host_port.substr(0, control.host_port.rfind(':')));
	std::string body;
	int error = 0;
	uint32_t lease = config_.lifetime_seconds;
	uint16_t external = config_.external_port;
	bool added = false;
	for (int attempt = 0; attempt < 4 && !added; attempt++)
	{
		const int code = soap(result.control_url, result.service_type, "AddPortMapping",
			add_mapping_arguments(external, config_.internal_port, client, config_.description, lease),
			config_.http_timeout, body, error);
		if (code == 200)
			added = true;
		else if (error == 725 && lease != 0)
			lease = 0;    // (OnlyPermanentLeasesSupported)
		else if (error == 718 || error == 727)
			external = uint16_t(external + 1);    // (ConflictInMappingEntry: taken by another machine)
		else
		{
			problem = "UPnP: AddPortMapping refused (" + (code ? (error ? "error " + std::to_string(error)
				: "HTTP " + std::to_string(code)) : std::string("no answer")) + ")";
			return result;
		}
	}
	if (!added)
	{
		problem = "UPnP: no free external port";
		return result;
	}
	result.mapped = true;
	result.protocol = mapping_protocol::upnp;
	result.external_port = external;
	result.lifetime_seconds = lease;
	if (soap(result.control_url, result.service_type, "GetExternalIPAddress", "", config_.http_timeout, body, error)
		== 200)
	{
		const std::string ip = xml_value(body, "NewExternalIPAddress");
		if (parse_ip(ip))
			result.external = ip + ":" + std::to_string(external);
	}
	return result;
}

port_mapping_result port_mapper::renew(const port_mapping_result &held)
{
	if (held.protocol == mapping_protocol::upnp)
	{
		std::string body;
		int error = 0;
		url control;
		parse_url(held.control_url, control);
		std::string client = config_.internal_client;
		if (client.empty())
			client = net::local_address_toward(control.host_port.substr(0, control.host_port.rfind(':')));
		port_mapping_result again = held;
		again.mapped = soap(held.control_url, held.service_type, "AddPortMapping",
			add_mapping_arguments(held.external_port, config_.internal_port, client, config_.description,
				held.lifetime_seconds), config_.http_timeout, body, error) == 200;
		if (!again.mapped)
			again.problem = "UPnP: the renewal was refused";
		return again;
	}
	if (held.protocol != mapping_protocol::pcp && held.protocol != mapping_protocol::nat_pmp)
		return held;
	const std::string gateway = config_.gateway.empty() ? net::default_gateway() : config_.gateway;
	std::string client = config_.internal_client;
	if (client.empty())
		client = net::local_address_toward(gateway);
	const bool pcp = held.protocol == mapping_protocol::pcp;
	const round_outcome got = pmp_round(config_, gateway, client, held.external_port, config_.lifetime_seconds,
		held.pcp_nonce, pcp, !pcp, false, config_.discovery_timeout);
	port_mapping_result again = held;
	again.mapped = pcp ? got.pcp_ok : got.pmp_ok;
	if (again.mapped)
	{
		again.lifetime_seconds = pcp ? got.pcp_lifetime : got.pmp_lifetime;
		again.external_port = pcp ? got.pcp_port : got.pmp_port;
		const std::string ip = pcp ? got.pcp_ip : got.pmp_ip;
		if (!ip.empty())
			again.external = ip + ":" + std::to_string(again.external_port);
	}
	else
		again.problem = pcp ? got.pcp_problem : got.pmp_problem;
	return again;
}

bool port_mapper::unmap(const port_mapping_result &held)
{
	if (!held.mapped)
		return true;
	if (held.protocol == mapping_protocol::upnp)
	{
		std::string body;
		int error = 0;
		return soap(held.control_url, held.service_type, "DeletePortMapping",
			"<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(held.external_port)
				+ "</NewExternalPort><NewProtocol>UDP</NewProtocol>", config_.http_timeout, body, error) == 200;
	}
	const std::string gateway = config_.gateway.empty() ? net::default_gateway() : config_.gateway;
	std::string client = config_.internal_client;
	if (client.empty())
		client = net::local_address_toward(gateway);
	const bool pcp = held.protocol == mapping_protocol::pcp;
	// (lifetime 0 deletes; NAT-PMP wants the external port 0 too, PCP the same nonce)
	const round_outcome got = pmp_round(config_, gateway, client, pcp ? held.external_port : 0, 0, held.pcp_nonce,
		pcp, !pcp, false, std::min(config_.discovery_timeout, milliseconds(700)));
	return pcp ? got.pcp_done : got.pmp_done;
}

// ---- on a thread of its own ----

async_port_mapping::async_port_mapping(port_mapping_config config) : mapper(std::move(config))
{
	worker = std::thread([this] { run(); });
}

async_port_mapping::~async_port_mapping()
{
	release();
}

port_mapping_result async_port_mapping::result() const
{
	std::lock_guard<std::mutex> hold(lock);
	return held;
}

void async_port_mapping::release()
{
	{
		std::lock_guard<std::mutex> hold(lock);
		if (stopping && !worker.joinable())
			return;
		stopping = true;
	}
	wake.notify_all();
	if (worker.joinable())
		worker.join();
}

void async_port_mapping::run()
{
	port_mapping_result current = mapper.map();
	{
		std::lock_guard<std::mutex> hold(lock);
		held = current;
	}
	finished = true;
	std::unique_lock<std::mutex> hold(lock);
	while (!stopping && current.mapped)
	{
		// renewed at half its lifetime (a permanent UPnP mapping: never; at least a minute between)
		const uint32_t lifetime = current.lifetime_seconds;
		if (lifetime == 0)
			wake.wait(hold, [this] { return stopping; });
		else
			wake.wait_for(hold, std::chrono::seconds(std::max<uint32_t>(lifetime / 2, 60)), [this] { return stopping; });
		if (stopping)
			break;
		hold.unlock();
		port_mapping_result again = mapper.renew(current);
		if (!again.mapped)
			again = mapper.map();
		current = again;
		hold.lock();
		held = current;
	}
	hold.unlock();
	if (current.mapped)
		mapper.unmap(current);
	std::lock_guard<std::mutex> relock(lock);
	held.mapped = false;
}

} // namespace netplay
