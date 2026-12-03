/*
 * Copyright (c) 2023, Rasmus Kleist Hørlyck Sørensen
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include <modm/math/utils/bcd.hpp>

#include "bcd_test.hpp"

void
BcdTest::testFromBcd()
{
	TEST_ASSERT_EQUALS(modm::fromBcd(0x01).value_or(UINT32_MAX), 0x01U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x02).value_or(UINT32_MAX), 0x02U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x03).value_or(UINT32_MAX), 0x03U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x04).value_or(UINT32_MAX), 0x04U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x05).value_or(UINT32_MAX), 0x05U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x06).value_or(UINT32_MAX), 0x06U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x07).value_or(UINT32_MAX), 0x07U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x08).value_or(UINT32_MAX), 0x08U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x09).value_or(UINT32_MAX), 0x09U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x123456).value_or(UINT32_MAX), 123456U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0x99999999).value_or(UINT32_MAX), 99999999U);
	TEST_ASSERT_EQUALS(modm::fromBcd(0).value_or(UINT32_MAX), 0U);

	TEST_ASSERT_FALSE(modm::fromBcd(0x1a));
	TEST_ASSERT_FALSE(modm::fromBcd(0xa0));
	TEST_ASSERT_FALSE(modm::fromBcd(0xff));
	TEST_ASSERT_FALSE(modm::fromBcd(0xf0000000));

	static_assert(modm::fromBcd(0x59) == 59u);
	static_assert(not modm::fromBcd(0x5a));
}

void
BcdTest::testToBcd()
{
	TEST_ASSERT_EQUALS(modm::toBcd(0x01), 0x01U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x02), 0x02U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x03), 0x03U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x04), 0x04U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x05), 0x05U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x06), 0x06U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x07), 0x07U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x08), 0x08U);
	TEST_ASSERT_EQUALS(modm::toBcd(0x09), 0x09U);
	TEST_ASSERT_EQUALS(modm::toBcd(0), 0U);
	TEST_ASSERT_EQUALS(modm::toBcd(59), 0x59U);
	TEST_ASSERT_EQUALS(modm::toBcd(99999999), 0x99999999U);
	// only 8 digits fit, the 9th one is dropped
	TEST_ASSERT_EQUALS(modm::toBcd(123456789), 0x23456789U);

	static_assert(modm::toBcd(12) == 0x12u);
}