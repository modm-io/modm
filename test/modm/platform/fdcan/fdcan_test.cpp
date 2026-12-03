/*
 * Copyright (c) 2021, Christopher Durand
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include "fdcan_test.hpp"

#include <modm/platform.hpp>
#include <modm/board.hpp>

using namespace modm::platform;

void
FdcanTest::testSendReceive()
{
	TEST_ASSERT_TRUE((Fdcan1::initialize<Board::SystemClock, 500_kbps, 1_pct>(9, Fdcan1::Mode::TestInternalLoopback)));
	// receive all extended messages
	Fdcan1::setExtendedFilter(0, Fdcan1::FilterConfig::Fifo1,
			modm::can::ExtendedIdentifier(0),
			modm::can::ExtendedMask(0));

	modm::can::Message message{0x12345678, 7};
	constexpr std::string_view data = "\xDE\xAD\xBE\xEF\x12\x34\x56";
	std::copy(std::begin(data), std::begin(data) + 7, message.data);

	TEST_ASSERT_FALSE(Fdcan1::isMessageAvailable());
	TEST_ASSERT_TRUE(Fdcan1::sendMessage(message));

	modm::delay_ms(1);

	modm::can::Message receivedMessage;
	TEST_ASSERT_TRUE(Fdcan1::getMessage(receivedMessage));
	TEST_ASSERT_EQUALS(receivedMessage.getIdentifier(), 0x12345678u);
	TEST_ASSERT_EQUALS(receivedMessage.getLength(), 7);
	TEST_ASSERT_TRUE(receivedMessage.isExtended());
	TEST_ASSERT_FALSE(receivedMessage.isRemoteTransmitRequest());
	TEST_ASSERT_TRUE(std::equal(std::begin(data), std::begin(data) + 7, receivedMessage.data));
}

void
FdcanTest::testFlexibleData()
{
	TEST_ASSERT_TRUE((Fdcan1::initialize<Board::SystemClock, 500_kbps, 1_pct, 5_Mbps>(
			9, Fdcan1::Mode::TestInternalLoopback)));
	// the data phase uses the transmitter delay compensation with prescaler 1
	TEST_ASSERT_TRUE(FDCAN1->DBTP & FDCAN_DBTP_TDC);
	TEST_ASSERT_EQUALS(uint32_t(FDCAN1->DBTP & FDCAN_DBTP_DBRP), 0u);
	Fdcan1::setExtendedFilter(0, Fdcan1::FilterConfig::Fifo1,
			modm::can::ExtendedIdentifier(0),
			modm::can::ExtendedMask(0));

	modm::can::Message message{0x1234567, modm::can::Message::capacity};
	message.setFlexibleData();
	message.setBitRateSwitching();
	for (uint8_t ii = 0; ii < message.getLength(); ++ii) message.data[ii] = ii * 7;
	TEST_ASSERT_TRUE(Fdcan1::sendMessage(message));

	modm::delay_ms(1);

	modm::can::Message receivedMessage;
	TEST_ASSERT_TRUE(Fdcan1::getMessage(receivedMessage));
	TEST_ASSERT_EQUALS(receivedMessage.getIdentifier(), 0x1234567u);
	TEST_ASSERT_EQUALS(receivedMessage.getLength(), message.getLength());
	TEST_ASSERT_TRUE(receivedMessage.isFlexibleData());
	TEST_ASSERT_TRUE(receivedMessage.isBitRateSwitching());
	TEST_ASSERT_TRUE(std::equal(message.data, message.data + message.getLength(), receivedMessage.data));
	// no protocol error in the data phase: 0 or 7 (unchanged since read)
	const uint32_t dataError = (FDCAN1->PSR & FDCAN_PSR_DLEC) >> FDCAN_PSR_DLEC_Pos;
	TEST_ASSERT_TRUE(dataError == 0 or dataError == 7);
}

void
FdcanTest::testFilters()
{
	TEST_ASSERT_TRUE((Fdcan1::initialize<Board::SystemClock, 500_kbps, 1_pct>(9, Fdcan1::Mode::TestInternalLoopback)));
	// receive all extended messages
	Fdcan1::setExtendedFilter(0, Fdcan1::FilterConfig::Fifo1,
			modm::can::ExtendedIdentifier(0),
			modm::can::ExtendedMask(0));

	Fdcan1::setStandardFilter(27, Fdcan1::FilterConfig::Fifo0,
			modm::can::StandardIdentifier(0x108),
			modm::can::StandardMask(0x1F8));

	modm::can::Message message{0x188, 0};
	message.setExtended(false);
	Fdcan1::sendMessage(message);
	modm::delay_ms(1);
	TEST_ASSERT_FALSE(Fdcan1::isMessageAvailable());

	message.setIdentifier(0xF09);
	Fdcan1::sendMessage(message);
	modm::delay_ms(1);
	TEST_ASSERT_TRUE(Fdcan1::isMessageAvailable());
	TEST_ASSERT_TRUE(Fdcan1::getMessage(message));
	TEST_ASSERT_FALSE(message.isExtended());
}

void
FdcanTest::testBuffers()
{
	TEST_ASSERT_TRUE((Fdcan1::initialize<Board::SystemClock, 500_kbps, 1_pct>(9, Fdcan1::Mode::TestInternalLoopback)));
	// receive all extended messages
	Fdcan1::setExtendedFilter(0, Fdcan1::FilterConfig::Fifo1,
			modm::can::ExtendedIdentifier(0),
			modm::can::ExtendedMask(0));

	// send (RxBufferSize + HW FIFO size) messages. Exceeds internal peripheral
	// queue size and software queue size individually, but not both added
	// together. So no message should get lost.
	const uint_fast16_t numberOfMsgs = Fdcan1::RxBufferSize + modm::platform::fdcan::Fdcan1MessageRamConfig.rxFifo1Elements;

	modm::can::Message message{0x4711, 0};
	for (uint_fast16_t i = 0; i < numberOfMsgs; ++i) {
		uint_fast8_t length = i % 8;
		message.setLength(length);
		for (uint_fast8_t dataIndex = 0; dataIndex < length; ++dataIndex) {
			message.data[dataIndex] = i;
		}
		Fdcan1::sendMessage(message);
	}

	modm::delay_ms(20);

	// try to receive same messages
	modm::can::Message receivedMessage;
	for (uint_fast16_t i = 0; i < numberOfMsgs; ++i) {
		TEST_ASSERT_TRUE(Fdcan1::getMessage(receivedMessage));

		TEST_ASSERT_EQUALS(receivedMessage.getIdentifier(), 0x4711u);
		uint_fast8_t length = i % 8;
		TEST_ASSERT_EQUALS(receivedMessage.getLength(), length);
		for (uint_fast8_t dataIndex = 0; dataIndex < length; ++dataIndex) {
			TEST_ASSERT_EQUALS(receivedMessage.data[dataIndex], i);
		}
	}
	TEST_ASSERT_FALSE(Fdcan1::isMessageAvailable());
	TEST_ASSERT_FALSE(Fdcan1::getMessage(message));
}
