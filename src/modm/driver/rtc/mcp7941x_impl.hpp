/*
 * Copyright (c) 2021, Odin Holmes
 * Copyright (c) 2021, Raphael Lehmann
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_MCP7941X_HPP
#	error  "Don't include this file directly, use 'mcp7941x.hpp' instead!"
#endif

// ----------------------------------------------------------------------------
template < typename I2cMaster >
constexpr modm::Mcp7941x<I2cMaster>::Mcp7941x(uint8_t address)
:	I2cDevice<I2cMaster>(address), dateTime{}
{
}

template < typename I2cMaster >
std::optional<modm::mcp7941x::DateTime>
modm::Mcp7941x<I2cMaster>::getDateTime()
{
	if (I2cDevice<I2cMaster>::writeRead(&addr_seconds, 1, scratch, 7)) {
		dateTime.seconds = decodeBcd(scratch[0] & 0b0111'1111);
		dateTime.minutes = decodeBcd(scratch[1]);
		dateTime.hours = decodeBcd(scratch[2] & 0b0011'1111);
		//no need for day of the week
		dateTime.days = decodeBcd(scratch[4]);
		dateTime.months = decodeBcd(scratch[5] & 0b0001'1111);
		dateTime.years = decodeBcd(scratch[6]);
		return dateTime;
	}
	return std::nullopt;
}

template < typename I2cMaster >
bool
modm::Mcp7941x<I2cMaster>::setDateTime(DateTime dt)
{
	scratch[0] = addr_seconds;
	scratch[1] = 0x00; // stop oscillator
	if (not I2cDevice<I2cMaster>::write(scratch, 2)) {
		return false;
	}
	// the counters may still roll over until OSCRUN is cleared, which takes at least 1 ms
	if (not modm::this_fiber::poll_for(std::chrono::milliseconds(10), [&]{ return not oscillatorRunning(); })) {
		return false;
	}
	scratch[0] = addr_seconds;
	scratch[1] = 0x00;
	scratch[2] = encodeBcd(dt.minutes);
	scratch[3] = encodeBcd(dt.hours);
	scratch[4] = 0b0000'1000 /* Set VBATEN bit */ | 1 /* weekday must be 1-7 */;
	scratch[5] = encodeBcd(dt.days);
	scratch[6] = encodeBcd(dt.months);
	scratch[7] = encodeBcd(dt.years);
	if (not I2cDevice<I2cMaster>::write(scratch, 8)) {
		return false;
	}
	scratch[0] = addr_seconds;
	scratch[1] = encodeBcd(dt.seconds) | 0b1000'0000 /* Start oscillator bit */;
	return I2cDevice<I2cMaster>::write(scratch, 2);
}

template < typename I2cMaster >
bool
modm::Mcp7941x<I2cMaster>::oscillatorRunning()
{
	if (I2cDevice<I2cMaster>::writeRead(&addr_weekday, 1, scratch, 1)) {
		return scratch[0] & 0b0010'0000 /* OSCRUN bit */;
	}
	return false;
}


template < typename I2cMaster >
constexpr modm::Mcp7941xEeprom<I2cMaster>::Mcp7941xEeprom(uint8_t address)
:	I2cDevice<I2cMaster>(address)
{
}

template < typename I2cMaster >
std::optional<std::array<uint8_t, 8>>
modm::Mcp7941xEeprom<I2cMaster>::getUniqueId()
{
	if (not I2cDevice<I2cMaster>::writeRead(&addr_unique_id, 1, data.data(), 8)) {
		return std::nullopt;
	}
	return data;
}
