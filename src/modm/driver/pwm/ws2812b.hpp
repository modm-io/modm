/*
 * Copyright (c) 2019, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#pragma once
#include <modm/math/units.hpp>
#include <modm/architecture/interface/spi_master.hpp>
#include <modm/ui/color.hpp>
#include <modm/processing/resumable.hpp>

namespace modm
{

/// @ingroup modm_driver_ws2812
template< class SpiMaster, class Output, size_t LEDs >
class Ws2812b : protected modm::NestedResumable<3>
{
protected:								  // 7654 3210 7654 3210 7654 3210
	static constexpr uint32_t base_mask  = 0b0010'0100'1001'0010'0100'1001;
	static constexpr uint32_t clear_mask = base_mask << 1;

	static constexpr size_t length = LEDs * 9;
	uint8_t data[length + 1]; // +1 for zero byte for reset

	static constexpr uint16_t
	spread(uint8_t nibble)
	{
		return ((nibble & 0b0001) << 10) | ((nibble & 0b0010) << 6) |
			   ((nibble & 0b0100) << 2) | ((nibble & 0b1000) >> 2);
	}

	static constexpr uint8_t
	gather(uint32_t pattern)
	{
		return ((pattern >> 10) & 0b0001) | ((pattern >> 6) & 0b0010) |
			   ((pattern >> 2) & 0b0100) | ((pattern << 2) & 0b1000);
	}

	// one color is 24 bits, stored LSB first
	constexpr uint32_t
	load(size_t index) const
	{
		return data[index] | uint32_t(data[index+1]) << 8 | uint32_t(data[index+2]) << 16;
	}

	constexpr void
	store(size_t index, uint32_t value)
	{
		data[index] = value;
		data[index+1] = value >> 8;
		data[index+2] = value >> 16;
	}

public:
	static constexpr size_t size = LEDs;

	constexpr Ws2812b()
	{
		clear();
	}

	template< class SystemClock >
	void
	initialize()
	{
		SpiMaster::template connect<typename Output::Mosi>();
		SpiMaster::template initialize<SystemClock, MHz(3), pct(10)>();
		SpiMaster::setDataOrder(SpiMaster::DataOrder::LsbFirst);
		SpiMaster::Hal::write(uint8_t(0));
	}

	void
	clear()
	{
		for (size_t ii=0; ii < length; ii += 3)
		{
			store(ii, base_mask);
		}
		data[length] = 0;
	}

	void
	setColor(size_t index, const color::Rgb &color)
	{
		if (index >= LEDs) return;

		const uint8_t colors[3] = {color.green, color.red, color.blue};
		for (size_t ii = 0; ii < 3; ii++)
		{
			const uint32_t c = (spread(colors[ii]) << 12) | spread(colors[ii] >> 4);
			store(index * 9 + ii*3, (load(index * 9 + ii*3) & ~clear_mask) | c);
		}
	}

	color::Rgb
	getColor(size_t index) const
	{
		if (index >= LEDs) return {};

		uint8_t color[3];
		for (size_t ii = 0; ii < 3; ii++)
		{
			const uint32_t value = load(index * 9 + ii*3);
			const uint8_t c = (gather(value) << 4) | gather(value >> 12);
			color[ii] = c;
		}
		return {color[1], color[0], color[2]};
	}

	modm::ResumableResult<void>
	write()
	requires (SpiMaster::usesDma())
	{
		RF_BEGIN();
		RF_CALL(SpiMaster::transfer(data, nullptr, length+1));
		RF_END_RETURN();
	}

	modm::ResumableResult<void>
	write()
	{
		RF_BEGIN();
		for (const auto value : data) {
			while (not SpiMaster::Hal::isTransmitRegisterEmpty()) ;
			SpiMaster::Hal::write(value);
		}
		RF_END_RETURN();
	}

};

}	// namespace modm
