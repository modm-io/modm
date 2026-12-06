// coding: utf-8
/*
 * Copyright (c) 2021, Raphael Lehmann
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_TOUCH2046_HPP
	#error	"Don't include this file directly, use 'touch2046.hpp' instead!"
#endif


template < class SpiMaster, class Cs >
std::tuple<uint16_t,uint16_t,uint16_t>
modm::Touch2046<SpiMaster, Cs>::getRawValues()
{
	modm::this_fiber::poll([&]{ return this->acquireMaster(); });
	Cs::reset();

	SpiMaster::transfer(
		bufferWrite.data(),
		bufferRead.data() + 1,
		17);

	z = 4095 + (uint16_t(bufferRead[2] << 8 | bufferRead[3]) >> 3)
		- (uint16_t(bufferRead[4] << 8 | bufferRead[5]) >> 3);

	y = (uint16_t(bufferRead[6] << 8 | bufferRead[7]) >> 3)
		+ (uint16_t(bufferRead[10] << 8 | bufferRead[11]) >> 3)
		+ (uint16_t(bufferRead[14] << 8 | bufferRead[15]) >> 3);

	x = (uint16_t(bufferRead[8] << 8 | bufferRead[9]) >> 3)
		+ (uint16_t(bufferRead[12] << 8 | bufferRead[13]) >> 3)
		+ (uint16_t(bufferRead[16] << 8 | bufferRead[17]) >> 3);

	if (this->releaseMaster()) {
		Cs::set();
	}

	return std::make_tuple(x, y, z);
}

template < class SpiMaster, class Cs >
bool
modm::Touch2046<SpiMaster, Cs>::isTouched()
{
	std::tie(std::ignore, std::ignore, z) = getRawValues();
	return z > cal.ThresholdZ;
}

template < class SpiMaster, class Cs >
std::tuple<uint16_t,uint16_t>
modm::Touch2046<SpiMaster, Cs>::getTouchPosition()
{
	std::tie(x, y, std::ignore) = getRawValues();

	x = std::clamp<int32_t>(
		((int64_t(x) * cal.FactorX / 1'000'000)
		+ cal.OffsetX),
		0, cal.MaxX);
	y = std::clamp<int32_t>(
		((int64_t(y) * cal.FactorY / 1'000'000)
		+ cal.OffsetY),
		0, cal.MaxY);

	// todo: orientation processing

	return std::make_tuple(x, y);
}
