/*
 * Copyright (c) 2016, Antal Szabó
 * Copyright (c) 2016, Kevin Läufer
 * Copyright (c) 2016-2018, Niklas Hauser
 * Copyright (c) 2018, Christopher Durand
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#ifndef MODM_COMMON_CAN_BIT_TIMINGS_HPP
#define MODM_COMMON_CAN_BIT_TIMINGS_HPP

#include <modm/architecture/interface/clock.hpp>
#include <modm/math/units.hpp>
#include <modm/math/utils/misc.hpp>
#include <algorithm>
#include <cmath>
#include <optional>

namespace modm
{


struct CanBitTimingConfiguration
{
	uint8_t bs1;
	uint8_t bs2;
	uint8_t sjw;
	uint16_t prescaler;
	float error;
};

/**
 * CAN Bit Timing
 *
 * A bit consists of the synchronization segment of one time quantum (tq), BS1
 * (propagation and phase segment 1) and BS2 (phase segment 2), and the bus is
 * sampled between BS1 and BS2:
 *
 *   bit time = (1 + BS1 + BS2) * tq,  tq = prescaler / Clk
 *   sample point = (1 + BS1) / (1 + BS1 + BS2)
 *
 * The configuration is chosen following ISO 11898-1, the Bosch application
 * note "The Configuration of the CAN Bit Timing" and CiA 601-3:
 *
 * 1. The most accurate bitrate with 8 or more tq per bit.
 * 2. The sample point closest to the one recommended by CiA 301: 87.5% up
 *    to 500 kbit/s, 80% up to 800 kbit/s, 75% above, also for the data
 *    phase of CAN FD.
 * 3. The smallest prescaler, which gives the finest resolution and, in CAN FD,
 *    the same tq in both phases where possible.
 *
 * BS2 is at least 2 tq, the information processing time of the CAN protocol.
 * The synchronization jump width (SJW) is as large as allowed, at most
 * min(BS1, BS2), which tolerates the largest oscillator deviation.
 *
 * @author	Kevin Laeufer
 * @ingroup	modm_platform_can_common
 */
template<int32_t Clk, int32_t Bitrate, uint8_t prescaler_width = 10, uint8_t bs1_width = 4, uint8_t bs2_width = 3, uint8_t sjw_width = 2>
class CanBitTiming
{
public:
	/// The sample point the configuration is chosen for
	static constexpr float
	targetSamplePoint()
	{
		if constexpr (Bitrate > 800'000) return 0.75f;
		else if constexpr (Bitrate > 500'000) return 0.8f;
		else return 0.875f;
	}

private:
	static constexpr uint32_t round_uint32(float f)
	{
		if (uint32_t f_int = (uint32_t) f; f - f_int > 0.5f)
			return f_int + 1;
		else
			return f_int;
	}

	static constexpr uint32_t maxBs1 = std::min(uint32_t(1) << bs1_width, uint32_t(255));
	static constexpr uint32_t maxBs2 = std::min(uint32_t(1) << bs2_width, uint32_t(255));
	static constexpr uint32_t maxSjw = std::min(uint32_t(1) << sjw_width, uint32_t(255));

	static constexpr CanBitTimingConfiguration calculateBestConfig()
	{
		constexpr float epsilon = 1e-6f;
		CanBitTimingConfiguration best{0, 0, 0, 0, 10'000.f};
		float bestDistance = 1;

		for (uint32_t prescaler = 1; prescaler <= (uint32_t(1) << prescaler_width); ++prescaler)
		{
			const float ideal = float(Clk) / (float(Bitrate) * prescaler);
			if (ideal < 7) break;
			// the closest bitrate is with the next shorter or longer bit
			for (const uint32_t quanta : {uint32_t(ideal), uint32_t(ideal) + 1})
			{
				if (quanta < 8 or quanta > 1 + maxBs1 + maxBs2) continue;
				const float error = constexpr_fabs(1 - ideal / quanta);

				// BS1 and BS2 within their limits, BS1 >= 1 tq, BS2 >= 2 tq
				const uint32_t bs2 = std::clamp(round_uint32((1 - targetSamplePoint()) * quanta),
												std::max(uint32_t(2), quanta - 1 - std::min(quanta - 2, maxBs1)),
												std::min(maxBs2, quanta - 2));
				const uint32_t bs1 = quanta - 1 - bs2;
				const float distance = constexpr_fabs(float(quanta - bs2) / quanta - targetSamplePoint());

				if (error < best.error - epsilon or
					(error < best.error + epsilon and distance < bestDistance - epsilon))
				{
					const uint32_t sjw = std::min({bs1, bs2, maxSjw});
					best = {uint8_t(bs1), uint8_t(bs2), uint8_t(sjw), uint16_t(prescaler), error};
					bestDistance = distance;
				}
			}
		}
		return best;
	}

	static constexpr CanBitTimingConfiguration BestConfig = calculateBestConfig();

public:
	static constexpr uint8_t getBS1() { return BestConfig.bs1; }
	static constexpr uint8_t getBS2() { return BestConfig.bs2; }
	static constexpr uint8_t getSJW() { return BestConfig.sjw; }
	static constexpr uint16_t getPrescaler() { return BestConfig.prescaler; }

	static constexpr CanBitTimingConfiguration
	getBitTimings()
	{
		return BestConfig;
	}

	/// The sample point of the chosen configuration
	static constexpr float
	getSamplePoint()
	{
		return float(1 + BestConfig.bs1) / (1 + BestConfig.bs1 + BestConfig.bs2);
	}

	template<percent_t tolerance>
	static constexpr void assertBitrateInTolerance()
	{
		static_assert(tolerance >= BestConfig.error,
			"The closest available bitrate exceeds the specified maximum tolerance!");
	}

private:
	// check assertions
	static_assert(getPrescaler() > 0, "CAN bitrate is too high for standard bit timings!");
	static_assert(getPrescaler() <= (1 << prescaler_width), "Prescaler value too large");
	static_assert(getBS1() <= (1 << bs1_width), "BS1 value too large");
	static_assert(getBS2() <= (1 << bs2_width), "BS2 value too large");
	static_assert(getSJW() <= (1 << sjw_width), "SJW value too large");
};

}	// namespace modm

#endif // MODM_COMMON_CAN_BIT_TIMINGS_HPP

