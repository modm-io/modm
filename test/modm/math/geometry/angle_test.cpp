/*
 * Copyright (c) 2009-2011, Fabian Greif
 * Copyright (c) 2010, Martin Rosekeit
 * Copyright (c) 2012, Niklas Hauser
 * Copyright (c) 2012, Sascha Schade
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include <modm/math/geometry/angle.hpp>
#include <modm/math/geometry/angle_int.hpp>

#include "angle_test.hpp"

static_assert(modm::Angle::reverse(0.f) == -std::numbers::pi_v<float>);
static_assert(modm::Angle::perpendicular(0.f, false) == std::numbers::pi_v<float> / 2);
static_assert(modm::Angle::normalize(3 * std::numbers::pi_v<float>) <= std::numbers::pi_v<float>);

void
AngleTest::testNormalize()
{
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::normalize( 0.3 * M_PI),  0.3 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::normalize(-0.6 * M_PI), -0.6 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::normalize( 2.9 * M_PI),  0.9 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::normalize(-2.9 * M_PI), -0.9 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::normalize( 1.5 * M_PI), -0.5 * M_PI);
}

void
AngleTest::testReverse()
{
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::reverse(-0.5 * M_PI),  0.5 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::reverse(-0.9 * M_PI),  0.1 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::reverse( 0.7 * M_PI), -0.3 * M_PI);
}

void
AngleTest::testPerpendicularCw()
{
	auto pi_angle = modm::Angle::perpendicular(-0.5 * M_PI, true);
	// angle wraps at M_PI
	// legal results can be -M_PI or M_PI due to numerical reasons
	if(pi_angle < 0) {
		pi_angle *= -1;
	}
	TEST_ASSERT_EQUALS_FLOAT(pi_angle, 1.0 * M_PI);

	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::perpendicular(-0.9 * M_PI, true),  0.6 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::perpendicular( 0.7 * M_PI, true),  0.2 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::perpendicular( 0.1 * M_PI, true), -0.4 * M_PI);
}

void
AngleTest::testPerpendicularCcw()
{
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::perpendicular(-0.5 * M_PI, false),  0.0 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::perpendicular(-0.9 * M_PI, false), -0.4 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::perpendicular( 0.7 * M_PI, false), -0.8 * M_PI);
	TEST_ASSERT_EQUALS_FLOAT(modm::Angle::perpendicular( 0.1 * M_PI, false),  0.6 * M_PI);
}

void
AngleTest::testIntegerAngleDelta()
{
	modm::IntegerAngle<12> angle{4094};
	TEST_ASSERT_EQUALS(angle.getDelta(), 0);
	angle.data = 4095;
	TEST_ASSERT_EQUALS(angle.getDelta(), 1);
	// wrap around by one count
	angle.data = 0;
	TEST_ASSERT_EQUALS(angle.getDelta(), 1);
	angle.data = 4095;
	TEST_ASSERT_EQUALS(angle.getDelta(), -1);

	// each instance has its own previous value
	modm::IntegerAngle<12> other{100};
	TEST_ASSERT_EQUALS(other.getDelta(), 0);

	TEST_ASSERT_EQUALS_FLOAT(modm::IntegerAngle<12>{2048}.toDegree(), 180.f);
}
