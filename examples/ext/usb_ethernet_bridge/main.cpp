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

/* USB to Ethernet adapter: the board is a CDC-NCM network device that forwards
 * every frame between USB and the Ethernet port unchanged, without a network
 * stack. The host gets its address from the Ethernet network (DHCP) as if it
 * was plugged in directly. The MAC receives all frames (promiscuous), since
 * they are addressed to the host's MAC address, not the board's.
 */

#include <modm/board.hpp>
#include <modm/driver/ethernet/lan8742a.hpp>
#include <modm/processing/timer.hpp>
#include <tusb.h>

#include <algorithm>

using namespace std::chrono_literals;
using Mac = modm::platform::EthernetMac;
using Phy = modm::Lan8742a<Board::eth::PhyAddress>;

struct
{
	uint32_t usbToEth, ethToUsb, ethBusy, dropped;
} counters;

// USB to Ethernet: copy the frame into the transmit ring right away
extern "C" bool
tud_network_recv_cb(const uint8_t* src, uint16_t size)
{
	const auto result = Mac::transmit({src, size});
	// TinyUSB keeps the frame until the next tud_network_recv_renew()
	if (result.error == Mac::TransmitError::Busy) { counters.ethBusy++; return false; }
	if (result) counters.usbToEth++;
	else counters.dropped++;
	return true;
}

extern "C" uint16_t
tud_network_xmit_cb(uint8_t* dst, void* ref, uint16_t)
{
	const auto frame = static_cast<Mac::ReceiveBufferLease*>(ref)->buffer();
	std::copy(frame.begin(), frame.end(), dst);
	return frame.size();
}

extern "C" void tud_network_init_cb() {}

// The host sees the Ethernet link state as the USB network connection state
bool linkUp{};
extern "C" bool tud_network_default_link_state_cb() { return linkUp; }

int
main()
{
	Board::initialize();
	Board::initializeUsb();
	tusb_init();
	MODM_LOG_INFO << "\nUSB to Ethernet bridge" << modm::endl;

	Board::eth::connect<Mac>();
	const auto initialized = Mac::initialize<Board::SystemClock>({.promiscuous = true});
	modm_assert(initialized, "eth.init", "Ethernet MAC initialization failed", uintptr_t(initialized.error));
	const auto phyInitialized = Phy::initialize<Mac>();
	modm_assert(phyInitialized, "eth.phy", "Ethernet PHY initialization failed", uintptr_t(phyInitialized.error));

	modm::PeriodicTimer linkTimer{100ms}, logTimer{10s};
	Mac::ReceiveBufferLease received;
	while (true)
	{
		tud_task();
		// Retries a frame that found the transmit ring full
		tud_network_recv_renew();

		// Ethernet to USB: the lease stays in the ring until NCM has room
		if (not received) received = Mac::tryAcquireReceiveBuffer();
		if (received)
		{
			if (not tud_ready()) { received.release(); counters.dropped++; }
			else if (tud_network_can_xmit(received.buffer().size()))
			{
				tud_network_xmit(&received, 0);
				received.release();
				counters.ethToUsb++;
			}
		}

		if (linkTimer.execute())
		{
			if (const auto observed = Phy::readLinkStatus<Mac>(); observed)
			{
				const auto link = Mac::notifyUpdatedLinkStatus(observed.status);
				if (const bool up = link and link.status.state == modm::ethernet::LinkState::Up; up != linkUp)
				{
					linkUp = up;
					Board::LedGreen::set(up);
					tud_network_link_state(TUD_OPT_RHPORT, up);
					MODM_LOG_INFO << "Link " << (up ? "up" : "down") << modm::endl;
				}
			}
		}
		if (logTimer.execute())
		{
			MODM_LOG_INFO << "usb>eth " << counters.usbToEth << " eth>usb " << counters.ethToUsb
						  << " busy " << counters.ethBusy << " dropped " << counters.dropped;
			const auto errors = Mac::getErrorCounters();
			MODM_LOG_INFO << " missed " << errors.rxMissedPackets << " overflow " << errors.rxOverflowPackets
						  << " crc " << errors.rxCrcErrors << " rbu " << errors.rxBufferUnavailable
						  << " txerr " << errors.txDescriptorErrors << modm::endl;
		}
	}
}
