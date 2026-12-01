/*
 * Copyright (c) 2009-2010, Martin Rosekeit
 * Copyright (c) 2009-2011, Fabian Greif
 * Copyright (c) 2011-2015, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_TMP175_HPP
#	error  "Don't include this file directly, use 'tmp175.hpp' instead!"
#endif

// ----------------------------------------------------------------------------
template < typename I2cMaster >
constexpr modm::Tmp175<I2cMaster>::Tmp175(Data &data, uint8_t address)
:	Lm75<I2cMaster>(reinterpret_cast<lm75::Data&>(data), address)
{
}

template < typename I2cMaster >
bool
modm::Tmp175<I2cMaster>::update()
{
	if (timer.execute())
	{
		startConversion();
		modm::this_fiber::sleep_for(std::chrono::milliseconds(conversionTime.count()));

		this->readTemperature();
		return true;
	}
	return false;
}

template < typename I2cMaster >
modm::tmp175::Data&
modm::Tmp175<I2cMaster>::getData()
{
	return reinterpret_cast<Data&>(this->data);
}

// MARK: - tasks
template < typename I2cMaster >
void
modm::Tmp175<I2cMaster>::setUpdateRate(uint8_t rate)
{
	// clamp conversion rate to max 33Hz (=~30ms)
	if (rate == 0) rate = 1;
	if (rate > 33) rate = 33;

	timer.restart(std::chrono::milliseconds(1000/rate));
}

template < typename I2cMaster >
bool
modm::Tmp175<I2cMaster>::setResolution(Resolution resolution)
{
	Resolution_t::set(reinterpret_cast<Config1_t&>(this->config_msb), resolution);

	// maximum conversion time: 37.5ms for 9 bits, doubling with every bit
	conversionTime = modm::ShortDuration(38 << uint8_t(resolution));

	return writeConfiguration();
}

// MARK: conversion
template < typename I2cMaster >
bool
modm::Tmp175<I2cMaster>::startConversion()
{
	reinterpret_cast<Config1_t&>(this->config_msb).set(Config1::OneShot);

	if ( writeConfiguration() )
	{
		reinterpret_cast<Config1_t&>(this->config_msb).reset(Config1::OneShot);
		return true;
	}

	return false;
}

// MARK: configuration
template < typename I2cMaster >
bool
modm::Tmp175<I2cMaster>::writeConfiguration()
{
	this->buffer[0] = uint8_t(Register::Configuration);
	this->buffer[1] = reinterpret_cast<Config1_t&>(this->config_msb).value;
	return I2cDevice<I2cMaster>::write(this->buffer, 2);
}

template < typename I2cMaster >
bool
modm::Tmp175<I2cMaster>::setLimitRegister(Register reg, float temperature)
{
	{
		uint8_t res = uint8_t(Resolution_t::get(reinterpret_cast<Config1_t&>(this->config_msb)));

		int16_t temp = temperature * (2 << res);
		temp <<= 4 + res;

		this->buffer[0] = uint8_t(reg);
		this->buffer[1] = (temp >> 8);
		this->buffer[2] = temp;
	}
	return I2cDevice<I2cMaster>::write(this->buffer, 3);
}

