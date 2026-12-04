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

#include "crc_unit_test.hpp"
#include <modm/platform.hpp>
#include <modm/math/utils/crc.hpp>

using namespace modm::platform;
using namespace modm::math;

namespace
{

alignas(4) const uint8_t check[] = "123456789";

alignas(4) uint8_t data[1031];

void
fill()
{
	uint32_t state{1};
	for (auto &byte : data)
	{
		state = state * 1664525ul + 1013904223ul;
		byte = state >> 24;
	}
}

/// Compares the unit with the software for all alignments and short lengths.
template< CrcParameters P >
bool
compare()
{
	for (uint8_t offset = 0; offset < 4; ++offset)
	{
		for (size_t length = 0; length <= 64; ++length)
			if (Crc::crc<P>(data + offset, length) != modm::math::crc<P>(data + offset, length))
				return false;
		const size_t length = sizeof(data) - offset;
		if (Crc::crc<P>(data + offset, length) != modm::math::crc<P>(data + offset, length))
			return false;
	}
	return true;
}

}	// namespace

void
CrcUnitTest::setUp()
{
	Crc::enable();
}

void
CrcUnitTest::testCheckValue()
{
	TEST_ASSERT_EQUALS(Crc::crc32(check, 9), 0xCBF4'3926ul);
	TEST_ASSERT_EQUALS(Crc::crc32(check, 0), 0ul);
	TEST_ASSERT_EQUALS(Crc::crc32(check + 1, 8), modm::math::crc32(check + 1, 8));
}

void
CrcUnitTest::testLengthsAndAlignments()
{
	fill();
	for (uint8_t offset = 0; offset < 4; ++offset)
	{
		for (size_t length = 0; length <= 64; ++length)
		{
			TEST_ASSERT_EQUALS(Crc::crc32(data + offset, length),
							   modm::math::crc32(data + offset, length));
		}
		TEST_ASSERT_EQUALS(Crc::crc32(data + offset, sizeof(data) - offset),
						   modm::math::crc32(data + offset, sizeof(data) - offset));
	}
}

void
CrcUnitTest::testCatalogue()
{
	fill();
	// Check values of the CRC catalogue
	TEST_ASSERT_EQUALS(Crc::crc<Crc32Bzip2>(check, 9), 0xFC89'1918ul);
	TEST_ASSERT_EQUALS(Crc::crc<Crc32Mpeg2>(check, 9), 0x0376'E6E7ul);
	TEST_ASSERT_TRUE(compare<Crc32Mpeg2>());
	TEST_ASSERT_TRUE((compare<CrcParameters{.init = 0, .reflect = false}>()));
	TEST_ASSERT_TRUE((compare<CrcParameters{.init = 0x1234'5678}>()));
#ifdef CRC_CR_POLYSIZE
	TEST_ASSERT_EQUALS(Crc::crc<Crc32c>(check, 9), 0xE306'9283ul);
	TEST_ASSERT_EQUALS(Crc::crc<Crc16Modbus>(check, 9), 0x4B37ul);
	TEST_ASSERT_EQUALS(Crc::crc<Crc16Ibm3740>(check, 9), 0x29B1ul);
	TEST_ASSERT_EQUALS(Crc::crc<Crc8Smbus>(check, 9), 0xF4ul);
	TEST_ASSERT_EQUALS(Crc::crc<Crc8Maxim>(check, 9), 0xA1ul);
	TEST_ASSERT_EQUALS(Crc::crc<Crc7Mmc>(check, 9), 0x75ul);
	TEST_ASSERT_TRUE(compare<Crc32c>());
	TEST_ASSERT_TRUE(compare<Crc16Modbus>());
	TEST_ASSERT_TRUE(compare<Crc16Ibm3740>());
	TEST_ASSERT_TRUE(compare<Crc8Maxim>());
	TEST_ASSERT_TRUE(compare<Crc7Mmc>());
	// CRC-7/ROHC
	TEST_ASSERT_TRUE((compare<CrcParameters{.polynomial = 0x4F, .width = 7, .init = 0x7F, .xorout = 0}>()));
#endif
}
