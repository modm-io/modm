/*
 * Copyright (c) 2012-2015, 2018, Niklas Hauser
 * Copyright (c) 2014, 2016, Sascha Schade
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_BMP085_HPP
#	error  "Don't include this file directly, use 'bmp085.hpp' instead!"
#endif
#include <modm/math/utils/bit_operation.hpp>
#include <modm/math/utils/endianness.hpp>

// ----------------------------------------------------------------------------
template < typename I2cMaster >
constexpr modm::Bmp085<I2cMaster>::Bmp085(DataBase &data, uint8_t address) :
	I2cDevice<I2cMaster>(address), data(data)
{
}

// ----------------------------------------------------------------------------
// MARK: - Tasks
template < typename I2cMaster >
bool
modm::Bmp085<I2cMaster>::initialize(Mode mode)
{
	setMode(mode);
	buffer[0] = i(Register::CAL_AC1);

	if (I2cDevice<I2cMaster>::writeRead(buffer, 1, reinterpret_cast<uint8_t*>(&data.calibration), 22))
	{
		auto &c = data.calibration;
		c.ac1 = modm::fromBigEndian(c.ac1);
		c.ac2 = modm::fromBigEndian(c.ac2);
		c.ac3 = modm::fromBigEndian(c.ac3);
		c.ac4 = modm::fromBigEndian(c.ac4);
		c.ac5 = modm::fromBigEndian(c.ac5);
		c.ac6 = modm::fromBigEndian(c.ac6);
		c.b1 = modm::fromBigEndian(c.b1);
		c.b2 = modm::fromBigEndian(c.b2);
		c.mb = modm::fromBigEndian(c.mb);
		c.mc = modm::fromBigEndian(c.mc);
		c.md = modm::fromBigEndian(c.md);

		return true;
	}

	return false;
}

template < typename I2cMaster >
bool
modm::Bmp085<I2cMaster>::readout()
{
	// Start temperature reading
	buffer[0] = i(Register::CONTROL);
	buffer[1] = i(Conversion::Temperature);
	if (not I2cDevice<I2cMaster>::write(buffer, 2))
		return false;

	// Wait until temperature reading is succeeded
	modm::this_fiber::sleep_for(5ms);

	// Get the temperature from sensor
	buffer[0] = i(Register::MSB);
	if (not I2cDevice<I2cMaster>::writeRead(buffer, 1, data.raw, 2))
		return false;

	// Notify data class about changed buffer.
	data.rawTemperatureTouched();

	// buffer the mode for the timer later
	bufferedMode = data.meta & i(Mode::Mask);
	// Now start converting the pressure
	buffer[0] = i(Register::CONTROL);
	buffer[1] = i(Conversion::Pressure) | bufferedMode;
	if (not I2cDevice<I2cMaster>::write(buffer, 2))
		return false;

	// Wait until sensor has converted the pressure
	modm::this_fiber::sleep_for(std::chrono::milliseconds(conversionDelay[bufferedMode >> 6]));

	// Get the pressure from sensor
	buffer[0] = i(Register::MSB);
	if (not I2cDevice<I2cMaster>::writeRead(buffer, 1, data.raw + 2, 3))
		return false;

	// Notify data class about changed buffer.
	data.rawPressureTouched();

	return true;
}

