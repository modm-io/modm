/*
 * Copyright (c) 2009-2011, Fabian Greif
 * Copyright (c) 2012-2014, Niklas Hauser
 * Copyright (c) 2014, Sascha Schade
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_ST7036_HPP
	#error	"Don't include this file directly, use 'st7036.hpp' instead!"
#endif

// ----------------------------------------------------------------------------

namespace modm {
	namespace st7036 {
		EXTERN_FLASH_STORAGE(uint8_t configuration[11]);
	}
}

// ----------------------------------------------------------------------------

template <typename SPI, typename CS, typename RS, unsigned int Width, unsigned int Heigth>
constexpr modm::St7036<SPI, CS, RS, Width, Heigth>::St7036() :
	CharacterDisplay(Width, Heigth)
{
}

// ----------------------------------------------------------------------------

template <typename SPI, typename CS, typename RS, unsigned int Width, unsigned int Heigth>
void
modm::St7036<SPI, CS, RS, Width, Heigth>::initialize()
{
	accessor::Flash<uint8_t> config(st7036::configuration);
	for (uint8_t i = 0; i < 11; ++i)
	{
		uint8_t command = config[i];
		// Function Set: N must be low in 1-line mode
		if ((i == 0 or i == 5) and Heigth == 1) command &= ~0x08;
		// Bias Set: FX must be high in 3-line mode
		if (i == 1 and Heigth == 3) command |= 0x01;
		writeCommand(command);
	}
}

template <typename SPI, typename CS, typename RS, unsigned int Width, unsigned int Heigth>
void
modm::St7036<SPI, CS, RS, Width, Heigth>::writeRaw(char c)
{
	RS::set();

	CS::reset();
	SPI::transfer(c);
	CS::set();
}

template <typename SPI, typename CS, typename RS, unsigned int Width, unsigned int Heigth>
void
modm::St7036<SPI, CS, RS, Width, Heigth>::execute(Command command)
{
	writeCommand(command);
}

template <typename SPI, typename CS, typename RS, unsigned int Width, unsigned int Heigth>
void
modm::St7036<SPI, CS, RS, Width, Heigth>::setCursor(uint8_t newColumn, uint8_t newLine)
{
	this->column = newColumn;
	this->line = newLine;

	// 3-line mode starts the lines at 0x00, 0x10 and 0x20, 2-line mode at 0x00 and 0x40
	newColumn += (Heigth == 3 ? 0x10 : 0x40) * newLine;
	writeCommand(0x80 | newColumn);
}

// ----------------------------------------------------------------------------

template <typename SPI, typename CS, typename RS, unsigned int Width, unsigned int Heigth>
void
modm::St7036<SPI, CS, RS, Width, Heigth>::writeCommand(uint8_t inCommand)
{
	RS::reset();

	CS::reset();
	SPI::transfer(inCommand);
	CS::set();

	// check if the command is 'clear display' oder 'return home', these
	// commands take a bit longer until they are finished.
	if ((inCommand & 0xfc) == 0) {
		modm::this_fiber::sleep_for(1200us);
	}
	else {
		modm::this_fiber::sleep_for(27us);
	}
}
