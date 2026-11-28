/**
 *    Name:        sockets.cpp
 *    Description: blocking socket operations with timeouts (netplay/sockets.h): BSD sockets, or Winsock and the IP
 *                 Helper on Windows
 *    Version:     0.1.0
 *    Created:     24-11-2026
 *    Modified:    24-11-2026
 *
 *    license:BSD-3-Clause
 */
#include "netplay/sockets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
using socket_length = int;
using native_socket = SOCKET;
static void close_socket(intptr_t handle) { closesocket(SOCKET(handle)); }
static bool bad_socket(native_socket handle) { return handle == INVALID_SOCKET; }
static bool in_progress() { const int error = WSAGetLastError(); return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS; }
static void set_nonblocking(native_socket handle, bool on) { u_long value = on ? 1 : 0; ioctlsocket(handle, FIONBIO, &value); }
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using socket_length = socklen_t;
using native_socket = int;
static void close_socket(intptr_t handle) { close(int(handle)); }
static bool bad_socket(native_socket handle) { return handle < 0; }
static bool in_progress() { return errno == EINPROGRESS || errno == EWOULDBLOCK || errno == EAGAIN; }
static void set_nonblocking(native_socket handle, bool on)
{
	const int flags = fcntl(handle, F_GETFL, 0);
	fcntl(handle, F_SETFL, on ? flags | O_NONBLOCK : flags & ~O_NONBLOCK);
}
#endif

namespace netplay::net
{

namespace
{

bool to_sockaddr(const address &text, sockaddr_in &out)
{
	const size_t colon = text.rfind(':');
	if (colon == std::string::npos)
		return false;
	std::memset(&out, 0, sizeof(out));
	out.sin_family = AF_INET;
	out.sin_port = htons(uint16_t(std::atoi(text.c_str() + colon + 1)));
	return inet_pton(AF_INET, text.substr(0, colon).c_str(), &out.sin_addr) == 1;
}

address from_sockaddr(const sockaddr_in &where)
{
	char host[INET_ADDRSTRLEN] = {};
	inet_ntop(AF_INET, &where.sin_addr, host, sizeof(host));
	return std::string(host) + ":" + std::to_string(ntohs(where.sin_port));
}

// Waits until the socket is readable (or writable): false on the timeout
bool wait_for(intptr_t handle, bool writing, milliseconds wait)
{
	fd_set set;
	FD_ZERO(&set);
	FD_SET(native_socket(handle), &set);
	timeval limit;
	const long count = long(wait.count() < 0 ? 0 : wait.count());
	limit.tv_sec = count / 1000;
	limit.tv_usec = (count % 1000) * 1000;
	const int ready = select(int(handle) + 1, writing ? nullptr : &set, writing ? &set : nullptr, nullptr, &limit);
	return ready > 0;
}

} // namespace

bool start()
{
#ifdef _WIN32
	static bool started = false;
	if (!started)
	{
		WSADATA data;
		if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
			return false;
		started = true;
	}
#endif
	return true;
}

// ---- UDP ----

std::unique_ptr<udp_socket> udp_socket::open(const std::string &ip, uint16_t port)
{
	if (!start())
		return nullptr;
	sockaddr_in here;
	if (!to_sockaddr(ip + ":" + std::to_string(port), here))
		return nullptr;
	const native_socket handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (bad_socket(handle))
		return nullptr;
	std::unique_ptr<udp_socket> made(new udp_socket());
	made->handle = intptr_t(handle);
	if (bind(handle, reinterpret_cast<const sockaddr *>(&here), sizeof(here)) != 0)
		return nullptr;
	socket_length length = sizeof(here);
	getsockname(handle, reinterpret_cast<sockaddr *>(&here), &length);
	made->bound_port = ntohs(here.sin_port);
	return made;
}

udp_socket::~udp_socket()
{
	if (handle >= 0)
		close_socket(handle);
}

bool udp_socket::send_to(const address &to, const uint8_t *data, size_t size)
{
	sockaddr_in where;
	if (!to_sockaddr(to, where))
		return false;
	return sendto(native_socket(handle), reinterpret_cast<const char *>(data), int(size), 0,
		reinterpret_cast<const sockaddr *>(&where), sizeof(where)) == int(size);
}

bool udp_socket::receive(address &from, std::vector<uint8_t> &data, milliseconds wait)
{
	if (!wait_for(handle, false, wait))
		return false;
	uint8_t buffer[2048];
	sockaddr_in where{};
	socket_length length = sizeof(where);
	const auto got = recvfrom(native_socket(handle), reinterpret_cast<char *>(buffer), sizeof(buffer), 0,
		reinterpret_cast<sockaddr *>(&where), &length);
	if (got < 0)
		return false;
	from = from_sockaddr(where);
	data.assign(buffer, buffer + got);
	return true;
}

// ---- TCP ----

std::unique_ptr<tcp_stream> tcp_stream::connect(const address &to, milliseconds timeout)
{
	if (!start())
		return nullptr;
	sockaddr_in where;
	if (!to_sockaddr(to, where))
		return nullptr;
	const native_socket handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (bad_socket(handle))
		return nullptr;
	std::unique_ptr<tcp_stream> made(new tcp_stream());
	made->handle = intptr_t(handle);
	set_nonblocking(handle, true);
	if (::connect(handle, reinterpret_cast<const sockaddr *>(&where), sizeof(where)) != 0)
	{
		if (!in_progress() || !wait_for(made->handle, true, timeout))
			return nullptr;
		int error = 0;
		socket_length length = sizeof(error);
		getsockopt(handle, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&error), &length);
		if (error != 0)
			return nullptr;
	}
	set_nonblocking(handle, false);
	return made;
}

tcp_stream::~tcp_stream()
{
	if (handle >= 0)
		close_socket(handle);
}

bool tcp_stream::send_all(const std::string &data, milliseconds timeout)
{
	size_t sent = 0;
	while (sent < data.size())
	{
		if (!wait_for(handle, true, timeout))
			return false;
		const auto count = send(native_socket(handle), data.data() + sent, int(data.size() - sent), 0);
		if (count <= 0)
			return false;
		sent += size_t(count);
	}
	return true;
}

bool tcp_stream::receive_some(std::string &into, milliseconds wait)
{
	if (ended || !wait_for(handle, false, wait))
		return false;
	char buffer[4096];
	const auto count = recv(native_socket(handle), buffer, sizeof(buffer), 0);
	if (count <= 0)
	{
		ended = true;
		return false;
	}
	into.append(buffer, size_t(count));
	return true;
}

std::unique_ptr<tcp_listener> tcp_listener::open(const std::string &ip, uint16_t port)
{
	if (!start())
		return nullptr;
	sockaddr_in here;
	if (!to_sockaddr(ip + ":" + std::to_string(port), here))
		return nullptr;
	const native_socket handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (bad_socket(handle))
		return nullptr;
	std::unique_ptr<tcp_listener> made(new tcp_listener());
	made->handle = intptr_t(handle);
	int yes = 1;
	setsockopt(handle, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&yes), sizeof(yes));
	if (bind(handle, reinterpret_cast<const sockaddr *>(&here), sizeof(here)) != 0 || listen(handle, 8) != 0)
		return nullptr;
	socket_length length = sizeof(here);
	getsockname(handle, reinterpret_cast<sockaddr *>(&here), &length);
	made->bound_port = ntohs(here.sin_port);
	return made;
}

tcp_listener::~tcp_listener()
{
	if (handle >= 0)
		close_socket(handle);
}

std::unique_ptr<tcp_stream> tcp_listener::accept(milliseconds wait)
{
	if (!wait_for(handle, false, wait))
		return nullptr;
	const native_socket got = ::accept(native_socket(handle), nullptr, nullptr);
	if (bad_socket(got))
		return nullptr;
	std::unique_ptr<tcp_stream> made(new tcp_stream());
	made->handle = intptr_t(got);
	return made;
}

// ---- addresses ----

std::string local_address_toward(const std::string &ip)
{
	if (!start())
		return {};
	sockaddr_in where;
	if (!to_sockaddr(ip + ":9", where))
		return {};
	const native_socket probe = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (bad_socket(probe))
		return {};
	std::string found;
	// (connected, never sent on: the system picks the interface and says its address)
	if (::connect(probe, reinterpret_cast<const sockaddr *>(&where), sizeof(where)) == 0)
	{
		sockaddr_in here{};
		socket_length length = sizeof(here);
		if (getsockname(probe, reinterpret_cast<sockaddr *>(&here), &length) == 0 && here.sin_addr.s_addr != 0)
		{
			const address text = from_sockaddr(here);
			found = text.substr(0, text.rfind(':'));
		}
	}
	close_socket(intptr_t(probe));
	return found;
}

std::string parse_proc_net_route(const std::string &text)
{
	std::istringstream lines(text);
	std::string line;
	std::getline(lines, line);    // (the heading)
	while (std::getline(lines, line))
	{
		std::istringstream fields(line);
		std::string name, destination, gateway, flags;
		if (!(fields >> name >> destination >> gateway >> flags))
			continue;
		const unsigned long route_flags = std::strtoul(flags.c_str(), nullptr, 16);
		if (destination != "00000000" || !(route_flags & 0x2) || !(route_flags & 0x1))
			continue;    // (the default route, up, through a gateway)
		const unsigned long value = std::strtoul(gateway.c_str(), nullptr, 16);
		// (the kernel writes the address as the host's integer: little-endian on the machines this runs on)
		char out[32];
		std::snprintf(out, sizeof(out), "%lu.%lu.%lu.%lu", value & 0xFF, (value >> 8) & 0xFF, (value >> 16) & 0xFF,
			(value >> 24) & 0xFF);
		if (value != 0)
			return out;
	}
	return {};
}

std::string default_gateway()
{
#ifdef _WIN32
	MIB_IPFORWARDROW row{};
	in_addr toward;
	inet_pton(AF_INET, "8.8.8.8", &toward);
	if (GetBestRoute(toward.s_addr, 0, &row) != NO_ERROR || row.dwForwardNextHop == 0)
		return {};
	in_addr hop;
	hop.s_addr = row.dwForwardNextHop;
	char text[INET_ADDRSTRLEN] = {};
	inet_ntop(AF_INET, &hop, text, sizeof(text));
	return text;
#else
	std::ifstream in("/proc/net/route");
	if (!in)
		return {};
	std::stringstream all;
	all << in.rdbuf();
	return parse_proc_net_route(all.str());
#endif
}

std::vector<address> resolve(const std::string &host_port)
{
	std::vector<address> found;
	if (!start())
		return found;
	std::string host, port;
	if (!host_port.empty() && host_port[0] == '[')
	{
		const size_t close = host_port.find(']');
		if (close == std::string::npos || close + 2 > host_port.size())
			return found;
		host = host_port.substr(1, close - 1);
		port = host_port.substr(close + 2);
	}
	else
	{
		const size_t colon = host_port.rfind(':');
		if (colon == std::string::npos)
			return found;
		host = host_port.substr(0, colon);
		port = host_port.substr(colon + 1);
	}
	addrinfo hints{}, *list = nullptr;
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_DGRAM;
	if (getaddrinfo(host.c_str(), port.c_str(), &hints, &list) != 0)
		return found;
	std::vector<address> six;
	for (addrinfo *each = list; each; each = each->ai_next)
	{
		char text[INET6_ADDRSTRLEN] = {};
		if (each->ai_family == AF_INET)
		{
			const sockaddr_in *four = reinterpret_cast<const sockaddr_in *>(each->ai_addr);
			inet_ntop(AF_INET, &four->sin_addr, text, sizeof(text));
			const address made = std::string(text) + ":" + port;
			if (std::find(found.begin(), found.end(), made) == found.end())
				found.push_back(made);
		}
		else if (each->ai_family == AF_INET6)
		{
			const sockaddr_in6 *v6 = reinterpret_cast<const sockaddr_in6 *>(each->ai_addr);
			inet_ntop(AF_INET6, &v6->sin6_addr, text, sizeof(text));
			const address made = "[" + std::string(text) + "]:" + port;
			if (std::find(six.begin(), six.end(), made) == six.end())
				six.push_back(made);
		}
	}
	freeaddrinfo(list);
	found.insert(found.end(), six.begin(), six.end());
	return found;
}

} // namespace netplay::net
