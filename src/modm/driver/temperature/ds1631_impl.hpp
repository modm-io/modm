/*
 * Copyright (c) 2009, Martin Rosekeit
 * Copyright (c) 2009-2011, Fabian Greif
 * Copyright (c) 2011, Georgi Grinshpun
 * Copyright (c) 2012-2015, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_DS1631_HPP
#	error	"Don't include this file directly, use 'ds1631.hpp' instead!"
#endif

// ----------------------------------------------------------------------------
template <typename I2cMaster>
constexpr modm::Ds1631<I2cMaster>::Ds1631(Data &data, uint8_t address) :
	I2cDevice<I2cMaster>(address), data(data)
{
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::initialize()
{
	buffer[0] = uint8_t(Command::Configuration);
	if (not I2cDevice<I2cMaster>::writeRead(buffer, 1, &config.value, 1))
		return false;
	updateConversionTime();
	return true;
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::update()
{
	if (timer.execute())
	{
		// in continuous mode the conversions run on their own
		if (config.any(Config::OneShot))
		{
			startConversion();
			modm::this_fiber::sleep_for(std::chrono::milliseconds(conversionTime.count()));
		}

		readTemperature();
		return true;
	}
	return false;
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::setUpdateRate(uint8_t rate)
{
	// clamp update rate to max 10Hz, the 9-bit conversion takes 94ms
	if (rate == 0) rate = 1;
	if (rate > 10) rate = 10;

	// in continuous mode the conversions only need to be started once
	if (config.none(Config::OneShot))
	{
		if (not startConversion())
			return false;
	}

	timer.restart(std::chrono::milliseconds(1000/rate));
	return true;
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::setResolution(Resolution resolution)
{
	Resolution_t::set(config, resolution);
	updateConversionTime();

	return writeConfiguration();
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::setAlertPolarity(AlertPolarity polarity)
{
	config.update(Config::Polarity, bool(polarity));

	return writeConfiguration();
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::setConversionMode(ConversionMode mode)
{
	config.update(Config::OneShot, bool(mode));

	return writeConfiguration();
}

// MARK: read temperature
template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::readTemperature()
{
	buffer[0] = uint8_t(Command::Temperature);
	return I2cDevice<I2cMaster>::writeRead(buffer, 1, data.data, 2);
}

// MARK: configuration
template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::writeConfiguration()
{
	// conversions must be stopped before writing the configuration
	if (not stopConversion()) return false;
	buffer[0] = uint8_t(Command::Configuration);
	// keep the THF and TLF flags that were set since the last read
	if (not I2cDevice<I2cMaster>::writeRead(buffer, 1, buffer + 1, 1)) return false;
	config.value = (buffer[1] & 0xf0) | (config.value & 0x0f);
	buffer[1] = config.value;
	if (not I2cDevice<I2cMaster>::write(buffer, 2)) return false;
	return restartConversion();
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::restartConversion()
{
	// wait for the EEPROM write of the POL, 1SHOT, TH and TL bits
	modm::this_fiber::sleep_for(std::chrono::milliseconds(10));
	// continuous conversions only run after a Start Convert T command
	if (config.none(Config::OneShot))
		return startConversion();
	return true;
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::writeCommand(Command cmd)
{
	buffer[0] = uint8_t(cmd);
	return I2cDevice<I2cMaster>::write(buffer, 1);
}

template < typename I2cMaster >
bool
modm::Ds1631<I2cMaster>::setLimitRegister(Command cmd, float temperature)
{
	// conversions must be stopped before writing TH or TL
	if (not stopConversion()) return false;
	{
		// same format as the temperature register for all resolutions
		const int16_t temp = temperature * 256.f;

		buffer[0] = uint8_t(cmd);
		buffer[1] = (temp >> 8);
		buffer[2] = temp;
	}
	if (not I2cDevice<I2cMaster>::write(buffer, 3)) return false;
	return restartConversion();
}
