/*
 * Copyright (c) 2009, Martin Rosekeit
 * Copyright (c) 2009, Thorsten Lajewski
 * Copyright (c) 2009-2010, Fabian Greif
 * Copyright (c) 2012, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include <modm/math/filter/pid.hpp>

#include "pid_test.hpp"

constexpr modm::Pid<int16_t, 10>::Parameter pidParameter(1.f, 0.5f, 0.f, 100, 200);

void
PidTest::testCreation()
{
	modm::Pid<int16_t, 10> controller;

	modm::Pid<int16_t, 10>::Parameter parameter(0.1, 0.2, 0.3, 32767, 100);

	controller.setParameter(parameter);

	controller.reset();

	controller.update(13);

	controller.getValue();
}

void
PidTest::testErrorSumLimit()
{
	// integral limited to 200, not 200 * ScaleFactor
	modm::Pid<int16_t, 10> scaled(0.f, 1.f, 0.f, 200, 30000);
	for (int ii = 0; ii < 5; ii++) scaled.update(100);
	TEST_ASSERT_EQUALS(scaled.getErrorSum(), 200);
	TEST_ASSERT_EQUALS(scaled.getValue(), 200);

	// the sum is limited before it can overflow
	modm::Pid<int16_t> pid(0.f, 1.f, 0.f, 30000, 32767);
	pid.update(20000);
	pid.update(20000);
	TEST_ASSERT_EQUALS(pid.getErrorSum(), 30000);
	TEST_ASSERT_EQUALS(pid.getValue(), 30000);
}
