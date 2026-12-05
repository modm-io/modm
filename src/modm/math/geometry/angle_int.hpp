// coding: utf-8
// ----------------------------------------------------------------------------
/*
 * Copyright (c) 2024, Thomas Sommer
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#pragma once

#include <cmath>
#include <limits>
#include <modm/architecture/utils.hpp>
#include <modm/math/utils/integer_traits.hpp>
#include <numbers>

namespace modm
{

/// @brief Represents an absolute angle in a full circle
/// @group modm_math_geometry
template<int Bits>
struct modm_packed IntegerAngle
{
	using T = modm::least_uint<Bits>;
	using DeltaType = std::make_signed_t<modm::least_uint<Bits + 1>>;

	T data;
	static constexpr T max = std::numeric_limits<T>::max() >> (std::numeric_limits<T>::digits - Bits);
	/// no previous value yet, the first delta is zero
	DeltaType previous{std::numeric_limits<DeltaType>::min()};

	constexpr DeltaType
	getDelta()
	{
		if (previous == std::numeric_limits<DeltaType>::min()) previous = data;
		DeltaType delta = DeltaType(data) - previous;

		// compare in DeltaType: with 16-bit int, max / 2 promotes to unsigned
		constexpr DeltaType half = max / 2;
		if (delta < -half)
		{
			delta = DeltaType(delta + max + 1);
		} else if (delta > half)
		{
			delta = DeltaType(delta - max - 1);
		}

		previous = data;

		return delta;
	}

	constexpr float
	toDegree() const
	{
		return float(data) * 360 / (max + 1.f);
	}

	constexpr float
	toRadian() const
	{
		return float(data) * 2 * std::numbers::pi_v<float> / (max + 1.f);
	}
};
}  // namespace modm