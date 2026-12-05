/*
 * Copyright (c) 2014-2015, Niklas Hauser
 * Copyright (c) 2022-2023, Raphael Lehmann
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_LSM6DSO_HPP
#	error  "Don't include this file directly, use 'lsm6dso.hpp' instead!"
#endif

namespace modm
{

template<class Transport>
constexpr Lsm6dso<Transport>::Lsm6dso(uint8_t address)
:	Transport(address), buffer{}
{
}

template<class Transport>
bool
Lsm6dso<Transport>::initialize()
{
	// nothing
	return true;
}

template<class Transport>
std::optional<uint8_t>
Lsm6dso<Transport>::readRegister(Register reg)
{
	if (!this->read(i(reg), buffer[0]))
	{
		return std::nullopt;
	}
	return buffer[0];
}

template<class Transport>
bool
Lsm6dso<Transport>::readRegisters(Register reg, std::span<uint8_t> values)
{
	return this->read(i(reg), &values[0], values.size());
}

template<class Transport>
bool
Lsm6dso<Transport>::writeRegister(Register reg, uint8_t value)
{
	return this->write(i(reg), value);
}

template<class Transport>
template<frequency_t outputDataRate, percent_t tolerance>
bool
Lsm6dso<Transport>::setOutputDataRate()
{
	constexpr auto actualOutputDataRate = getClosestOdr<outputDataRate>();
	modm::PeripheralDriver::assertBaudrateInTolerance<std::lround(actualOutputDataRate.first * 100), outputDataRate * 100, tolerance>();

	// Set linear and angular ODR
	if (! this->read(i(Register::CTRL1_XL), buffer.data(), 2))
	{
		return false;
	}

	buffer[0] = (actualOutputDataRate.second << 4) | (buffer[0] & ~Ctrl1XlOutputDataRateMask);
	buffer[1] = (actualOutputDataRate.second << 4) | (buffer[1] & ~Ctrl2GOutputDataRateMask);

	if (!writeRegister(Register::CTRL1_XL, buffer[0]))
	{
		return false;
	}
	return writeRegister(Register::CTRL2_G, buffer[1]);
}

template<class Transport>
bool
Lsm6dso<Transport>::setRange(LinearRange lr, AngularRange ar)
{
	if (! this->read(i(Register::CTRL1_XL), buffer.data(), 2))
	{
		return false;
	}

	buffer[0] = i(lr) | (buffer[0] & ~Ctrl1XlLinearRangeMask);
	buffer[1] = i(ar) | (buffer[1] & ~Ctrl2GAngularRangeMask);

	if (!writeRegister(Register::CTRL1_XL, buffer[0]))
	{
		return false;
	}
	return writeRegister(Register::CTRL2_G, buffer[1]);
}

template<class Transport>
template<frequency_t outputDataRate, percent_t tolerance>
bool
Lsm6dso<Transport>::setOutputDataRateAndRange(LinearRange lr, AngularRange ar)
{
	constexpr auto actualOutputDataRate = getClosestOdr<outputDataRate>();
	modm::PeripheralDriver::assertBaudrateInTolerance<std::lround(actualOutputDataRate.first * 100), outputDataRate * 100, tolerance>();
	if (!writeRegister(Register::CTRL1_XL, (actualOutputDataRate.second << 4) | i(lr)))
	{
		return false;
	}
	return writeRegister(Register::CTRL2_G, (actualOutputDataRate.second << 4) | i(ar));
}

} // namespace modm
