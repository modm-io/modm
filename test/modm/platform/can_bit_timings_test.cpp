/*
 * Copyright (c) 2016, Antal Szabó
 * Copyright (c) 2016, Kevin Läufer
 * Copyright (c) 2017, Fabian Greif
 * Copyright (c) 2018, 2026, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include "can_bit_timings_test.hpp"

#include <modm/architecture/interface/clock.hpp>
#include <modm/architecture/interface/can.hpp>
#include <modm/platform/can/can_bit_timings.hpp>
#include <algorithm>
#include <cmath>

using namespace modm;
using namespace modm::literals;

#define TEST_TIMING(timing, bs1, bs2, sjw, prescaler) \
	TEST_ASSERT_EQUALS(timing::getBS1(), uint8_t(bs1)); \
	TEST_ASSERT_EQUALS(timing::getBS2(), uint8_t(bs2)); \
	TEST_ASSERT_EQUALS(timing::getSJW(), uint8_t(sjw)); \
	TEST_ASSERT_EQUALS(timing::getPrescaler(), uint16_t(prescaler));

// The exhaustive check is too large for small targets and only tests the
// constexpr search, which gives the same results on every target
#ifdef MODM_OS_HOSTED
namespace
{

struct Reference
{
	float error;
	float distance;
};

// Exhaustive search over all prescalers and splits of the bit for the most
// accurate bitrate and then the closest sample point
Reference
reference(uint32_t clk, uint32_t bitrate, uint32_t maxPrescaler,
		  uint32_t maxBs1, uint32_t maxBs2, float samplePoint)
{
	Reference best{1e9f, 1e9f};
	for (uint32_t prescaler = 1; prescaler <= maxPrescaler; ++prescaler)
	{
		const float ideal = float(clk) / (float(bitrate) * prescaler);
		for (const uint32_t quanta : {uint32_t(ideal), uint32_t(ideal) + 1})
		{
			if (quanta < 8) continue;
			const float error = std::abs(1 - ideal / quanta);
			for (uint32_t bs2 = 2; bs2 <= std::min(maxBs2, quanta - 2); ++bs2)
			{
				if (quanta - 1 - bs2 > maxBs1) continue;
				const float distance = std::abs(float(quanta - bs2) / quanta - samplePoint);
				if (error < best.error - 1e-6f or
					(error < best.error + 1e-6f and distance < best.distance - 1e-6f))
					best = {error, distance};
			}
		}
	}
	return best;
}

template<int32_t Clk, uint8_t pw, uint8_t b1w, uint8_t b2w, uint8_t sw, int32_t Bitrate>
bool
followsRules()
{
	using Timing = CanBitTiming<Clk, Bitrate, pw, b1w, b2w, sw>;
	const auto config = Timing::getBitTimings();
	const uint32_t maxBs1 = std::min(1u << b1w, 255u);
	const uint32_t maxBs2 = std::min(1u << b2w, 255u);
	const uint32_t maxSjw = std::min(1u << sw, 255u);
	const auto best = reference(Clk, Bitrate, 1u << pw, maxBs1, maxBs2, Timing::targetSamplePoint());

	return 1 + config.bs1 + config.bs2 >= 8 and
		config.bs1 >= 1 and config.bs1 <= maxBs1 and
		config.bs2 >= 2 and config.bs2 <= maxBs2 and
		config.sjw == std::min({uint32_t(config.bs1), uint32_t(config.bs2), maxSjw}) and
		std::abs(config.error - best.error) < 1e-6f and
		std::abs(std::abs(Timing::getSamplePoint() - Timing::targetSamplePoint()) - best.distance) < 1e-6f;
}

// bxCAN, FDCAN nominal and FDCAN data bit timing
template<int32_t Clk>
bool
bxcanRules()
{
	return followsRules<Clk, 10, 4, 3, 2, 10_kbps>() and followsRules<Clk, 10, 4, 3, 2, 20_kbps>() and
		followsRules<Clk, 10, 4, 3, 2, 50_kbps>() and followsRules<Clk, 10, 4, 3, 2, 100_kbps>() and
		followsRules<Clk, 10, 4, 3, 2, 125_kbps>() and followsRules<Clk, 10, 4, 3, 2, 250_kbps>() and
		followsRules<Clk, 10, 4, 3, 2, 500_kbps>() and followsRules<Clk, 10, 4, 3, 2, 800_kbps>() and
		followsRules<Clk, 10, 4, 3, 2, 1_Mbps>();
}

template<int32_t Clk>
bool
fdcanRules()
{
	return followsRules<Clk, 9, 8, 7, 7, 10_kbps>() and followsRules<Clk, 9, 8, 7, 7, 20_kbps>() and
		followsRules<Clk, 9, 8, 7, 7, 50_kbps>() and followsRules<Clk, 9, 8, 7, 7, 100_kbps>() and
		followsRules<Clk, 9, 8, 7, 7, 125_kbps>() and followsRules<Clk, 9, 8, 7, 7, 250_kbps>() and
		followsRules<Clk, 9, 8, 7, 7, 500_kbps>() and followsRules<Clk, 9, 8, 7, 7, 800_kbps>() and
		followsRules<Clk, 9, 8, 7, 7, 1_Mbps>() and
		followsRules<Clk, 5, 5, 4, 4, 1_Mbps>() and followsRules<Clk, 5, 5, 4, 4, 2_Mbps>() and
		followsRules<Clk, 5, 5, 4, 4, 4_Mbps>() and followsRules<Clk, 5, 5, 4, 4, 5_Mbps>();
}

}	// namespace
#endif

void
CanBitTimingsTest::testRules()
{
#ifdef MODM_OS_HOSTED
	TEST_ASSERT_TRUE(bxcanRules<8_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<16_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<24_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<25_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<30_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<32_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<36_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<42_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<45_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<48_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<50_MHz>());
	TEST_ASSERT_TRUE(bxcanRules<54_MHz>());

	TEST_ASSERT_TRUE(fdcanRules<40_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<48_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<50_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<64_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<80_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<100_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<120_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<160_MHz>());
	TEST_ASSERT_TRUE(fdcanRules<170_MHz>());
#endif
}

void
CanBitTimingsTest::testExamples()
{
	// CiA 301 sample points
	TEST_ASSERT_EQUALS((CanBitTiming<80_MHz, 125_kbps>::targetSamplePoint()), 0.875f);
	TEST_ASSERT_EQUALS((CanBitTiming<80_MHz, 500_kbps>::targetSamplePoint()), 0.875f);
	TEST_ASSERT_EQUALS((CanBitTiming<80_MHz, 800_kbps>::targetSamplePoint()), 0.8f);
	TEST_ASSERT_EQUALS((CanBitTiming<80_MHz, 1_Mbps>::targetSamplePoint()), 0.75f);
	TEST_ASSERT_EQUALS((CanBitTiming<80_MHz, 5_Mbps>::targetSamplePoint()), 0.75f);

	// 87.5% at 125 kbit/s: 16 tq, 14 before the sample point
	using Bxcan36 = CanBitTiming<36_MHz, 125_kbps>;
	TEST_TIMING(Bxcan36, 13, 2, 2, 18);
	TEST_ASSERT_EQUALS(Bxcan36::getSamplePoint(), 0.875f);

	using Bxcan48 = CanBitTiming<48_MHz, 500_kbps>;
	TEST_TIMING(Bxcan48, 13, 2, 2, 6);

	// 75% at 1 Mbit/s
	using Bxcan48M = CanBitTiming<48_MHz, 1_Mbps>;
	TEST_TIMING(Bxcan48M, 11, 4, 4, 3);
	TEST_ASSERT_EQUALS(Bxcan48M::getSamplePoint(), 0.75f);

	// 25 tq don't fit the 75% sample point within BS1 <= 16 and BS2 <= 8
	using Bxcan25 = CanBitTiming<25_MHz, 1_Mbps>;
	TEST_TIMING(Bxcan25, 16, 8, 4, 1);
	TEST_ASSERT_EQUALS(Bxcan25::getBitTimings().error, 0.f);

	using Bxcan8 = CanBitTiming<8_MHz, 1_Mbps>;
	TEST_TIMING(Bxcan8, 5, 2, 2, 1);

	// prescalers above 255
	using Bxcan80 = CanBitTiming<80_MHz, 10_kbps>;
	TEST_TIMING(Bxcan80, 13, 2, 2, 500);

	// FDCAN nominal: the smallest prescaler
	using Fdcan25 = CanBitTiming<25_MHz, 1_Mbps, 9, 8, 7, 7>;
	TEST_TIMING(Fdcan25, 18, 6, 6, 1);
	using Fdcan170 = CanBitTiming<170_MHz, 1_Mbps, 9, 8, 7, 7>;
	TEST_TIMING(Fdcan170, 127, 42, 42, 1);

	// FDCAN data
	using Data80 = CanBitTiming<80_MHz, 5_Mbps, 5, 5, 4, 4>;
	TEST_TIMING(Data80, 11, 4, 4, 1);
}
