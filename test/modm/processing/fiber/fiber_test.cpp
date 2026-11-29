/*
 * Copyright (c) 2020, Erik Henriksson
 * Copyright (c) 2024, Niklas Hauser
 *
 * This file is part of the modm project.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 */
// ----------------------------------------------------------------------------

#include "fiber_test.hpp"
#include "shared.hpp"

#include <modm/architecture/detect.hpp>
#include <modm/processing/timer.hpp>
#include <modm/io/iodevice_wrapper.hpp>
#include <modm-test/mock/clock.hpp>

using namespace std::chrono_literals;
using test_clock_ms = modm_test::chrono::milli_clock;
using test_clock_us = modm_test::chrono::micro_clock;

void
FiberTest::setUp()
{
	test_clock_ms::enable();
	test_clock_us::enable();
	state = 0;
}

void
FiberTest::tearDown()
{
	test_clock_ms::disable();
	test_clock_us::disable();
}

// ================================== FIBER ===================================
static void
f1()
{
	TEST_ASSERT_EQUALS(state++, 0u);
	modm::this_fiber::yield();
	TEST_ASSERT_EQUALS(state++, 1u);
}

void
FiberTest::testOneFiber()
{
	modm::fiber::Task fiber(stack1, f1);
	TEST_ASSERT_DIFFERS(fiber.get_id(), modm::fiber::id(0));
	TEST_ASSERT_TRUE(fiber.joinable());
	modm::fiber::Scheduler::run();
	TEST_ASSERT_FALSE(fiber.joinable());
}

void
FiberTest::testTwoFibers()
{
	modm::fiber::Task fiber1(stack1, []
	{
		TEST_ASSERT_EQUALS(state++, 0u);
		modm::this_fiber::yield(); // goto 1
		TEST_ASSERT_EQUALS(state++, 2u);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 3u);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 4u);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 5u);
	});
	modm::fiber::Task fiber2(stack2, [&]
	{
		TEST_ASSERT_EQUALS(state++, 1u);
		TEST_ASSERT_TRUE(fiber1.joinable());
		TEST_ASSERT_FALSE(fiber2.joinable());
		fiber1.join(); // goto 2
		TEST_ASSERT_EQUALS(state++, 6u);
		fiber2.join(); // should not hang
		TEST_ASSERT_EQUALS(state++, 7u);
	});
	modm::fiber::Scheduler::run();
}

namespace
{
// counts the live copies to check that closures are destructed
struct Live
{
	static inline int8_t count{0};
	Live() { count++; }
	Live(const Live&) { count++; }
	~Live() { count--; }
};
}

void
FiberTest::testFiberArguments()
{
	uint32_t sum{0};
	{
		modm::fiber::Task fiber(stack1, [&](uint8_t a, uint32_t b)
		{
			sum += a * b;
			modm::this_fiber::yield();
			sum += 1;
		}, 3, 1000);
		modm::fiber::Scheduler::run();
		TEST_ASSERT_EQUALS(sum, 3001u);
		// Restarting reuses the same arguments
		TEST_ASSERT_TRUE(fiber.start());
		modm::fiber::Scheduler::run();
		TEST_ASSERT_EQUALS(sum, 6002u);
	}
	{
		// Without a closure the task cannot be started
		modm::fiber::Task stoppable(stack1);
		TEST_ASSERT_FALSE(stoppable.isRunning());
		TEST_ASSERT_FALSE(stoppable.start());
		TEST_ASSERT_FALSE(stoppable.isRunning());
		// With a stop token and a delayed start
		modm::fiber::Task stopper(stack2, [&]
		{
			modm::this_fiber::yield();
			stoppable.request_stop();
		});
		TEST_ASSERT_TRUE(stoppable.start([&](modm::fiber::stop_token stoken, int value)
		{
			while (not stoken.stop_requested()) modm::this_fiber::yield();
			sum = value;
		}, 42));
		modm::fiber::Scheduler::run();
		TEST_ASSERT_EQUALS(sum, 42u);
	}
	{
		// Closures and arguments are destructed with the task
		modm::fiber::Task fiber(stack1, [live=Live{}](Live) {}, Live{});
		TEST_ASSERT_EQUALS(Live::count, 2);
		modm::fiber::Scheduler::run();
		TEST_ASSERT_EQUALS(Live::count, 2);
	}
	TEST_ASSERT_EQUALS(Live::count, 0);

	// Start the empty task with a closure and arguments
	modm::fiber::Task fiber_args(stack2);
	TEST_ASSERT_FALSE(fiber_args.start());
	TEST_ASSERT_TRUE(fiber_args.start([&, live=Live{}](uint8_t a)
	{
		modm::this_fiber::yield();
		sum = a;
	}, 7));
	TEST_ASSERT_EQUALS(Live::count, 1);
	// Already running: neither restarted nor replaced
	TEST_ASSERT_FALSE(fiber_args.start([&](uint8_t a) { sum = a; }, 5));
	TEST_ASSERT_EQUALS(Live::count, 1);
	modm::fiber::Scheduler::run();
	TEST_ASSERT_EQUALS(sum, 7u);

	TEST_ASSERT_TRUE(fiber_args.start([&](uint16_t a, uint32_t b) { sum = a + b; }, 1000, 2000));
	TEST_ASSERT_EQUALS(Live::count, 0);
	modm::fiber::Scheduler::run();
	TEST_ASSERT_EQUALS(sum, 3000u);
}

static __attribute__((noinline)) void
subroutine()
{
	TEST_ASSERT_EQUALS(state++, 2u);
	modm::this_fiber::yield(); // goto 3
	TEST_ASSERT_EQUALS(state++, 4u);
}

void
FiberTest::testYieldFromSubroutine()
{
	modm::fiber::Task fiber1(stack1, []
	{
		TEST_ASSERT_EQUALS(state++, 0u);
		modm::this_fiber::yield(); // goto 1
		TEST_ASSERT_EQUALS(state++, 3u);
	});
	modm::fiber::Task fiber2(stack2, [&]
	{
		TEST_ASSERT_EQUALS(state++, 1u);
		TEST_ASSERT_TRUE(fiber1.joinable());
		subroutine();
		TEST_ASSERT_FALSE(fiber1.joinable());
		TEST_ASSERT_EQUALS(state++, 5u);
	});
	modm::fiber::Scheduler::run();
}


void
FiberTest::testPollFor()
{
	test_clock_ms::setTime(1251);
	TEST_ASSERT_TRUE(modm::this_fiber::poll_for(20ms, []{ return true; }));
	// timeout is tested in the SleepFor() test
}


void
FiberTest::testPollUntil()
{
	test_clock_ms::setTime(451250);
	TEST_ASSERT_TRUE(modm::this_fiber::poll_until(modm::Clock::now() + 20ms, []{ return true; }));
	TEST_ASSERT_TRUE(modm::this_fiber::poll_until(modm::Clock::now() - 20ms, []{ return true; }));
	// timeout is tested in the SleepUntil() tests
}


static void
f4()
{
	TEST_ASSERT_EQUALS(state++, 0u);
	// yields only once
	modm::this_fiber::sleep_for(0s); // goto 1

	TEST_ASSERT_EQUALS(state++, 2u);
	// rounds up to 1us, not 0us!
	modm::this_fiber::sleep_for(100ns); // goto 3

	TEST_ASSERT_EQUALS(state++, 5u);
	modm::this_fiber::sleep_for(50ms); // goto 6
	TEST_ASSERT_EQUALS(state++, 10u);
}

static void
f5()
{
	TEST_ASSERT_EQUALS(state++, 1u);
	modm::this_fiber::yield(); // goto 2

	TEST_ASSERT_EQUALS(state++, 3u);
	modm::this_fiber::yield();

	TEST_ASSERT_EQUALS(state++, 4u);
	test_clock_us::increment(1);
	modm::this_fiber::yield(); // goto 5

	TEST_ASSERT_EQUALS(state++, 6u);
	test_clock_ms::increment(10);
	TEST_ASSERT_EQUALS(state++, 7u);
	modm::this_fiber::yield();

	test_clock_ms::increment(20);
	TEST_ASSERT_EQUALS(state++, 8u);
	modm::this_fiber::yield();

	test_clock_ms::increment(30);
	TEST_ASSERT_EQUALS(state++, 9u);
	modm::this_fiber::yield(); // goto 10

	TEST_ASSERT_EQUALS(state++, 11u);
}

static void
runSleepFor(uint32_t startTime)
{
	test_clock_ms::setTime(startTime);
	test_clock_us::setTime(startTime);
	modm::fiber::Task fiber1(stack1, f4), fiber2(stack2, f5);
	modm::fiber::Scheduler::run();
}


void
FiberTest::testSleepFor()
{
	runSleepFor(16203);
	state = 0;
	runSleepFor(0xffff'ffff - 30);
}

static void
f6()
{
	TEST_ASSERT_EQUALS(state++, 1u);
	test_clock_ms::increment(10);
	TEST_ASSERT_EQUALS(state++, 2u);
	modm::this_fiber::yield();

	test_clock_ms::increment(20);
	TEST_ASSERT_EQUALS(state++, 3u);
	modm::this_fiber::yield();

	test_clock_ms::increment(30);
	TEST_ASSERT_EQUALS(state++, 4u);
	modm::this_fiber::yield(); // goto 5

	TEST_ASSERT_EQUALS(state++, 6u);
}

static void
f7()
{
	TEST_ASSERT_EQUALS(state++, 0u); // goto 1
	modm::this_fiber::sleep_until(modm::Clock::now() + 50ms);
	TEST_ASSERT_EQUALS(state++, 5u);
	modm::this_fiber::yield(); // goto 6
	modm::this_fiber::sleep_until(modm::Clock::now() - 50ms);
	TEST_ASSERT_EQUALS(state++, 7u);
	// unsigned time_point in the past must not wrap around to ~49 days
	modm::Clock::time_point deadline = modm::Clock::now();
	deadline -= 50ms;
	modm::this_fiber::sleep_until(deadline);
	TEST_ASSERT_EQUALS(state++, 8u);
	// negative duration must not wrap around to ~49 days
	modm::this_fiber::sleep_for(-5ms);
	TEST_ASSERT_EQUALS(state++, 9u);
}

static void
runSleepUntil(uint32_t startTime)
{
	test_clock_ms::setTime(startTime);
	modm::fiber::Task fiber1(stack1, f7), fiber2(stack2, f6);
	modm::fiber::Scheduler::run();
}

void
FiberTest::testSleepUntil()
{
	runSleepUntil(1502);
	state = 0;
	runSleepUntil(0xffff'ffff - 30);
}

static void
f8(modm::fiber::stop_token stoken)
{
	TEST_ASSERT_EQUALS(state++, 0u);
	TEST_ASSERT_TRUE(stoken.stop_possible());
	TEST_ASSERT_FALSE(stoken.stop_requested());
	while(not stoken.stop_requested())
	{
		modm::this_fiber::yield(); // goto 1
		state++; // 2, 4
	}
	TEST_ASSERT_TRUE(stoken.stop_requested());
	TEST_ASSERT_EQUALS(state++, 5u);
}

void
FiberTest::testStopToken()
{
	modm::fiber::Task fiber1(stack1, f8);
	modm::fiber::Task fiber2(stack2, [&](modm::fiber::stop_token stoken)
	{
		TEST_ASSERT_EQUALS(state++, 1u);
		TEST_ASSERT_TRUE(stoken.stop_possible());
		TEST_ASSERT_FALSE(stoken.stop_requested());
		modm::this_fiber::yield(); // goto 2
		TEST_ASSERT_EQUALS(state++, 3u);
		fiber1.request_stop();
		modm::this_fiber::yield(); // goto 4
		TEST_ASSERT_EQUALS(state++, 6u);
	});
	modm::fiber::Scheduler::run();
	// repeat the same test exactly the same
	state = 0;
	fiber1.start();
	fiber2.start();
	modm::fiber::Scheduler::run();
}

void
FiberTest::testTimeoutWait()
{
	modm::ShortTimeout timeout(20ms);
	modm::fiber::Task fiber1(stack1, [&]
	{
		TEST_ASSERT_EQUALS(state++, 0u);

		timeout.wait();
		TEST_ASSERT_EQUALS(state++, 5u);

	});
	modm::fiber::Task fiber2(stack2, [&]
	{
		TEST_ASSERT_EQUALS(state++, 1u);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 2u);
		test_clock_ms::increment(1);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 3u);
		test_clock_ms::increment(10);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 4u);
		test_clock_ms::increment(30);
		modm::this_fiber::yield(); // goto 3

		TEST_ASSERT_EQUALS(state++, 6u);
	});
	modm::fiber::Scheduler::run();
}

void
FiberTest::testPeriodicTimerWait()
{
	modm::ShortPeriodicTimer timer(20ms);
	modm::fiber::Task fiber1(stack1, [&]
	{
		TEST_ASSERT_EQUALS(state++, 0u);

		TEST_ASSERT_EQUALS(timer.wait(), 1u);
		TEST_ASSERT_EQUALS(state++, 3u);

		TEST_ASSERT_EQUALS(timer.wait(), 1u); // goto 4
		TEST_ASSERT_EQUALS(state++, 6u);

		TEST_ASSERT_EQUALS(timer.wait(), 3u); // goto 7
		TEST_ASSERT_EQUALS(state++, 9u);

	});
	modm::fiber::Task fiber2(stack2, [&]
	{
		TEST_ASSERT_EQUALS(state++, 1u);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 2u);
		test_clock_ms::increment(30);
		modm::this_fiber::yield(); // goto 3

		TEST_ASSERT_EQUALS(state++, 4u);
		test_clock_ms::increment(9);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 5u);
		test_clock_ms::increment(1);
		modm::this_fiber::yield(); // goto 6

		TEST_ASSERT_EQUALS(state++, 7u);
		test_clock_ms::increment(15);
		modm::this_fiber::yield();
		TEST_ASSERT_EQUALS(state++, 8u);
		test_clock_ms::increment(50);
		modm::this_fiber::yield(); // goto 9

		TEST_ASSERT_EQUALS(state++, 10u);
	});
	modm::fiber::Scheduler::run();
}

struct BufferDevice
{
	static inline char buffer[32];
	static inline uint8_t size, space;
	static bool write(uint8_t c) { if (not space) return false; space--; buffer[size++] = c; return true; }
	static bool isWriteFinished() { return true; }
	static bool read(uint8_t&) { return false; }
};

void
FiberTest::testIODeviceLine()
{
	modm::IODeviceWrapper<BufferDevice, modm::IOBuffer::BlockIfFull> device;
	BufferDevice::size = 0;
	BufferDevice::space = 1;
	modm::fiber::Task fiber1(stack1, [&]
	{
		device.write('a');
		device.write('b'); // blocks on the full device and keeps the line
		device.write('\n');
		device.write('c');
		modm::this_fiber::yield(); // gives up the line
		device.write('d');
		device.write('\n');
		device.write('e'); // returns in the middle of the line
	});
	modm::fiber::Task fiber2(stack2, [&]
	{
		BufferDevice::space = sizeof(BufferDevice::buffer) - 1;
		device.write('x'); // waits for "ab\n", ends "c" with a newline
		device.write('\n');
		device.write('y');
		device.flush(); // in the middle of its own line
		device.write('\n');
	});
	modm::fiber::Scheduler::run();
	device.write('z'); // ends "e" with a newline
	TEST_ASSERT_EQUALS(BufferDevice::size, 14u);
	TEST_ASSERT_EQUALS_ARRAY(BufferDevice::buffer, "ab\nc\nx\ny\nd\ne\nz", 14);
}

void
FiberTest::testStackUsage()
{
#ifndef MODM_OS_HOSTED // threads do not run on the fiber stack
	constexpr size_t words = 128;
	alignas(modm::fiber::StackAlignment) static uintptr_t stack[words];
	const auto usage = [&](size_t word) { return (words - word) * sizeof(uintptr_t); };
	modm_context_t ctx;
	modm_context_init(&ctx, stack, stack + words, 0, 0);
	modm_context_stack_watermark(&ctx);
	const uintptr_t watermark = stack[0];
	// only the register file is used
	const size_t registers = modm_context_stack_usage(&ctx);
	TEST_ASSERT_TRUE(0 < registers and registers < usage(words / 2));

	for (size_t word = 50; word < words; word++) stack[word] = 1;
	TEST_ASSERT_EQUALS(modm_context_stack_usage(&ctx), usage(50));

	// a binary search lands on one of these unused words
	for (size_t word = 20; word < words; word++)
		stack[word] = (word % 32) ? 1 : watermark;
	TEST_ASSERT_EQUALS(modm_context_stack_usage(&ctx), usage(20));

	// or in this unused buffer above a few used words
	for (size_t word = 10; word < 100; word++)
		stack[word] = (30 <= word and word < 34) ? 1 : watermark;
	TEST_ASSERT_EQUALS(modm_context_stack_usage(&ctx), usage(30));

	// the bottom word is also the stack overflow check
	stack[0] = 1;
	TEST_ASSERT_EQUALS(modm_context_stack_usage(&ctx), usage(0));
#endif
}

#if defined(__ARM_FP) && !defined(MODM_OS_HOSTED)
extern "C" void modm_used
fiber_test_yield()
{
	modm::this_fiber::yield();
}

// Writes s16-s31, yields and returns the number of changed registers
static uint32_t
fpu_yield_check(uint32_t seed)
{
	register uint32_t s asm("r4") = seed;
	register uint32_t e asm("r5") = 0;
#define S(n) "add ip, %[s], #" #n "\n\t vmov s" #n ", ip\n\t"
#define C(n) "vmov ip, s" #n "\n\t sub ip, ip, %[s]\n\t cmp ip, #" #n "\n\t it ne\n\t addne %[e], %[e], #1\n\t"
	asm volatile
	(
		S(16) S(17) S(18) S(19) S(20) S(21) S(22) S(23) S(24) S(25) S(26) S(27) S(28) S(29) S(30) S(31)
		"bl fiber_test_yield \n\t"
		C(16) C(17) C(18) C(19) C(20) C(21) C(22) C(23) C(24) C(25) C(26) C(27) C(28) C(29) C(30) C(31)
		: [s] "+r" (s), [e] "+r" (e)
		:: "r0", "r1", "r2", "r3", "ip", "lr", "cc", "memory", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27", "s28", "s29", "s30", "s31"
	);
#undef S
#undef C
	return e;
}
#endif

void
FiberTest::testFpuRegisters()
{
#if defined(__ARM_FP) && !defined(MODM_OS_HOSTED)
	static modm::fiber::Stack<> stack3;
	uint32_t errors{0};
	modm::fiber::Task fiber1(stack1, [&]
	{
		for (uint32_t ii = 0; ii < 100; ii++) errors += fpu_yield_check(0x1000 + ii);
	});
	modm::fiber::Task fiber2(stack2, [&]
	{
		for (uint32_t ii = 0; ii < 100; ii++) modm::this_fiber::yield();
	});
	modm::fiber::Task fiber3(stack3, [&]
	{
		for (uint32_t ii = 0; ii < 100; ii++) errors += fpu_yield_check(0x2000'0000 + ii * 0x100);
	});
	modm::fiber::Scheduler::run();
	TEST_ASSERT_EQUALS(errors, 0u);
#endif
}

// =============================== THREAD LOCAL ===============================
#ifdef MODM_CONTEXT_TLS
static constinit thread_local uint32_t tls_data{0x1234'5678};	// .tdata
static constinit thread_local uint32_t tls_bss[3];				// .tbss
alignas(16) static constinit thread_local uint8_t tls_aligned{7};
struct TlsObject
{
	uint32_t value;
	TlsObject() : value{tls_data} {}
};
static thread_local TlsObject tls_object;					// dynamic init

static void
tls_fiber(uint32_t id)
{
	TEST_ASSERT_EQUALS(tls_data, 0x1234'5678u);
	TEST_ASSERT_EQUALS(tls_bss[2], 0u);
	TEST_ASSERT_EQUALS(tls_aligned, 7u);
	TEST_ASSERT_EQUALS(uintptr_t(&tls_aligned) % 16, 0u);
	for (uint32_t ii = 0; ii < 3; ii++)
	{
		tls_data += id;
		tls_bss[ii] = id;
		tls_aligned += id;
		modm::this_fiber::yield();
	}
	TEST_ASSERT_EQUALS(tls_data, 0x1234'5678u + 3 * id);
	TEST_ASSERT_EQUALS(tls_bss[0] + tls_bss[1] + tls_bss[2], 3 * id);
	TEST_ASSERT_EQUALS(tls_aligned, 7u + 3 * id);
	// constructed on first use with this fiber's value
	TEST_ASSERT_EQUALS(tls_object.value, tls_data);
	state += id;
}

static uint8_t tls_constructed, tls_destroyed;
struct TlsTracked
{
	uint8_t id{};
	TlsTracked() { tls_constructed++; }
	~TlsTracked() { tls_destroyed++; }
};
static thread_local TlsTracked tls_tracked_a, tls_tracked_b;

static void
tls_plain()
{
	TEST_ASSERT_EQUALS(tls_data, 0x1234'5678u);
	TEST_ASSERT_EQUALS(tls_bss[1], 0u);
	tls_bss[1] = 10;
	modm::this_fiber::yield();
	TEST_ASSERT_EQUALS(tls_bss[1], 10u);
	state += 10;
}
#endif

void
FiberTest::testThreadLocal()
{
#ifdef MODM_CONTEXT_TLS
	tls_data = 1;
	uint32_t *const main_bss = tls_bss;
	modm::fiber::Task fiber1(stack1, tls_fiber, 1u);
	modm::fiber::Task fiber2(stack2, tls_fiber, 2u);
	modm::fiber::Scheduler::run();
	TEST_ASSERT_EQUALS(state, 3u);
	// the main context is unchanged
	TEST_ASSERT_EQUALS(tls_data, 1u);
	TEST_ASSERT_TRUE(main_bss == tls_bss);
	TEST_ASSERT_FALSE(fiber1.joinable());

	// restarting a fiber resets its thread-local storage
	TEST_ASSERT_TRUE(fiber1.start());
	modm::fiber::Scheduler::run();
	TEST_ASSERT_EQUALS(state, 4u);

	// a plain function without closure also has its own storage
	TEST_ASSERT_TRUE(fiber1.start(tls_plain));
	TEST_ASSERT_TRUE(fiber2.start(tls_plain));
	modm::fiber::Scheduler::run();
	TEST_ASSERT_EQUALS(state, 24u);
	TEST_ASSERT_EQUALS(tls_bss[1], 0u);
#endif
}

void
FiberTest::testThreadLocalDestructor()
{
#ifdef MODM_CONTEXT_TLS
	tls_constructed = tls_destroyed = 0;
	// all thread_local objects of a translation unit are constructed together
	modm::fiber::Task fiber1(stack1, [] { tls_tracked_a.id = 1; });
	modm::fiber::Scheduler::run();
	TEST_ASSERT_EQUALS(tls_constructed, 2u);
	// every start constructs them again, but they are only destroyed on hosted
	for (uint8_t ii = 0; ii < 5; ii++)
	{
		TEST_ASSERT_TRUE(fiber1.start([] { tls_tracked_b.id = 2; }));
		modm::fiber::Scheduler::run();
	}
	TEST_ASSERT_EQUALS(tls_constructed, 12u);
#ifdef MODM_OS_HOSTED
	TEST_ASSERT_EQUALS(tls_destroyed, 12u);
#else
	TEST_ASSERT_EQUALS(tls_destroyed, 0u);
#endif
#endif
}

static uint8_t closure_alive, closure_errors;
struct CountedClosure
{
	static constexpr uint32_t Magic{0x600D'C0DE};
	uint32_t magic{Magic};
	CountedClosure() { closure_alive++; }
	CountedClosure(const CountedClosure&) { closure_alive++; }
	CountedClosure(CountedClosure&&) { closure_alive++; }
	~CountedClosure() { if (magic != Magic) closure_errors++; magic = 0; closure_alive--; }
	void operator()() const { state++; }
};

void
FiberTest::testClosureDestructor()
{
	auto &alive = closure_alive;
	auto &errors = closure_errors;
	using Closure = CountedClosure;
	alive = errors = 0;
	{
		modm::fiber::Task fiber1(stack1, Closure{});
		modm::fiber::Scheduler::run();
		TEST_ASSERT_EQUALS(alive, 1u);
		// replacing the closure destroys the previous one
		TEST_ASSERT_TRUE(fiber1.start(Closure{}));
		modm::fiber::Scheduler::run();
		TEST_ASSERT_EQUALS(alive, 1u);
		TEST_ASSERT_TRUE(fiber1.start([] { state++; }));
		modm::fiber::Scheduler::run();
		TEST_ASSERT_EQUALS(alive, 0u);
		TEST_ASSERT_TRUE(fiber1.start(Closure{}));
		modm::fiber::Scheduler::run();
	}
	// destroying the task destroys the closure
	TEST_ASSERT_EQUALS(alive, 0u);
	TEST_ASSERT_EQUALS(errors, 0u);
	TEST_ASSERT_EQUALS(state, 4u);
}
