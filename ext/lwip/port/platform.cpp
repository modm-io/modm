/*
 * Copyright (c) 2026, Kaelin Laundry
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */

#include <modm/architecture/interface/assert.hpp>
#include <modm/architecture/interface/clock.hpp>
#include <modm/architecture/utils.hpp>
#if __has_include(<modm/debug/logger.hpp>)
#	include <modm/debug/logger.hpp>
#	define MODM_LWIP_HAS_LOGGER 1
#endif

#include <cstdarg>
#include <cstdio>

extern "C" void
modm_lwip_diag(const char* format, ...)
{
#ifdef MODM_LWIP_HAS_LOGGER
	MODM_LOG_DEBUG << "[lwIP] ";
	va_list args;
	va_start(args, format);
	MODM_LOG_DEBUG.vprintf(format, args);
	va_end(args);
	MODM_LOG_DEBUG << modm::endl;
#else
	(void) format; // without modm:debug the diagnostics go nowhere
#endif
}

extern "C" void
modm_lwip_assert_fail(const char* message, const char* file, int line)
{
#if MODM_ASSERTION_INFO_HAS_DESCRIPTION
	char description[192];
	std::snprintf(description, sizeof(description), "%s at %s:%d", message, file, line);
	modm_assert(false, "lwip.assert", description, line);
#else
	// The description is not part of the assertion info, the line is the context
	(void) message; (void) file;
	modm_assert(false, "lwip.assert", "", line);
#endif
}

extern "C" modm_weak unsigned long
modm_lwip_rand()
{
	// xorshift32, seeded from the microsecond clock on first use
	static uint32_t state{0};
	if (state == 0) state = modm::chrono::micro_clock::now().time_since_epoch().count() | 1;
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}
