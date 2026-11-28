/*
 * Copyright (c) 2026, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

/* USB network device with a web page to switch the board's LEDs.
 *
 * With device.ncm in modm:ext:tinyusb:config the board is a CDC-NCM adapter,
 * with device.ecm_rndis it offers an RNDIS configuration (Windows) and a
 * CDC-ECM configuration (macOS), Linux takes either.
 *
 * The DFU runtime interface (device.dfu_rt, listed first, so that it is
 * interface 0 for `scons program-dfu`) restarts the board in the STM32 system
 * bootloader, which updates it without a debugger. Flash the board once via
 * its BOOT0 button and DFU, or a debugger.
 *
 * By default board and host pick link-local addresses themselves: 169.254.x.y
 * (AutoIP) and IPv6, no DHCP. The board answers mDNS as modm.local and announces
 * its web page as the _http._tcp service "modm xxxx", with the last two bytes
 * of its MAC address, which comes from the unique ID. With several boards on
 * one host, modm.local reaches any of them, but Bonjour browsers find each one
 * by its service. With Zeroconf = false the board is 192.168.7.1 and gives
 * the host 192.168.7.2 via DHCP, without router or DNS options so the host
 * keeps its default route.
 *
 *   GET  /            the web page
 *   GET  /api/state   {"led":..,"uptime":..}
 *   POST /api/led?v=1 LEDs on (0 off, t toggle), returns the state
 */

#include <modm/board.hpp>
#include <modm/processing/timer.hpp>
#include <modm_lwip.hpp>
#include <tusb.h>
#include <class/net/dhserver.h>

#include <lwip/apps/mdns.h>
#include <lwip/autoip.h>
#include <lwip/etharp.h>
#include <lwip/ethip6.h>
#include <lwip/tcp.h>
#include <netif/ethernet.h>

#include <cstdio>
#include <cstring>
#include <iterator>

#include "index.hpp"

using namespace std::chrono_literals;

/// true: link-local AutoIP addresses, false: fixed address and DHCP server
constexpr bool Zeroconf = true;

// ============================================================================
// lwIP network interface on top of the TinyUSB network class
netif usbNetif;
pbuf* receivedFrame{};

static err_t
linkOutput(netif*, pbuf* p)
{
	while (true)
	{
		if (not tud_ready()) return ERR_USE;
		if (tud_network_can_xmit(p->tot_len)) {
			tud_network_xmit(p, 0);
			return ERR_OK;
		}
		tud_task();
	}
}

extern "C" bool
tud_network_recv_cb(const uint8_t* src, uint16_t size)
{
	if (receivedFrame) return false; // busy, TinyUSB keeps it until recv_renew
	if (size and (receivedFrame = pbuf_alloc(PBUF_RAW, size, PBUF_POOL)))
		pbuf_take(receivedFrame, src, size);
	return true;
}

extern "C" uint16_t
tud_network_xmit_cb(uint8_t* dst, void* ref, uint16_t)
{
	pbuf* p = static_cast<pbuf*>(ref);
	return pbuf_copy_partial(p, dst, p->tot_len, 0);
}

extern "C" void
tud_network_init_cb()
{
	if (receivedFrame) pbuf_free(receivedFrame);
	receivedFrame = nullptr;
}

static err_t
netifInit(netif* nif)
{
	nif->mtu = CFG_TUD_NET_MTU - 14;
	nif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_IGMP |
				 NETIF_FLAG_MLD6 | NETIF_FLAG_LINK_UP | NETIF_FLAG_UP;
	nif->name[0] = 'u'; nif->name[1] = 's';
	nif->linkoutput = linkOutput;
	nif->output = etharp_output;
	nif->output_ip6 = ethip6_output;
	nif->hwaddr_len = 6;
	// The host uses tud_network_mac_address, the board the same with the last bit flipped
	std::memcpy(nif->hwaddr, tud_network_mac_address, 6);
	nif->hwaddr[5] ^= 0x01;
	return ERR_OK;
}

// ============================================================================
// DHCP server (TinyUSB lib/networking) for up to three hosts
constexpr ip4_addr_t
ip4(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { return {PP_HTONL(LWIP_MAKEU32(a, b, c, d))}; }

const ip4_addr_t ownAddress = ip4(192, 168, 7, 1);
const ip4_addr_t netmask = ip4(255, 255, 255, 0);
dhcp_entry_t dhcpEntries[] =
{
	{.mac = {}, .addr = ip4(192, 168, 7, 2), .lease = 24 * 3600},
	{.mac = {}, .addr = ip4(192, 168, 7, 3), .lease = 24 * 3600},
	{.mac = {}, .addr = ip4(192, 168, 7, 4), .lease = 24 * 3600},
};
// No router and no DNS server, so the host keeps using its own
const dhcp_config_t dhcpConfig =
{
	.router = {}, .port = 67, .dns = {}, .domain = nullptr,
	.num_entry = std::size(dhcpEntries), .entries = dhcpEntries,
};

// ============================================================================
// HTTP: one request per connection, the request line must fit the first segment
// ponytail: no header parsing, add a real parser when requests grow beyond one segment
static bool
respond(tcp_pcb* pcb, const char* type, const char* body, size_t length, bool copy)
{
	char buffer[192];
	size_t n = std::snprintf(buffer, sizeof(buffer), "HTTP/1.1 200 OK\r\nContent-Type: %s\r\n"
			"Content-Length: %u\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
			type, unsigned(length));
	// Small bodies go into the same segment as the header
	if (copy) { std::memcpy(buffer + n, body, length); n += length; length = 0; }
	if (tcp_write(pcb, buffer, n, TCP_WRITE_FLAG_COPY | (length ? TCP_WRITE_FLAG_MORE : 0)) != ERR_OK)
		return false;
	// The page stays in flash, lwIP sends it from there
	return not length or tcp_write(pcb, body, length, 0) == ERR_OK;
}

static err_t
httpReceive(void*, tcp_pcb* pcb, pbuf* p, err_t)
{
	if (not p) { tcp_close(pcb); return ERR_OK; }
	char request[64]{};
	pbuf_copy_partial(p, request, sizeof(request) - 1, 0);
	tcp_recved(pcb, p->tot_len);
	pbuf_free(p);

	// "METHOD /path HTTP/1.1"
	char* path = std::strchr(request, ' ');
	if (not path) { tcp_abort(pcb); return ERR_ABRT; }
	*path++ = 0;
	if (char* end = std::strchr(path, ' ')) *end = 0;
	if (not std::strcmp(request, "POST") and not std::strncmp(path, "/api/led?v=", 11))
	{
		using namespace Board;
		if (path[11] == '1') Leds::write((1u << Leds::width) - 1);
		else if (path[11] == '0') Leds::write(0);
		else if (path[11] == 't') Leds::toggle();
	}
	bool ok;
	if (not std::strncmp(path, "/api/", 5))
	{
		char json[64];
		const int n = std::snprintf(json, sizeof(json), R"({"led":%s,"uptime":%lu})",
				Board::Leds::read() ? "true" : "false",
				(unsigned long) modm::Clock::now().time_since_epoch().count() / 1000);
		ok = respond(pcb, "application/json", json, n, true);
	}
	else ok = respond(pcb, "text/html; charset=utf-8", indexHtml, sizeof(indexHtml) - 1, false);
	// Out of segments or memory: a reset is better than a truncated response
	if (not ok) { tcp_abort(pcb); return ERR_ABRT; }
	tcp_close(pcb);
	return ERR_OK;
}

// ============================================================================
#if CFG_TUD_DFU_RUNTIME
modm::Timeout dfuTimeout;

// Invoked on DFU_DETACH, the reboot waits until TinyUSB finished the request
extern "C" void
tud_dfu_runtime_reboot_to_dfu_cb()
{
	dfuTimeout.restart(100ms);
}
#endif

// ============================================================================
int
main()
{
	Board::initialize();
	Board::initializeUsb();
	tusb_init();

	modm::lwip::initialize();
	if constexpr (Zeroconf)
	{
		netif_add_noaddr(&usbNetif, nullptr, netifInit, ethernet_input);
		autoip_start(&usbNetif);
	}
	else
	{
		netif_add(&usbNetif, &ownAddress, &netmask, IP4_ADDR_ANY4, nullptr, netifInit, ethernet_input);
		dhserv_init(&dhcpConfig);
	}
	netif_set_default(&usbNetif);
	// IPv6 link-local address, also so that mDNS can answer AAAA queries
	netif_create_ip6_linklocal_address(&usbNetif, 1);

	mdns_resp_init();
	mdns_resp_add_netif(&usbNetif, "modm");
	char service[16];
	std::snprintf(service, sizeof(service), "modm %02x%02x", usbNetif.hwaddr[4], usbNetif.hwaddr[5]);
	mdns_resp_add_service(&usbNetif, service, "_http", DNSSD_PROTO_TCP, 80, nullptr, nullptr);

	tcp_pcb* http = tcp_new_ip_type(IPADDR_TYPE_ANY);
	tcp_bind(http, IP_ANY_TYPE, 80);
	tcp_accept(tcp_listen(http), [](void*, tcp_pcb* pcb, err_t) -> err_t {
		tcp_recv(pcb, httpReceive);
		return ERR_OK;
	});

	while (true)
	{
		tud_task();
		if (receivedFrame)
		{
			if (usbNetif.input(receivedFrame, &usbNetif) != ERR_OK) pbuf_free(receivedFrame);
			receivedFrame = nullptr;
			tud_network_recv_renew();
		}
		sys_check_timeouts();
#if CFG_TUD_DFU_RUNTIME
		if (dfuTimeout.execute()) SystemBootloader::reboot();
#endif
	}
	return 0;
}
