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

/* lwIP over PPP on the ST-LINK virtual COM port, for boards without Ethernet
 * or USB device. The board is the PPP server at 192.168.8.1 and assigns
 * 192.168.8.2 to the peer, no authentication. On Linux or macOS:
 *
 *   sudo pppd /dev/ttyACM0 921600 noauth local nocrtscts nodetach
 *
 *   TCP port 7    echoes everything back
 *   TCP port 80   GET /         {"led":..,"button":..,"uptime":..}
 *                 GET /led?v=1  LED on (0 off, t toggle), returns the state
 *
 * The PPP frames use the logger's UART, so nothing may log to it.
 */

#include <modm/board.hpp>
#include <modm_lwip.hpp>

#include <lwip/tcp.h>
#include <netif/ppp/pppos.h>

#include <cstdio>
#include <cstring>

using namespace Board;

// The board's logger UART without a receive buffer would lose PPP frames
using PppUart = BufferedUart<UsartHal2, UartTxBuffer<2048>, UartRxBuffer<2048>>;

const ip4_addr_t ownAddress{PP_HTONL(LWIP_MAKEU32(192, 168, 8, 1))};
const ip4_addr_t peerAddress{PP_HTONL(LWIP_MAKEU32(192, 168, 8, 2))};

netif pppNetif;
ppp_pcb* ppp;

static u32_t
pppOutput(ppp_pcb*, const void* data, u32_t length, void*)
{
	auto* bytes = static_cast<const uint8_t*>(data);
	for (u32_t sent = 0; sent < length;)
		sent += PppUart::write(bytes + sent, length - sent);
	return length;
}

static void
pppStatus(ppp_pcb* pcb, int error, void*)
{
	// Wait for the next peer after it hung up or the link failed
	if (error != PPPERR_NONE and error != PPPERR_USER) ppp_listen(pcb);
}

// ============================================================================
// TCP echo: data is only acknowledged once it was written back, so the peer
// cannot send more than the receive window while the send buffer is full.
static void
echoPending(tcp_pcb* pcb, pbuf*& pending)
{
	while (pending and pending->len <= tcp_sndbuf(pcb))
	{
		if (tcp_write(pcb, pending->payload, pending->len, TCP_WRITE_FLAG_COPY) != ERR_OK) break;
		tcp_recved(pcb, pending->len);
		pbuf* next = pending->next;
		if (next) pbuf_ref(next);
		pbuf_free(pending);
		pending = next;
	}
	tcp_output(pcb);
}

static err_t
echoAccept(void*, tcp_pcb* pcb, err_t)
{
	tcp_arg(pcb, nullptr); // the pending pbuf chain
	tcp_recv(pcb, [](void* arg, tcp_pcb* pcb, pbuf* p, err_t) -> err_t
	{
		auto pending = static_cast<pbuf*>(arg);
		if (not p)
		{
			if (pending) pbuf_free(pending);
			tcp_arg(pcb, nullptr);
			if (tcp_close(pcb) != ERR_OK) { tcp_abort(pcb); return ERR_ABRT; }
			return ERR_OK;
		}
		if (pending) pbuf_cat(pending, p); else pending = p;
		echoPending(pcb, pending);
		tcp_arg(pcb, pending);
		return ERR_OK;
	});
	tcp_sent(pcb, [](void* arg, tcp_pcb* pcb, u16_t) -> err_t
	{
		auto pending = static_cast<pbuf*>(arg);
		echoPending(pcb, pending);
		tcp_arg(pcb, pending);
		return ERR_OK;
	});
	tcp_err(pcb, [](void* arg, err_t) { if (arg) pbuf_free(static_cast<pbuf*>(arg)); });
	return ERR_OK;
}

// ============================================================================
// HTTP: one request per connection, the request line must fit the first segment
// ponytail: no header parsing, add a real parser when requests grow beyond one segment
static err_t
httpAccept(void*, tcp_pcb* pcb, err_t)
{
	tcp_recv(pcb, [](void*, tcp_pcb* pcb, pbuf* p, err_t) -> err_t
	{
		if (not p) { tcp_close(pcb); return ERR_OK; }
		char request[64]{};
		pbuf_copy_partial(p, request, sizeof(request) - 1, 0);
		tcp_recved(pcb, p->tot_len);
		pbuf_free(p);

		if (const char* v = std::strstr(request, "/led?v="); v and v < std::strchr(request, '\n'))
		{
			if (v[7] == '1') LedD13::set();
			else if (v[7] == '0') LedD13::reset();
			else if (v[7] == 't') LedD13::toggle();
		}
		char response[192];
		const int body = std::snprintf(response + 96, 96, R"({"led":%s,"button":%s,"uptime":%lu})",
				LedD13::isSet() ? "true" : "false", Button::read() ? "true" : "false",
				(unsigned long) modm::Clock::now().time_since_epoch().count() / 1000);
		const int head = std::snprintf(response, 96, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
				"Content-Length: %d\r\nConnection: close\r\n\r\n", body);
		tcp_write(pcb, response, head, TCP_WRITE_FLAG_COPY);
		tcp_write(pcb, response + 96, body, TCP_WRITE_FLAG_COPY);
		tcp_close(pcb);
		return ERR_OK;
	});
	return ERR_OK;
}

static void
listen(uint16_t port, tcp_accept_fn accept)
{
	tcp_pcb* pcb = tcp_new();
	tcp_bind(pcb, IP_ADDR_ANY, port);
	tcp_accept(tcp_listen(pcb), accept);
}

// ============================================================================
int
main()
{
	Board::initialize();
	PppUart::connect<stlink::Tx::Tx, stlink::Rx::Rx>();
	PppUart::initialize<SystemClock, 921600_Bd>();

	modm::lwip::initialize();
	ppp = pppos_create(&pppNetif, pppOutput, pppStatus, nullptr);
	ppp_set_ipcp_ouraddr(ppp, &ownAddress);
	ppp_set_ipcp_hisaddr(ppp, &peerAddress);
	ppp_set_default(ppp);
	ppp_listen(ppp);

	listen(7, echoAccept);
	listen(80, httpAccept);

	while (true)
	{
		uint8_t buffer[256];
		const size_t length = PppUart::read(buffer, sizeof(buffer));
		if (length) pppos_input(ppp, buffer, length);
		sys_check_timeouts();
	}
	return 0;
}
