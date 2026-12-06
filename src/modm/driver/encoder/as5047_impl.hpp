// coding: utf-8
// ----------------------------------------------------------------------------
/*
 * Copyright (c) 2024, Henrik Hose
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

namespace modm
{

template<typename SpiMaster, typename Cs>
constexpr As5047<SpiMaster, Cs>::As5047(Data &data) : data(data)
{
	this->attachConfigurationHandler([] { SpiMaster::setDataMode(SpiMaster::DataMode::Mode1); });
	Cs::setOutput(modm::Gpio::High);
}

template<typename SpiMaster, typename Cs>
void
As5047<SpiMaster, Cs>::read()
{
	modm::this_fiber::poll([&]{ return this->acquireMaster(); });

	Cs::reset();
	outBuffer[1] = static_cast<uint8_t>(Register::ReadAngleunc);
	outBuffer[0] = static_cast<uint8_t>(static_cast<uint16_t>(Register::ReadAngleunc) >> 8);
	SpiMaster::transfer(outBuffer, inBuffer, 2);
	Cs::set();

	modm::this_fiber::sleep_for(1us);

	Cs::reset();
	// a 0x0000 frame would write NOP, read NOP to fetch the result
	outBuffer[1] = static_cast<uint8_t>(Register::ReadNop);
	outBuffer[0] = static_cast<uint8_t>(static_cast<uint16_t>(Register::ReadNop) >> 8);
	SpiMaster::transfer(outBuffer, inBuffer, 2);
	data.data = (static_cast<uint16_t>(inBuffer[1]) | (static_cast<uint16_t>(inBuffer[0]) << 8)) & 0x3FFF;

	if (this->releaseMaster()) { Cs::set(); }
}

}  // namespace modm
