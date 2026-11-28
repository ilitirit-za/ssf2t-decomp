/* Unit tests of router port mapping (netplay/port_mapping.h) against fake routers in this process, on loopback: a
   PCP router, a NAT-PMP-only one, one that refuses, a UPnP IGD (SSDP, a chunked description, SOAP with a taken port
   first), one whose HTTP never answers, and none at all (the time a missing feature costs); renewal, deletion, the
   thread that keeps a mapping; and the text parts (/proc/net/route, SSDP replies, descriptions, SOAP values) */
#define CHECK_MAIN
#include "check.h"

#include "netplay/port_mapping.h"
#include "netplay/sockets.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>
#include <thread>

using namespace netplay;
using namespace std::chrono_literals;

namespace
{

const char *external_ip = "198.51.100.77";

void put16(std::vector<uint8_t> &out, size_t at, uint16_t value)
{
	out[at] = uint8_t(value >> 8);
	out[at + 1] = uint8_t(value);
}
void put32(std::vector<uint8_t> &out, size_t at, uint32_t value)
{
	put16(out, at, uint16_t(value >> 16));
	put16(out, at + 2, uint16_t(value));
}
uint16_t get16(const std::vector<uint8_t> &in, size_t at) { return uint16_t(in[at] << 8 | in[at + 1]); }
uint32_t get32(const std::vector<uint8_t> &in, size_t at) { return uint32_t(get16(in, at)) << 16 | get16(in, at + 2); }

// A router's PCP / NAT-PMP side on loopback, answering as its mode says, on a thread of its own
struct fake_gateway
{
	enum class mode { pcp, nat_pmp_only, refusing, silent };
	explicit fake_gateway(mode kind) : kind(kind), socket(net::udp_socket::open("127.0.0.1"))
	{
		worker = std::thread([this] { run(); });
	}
	~fake_gateway()
	{
		stop = true;
		worker.join();
	}
	uint16_t port() const { return socket->port(); }
	void run()
	{
		while (!stop)
		{
			address from;
			std::vector<uint8_t> got;
			if (!socket->receive(from, got, 10ms) || kind == mode::silent || got.size() < 2)
				continue;
			std::lock_guard<std::mutex> hold(lock);
			if (got[0] == 2 && got.size() >= 60)
			{
				pcp_requests++;
				if (get32(got, 4) == 0)
					deletes++;
				if (kind == mode::nat_pmp_only)
				{
					std::vector<uint8_t> reply(8, 0);
					reply[1] = 129;
					put16(reply, 2, 1);    // (unsupported version)
					socket->send_to(from, reply.data(), reply.size());
					continue;
				}
				std::vector<uint8_t> reply(60, 0);
				reply[0] = 2;
				reply[1] = 0x81;
				reply[3] = kind == mode::refusing ? 2 : 0;    // (2: not authorized)
				put32(reply, 4, std::min<uint32_t>(get32(got, 4), 1800));
				std::memcpy(&reply[24], &got[24], 12);    // (the nonce)
				reply[36] = 17;
				put16(reply, 40, get16(got, 40));
				put16(reply, 42, get16(got, 42));
				reply[54] = reply[55] = 0xFF;
				reply[56] = 198;
				reply[57] = 51;
				reply[58] = 100;
				reply[59] = 77;
				socket->send_to(from, reply.data(), reply.size());
			}
			else if (got[0] == 0 && got[1] == 0)
			{
				std::vector<uint8_t> reply(12, 0);
				reply[1] = 128;
				put16(reply, 2, kind == mode::refusing ? 2 : 0);
				reply[8] = 198;
				reply[9] = 51;
				reply[10] = 100;
				reply[11] = 77;
				socket->send_to(from, reply.data(), reply.size());
			}
			else if (got[0] == 0 && got[1] == 1 && got.size() >= 12)
			{
				pmp_requests++;
				if (get32(got, 8) == 0)
					deletes++;
				std::vector<uint8_t> reply(16, 0);
				reply[1] = 129;
				put16(reply, 2, kind == mode::refusing ? 2 : 0);
				put16(reply, 8, get16(got, 4));
				put16(reply, 10, get16(got, 6) ? get16(got, 6) : get16(got, 4));
				put32(reply, 12, get32(got, 8));
				socket->send_to(from, reply.data(), reply.size());
			}
		}
	}
	mode kind;
	std::unique_ptr<net::udp_socket> socket;
	std::atomic<bool> stop{ false };
	std::thread worker;
	std::mutex lock;
	int pcp_requests = 0, pmp_requests = 0, deletes = 0;
};

// A UPnP IGD on loopback: SSDP answers, a description (chunked), a WANIPConnection control point
struct fake_igd
{
	explicit fake_igd(bool http_answers = true, int conflicts = 1)
		: http_answers(http_answers), conflicts(conflicts), ssdp(net::udp_socket::open("127.0.0.1")),
		  http(net::tcp_listener::open("127.0.0.1"))
	{
		worker = std::thread([this] { run(); });
	}
	~fake_igd()
	{
		stop = true;
		worker.join();
	}
	address ssdp_address() const { return "127.0.0.1:" + std::to_string(ssdp->port()); }
	static std::string respond(int status, const std::string &body, bool chunked = false)
	{
		std::string out = "HTTP/1.1 " + std::to_string(status) + (status == 200 ? " OK" : " Internal Server Error")
			+ "\r\nContent-Type: text/xml\r\nConnection: close\r\n";
		if (!chunked)
			return out + "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
		out += "Transfer-Encoding: chunked\r\n\r\n";
		for (size_t at = 0; at < body.size(); at += 100)
		{
			const std::string piece = body.substr(at, 100);
			char size[16];
			std::snprintf(size, sizeof(size), "%zx", piece.size());
			out += std::string(size) + "\r\n" + piece + "\r\n";
		}
		return out + "0\r\n\r\n";
	}
	static std::string soap_reply(const std::string &action, const std::string &inner)
	{
		return "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\"><s:Body>"
			"<u:" + action + "Response xmlns:u=\"urn:schemas-upnp-org:service:WANIPConnection:1\">" + inner + "</u:"
			+ action + "Response></s:Body></s:Envelope>";
	}
	static std::string soap_error(int code)
	{
		return "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\"><s:Body>"
			"<s:Fault><faultcode>s:Client</faultcode><faultstring>UPnPError</faultstring><detail><UPnPError "
			"xmlns=\"urn:schemas-upnp-org:control-1-0\"><errorCode>" + std::to_string(code) + "</errorCode>"
			"<errorDescription>Conflict</errorDescription></UPnPError></detail></s:Fault></s:Body></s:Envelope>";
	}
	void serve(net::tcp_stream &client)
	{
		std::string request;
		const auto deadline = std::chrono::steady_clock::now() + 1s;
		while (std::chrono::steady_clock::now() < deadline)
		{
			client.receive_some(request, 20ms);
			const size_t end = request.find("\r\n\r\n");
			if (end == std::string::npos)
				continue;
			const size_t length_at = request.find("Content-Length: ");
			const size_t length = length_at == std::string::npos ? 0 : size_t(std::atoi(request.c_str() + length_at + 16));
			if (request.size() >= end + 4 + length)
				break;
		}
		if (!http_answers)
		{
			std::this_thread::sleep_for(1500ms);    // (accepts, never answers)
			return;
		}
		std::lock_guard<std::mutex> hold(lock);
		if (request.compare(0, 14, "GET /desc.xml ") == 0)
		{
			const std::string description = "<?xml version=\"1.0\"?><root><device><deviceType>urn:schemas-upnp-org:"
				"device:InternetGatewayDevice:1</deviceType><deviceList><device><deviceList><device><serviceList>"
				"<service><serviceType>urn:schemas-upnp-org:service:WANPPPConnection:1</serviceType><controlURL>"
				"/ctl/PPPConn</controlURL></service><service><serviceType>urn:schemas-upnp-org:service:"
				"WANIPConnection:1</serviceType><serviceId>urn:upnp-org:serviceId:WANIPConn1</serviceId><controlURL>"
				"/ctl/IPConn</controlURL><eventSubURL>/evt/IPConn</eventSubURL></service></serviceList></device>"
				"</deviceList></device></deviceList></device></root>";
			client.send_all(respond(200, description, true), 1s);
			return;
		}
		if (request.compare(0, 18, "POST /ctl/IPConn H") != 0)
		{
			client.send_all(respond(404, ""), 1s);
			return;
		}
		if (request.find("#AddPortMapping\"") != std::string::npos)
		{
			added_requests++;
			if (conflicts > 0)
			{
				conflicts--;
				client.send_all(respond(500, soap_error(718)), 1s);
				return;
			}
			const size_t at = request.find("<NewExternalPort>");
			added_port = std::atoi(request.c_str() + at + 17);
			client_seen = request.substr(request.find("<NewInternalClient>") + 19, 9);
			client.send_all(respond(200, soap_reply("AddPortMapping", "")), 1s);
		}
		else if (request.find("#GetExternalIPAddress\"") != std::string::npos)
			client.send_all(respond(200, soap_reply("GetExternalIPAddress",
				std::string("<NewExternalIPAddress>") + external_ip + "</NewExternalIPAddress>")), 1s);
		else if (request.find("#DeletePortMapping\"") != std::string::npos)
		{
			deleted++;
			client.send_all(respond(200, soap_reply("DeletePortMapping", "")), 1s);
		}
		else
			client.send_all(respond(500, soap_error(401)), 1s);
	}
	void run()
	{
		while (!stop)
		{
			address from;
			std::vector<uint8_t> got;
			if (ssdp->receive(from, got, 5ms))
			{
				const std::string text(got.begin(), got.end());
				if (text.compare(0, 8, "M-SEARCH") == 0 && text.find("ssdp:discover") != std::string::npos)
				{
					searches++;
					ssdp->send_to(from, "HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=120\r\nST: urn:schemas-upnp-org:"
						"device:InternetGatewayDevice:1\r\nUSN: uuid:fake::urn:schemas-upnp-org:device:"
						"InternetGatewayDevice:1\r\nEXT:\r\nSERVER: fake/1.0 UPnP/1.1\r\nLocation: http://127.0.0.1:"
						+ std::to_string(http->port()) + "/desc.xml\r\n\r\n");
				}
			}
			if (auto client = http->accept(5ms))
				serve(*client);
		}
	}
	bool http_answers;
	int conflicts;
	std::unique_ptr<net::udp_socket> ssdp;
	std::unique_ptr<net::tcp_listener> http;
	std::atomic<bool> stop{ false };
	std::thread worker;
	std::mutex lock;
	int searches = 0, added_requests = 0, added_port = 0, deleted = 0;
	std::string client_seen;
};

port_mapping_config config_for(uint16_t gateway_port, const address &ssdp)
{
	port_mapping_config config;
	config.internal_port = 47744;
	config.gateway = "127.0.0.1";
	config.gateway_port = gateway_port;
	config.internal_client = "127.0.0.1";
	config.ssdp = ssdp;
	return config;
}

long elapsed_ms(std::chrono::steady_clock::time_point since)
{
	return long(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - since).count());
}

} // namespace

TEST(pcp_maps_renews_and_deletes)
{
	fake_gateway router(fake_gateway::mode::pcp);
	auto quiet_ssdp = net::udp_socket::open("127.0.0.1");
	port_mapper mapper(config_for(router.port(), "127.0.0.1:" + std::to_string(quiet_ssdp->port())));
	const auto start = std::chrono::steady_clock::now();
	const port_mapping_result got = mapper.map();
	CHECK(got.mapped);
	CHECK(got.protocol == mapping_protocol::pcp);
	CHECK_EQ(got.external, address("198.51.100.77:47744"));
	CHECK_EQ(got.lifetime_seconds, uint32_t(1800));
	CHECK(elapsed_ms(start) < 500);
	const port_mapping_result again = mapper.renew(got);
	CHECK(again.mapped && again.external == got.external);
	CHECK(mapper.unmap(got));
	std::lock_guard<std::mutex> hold(router.lock);
	CHECK(router.pcp_requests >= 3);
	CHECK_EQ(router.deletes, 1);
}

TEST(nat_pmp_when_the_router_lacks_pcp)
{
	fake_gateway router(fake_gateway::mode::nat_pmp_only);
	auto quiet_ssdp = net::udp_socket::open("127.0.0.1");
	port_mapping_config config = config_for(router.port(), "127.0.0.1:" + std::to_string(quiet_ssdp->port()));
	config.external_port = 47750;
	port_mapper mapper(config);
	const port_mapping_result got = mapper.map();
	CHECK(got.mapped);
	CHECK(got.protocol == mapping_protocol::nat_pmp);
	CHECK_EQ(got.external, address("198.51.100.77:47750"));
	CHECK(mapper.renew(got).mapped);
	CHECK(mapper.unmap(got));
	std::lock_guard<std::mutex> hold(router.lock);
	CHECK_EQ(router.deletes, 1);
}

TEST(upnp_maps_after_a_taken_port_and_deletes)
{
	auto silent = net::udp_socket::open("127.0.0.1");    // (no PCP, no NAT-PMP)
	fake_igd igd(true, 1);
	port_mapper mapper(config_for(silent->port(), igd.ssdp_address()));
	const auto start = std::chrono::steady_clock::now();
	const port_mapping_result got = mapper.map();
	const long spent = elapsed_ms(start);
	CHECK(got.mapped);
	CHECK(got.protocol == mapping_protocol::upnp);
	CHECK_EQ(got.external_port, uint16_t(47745));    // (47744 was "taken": ConflictInMappingEntry)
	CHECK_EQ(got.external, address("198.51.100.77:47745"));
	CHECK(got.control_url.find("/ctl/IPConn") != std::string::npos);
	CHECK(got.service_type.find("WANIPConnection") != std::string::npos);
	CHECK(spent < 1500);
	std::printf("UPnP mapped in %ld ms (no PCP or NAT-PMP answer)\n", spent);
	CHECK(mapper.renew(got).mapped);
	CHECK(mapper.unmap(got));
	std::lock_guard<std::mutex> hold(igd.lock);
	CHECK(igd.searches >= 1);
	CHECK_EQ(igd.added_requests, 3);
	CHECK_EQ(igd.client_seen, std::string("127.0.0.1"));
	CHECK_EQ(igd.deleted, 1);
}

TEST(refusals_and_silence_cost_little_and_say_why)
{
	{
		fake_gateway router(fake_gateway::mode::refusing);
		auto quiet_ssdp = net::udp_socket::open("127.0.0.1");
		port_mapping_config config = config_for(router.port(), "127.0.0.1:" + std::to_string(quiet_ssdp->port()));
		const auto start = std::chrono::steady_clock::now();
		const port_mapping_result got = port_mapper(config).map();
		CHECK(!got.mapped);
		CHECK(got.problem.find("PCP: not authorized") != std::string::npos);
		CHECK(got.problem.find("NAT-PMP: refused") != std::string::npos);
		CHECK(got.problem.find("UPnP: no gateway answered") != std::string::npos);
		CHECK(elapsed_ms(start) < 1400);
	}
	{
		auto silent = net::udp_socket::open("127.0.0.1"), quiet_ssdp = net::udp_socket::open("127.0.0.1");
		port_mapping_config config = config_for(silent->port(), "127.0.0.1:" + std::to_string(quiet_ssdp->port()));
		const auto start = std::chrono::steady_clock::now();
		const port_mapping_result got = port_mapper(config).map();
		const long spent = elapsed_ms(start);
		CHECK(!got.mapped);
		CHECK(got.problem.find("PCP: no answer") != std::string::npos);
		CHECK(got.problem.find("NAT-PMP: no answer") != std::string::npos);
		CHECK(spent >= 900 && spent < 1400);
		std::printf("no router feature: %ld ms\n", spent);
		std::printf("  (%s)\n", got.problem.c_str());
	}
	{
		// an IGD that answers SSDP, then never answers HTTP: the HTTP timeout on top
		auto silent = net::udp_socket::open("127.0.0.1");
		fake_igd igd(false);
		port_mapping_config config = config_for(silent->port(), igd.ssdp_address());
		config.http_timeout = 500ms;
		const auto start = std::chrono::steady_clock::now();
		const port_mapping_result got = port_mapper(config).map();
		const long spent = elapsed_ms(start);
		CHECK(!got.mapped);
		CHECK(got.problem.find("did not come") != std::string::npos);
		CHECK(spent < 1500);
	}
	{
		// everything off: nothing tried, at once
		port_mapping_config config = config_for(1, "127.0.0.1:1");
		config.pcp = config.nat_pmp = config.upnp = false;
		const auto start = std::chrono::steady_clock::now();
		CHECK(!port_mapper(config).map().mapped);
		CHECK(elapsed_ms(start) < 1200);
	}
}

TEST(async_mapping_holds_and_deletes)
{
	fake_gateway router(fake_gateway::mode::pcp);
	auto quiet_ssdp = net::udp_socket::open("127.0.0.1");
	{
		async_port_mapping held(config_for(router.port(), "127.0.0.1:" + std::to_string(quiet_ssdp->port())));
		for (int wait = 0; wait < 200 && !held.done(); wait++)
			std::this_thread::sleep_for(5ms);
		CHECK(held.done());
		CHECK(held.result().mapped);
	}
	std::lock_guard<std::mutex> hold(router.lock);
	CHECK_EQ(router.deletes, 1);
}

TEST(the_text_parts)
{
	const std::string route = "Iface\tDestination\tGateway \tFlags\tRefCnt\tUse\tMetric\tMask\t\tMTU\tWindow\tIRTT\n"
		"eth0\t0001A8C0\t00000000\t0001\t0\t0\t0\t00FFFFFF\t0\t0\t0\n"
		"eth0\t00000000\t0101A8C0\t0003\t0\t0\t100\t00000000\t0\t0\t0\n";
	CHECK_EQ(net::parse_proc_net_route(route), std::string("192.168.1.1"));
	CHECK_EQ(net::parse_proc_net_route("Iface\tDestination\tGateway\n"), std::string());
	CHECK_EQ(ssdp_location("HTTP/1.1 200 OK\r\nST: x\r\nLOCATION:  http://10.0.0.1:5000/rootDesc.xml\r\n\r\n"),
		std::string("http://10.0.0.1:5000/rootDesc.xml"));
	CHECK_EQ(ssdp_location("HTTP/1.1 404 Not Found\r\nLocation: http://x/\r\n\r\n"), std::string());
	std::string type, control;
	CHECK(find_wan_service("<root><URLBase>http://10.0.0.1:80/</URLBase><service><serviceType>urn:schemas-upnp-org:"
		"service:WANPPPConnection:1</serviceType><controlURL>ppp</controlURL></service></root>",
		"http://10.0.0.1:5000/d.xml", type, control));
	CHECK_EQ(control, std::string("http://10.0.0.1:80/ppp"));
	CHECK(find_wan_service("<service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:2</serviceType>"
		"<controlURL>http://10.0.0.2:1/c</controlURL></service>", "http://10.0.0.1:5000/d.xml", type, control));
	CHECK_EQ(control, std::string("http://10.0.0.2:1/c"));
	CHECK(!find_wan_service("<service><serviceType>urn:schemas-upnp-org:service:Layer3Forwarding:1</serviceType>"
		"<controlURL>/l3f</controlURL></service>", "http://10.0.0.1:5000/d.xml", type, control));
	CHECK_EQ(xml_value("<m:R><NewExternalIPAddress> 1.2.3.4 </NewExternalIPAddress></m:R>", "NewExternalIPAddress"),
		std::string("1.2.3.4"));
	CHECK_EQ(xml_value("<a:errorCode>718</a:errorCode>", "errorCode"), std::string("718"));
	CHECK_EQ(xml_value("<NoerrorCode>1</NoerrorCode>", "errorCode"), std::string());
}
