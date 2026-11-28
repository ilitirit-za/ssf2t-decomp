/**
 *    Name:        udp_transport.cpp
 *    Description: datagrams over a UDP socket (netplay/udp_transport.h): BSD sockets, or Winsock on Windows
 *    Version:     0.1.0
 *    Created:     16-11-2026
 *    Modified:    16-11-2026
 *
 *    license:BSD-3-Clause
 *    One dual-stack IPv6 socket takes both IPv4 (as mapped addresses) and IPv6 peers.
 */
#include "netplay/udp_transport.h"

#include <cstring>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
using socket_length = int;
static void close_socket(intptr_t handle) { closesocket(SOCKET(handle)); }
static bool would_block() { return WSAGetLastError() == WSAEWOULDBLOCK; }
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using socket_length = socklen_t;
static void close_socket(intptr_t handle) { close(int(handle)); }
static bool would_block() { return errno == EAGAIN || errno == EWOULDBLOCK; }
#endif

namespace netplay
{

struct udp_transport::resolved
{
	sockaddr_storage where{};
	socket_length length = 0;
	bool good = false;
};

namespace
{

// "host:port", "[v6]:port" or "v4:port" -> host and port
bool split(const address &text, std::string &host, std::string &port)
{
	if (!text.empty() && text[0] == '[')
	{
		const size_t close = text.find(']');
		if (close == std::string::npos || close + 1 >= text.size() || text[close + 1] != ':')
			return false;
		host = text.substr(1, close - 1);
		port = text.substr(close + 2);
		return true;
	}
	const size_t colon = text.rfind(':');
	if (colon == std::string::npos)
		return false;
	host = text.substr(0, colon);
	port = text.substr(colon + 1);
	return !host.empty() && !port.empty();
}

address text_of(const sockaddr_storage &where)
{
	char host[INET6_ADDRSTRLEN] = {};
	if (where.ss_family == AF_INET6)
	{
		const sockaddr_in6 &six = reinterpret_cast<const sockaddr_in6 &>(where);
		const uint8_t *bytes = six.sin6_addr.s6_addr;
		static const uint8_t mapped[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF };
		if (std::memcmp(bytes, mapped, sizeof(mapped)) == 0)
		{
			// (an IPv4 peer on the dual-stack socket: named as IPv4)
			in_addr four;
			std::memcpy(&four, bytes + 12, 4);
			inet_ntop(AF_INET, &four, host, sizeof(host));
			return std::string(host) + ":" + std::to_string(ntohs(six.sin6_port));
		}
		inet_ntop(AF_INET6, &six.sin6_addr, host, sizeof(host));
		return "[" + std::string(host) + "]:" + std::to_string(ntohs(six.sin6_port));
	}
	const sockaddr_in &four = reinterpret_cast<const sockaddr_in &>(where);
	inet_ntop(AF_INET, &four.sin_addr, host, sizeof(host));
	return std::string(host) + ":" + std::to_string(ntohs(four.sin_port));
}

} // namespace

std::unique_ptr<udp_transport> udp_transport::open(uint16_t port, std::string &error)
{
#ifdef _WIN32
	static bool started = false;
	if (!started)
	{
		WSADATA data;
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
		{
			error = "Winsock does not start";
			return nullptr;
		}
		started = true;
	}
#endif
	std::unique_ptr<udp_transport> made(new udp_transport());
	const auto handle = socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
#ifdef _WIN32
	if (handle == INVALID_SOCKET)
#else
	if (handle < 0)
#endif
	{
		error = "no UDP socket";
		return nullptr;
	}
	made->handle = intptr_t(handle);
	int off = 0;
	setsockopt(handle, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char *>(&off), sizeof(off));
	sockaddr_in6 here{};
	here.sin6_family = AF_INET6;
	here.sin6_addr = in6addr_any;
	here.sin6_port = htons(port);
	if (bind(handle, reinterpret_cast<const sockaddr *>(&here), sizeof(here)) != 0)
	{
		error = "UDP port " + std::to_string(port) + " is taken";
		return nullptr;
	}
	socket_length length = sizeof(here);
	getsockname(handle, reinterpret_cast<sockaddr *>(&here), &length);
	made->bound_port = ntohs(here.sin6_port);
#ifdef _WIN32
	u_long nonblocking = 1;
	ioctlsocket(handle, FIONBIO, &nonblocking);
#else
	fcntl(int(handle), F_SETFL, fcntl(int(handle), F_GETFL, 0) | O_NONBLOCK);
#endif
	return made;
}

std::unique_ptr<udp_transport> udp_transport::open_preferring(uint16_t preferred, std::string &error)
{
	if (auto made = open(preferred, error))
		return made;
	return open(0, error);
}

std::vector<address> udp_transport::local_candidates(const address &toward) const
{
	std::vector<address> found;
	std::string host, port;
	addrinfo hints{}, *list = nullptr;
	hints.ai_family = AF_INET6;
	hints.ai_socktype = SOCK_DGRAM;
	hints.ai_flags = AI_V4MAPPED | AI_ALL;
	if (!split(toward, host, port) || getaddrinfo(host.c_str(), port.c_str(), &hints, &list) != 0 || !list)
	{
		if (list)
			freeaddrinfo(list);
		return found;
	}
	// (a socket of its own, connected but never sent on: the system picks the interface, and says its address)
	const auto probe = socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
#ifdef _WIN32
	const bool opened = probe != INVALID_SOCKET;
#else
	const bool opened = probe >= 0;
#endif
	if (opened)
	{
		int off = 0;
		setsockopt(probe, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char *>(&off), sizeof(off));
		if (connect(probe, list->ai_addr, socket_length(list->ai_addrlen)) == 0)
		{
			sockaddr_storage here{};
			socket_length length = sizeof(here);
			if (getsockname(probe, reinterpret_cast<sockaddr *>(&here), &length) == 0)
			{
				reinterpret_cast<sockaddr_in6 &>(here).sin6_port = htons(bound_port);
				const address text = text_of(here);
				if (text.compare(0, 4, "[::]") != 0 && text.compare(0, 8, "0.0.0.0:") != 0)
					found.push_back(text);
			}
		}
		close_socket(intptr_t(probe));
	}
	freeaddrinfo(list);
	return found;
}

udp_transport::~udp_transport()
{
	if (handle >= 0)
		close_socket(handle);
}

void udp_transport::send(const address &to, const uint8_t *data, size_t size)
{
	std::shared_ptr<resolved> &where = known[to];
	if (!where)
	{
		where = std::make_shared<resolved>();
		std::string host, port;
		addrinfo hints{}, *found = nullptr;
		hints.ai_family = AF_INET6;
		hints.ai_socktype = SOCK_DGRAM;
		hints.ai_flags = AI_V4MAPPED | AI_ALL;
		if (split(to, host, port) && getaddrinfo(host.c_str(), port.c_str(), &hints, &found) == 0 && found)
		{
			std::memcpy(&where->where, found->ai_addr, found->ai_addrlen);
			where->length = socket_length(found->ai_addrlen);
			where->good = true;
		}
		if (found)
			freeaddrinfo(found);
	}
	if (where->good)
		sendto(handle, reinterpret_cast<const char *>(data), int(size), 0,
			reinterpret_cast<const sockaddr *>(&where->where), where->length);
}

bool udp_transport::receive(address &from, std::vector<uint8_t> &data)
{
	uint8_t buffer[2048];
	sockaddr_storage where{};
	socket_length length = sizeof(where);
	const auto got = recvfrom(handle, reinterpret_cast<char *>(buffer), sizeof(buffer), 0,
		reinterpret_cast<sockaddr *>(&where), &length);
	if (got < 0)
	{
		(void)would_block;
		return false;
	}
	from = text_of(where);
	data.assign(buffer, buffer + got);
	return true;
}

} // namespace netplay
