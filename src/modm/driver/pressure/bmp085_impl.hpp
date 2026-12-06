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
		const auto *raw = reinterpret_cast<const uint8_t*>(&c);
		c.ac1 = raw[0] << 8 | raw[1];
		c.ac2 = raw[2] << 8 | raw[3];
		c.ac3 = raw[4] << 8 | raw[5];
		c.ac4 = raw[6] << 8 | raw[7];
		c.ac5 = raw[8] << 8 | raw[9];
		c.ac6 = raw[10] << 8 | raw[11];
		c.b1 = raw[12] << 8 | raw[13];
		c.b2 = raw[14] << 8 | raw[15];
		c.mb = raw[16] << 8 | raw[17];
		c.mc = raw[18] << 8 | raw[19];
		c.md = raw[20] << 8 | raw[21];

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

