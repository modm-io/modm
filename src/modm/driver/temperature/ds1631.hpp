/*
 * Copyright (c) 2009-2011, Fabian Greif
 * Copyright (c) 2010, Martin Rosekeit
 * Copyright (c) 2011, Georgi Grinshpun
 * Copyright (c) 2012-2016, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_DS1631_HPP
#define MODM_DS1631_HPP

#include <modm/architecture/interface/register.hpp>
#include <modm/architecture/interface/i2c_device.hpp>
#include <modm/processing/timer.hpp>
#include "lm75.hpp"

namespace modm
{

/// @ingroup modm_driver_ds1631
struct ds1631
{
protected:
	/// @cond
	enum class
	Command : uint8_t
	{
		Temperature = 0xAA,
		Configuration = 0xAC,
		TemperatureUpperLimit = 0xA1,
		TemperatureLowerLimit = 0xA2,

		/**
		 * Initiates temperature conversions. If the part is in one-shot mode (1SHOT = 1), only
		 * one conversion is performed. In continuous mode (1SHOT = 0), continuous temperature
		 * conversions are performed until a Stop Convert T command is issued.
		 */
		StartConvert = 0x51,
		/// Stops temperature conversions when the device is in continuous conversion mode (1SHOT = 0).
		StopConvert = 0x22,

		/**
		 * Initiates a software power-on-reset (POR), which stops temperature conversions and resets all
		 * registers and logic to their power-up states. The software POR allows the user to simulate
		 * cycling the power without actually powering down the device.
		 */
		SoftwareReset = 0x54
	};

	enum class
	Config : uint8_t
	{
		Done = Bit7,
		TemperatureHighFlag = Bit6,
		TemperatureLowFlag = Bit5,
		MemoryBusy = Bit4,
		// Resolution 3:2
		Polarity = Bit1,
		OneShot = Bit0
	};
	MODM_FLAGS8(Config);
	/// @endcond

public:
	enum class
	ConversionMode : uint8_t
	{
		Continous = 0,
		OneShot = int(Config::OneShot)
	};

	enum class
	AlertPolarity : uint8_t
	{
		ActiveLow = 0,
		ActiveHigh = int(Config::Polarity)
	};

	enum class
	Resolution : uint8_t
	{
		Bits9 = 0,				///< Conversion Time:  94ms
		Bits10 = Bit0,			///< Conversion Time: 188ms
		Bits11 = Bit1,			///< Conversion Time: 375ms
		Bits12 = Bit1 | Bit0	///< Conversion Time: 750ms
	};
protected:
	/// @cond
	using Resolution_t = Configuration< Config_t, Resolution, (Bit1 | Bit0), 2 >;
	/// @endcond

public:
	using Data = lm75::Data;
};

/**
 * DS1631, DS1631A and DS1731 temperature sensor driver.
 *
 * @see	ds1631
 *
 * @ingroup	modm_driver_ds1631
 * @author	Fabian Greif
 * @author	Niklas Hauser
 */
template < typename I2cMaster >
class Ds1631 :	public ds1631, public I2cDevice< I2cMaster >
{
public:
	///
	constexpr Ds1631(Data &data, uint8_t address=0x48);

	bool
	update();

	bool
	initialize();

	// @param	rate	Update rate in Hz: 1 to 10. The resolution limits the
	//					actual rate, a 12-bit conversion takes 750ms.
	bool
	setUpdateRate(uint8_t rate);

	bool
	setResolution(Resolution resolution);

	bool
	setAlertPolarity(AlertPolarity polarity);

	bool
	setConversionMode(ConversionMode mode);

	/// Writes the upper limit of the alarm.
	bool
	setUpperLimit(float temperature)
	{ return setLimitRegister(Command::TemperatureUpperLimit, temperature); }

	/// Writes the lower limit of the alarm.
	bool
	setLowerLimit(float temperature)
	{ return setLimitRegister(Command::TemperatureLowerLimit, temperature); }


	/// reads the Temperature registers and buffers the results
	bool
	readTemperature();


	bool
	startConversion()
	{ return writeCommand(Command::StartConvert); }

	bool
	stopConversion()
	{ return writeCommand(Command::StopConvert); }

	bool
	reset()
	{
		if (not writeCommand(Command::SoftwareReset) or not initialize()) return false;
		// the software POR stops conversions, continuous mode needs a restart
		return config.any(Config::OneShot) or startConversion();
	}


	inline Data&
	getData()
	{ return data; }

private:
	bool
	writeCommand(Command cmd);

	bool
	writeConfiguration();

	bool
	restartConversion();

	bool
	setLimitRegister(Command cmd, float temperature);

	/// maximum conversion time: 93.75ms for 9 bits, doubling with every bit
	void
	updateConversionTime()
	{ conversionTime = modm::ShortDuration(94 << uint8_t(Resolution_t::get(config))); }

	Data &data;
	uint8_t buffer[3];
	Config_t config{0};

	modm::ShortDuration conversionTime{752ms};
	modm::ShortPeriodicTimer timer{250ms};
};

}	// namespace modm

#include "ds1631_impl.hpp"

#endif // MODM_DS1631_HPP
