/*
 * Copyright (c) 2026, Tudor Fanaru
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include <modm/math/utils/crc.hpp>

#include "crc_test.hpp"

namespace
{
	// "123456789" is the input the CRC catalogue publishes check values against,
	// so the expectations below are external references.
	const uint8_t check_input[9] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
}

void
CrcTest::testCrc8CcittCheckValue()
{
	// CRC-8 with polynomial 0x07 and init 0xFF.
	TEST_ASSERT_EQUALS(modm::math::crc8_ccitt(check_input, sizeof(check_input)), 0xFBU);
}

void
CrcTest::testCrc8CcittUsesEveryInputBit()
{
	// Regression: shifting before testing bit 7 discards it, leaving the MSB of
	// every input byte unexamined. That made crc8_ccitt_update(crc, d) equal
	// crc8_ccitt_update(crc, d ^ 0x80) for all 32768 (crc, d) pairs, put only
	// 128 of 256 outputs in reach, and left single-bit errors in that position
	// undetectable.
	for (uint16_t crc = 0; crc < 256; ++crc)
	{
		for (uint16_t data = 0; data < 128; ++data)
		{
			const uint8_t a = modm::math::crc8_ccitt_update(uint8_t(crc), uint8_t(data));
			const uint8_t b = modm::math::crc8_ccitt_update(uint8_t(crc), uint8_t(data ^ 0x80));
			TEST_ASSERT_TRUE(a != b);
		}
	}
}

void
CrcTest::testCrc16CcittCheckValue()
{
	// CRC-16/MCRF4XX: reflected polynomial 0x8408, init 0xFFFF, no final xor.
	TEST_ASSERT_EQUALS(modm::math::crc16_ccitt(check_input, sizeof(check_input)), 0x6F91U);
}

void
CrcTest::testCrc32CheckValue()
{
	// CRC-32/ISO-HDLC, as used by zlib and PNG.
	TEST_ASSERT_EQUALS(modm::math::crc32(check_input, sizeof(check_input)), 0xCBF43926UL);
}

void
CrcTest::testCatalogueCheckValues()
{
	using namespace modm::math;
	const uint8_t *data = check_input;
	TEST_ASSERT_EQUALS(crc<Crc32>(data, 9), 0xCBF4'3926UL);
	TEST_ASSERT_EQUALS(crc<Crc32Bzip2>(data, 9), 0xFC89'1918UL);
	TEST_ASSERT_EQUALS(crc<Crc32Mpeg2>(data, 9), 0x0376'E6E7UL);
	TEST_ASSERT_EQUALS(crc<Crc32c>(data, 9), 0xE306'9283UL);
	TEST_ASSERT_EQUALS(crc<Crc16Modbus>(data, 9), 0x4B37UL);
	TEST_ASSERT_EQUALS(crc<Crc16Arc>(data, 9), 0xBB3DUL);
	TEST_ASSERT_EQUALS(crc<Crc16Ibm3740>(data, 9), 0x29B1UL);
	TEST_ASSERT_EQUALS(crc<Crc16Xmodem>(data, 9), 0x31C3UL);
	TEST_ASSERT_EQUALS(crc<Crc16Kermit>(data, 9), 0x2189UL);
	TEST_ASSERT_EQUALS(crc<Crc16Mcrf4xx>(data, 9), 0x6F91UL);
	TEST_ASSERT_EQUALS(crc<Crc8Ccitt>(data, 9), 0xFBUL);
	TEST_ASSERT_EQUALS(crc<Crc8Smbus>(data, 9), 0xF4UL);
	TEST_ASSERT_EQUALS(crc<Crc8Maxim>(data, 9), 0xA1UL);
	TEST_ASSERT_EQUALS(crc<Crc7Mmc>(data, 9), 0x75UL);
	// CRC-7/ROHC, reflected and shorter than a byte
	TEST_ASSERT_EQUALS((crc<CrcParameters{.polynomial = 0x4F, .width = 7, .init = 0x7F, .xorout = 0}>(data, 9)), 0x53UL);
	// CRC-16/MCRF4XX computed bitwise instead of by crc16_ccitt()
	TEST_ASSERT_EQUALS((crc<CrcParameters{.polynomial = 0x1021, .width = 16, .init = 0xFFFF'FFFF, .xorout = 0}>(data, 9)), 0x6F91UL);
	// CRC-32/JAMCRC
	TEST_ASSERT_EQUALS(crc<CrcParameters{.xorout = 0}>(data, 9), 0x340B'C6D9UL);
	static constexpr uint8_t input[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
	static_assert(crc<Crc16Modbus>(input, 9) == 0x4B37);
}

namespace
{

template< modm::math::CrcParameters P >
bool
compareTables(const uint8_t *data, size_t size)
{
	using namespace modm::math;
	for (size_t length = 0; length <= size; ++length)
	{
		const uint32_t bitwise = crc<P>(data, length);
		if (crc<P, CrcTable::Nibble>(data, length) != bitwise) return false;
		if (crc<P, CrcTable::Byte>(data, length) != bitwise) return false;
	}
	return true;
}

}

void
CrcTest::testTables()
{
	using namespace modm::math;
	uint8_t data[64];
	uint32_t state{1};
	for (auto &byte : data)
	{
		state = state * 1664525ul + 1013904223ul;
		byte = state >> 24;
	}
	// The presets with a dedicated function check the tables against it
	TEST_ASSERT_TRUE(compareTables<Crc32>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc32Mpeg2>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc16Mcrf4xx>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc16Ibm3740>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc8Ccitt>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc8Maxim>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc7Mmc>(data, sizeof(data)));
	// CRC-7/ROHC, CRC-5/USB and CRC-3/GSM: widths below a byte and a nibble
	constexpr CrcParameters Crc7Rohc{.polynomial = 0x4F, .width = 7, .init = 0x7F, .xorout = 0};
	constexpr CrcParameters Crc5Usb{.polynomial = 0x05, .width = 5, .init = 0x1F, .xorout = 0x1F};
	constexpr CrcParameters Crc3Gsm{.polynomial = 0x3, .width = 3, .init = 0, .reflect = false, .xorout = 0x7};
	TEST_ASSERT_TRUE(compareTables<Crc7Rohc>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc5Usb>(data, sizeof(data)));
	TEST_ASSERT_TRUE(compareTables<Crc3Gsm>(data, sizeof(data)));
	TEST_ASSERT_EQUALS((crc<Crc5Usb, CrcTable::Byte>(check_input, 9)), 0x19UL);
	TEST_ASSERT_EQUALS((crc<Crc5Usb, CrcTable::Nibble>(check_input, 9)), 0x19UL);
	TEST_ASSERT_EQUALS((crc<Crc3Gsm, CrcTable::Byte>(check_input, 9)), 0x4UL);
	TEST_ASSERT_EQUALS((crc<Crc3Gsm, CrcTable::Nibble>(check_input, 9)), 0x4UL);
	TEST_ASSERT_EQUALS((crc<Crc32c, CrcTable::Byte>(check_input, 9)), 0xE306'9283UL);
	static constexpr uint8_t input[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
	static_assert(crc<Crc16Modbus, CrcTable::Byte>(input, 9) == 0x4B37);
	static_assert(crc<Crc16Xmodem, CrcTable::Nibble>(input, 9) == 0x31C3);
}
