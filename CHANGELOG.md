# Changelog

The purpose of this changelog is to give a good overview of the changes in modm.
It is an editorialized version of the git history, with features, PRs and fixes
chosen for their importance to modm users as judged by the maintainers.
This means that not every small commit makes it in here.

<details>
<summary>Changelog format</summary>

The release summaries are formatted as:

> #### yyyy-mm-dd: yyyyqn release
>
> Breaking changes: [list]  
> Features: [list]  
> Fixes: [list]  
> New development boards: [list]  
> New device drivers: [list]  
> Known bugs: [list]  
> Contributors: [list]
>
> PR #[GitHub] -> [release tag].

With a more detailed changelog below with this format:

> ##### yyyy-mm-dd: [summary]
>
> [detailed summary]
>
> PR #[GitHub] -> [sha1] (with [level] impact (on [scope])).  
> Tested in hardware by [contributor].

Note that `-> [sha1]` means "all changes up to and including this commit" which
needs to be interpreted in the context of the git history.
This usually corresponds to the changes in the Pull Request on GitHub though.

This changelog also labels the changes with an impact and usually also scopes
them to the relevant subset of modm code or targets.
This describes the anticipated impact of these changes on users of modm and has
four levels:

1. No impact mentioned: No influence. Adds new features and does not touch existing code.
2. Low impact: No expected influence. Modifies modm in a backwards compatible way.
3. Medium impact: Likely influence. Modifies modm in a non-backwards compatible way.
4. High impact: Definite influence. Breaks the API within the scope.

High impact changes are explicitly called out in the release notes for you to
pay attention to. Medium impact changes are also worth looking at.

</details>

<!--releases-->

## 2027-01-02: 2026q4 release

This release covers everything from 2026-10-01 and has been tested with avr-gcc
v15.3 and Arm GCC v15.3 from our Docker images.

Breaking changes:

High impact, please check these when upgrading:

- STM32F7, G4, H7, L1, L4 and L5: The old RCC API is removed. Custom
  `SystemClock` configurations must be ported, for example `Rcc::PllFactors` to
  `Rcc::PllConfig`, `Rcc::enableExternalClock()` to `Rcc::enableHseClock()`, and
  `Rcc::Apb1Prescaler` to `Rcc::ApbPrescaler`. See the board support packages
  for examples.
- STM32 IWDG and nRF WDT: `initialize()` now starts the watchdog, which cannot be
  stopped again. `enable()` does nothing and is deprecated. Move `initialize()`
  to where `enable()` was called.
- STM32 RTC: The year is now stored relative to 2000 instead of 1970, since the
  hardware inserted wrong leap days. **RTCs set by older modm versions read 30
  years ahead** and must be set again after upgrading.

Medium impact:

- STM32 I2C: The transaction queue and the `buffer.transaction` lbuild option are
  removed. `I2cMaster::start()` returns false while the bus is in use and the
  caller must retry. `modm::I2cDevice` now times out after 100 ms by default,
  which can be changed with `setTimeout()`.
- The TLSF and block allocators are removed together with the `modm:tlsf` and
  `modm:driver:block.allocator` modules. The `tlsf` option now selects the Zephyr
  heap and `block` selects newlib, both with a warning. Targets with several RAM
  regions now default to the Zephyr heap, and targets with up to 4 kB RAM now
  default to newlib.
- `modm::atomic::Flag` and `modm::atomic::Container` are removed, use
  `std::atomic` instead. `modm::atomic::Queue` moved to
  `<modm/architecture/interface/atomic_queue.hpp>`.
- The fiber synchronization primitives moved from
  `<modm/processing/fiber/*.hpp>` to `<modm/architecture/interface/fiber/*.hpp>`.
  Including `<modm/processing/fiber.hpp>` continues to work.
- lbuild v1.24.2 or newer is required.
- STM32 TinyUSB: The USB serial number is now the 12 digit serial number of the
  system bootloader instead of 32 digits, so that the device keeps its serial
  number in DFU mode. Update udev rules and scripts using the old number.
- CAN bit timings now follow the ISO 11898-1 and CiA recommendations. The bitrate
  is the same, but the sample point and SJW change in almost every configuration.
  Upgrade all nodes on a bus together.
- Many sensor drivers returned wrongly scaled, swapped or offset values, which are
  now corrected. Remove your own workarounds and check your calibration for:
  AS5047, BME280, BMP085, BNO055, DS1302, HCLA, HMC58x3, ICM-42xxx, ITG3200,
  L3GD20, LIS3MDL, LSM303A, LSM6DS33 and LTC2499.
- WS2812B and SK6812W: The color bit order is corrected, so most colors change
  and can be brighter than before.
- AMNB: Errors are now sent as errors instead of responses, and messages above
  255 bytes are no longer truncated. Upgrade all nodes on a bus together.
- Updated LVGL to v9.6, TinyUSB to v0.21, FreeRTOS to 202411, nrfx to v4.7 and
  pico-sdk to v2.3.1. Code using these libraries directly may need to be adapted.

Low impact:

- XPCC is deprecated and moved to [modm-io/xpcc](https://github.com/modm-io/xpcc). Delete the `generated/` folder
  of existing XPCC projects, since the generator does not rebuild the packets
  when only its template changes.
- Many outdated APIs are deprecated for removal in 2027q4, including the modm
  containers replaced by the standard library, `modm::BoundedQueue`,
  `modm::BoundedStack`, `modm::min`, `modm::max`, `modm::UnixTime`,
  `modm::Date` and `fiber::Start`.
- STM32: Passing an integer offset to `Flash::getPage()` and `Flash::getSector()`
  still works, but is deprecated for removal in 2027q4. Pass a pointer instead:
  `Flash::getPage(Flash::Origin + offset)`. Both functions now return `uint16_t`.
- All external modules moved below `modm:ext`, for example `modm:freertos` to
  `modm:ext:freertos`, and `modm:zephyr-heap` is now `modm:ext:zheap`. The old
  names remain as aliases until 2027q4, but are deprecated.
- MC33XS2410: `getOutput()` now reports the commanded output state.
- STM32F429I-DISCO, STM32F723E-DISCO and STM32F746G-DISCO: The external SDRAM or
  PSRAM is configured before `main()` and added to the heap.
- Cortex-M: `-fshort-wchar` is removed, so `wchar_t` is now 32-bit as in the
  precompiled newlib and libstdc++. Use `u"..."` instead of `L"..."` for UTF-16
  strings, for example in `tud_descriptor_string_cb()`.
- `modm::fromBcd()` now returns `std::optional` to reject invalid digits.
- The endianness functions, `modm::BigEndian`, `modm::LittleEndian` and
  `modm::asUnaligned` are deprecated for removal in 2027q4. Use shifts,
  `std::byteswap` or `std::memcpy` instead.
- The LPUART clocks of 13 boards are renamed from `LpUartN` to `LpuartN`.
- The `modm::Pid` error sum is now limited to `maxErrorSum` without the scale
  factor, which can change the behavior of tuned controllers.
- St7036: `setCursor()` no longer swaps column and line.
- DS1631: The default address is now the 7-bit `0x48`.
- AVR: `modm::Clock` no longer runs 0.4% slow, and the ADC clock prescaler is one
  step slower to stay within the specification.
- `modm::BoundedDeque` now has the interface of `std::deque`.
- Corrected clock trees, RCC encodings and board clock constants can change the
  frequencies of affected targets.
- The user button polarity of NUCLEO-G474RE and NUCLEO-G431RB is corrected.
- bxCAN filters now match correctly and may reject frames accepted before.
- `counting_semaphore::release()` saturates at its maximum.
- Examples are sorted by use-case instead of board, and integration tests moved
  to `test/integration`.

Features:

- Link-Time Optimization with `modm:build:lto`, saving 3-20% Flash in our examples.
- Modernized with the C++23 standard library, with constant initialization of
  static objects reducing static RAM by up to 48%.
- Compilation with Clang on hosted Linux for tooling support.
- Multiple build configurations per example.
- Fibers: arguments and empty construction like `std::thread`, thread-local
  storage on Cortex-M and AVR, hosted fibers with threads, and synchronization
  primitives shared across schedulers.
- STM32C5, STM32G5, STM32H7P and STM32H7R/S support.
- STM32 flash driver for all families, also usable as block device.
- STM32 GPDMA, HPDMA and LPDMA driver.
- STM32 system bootloader module.
- STM32H7 dual-core devices with shared memory between cores.
- `serial` build option to select the DFU device.
- RP2350 support.
- Faster fiber context switch, with the scheduler in the fastest RAM.
- `GpioSet::setAlternateFunction()` and `GpioConnector::connect()` writing each
  GPIO port only once.
- External memory on the STM32F429I-DISCO, STM32F723E-DISCO and
  STM32F746G-DISCO.
- UBSan runtime for Cortex-M as [`modm:platform:ubsan`][].
- lwIP with TinyUSB network device classes, mDNS and PPP over serial.
- libcanard for the modm CAN drivers with a DroneCAN code generator.
- STM32 CRC unit driver as `modm:platform:crc`, and any CRC in software with
  `modm::math::crc()`.
- `modm_hot` and `modm_cold` function attributes.
- `BitBangI2cMaster` can transfer without yielding between bytes.
- Extended SPI driver on STM32U3 and U5.
- MC33XS2410 batched `transfer()` and 10 MHz SPI.
- DMA logic analyzer for one to four GPIO ports.
- Power-loss safe Zephyr Memory Storage (ZMS) on block devices.
- Zephyr heap and o1heap allocators.
- Priority sorted CAN TX queue and bit rate switching.
- RP2040 TIMER clock module and `program-picoboot` tool.
- Port arguments for OpenOCD and J-Link GDB and RTT servers.
- Patches are applied to external code during generation.

Integrated Projects:

- CMSIS-Core updated to v6.4.0.
- CMSIS-DSP updated to v1.18.0.
- ETL updated to v20.49.0.
- FreeRTOS updated to 202411.
- libcanard v5.0.0 added.
- LVGL updated to v9.6.0.
- lwIP v2.2.1 added.
- nanopb updated to v0.4.9.2.
- nrfx updated to v4.7.0.
- o1heap added.
- pico-sdk updated to v2.3.1.
- printf updated to v6.4.0.
- SEGGER RTT updated to v8.58.
- TinyUSB updated to v0.21.0.
- Zephyr heap and ZMS added.

Fixes:

- STM32 I2C drivers rewritten from peripheral models, with bus recovery.
- STM32 bxCAN and FDCAN transmit order, races, filters and bus-off recovery.
- STM32 RCC encodings and board clock configurations.
- STM32 EXTI port selection and lines 32 and above.
- STM32 extended SPI last received byte, idle SCK and long DMA transfers.
- STM32 ADC sample times, advanced timer channels 5 and 6, DMA and EXTI flags lost
  during handlers, UART OVER8 and LPUART baudrates and FSMC regions 2-4.
- SAM, SAMD, RP2040, nRF and AVR UART, SPI, I2C, PIO, timer, external interrupt
  and heap bugs.
- MC33XS2410 lost read-to-clear events and `getOutput()` reporting.
- SysTick clocks jumping back while the interrupt is pending.
- Fibers sleeping for up to 49 days if the time has already passed, and timeouts
  across the clock wrap-around.
- `modm::Scheduler` running tasks with interrupts disabled.
- Many device driver bugs found by checking against the datasheets, and 26 driver
  files that did not compile. All driver class templates are now compiled in the CI.
- Unaligned accesses in sensor drivers causing a HardFault on Cortex-M0.
- Block device range checks and `BdSpiFlash` erase.
- Fiber synchronization primitives with interrupts and multicore.
- Fiber IODevice lock, stack overflow handling and ARMv8-M overflow reports.
- RP2040 atomic lock with interrupts and on both cores.
- `modm::math::Matrix` out-of-bounds read and Cortex-M `Undefined_Handler`
  out-of-bounds write.
- `modm::range` with steps overflowing the type.
- LTO with libstdc++ throw paths and newlib's wide and integer printf.
- RP2040 UART receive tail, I2C ping and QSPI pad configuration.
- STM32F469-DISCO SDRAM pin configuration resetting other pins of the same port.
- Size report with external memory.
- Build system on Windows.

New development boards:

- Hosted targets as [`modm:board:hosted`][].
- NUCLEO-C5A3ZG as [`modm:board:nucleo-c5a3zg`][].
- NUCLEO-G564RE as [`modm:board:nucleo-g564re`][].
- NUCLEO-H7A3ZI-Q as [`modm:board:nucleo-h7a3zi-q`][].
- NUCLEO-H745ZI-Q as [`modm:board:nucleo-h745zi-q`][].
- NUCLEO-H7S3L8 as [`modm:board:nucleo-h7s3l8`][].
- NUCLEO-L4R5ZI as [`modm:board:nucleo-l4r5zi`][].
- NUCLEO-U5A5ZJ-Q as [`modm:board:nucleo-u5a5zj-q`][].
- Raspberry Pi Pico 2 as [`modm:board:rp-pico2`][].
- WeAct G030F6 as [`modm:board:weact-g030f6`][].
- WeAct H7R3Z8 as [`modm:board:weact-h7r3z8`][].

New device drivers:

- ADXL345 accelerometer as [`modm:driver:adxl345`][].
- DMA logic analyzer as [`modm:driver:logic_analyzer`][].
- USB3803 USB 2.0 hub as [`modm:driver:usb3803`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors:

- Christopher Durand ([@chris-durand][])
- Kaelin Laundry ([@WasabiFan][])
- Niklas Hauser ([@salkinium][])
- Sid Prabhakaran ([@bid-p][]) 🎉

PR [#1474][] -> [2026q4][].

<details>
<summary>Detailed changelog</summary>

#### 2026-12-12: Add modm_hot and modm_cold

PR [#1473][] -> [2a4114c][].
Tested in hardware by [@salkinium][].

#### 2026-12-11: Optionally do not yield between bytes in BitBangI2cMaster

PR [#1472][] -> [9b97f96][].
Tested in hardware by [@salkinium][].

#### 2026-12-07: Compile all driver class templates in CI

PR [#1471][] -> [1e43880][].

#### 2026-12-06: Fix leftover driver bugs and deprecate endian helpers

PR [#1470][] -> [0030511][] with medium impact on WS2812B and SK6812W users.
Tested in hardware by [@salkinium][].

#### 2026-12-06: Fix datasheet follow-ups for drivers and STM32 peripherals

PR [#1469][] -> [0b97252][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-12-06: Fix SAM, SAMD, RP2040, nRF and AVR platform bugs

PR [#1468][] -> [fde8214][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-12-06: Fix math, container, IO and communication library bugs

PR [#1467][] -> [218d227][] with medium impact on AMNB users.
Tested in hardware by [@salkinium][].

#### 2026-12-06: Fix display, GPIO expander, radio, CAN and storage drivers

PR [#1466][] -> [cd33901][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-12-06: Fix encoder, pressure, color and temperature drivers

PR [#1465][] -> [05f4415][] with medium impact on these drivers.
Tested in hardware by [@salkinium][].

#### 2026-12-06: Fix IMU and magnetometer drivers

PR [#1464][] -> [3f132ff][] with medium impact on these drivers.
Tested in hardware by [@salkinium][].

#### 2026-12-05: Fix drivers that did not compile

PR [#1463][] -> [cfa4ec3][].
Tested in hardware by [@salkinium][].

#### 2026-12-05: Fix STM32 and AVR peripheral register bugs

PR [#1462][] -> [5206b98][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-12-05: Fix clock wrap-around, STM32 RTC leap years and timers

PR [#1459][] -> [e8cec49][] with high impact on STM32 RTC users.
Tested in hardware by [@salkinium][].

#### 2026-12-04: Add STM32 CRC unit driver and generic CRCs

PR [#1461][] -> [2711b89][].
Tested in hardware by [@salkinium][].

#### 2026-12-04: Add libcanard and DroneCAN code generation

PR [#1436][] -> [bca2d4d][] with medium impact on CAN bit timings.
Tested in hardware by [@salkinium][].

#### 2026-12-03: Fix LTC2499 temperature and report MC33XS2410 SPI status

PR [#1460][] -> [1aea2a1][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-11-29: Add lwIP with USB network and PPP

PR [#1458][] -> [4c0d1be][].
Tested in hardware by [@salkinium][].

#### 2026-11-28: Faster fiber context switch

PR [#1457][] -> [fb02732][].
Tested in hardware by [@salkinium][].

#### 2026-11-27: Balance the compile-all CI jobs

PR [#1456][] -> [0cc17e7][].

#### 2026-11-27: Stop ignoring the STM32G411 and STM32G414 devices

PR [#1455][] -> [b7b6ae1][].

#### 2026-11-27: Add RP2350 support and the Raspberry Pi Pico 2

PR [#1454][] -> [0b4d7eb][].
Tested in hardware by [@salkinium][].

#### 2026-11-26: Add external memory to the F429, F723 and F746 Discovery boards

PR [#1452][] -> [48c9cf6][] with low impact on users of these boards.
Tested in hardware by [@salkinium][].

#### 2026-11-26: Connect GPIOs per port and count external memory in the size report

PR [#1451][] -> [9cbd3e6][].
Tested in hardware by [@salkinium][].

#### 2026-11-24: Run the hosted unit tests with sanitizers

PR [#1450][] -> [0cce4ed][].
Tested in hardware by [@salkinium][].

#### 2026-11-24: Select the DFU device by serial number

PR [#1449][] -> [2c0c21b][] with medium impact on STM32 TinyUSB users.
Tested in hardware by [@salkinium][].

#### 2026-11-24: Fix LTO with libstdc++ and newlib's wide and integer printf

PR [#1448][] -> [544fa2d][] with low impact on wide string users.
Tested in hardware by [@salkinium][].

#### 2026-11-24: Support the dual-core STM32H7 devices

PR [#1447][] -> [e14d24d][].
Tested in hardware by [@salkinium][].

#### 2026-11-22: Keep Flash::getPage(offset) working as deprecated

PR [#1446][] -> [40bb0d2][] with low impact on STM32 flash users.
Tested in hardware by [@salkinium][].

#### 2026-11-22: Add batched MC33XS2410 transfer() and fix lost events

PR [#1444][] -> [185de94][] with low impact on MC33XS2410 users.
Tested in hardware by [@salkinium][].

#### 2026-11-22: Fix extended SPI and enable it on STM32U3 and U5

PR [#1445][] -> [d532cbc][].
Tested in hardware by [@salkinium][].

#### 2026-11-22: Move external modules into modm:ext

PR [#1443][] -> [55adcde][] with low impact, requires lbuild v1.24.2.

#### 2026-11-22: Fix API docs, STM32 system bootloader and add RP2040 PICOBOOT

PR [#1441][] -> [49ff853][].
Tested in hardware by [@salkinium][].

#### 2026-11-22: Fix RP2040 atomic lock and share fiber primitives across schedulers

PR [#1440][] -> [07d6c32][] with low impact on RP2040.
Tested in hardware by [@salkinium][].

#### 2026-11-21: Implement hosted fibers with threads

PR [#1439][] -> [ad3124a][] with low impact on hosted targets.
Tested in hardware by [@salkinium][].

#### 2026-11-21: Fix nRF watchdog and CMSIS handler aliases

PR [#1438][] -> [4f6abdf][] with high impact on nRF watchdog users.
Tested in hardware by [@salkinium][].

#### 2026-11-21: Add thread-local storage per fiber

PR [#1437][] -> [3138dba][].
Tested in hardware by [@salkinium][].

#### 2026-11-21: Add power-loss safe Zephyr Memory Storage

PR [#1431][] -> [3ef09a0][].
Tested in hardware by [@salkinium][].

#### 2026-11-19: Fix bxCAN and FDCAN drivers and add priority TX queue

PR [#1435][] -> [666f20f][] with medium impact on STM32 CAN.
Tested in hardware by [@salkinium][].

#### 2026-11-17: Add STM32 system bootloader module

PR [#1434][] -> [e3057b8][].
Tested in hardware by [@salkinium][].

#### 2026-11-17: Fix I2C bus clear and bit-banged STOP

PR [#1433][] -> [10da533][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-11-15: Add STM32C5, STM32G5 and STM32H7P support

PR [#1432][] -> [55b73ef][].
Tested in hardware by [@salkinium][].

#### 2026-11-14: Move XPCC to modm-io/xpcc and deprecate it

PR [#1429][] -> [78a900e][] with low impact on XPCC users.

#### 2026-11-14: Rewrite flash driver for all STM32 families

PR [#1424][] -> [b86fb78][] with low impact on STM32 flash users.
Tested in hardware by [@salkinium][].

#### 2026-11-13: Add five new development boards

PR [#1428][] -> [a9e16a6][].
Tested in hardware by [@salkinium][].

#### 2026-11-12: STM32 IWDG initialize() starts the watchdog

PR [#1427][] -> [834fd05][] with high impact on STM32 watchdog users.
Tested in hardware by [@salkinium][].

#### 2026-11-12: Fix fiber IODevice lock and synchronization primitives

PR [#1426][] -> [40d479e][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-11-12: Fix STM32 clock tree bugs

PR [#1425][] -> [8624372][] with medium impact on STM32.
Tested in hardware by [@salkinium][].

#### 2026-11-11: Rewrite STM32 I2C drivers from peripheral models

PR [#1423][] -> [be79d14][] with medium impact on STM32 I2C.
Tested in hardware by [@salkinium][] and [@marinauterion][].

#### 2026-11-09: Update external submodules

PR [#1421][] -> [32797fe][] with low impact on external libraries.
Tested in hardware by [@salkinium][].

#### 2026-11-08: Replace TLSF and block heaps with Zephyr heap and o1heap

PR [#1420][] -> [ea82625][] with medium impact on Cortex-M.
Tested in hardware by [@salkinium][].

#### 2026-11-08: Fix fiber overflow and delay bugs

PR [#1419][] -> [47f5a5b][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-11-08: Add port arguments for OpenOCD and J-Link servers

PR [#1418][] -> [42de62a][].
Tested in hardware by [@salkinium][].

#### 2026-11-08: Add DMA logic analyzer

PR [#1404][] -> [9bd4c03][].
Tested in hardware by [@salkinium][].

#### 2026-11-06: Fix J-Link programming and delays on nRF5340

PR [#1416][] -> [51546f4][] with low impact on nRF5340.
Tested in hardware by [@salkinium][].

#### 2026-11-06: Fix G474RE button polarity and flash sector overflow

PR [#1415][] -> [2ec66cf][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-11-02: Enable the DMA driver on STM32U0

PR [#1412][] -> [fd0b8a9][].
Tested in hardware by [@salkinium][].

#### 2026-11-01: Add DMA driver for STM32 GPDMA, HPDMA and LPDMA

PR [#1411][] -> [79b644f][].
Tested in hardware by [@salkinium][].

#### 2026-11-01: Update modm-devices to data from modm-data

PR [#1410][] -> [92b7e2d][] with low impact.

#### 2026-10-31: More constexpr and modern C++ for math and vectors

PR [#1408][] -> [32e9bd6][] with low impact.

#### 2026-10-30: Modernize modm with the C++23 standard library

PR [#1394][] -> [b4678bf][] with low impact, deprecates many APIs.
Tested in hardware by [@salkinium][].

#### 2026-10-29: Fiber arguments and empty construction

PR [#1407][] -> [9b965c9][] with low impact on fibers.
Tested in hardware by [@salkinium][].

#### 2026-10-27: Add USB3803 USB 2.0 hub driver

PR [#1406][] -> [1c2f0e0][].
Tested in hardware by [@salkinium][].

#### 2026-10-25: Recover the I2C bus from stuck devices

PR [#1403][] -> [bba5af3][] with low impact on I2C.
Tested in hardware by [@salkinium][].

#### 2026-10-25: Fix bugs found on hardware and in the issue tracker

PR [#1402][] -> [a32b2e9][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-10-24: Fix STM32 EXTI port selection and lines 32+

PR [#1401][] -> [b4c85bf][] with low impact on STM32.
Tested in hardware by [@salkinium][].

#### 2026-10-22: Add STM32H7R/S support

PR [#1396][] -> [37b1859][].
Tested in hardware by [@salkinium][].

#### 2026-10-21: Move remaining STM32 families to new RCC API

PR [#1400][] -> [096405b][] with high impact on STM32F7/G4/H7/L1/L4/L5.
Tested in hardware by [@salkinium][].

#### 2026-10-20: Fix SysTick clocks jumping back

PR [#1399][] -> [5229a44][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-10-20: Apply patches during generation with lbuild

PR [#1397][] -> [1f69361][] with medium impact, requires lbuild v1.24.

#### 2026-10-18: Modernize atomic module with std::atomic

PR [#1395][] -> [7cafd17][] with medium impact.
Tested in hardware by [@salkinium][].

#### 2026-10-17: Fix bugs found by running the examples on hardware

PR [#1393][] -> [b972e2c][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-10-17: Move fiber synchronization primitives

PR [#1388][] -> [6c23e5e][] with medium impact on fibers.
Tested in hardware by [@salkinium][].

#### 2026-10-17: Add multiple configurations to deduplicate examples

PR [#1118][] -> [8dcc5e2][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-10-13: Fix build system on Windows

PR [#1389][] -> [7d99e46][] with low impact.

#### 2026-10-07: Add board connections and hosted configuration

PR [#1387][] -> [50d0d82][].

#### 2026-10-04: Make modm compilable with Clang

PR [#1349][] -> [d99b6e5][].

#### 2026-10-03: Fix bugs found by LTO and update pico-sdk to v2.3.1

PR [#1386][] -> [d211cfe][] with low impact.
Tested in hardware by [@salkinium][].

#### 2026-10-03: Add Link-Time Optimization

PR [#1375][] -> [88c4188][].
Tested in hardware by [@salkinium][].

#### 2026-10-01: Update external submodules

PR [#1382][] -> [353f327][] with medium impact on external libraries.
Tested in hardware by [@salkinium][].

#### 2026-10-01: Update to GCC 15

PR [#1342][] -> [4fcec7b][] with medium impact.
Tested in hardware by [@salkinium][].

</details>


## 2026-10-01: 2026q3 release

This release covers everything from 2026-07-01 and has been tested with avr-gcc
v14.2.0 from upstream and arm-none-eabi-gcc v14.2.1 from xpack.

Breaking changes:

`modm::math::crc8_ccitt` discarded the MSB of every input byte on non-AVR
targets and now computes the correct CRC. This changes the AMNB header CRCs on
the wire, so AMNB nodes must be updated together.

Features:

- RP2040 PIO driver with compile-time assembler.
- RP2040 flash driver.
- STM32H7 flash driver with single and dual bank support.
- CMSIS-DAPv2 integration to turn any USB-capable board into a debug probe.
- CRC-8/Maxim implementation.

Integrated Projects:

- CMSIS-DAP added at v2.1.2.

Fixes:

- Fix PSPLIM triggering during fiber context switch on ARMv8-M.
- 32-bit timer counter size for TIM2 and TIM5 on STM32H5.
- Compilation of STM32 GPIO module with GCC15.
- Flash memory detection for aliased and banked flash on Cortex-M.
- Windows compatibility of TinyUSB descriptors.

New device drivers:

- LTC2497 ADC as [`modm:driver:ltc2497`][].
- LTC2499 ADC as [`modm:driver:ltc2499`][].
- MCP23008/MCP23S08 IO expander as [`modm:driver:mcp23x08`][].
- PCAL6524 IO expander as [`modm:driver:pcal6524`][].
- MAX14661 analog multiplexer as [`modm:driver:max14661`][].
- MC33XS2410 power switch as [`modm:driver:mc33xs2410`][].
- AT21CSx1 single-wire EEPROM as [`modm:driver:at21csx1`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors:

- Andrey Kunitsyn ([@andryblack][])
- Christopher Durand ([@chris-durand][])
- Henrik Hose ([@hshose][])
- Matthias Schuller ([@maschull106][]) 🎉
- Niklas Hauser ([@salkinium][])
- TudorFanaru18 ([@TudorFanaru18][]) 🎉

PR [#1383][] -> [2026q3][].

<details>
<summary>Detailed changelog</summary>

#### 2026-09-20: Add AT21CSx1 EEPROM and MC33XS2410 power switch drivers

PR [#1378][] -> [434ca5c][].
Tested in hardware by [@salkinium][].

#### 2026-08-07: Add ADC, IO expander and analog MUX drivers

PR [#1372][] -> [3db0a3d][].
Tested in hardware by [@salkinium][].

#### 2026-07-14: Add STM32H7 flash driver

PR [#1345][] -> [cb9cff4][].
Tested in hardware by [@hshose][].

#### 2026-07-12: Add CMSIS-DAPv2 integration

PR [#1360][] -> [42ae970][].
Tested in hardware by [@salkinium][].

#### 2026-07-05: Add RP2040 flash driver

PR [#1362][] -> [4d55600][].
Tested in hardware by [@andryblack][].

#### 2026-07-04: Add RP2040 PIO driver with compile-time assembler

PR [#1358][] -> [a50e1cc][].
Tested in hardware by [@andryblack][].

</details>


## 2026-07-01: 2026q2 release

This release covers everything from 2026-04-19 and has been tested with avr-gcc
v14.2.0 from upstream and arm-none-eabi-gcc v14.2.1 from xpack.

Features:

- Support for watchdog timer on nRF51, nRF52 and nRF53 device families.

Fixes:

- Fix `GenericTimeout::wait()` to wait while timer is armed.
- Reset fiber stop token on fiber restart.
- Avoid double counting secure memories on ARMv8-M devices in size reporting.
- Update compilation database generation for build system changes.

New development boards:

- NUCLEO-H563ZI as [`modm:nucleo-h563zi`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors:

- Christopher Durand ([@chris-durand][])
- Marin Dötterer ([@marinauterion][]) 🎉
- Niklas Hauser ([@salkinium][])

PR [#1361][] -> [2026q2][].

<details>
<summary>Detailed changelog</summary>

#### 2026-06-28: Add NUCLEO-H563ZI board support and STM32H5 follow-up fixes

PR [#1356][] -> [8515ab5][].
Tested in hardware by [@salkinium][].

#### 2026-05-12: Add watchdog timer implementation for NRF5x

PR [#1354][] -> [16385fa][].
Tested in hardware by [@salkinium][].

#### 2026-05-11: Fix GenericTimeout::wait() behavior

PR [#1353][] -> [91dabcb][].

#### 2026-04-24: Reset stop token on fiber restart

PR [#1351][] -> [ffd7fdf][].

#### 2026-04-19: Update compilation_db for build system changes

PR [#1348][] -> [1e08970][].

</details>


## 2026-04-06: 2026q1 release

This release covers everything from 2026-01-01 and has been tested with avr-gcc
v14.2.0 from upstream and arm-none-eabi-gcc v14.2.1 from xpack.

Breaking changes:

The RCC APIs for STM32C0, F0, F1, F2, F3, F4, G0, L0 and U5 have been migrated
to the new naming and configuration API. Existing clock setup code on these
families must be updated.

Features:

- Support for nRF51, nRF52 and nRF53 device families.
- Support for STM32H5, STM32U0 and STM32U3 device families.
- Support for CMSIS-DSP on hosted Linux.

Integrated Projects:

- nrfx added at v4.1.0.

Fixes:

- Support and use both flash banks of STM32 devices for linkerscript.
- `boost::system` deprecation on hosted Linux.
- PLL3 configuration for NUCLEO-H743ZI.
- CDC port readiness checks in TinyUSB.
- Add NT35510 display driver for newer DISCO-F469NI revisions.

New device drivers:

- BMP581 pressure sensor as [`modm:driver:bmp581`][].
- BMI270 IMU as [`modm:driver:bmi270`][].
- TI IWR6843AOP radar as [`modm:driver:iwr6843aop`][].

New development boards:

- NUCLEO-F207ZG as [`modm:nucleo-f207zg`][].
- NUCLEO-F722ZE as [`modm:nucleo-f722ze`][].
- NUCLEO-H503RB as [`modm:nucleo-h503rb`][].
- NUCLEO-H533RE as [`modm:nucleo-h533re`][].
- NUCLEO-H743ZI2 as [`modm:nucleo-h743zi2`][].
- NUCLEO-H753ZI as [`modm:nucleo-h753zi`][].
- NUCLEO-U083RC as [`modm:nucleo-u083rc`][].
- NUCLEO-U385RG-Q as [`modm:nucleo-u385rg-q`][].
- nRF51422-DK as [`modm:nrf51422-dk`][].
- nRF52840-DK as [`modm:nrf52840-dk`][].
- nRF5340-DK as [`modm:nrf5340-dk`][].
- WeAct-H503CB as [`modm:weact-h503cb`][].
- WeAct-H503RB as [`modm:weact-h503rb`][].
- WeAct-H523CE as [`modm:weact-h523ce`][].
- WeAct-H562RG as [`modm:weact-h562rg`][].
- WeAct-U585CI as [`modm:weact-u585ci`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors:

- Hannes Ellinger ([@el-han][])
- Henrik Hose ([@hshose][])
- Joël Schulz-Andres ([@joelsa][]) 🎉
- Michael Jossen ([@Javask][])
- Niklas Hauser ([@salkinium][])

PR [#1347][] -> [2026q1][].

<details>
<summary>Detailed changelog</summary>

#### 2026-03-09: Add Bosch BMI270 IMU driver

PR [#1340][] -> [cf1ad9c][].
Tested in hardware by [@hshose][].

#### 2026-03-08: Add support for nRF51, nRF52, nRF53

PR [#1333][] -> [911d4a9][].
Tested in hardware by [@salkinium][].

#### 2026-03-08: Move STM32F4 RCC to new API

PR [#1332][] -> [08a6a20][].
Tested in hardware by [@salkinium][].

#### 2026-01-27: Move STM32F3 RCC to new API

PR [#1327][] -> [131aab2][].
Tested in hardware by [@salkinium][].

#### 2026-01-25: Move STM32F2 RCC to new API

PR [#1326][] -> [aa3d258][].
Tested in hardware by [@salkinium][].

#### 2026-01-25: Move STM32F1 RCC to new API

PR [#1324][] -> [45f0685][].
Tested in hardware by [@salkinium][].

#### 2026-01-24: Move STM32L0 RCC to new API

PR [#1323][] -> [a9e4bc2][].
Tested in hardware by [@salkinium][].

#### 2026-01-19: Move STM32F0 RCC to new API

PR [#1322][] -> [36130b9][].
Tested in hardware by [@salkinium][].

#### 2026-01-18: Move STM32C0 RCC to new API

PR [#1321][] -> [20ed534][].
Tested in hardware by [@salkinium][].

#### 2026-01-17: Move STM32G0 RCC to new API

PR [#1318][] -> [9d4cf91][].
Tested in hardware by [@salkinium][].

#### 2026-03-07: Add NUCLEO-H533RE board support

PR [#1341][] -> [06a1618][].
Tested in hardware by [@salkinium][].

#### 2026-03-03: Add BMP581 pressure sensor driver

PR [#1339][] -> [d0fcb0d][].
Tested in hardware by [@joelsa][].

#### 2026-03-03: Add TI IWR6843 AOP radar driver

PR [#1336][] -> [20a9705][].
Tested in hardware by [@hshose][] and [@joelsa][].

#### 2026-02-23: Allow CMSIS-DSP on hosted Linux

PR [#1331][] -> [03bfac6][].

#### 2026-02-10: Fix STM32U5 memory map and RCC

PR [#1330][] -> [7548c0f][].

#### 2026-02-08: Move STM32U5 RCC to new API

PR [#1329][] -> [7173477][].
Tested in hardware by [@salkinium][].

#### 2026-01-18: Add STM32U3 support

PR [#1320][] -> [acaa7ff][].
Tested in hardware by [@salkinium][].

#### 2026-01-11: Add STM32U0 support

PR [#1317][] -> [96eb252][].
Tested in hardware by [@salkinium][].

#### 2026-01-10: Add STM32H5 support

PR [#1239][] -> [20890c5][].
Tested in hardware by [@salkinium][].

</details>


## 2026-01-01: 2025q4 release

This release covers everything from 2025-10-01 and has been tested with avr-gcc
v14.2.0 from upstream and arm-none-eabi-gcc v14.2.1 from xpack.

Features:

- libeigen integration added.
- Support for precision() and width() added to IOStream.

Integrated Projects:

- CMSIS Core upgraded from v6.1.0 to v6.2.0.
- Eigen added at v5.0.1.
- ETL upgraded from v20.40.0 to v20.44.1.
- FatFS upgraded from v0.15a_p1 to v0.16.
- LVGL upgraded from v9.2.2 to v9.4.0.
- RTT upgraded from v8.54 to v8.56a.
- STM32F4 headers upgraded from v2.6.10 to v2.6.11.
- STM32F7 headers upgraded from v1.2.9 to v1.2.10.
- STM32L4 headers upgraded from v1.7.4 to v1.7.5.
- STM32L5 headers upgraded from v1.0.6 to v1.0.7
- TinyUSB upgraded from v0.18.0 to v0.20.0.

Fixes:

- Compilation of PCB9535 driver.
- Compatibility with Python 3.14.
- PLL configuration for STM32G0, G4, L4, L5 families.
- TinyUSB integration for STM32G0.
- Fix recursive header dependency issue in assert implementation.

New device drivers:

- VL53L5CX distance sensor as [`modm:driver:vl53:vl53l5cx`][].
- VL53L7/VL53L8 distance sensor as [`modm:driver:vl53:vl53lmz`][].

New development boards:

- NUCLEO-F071RB as [`modm:board:disco-g071rb`][].
- WeAct-G0B1CB as [`modm:board:weact-g0b1cb`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors:

- Alex Evers ([@Tecnologic][])
- Henrik Hose ([@hshose][])
- Niklas Hauser ([@salkinium][])

PR [#1311][] -> [2025q4][].

<details>
<summary>Detailed changelog</summary>

#### 2025-12-24: Add WeAct-G0B1CB board

PR [#1306][] -> [10eff63][].  
Tested in hardware by [@salkinium][].

#### 2025-12-04: Add VL53L5/7/8 drivers

PR [#1296][] -> [a40f206][].  
Tested in hardware by [@hshose][].

#### 2025-11-16: Add NUCLEO-F071RB board

PR [#1300][] -> [584f5e3][].  
Tested in hardware by [@salkinium][].

</details>


## 2025-10-01: 2025q3 release

This release covers everything from 2025-07-01 and has been tested with avr-gcc
v14.2.0 from upstream and arm-none-eabi-gcc v14.2.1 from xpack.

Breaking changes:

1. **Protothreads and Resumables are removed!**

   They were announced as deprecated in 2024q4 and now all usage of them has
   been removed from modm's code base. The modules are still available in the
   source code, but nothing in modm uses them anymore. The modules will be
   deleted in the future. Please port your code to use fibers instead. Consult
   the `modm:processing:fiber` module docs for more information.

2. RTT IODevice has been re-implemented as a static template class:

   ```cpp
   Rtt rtt(0);
   modm::IODeviceObjectWrapper< Rtt, modm::IOBuffer::DiscardIfFull > rtt_device(rtt);
   // has been replaced with
   modm::IODeviceWrapper< Rtt<0>, modm::IOBuffer::DiscardIfFull > rtt_device;
   ```

3. The class `Qmc5883l` has been properly namespaced into `modm::Qmc5883l`.

4. The MCP2515 driver has been re-implemented to be compatible with fibers.
   The API has changed slightly. Please consult the module documentation for
   details.


Features:

- Support for blocking IODevice in fibers.
- Use of RTT for boards without serial connections.
- Fiberize all UART drivers to yield in blocking calls.
- Add option to automatically watermark fiber stacks.
- Add external triggers and offset for the STM32F3/G4/L4/H7 ADC driver.

Integrated Projects:

- Segger RTT added at v8.54.

Fixes:

- Use HSE as RTC clock source instead of LSI for boards when possible.

New device drivers:

- ADS868x ADC as [`modm:driver:ads868x`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors:

- Alex Evers ([@Tecnologic][]) 🎉
- Nick Fiege ([@kikass13][]) 🎉
- Niklas Hauser ([@salkinium][])
- Vivien Henry ([@lukh][])

PR [#1293][] -> [2025q3][].

<details>
<summary>Detailed changelog</summary>

#### 2025-09-27: Add external triggers and offsets to STM32 ADC driver

PR [#1275][] -> [9c6d656][].  
Tested in hardware by [@Tecnologic][] and [@chris-durand][].

#### 2025-09-08: Refactor MCP2515 driver

PR [#817][] -> [3db3bcd][].

#### 2025-09-07: Add ADS868x ADC driver

PR [#860][] -> [7b8f2cc][].

#### 2025-09-03: Add automatic fiber stack watermarking

PR [#1290][] -> [5f8a558][].  
Tested in hardware by [@salkinium][].

#### 2025-08-24: Remove all Protothread and Resumable code

PR [#1285][] -> [211f24e][].  
Tested in hardware by [@salkinium][].

#### 2025-08-17: Fiberize all UART drivers

PR [#1284][] -> [93c4805][].  
Tested in hardware by [@salkinium][].

#### 2025-08-15: Use HSE as RTC clock when possible

PR [#1282][] -> [aeee675][].  
Tested in hardware by [@salkinium][].

#### 2025-08-11: Integrate Segger RTT code

PR [#1281][] -> [89f387f][].  
Tested in hardware by [@salkinium][].

#### 2025-08-03: Implement blocking IODevice for fibers

It blocks until a newline character has been sent.

PR [#1279][] -> [7d9070d][].  
Tested in hardware by [@salkinium][].

</details>


## 2025-07-01: 2025q2 release

This release covers everything from 2025-04-01 and has been tested with avr-gcc
v14.2.0 from upstream and arm-none-eabi-gcc v14.2.1 from xpack.

Features:

- Support for GCC14.
- Support for 48 more STM32 devices.

Integrated Projects:

- ETL upgraded from v20.39.4 to v20.40.0.
- FatFS upgraded from v0.15a to v0.15a_p1.
- JSON upgraded from v3.11.3 to v3.12.0.
- LVGL upgraded from v9.2.0 to v9.2.2.
- NanoPB upgraded from v0.4.9 to v0.4.9.1.
- STM32C0 headers upgraded from v1.2.0 to v1.3.0.
- STM32G4 headers upgraded from v1.2.4 to v1.2.5.
- STM32H5 headers upgraded from v1.3.0 to v1.4.0.
- STM32H7 headers upgraded from v1.10.4 to v1.10.6.
- STM32L0 headers upgraded from v1.9.3 to v1.9.4.
- STM32L1 headers upgraded from v2.3.3 to v2.3.4.
- STM32U0 headers upgraded from v1.1.0 to v1.2.0.
- STM32U5 headers upgraded from v1.4.0 to v1.4.1.
- TinyUSB upgraded from v0.17.0 to v0.18.0.

Fixes:

- DW3110 initialization on fast CPUs.
- Support for STM32F723 HS USB PHY.
- Only disable previously enabled caches on Cortex-M7.

New development boards:

- DISCO-F723IE as [`modm:board:disco-f723ie`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors:

- Michael Jossen ([@Javask][])
- Niklas Hauser ([@salkinium][])

PR [#1274][] -> [2025q2][].

<details>
<summary>Detailed changelog</summary>

#### 2025-05-17: Add DISCO-F723IE board

Adds support for internal HS USB PHY on STM32.

PR [#1264][] -> [4fdd2a1][].  
Tested in hardware by [@salkinium][].

</details>


## 2025-04-01: 2025q1 release

This release covers everything from 2025-01-01 and has been tested with avr-gcc
v13.2.0 from upstream and arm-none-eabi-gcc v13.2.1 from xpack.

Features:

- Add missing HSI48-related functionality for some STM32.
- Enable Cortex-M7 I/D-Cache via lbuild.
- Speed up startup copying and zeroing of data sections.

Fixes:

- Fix wrong CMake program target `*.elf` path.

Known bugs:

- STM32F723 is missing support to use built-in USB HS PHY. See [#1171][].
- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Joshua ([@JeyRunner][]) 🎉
- Niklas Hauser ([@salkinium][])
- dokee ([@dokee39][]) 🎉

PR [#1260][] -> [2025q1][].

<details>
<summary>Detailed changelog</summary>

#### 2025-01-29: Enable Cortex-M7 I/D-Cache via lbuild

PR [#1255][] -> [13e35ea][].  
Tested in hardware by [@salkinium][].

#### 2025-01-05: STM32: Add missing HSI48-related functionality

Added for STM32G0/G4/L0/H7/H5/U0

PR [#1252][] -> [e39bca4][].

</details>


## 2025-01-01: 2024q4 release

This release covers everything from 2024-10-01 and has been tested with avr-gcc
v13.2.0 from Upstream and arm-none-eabi-gcc v13.2.1 from xpack.

Breaking changes:

**Protothreads and Resumables are deprecated! Please use Fibers instead!**
Note that you can disable the deprecation by resetting the option
`modm:processing:protothread:use_fiber` to `false`, however, you will be limited
to using GCC12 as GCC13 and newer does not compile our implementation anymore.

A shim is provided to allow the use of Protothreads and Resumables with Fibers
without any significant modification of the existing code. However you must
replace the main loop calling all protothreads with the fiber scheduler:

```cpp
int main()
{
    /*
    while(true)
    {
        protothread1.update();
        protothread2.update();
    }
    */
    modm::fiber::Scheduler::run();
    return 0;
}
```

The `modm:processing:protothread` and `modm:processing:resumable` modules will
be removed by the end of 2025. Please port your code to use fibers instead.
Consult the `modm:processing:fiber` module docs for more information.

Features:

- Add efficient stack overflow check in fiber yield function.
- Enable D-Cache for Cortex-M7 if DMA is not used.
- Support for GCC13 which was blocked on deprecating Resumables and Protothreads.
- Add RTC driver for STM32.
- Enable low speed clock input on all STM32 boards.

Integrated Projects:

- CMSIS-Core upgraded to v6.1.0.
- CMSIS-DSP upgraded to v1.16.2.
- STM32L4 headers upgraded to v1.7.4.
- STM32F1 headers upgraded to v4.3.5.
- LVGL upgraded to v9.2.0.
- TinyUSB upgraded to v0.17.
- printf upgraded to v6.2.0.
- ETL upgraded to v20.39.4.
- nanopb upgraded to v0.4.9.

Fixes:

- Make AMNB usable in Fibers.
- Reset AVRs on abandonment.
- Prevent RX FIFO overflow in STM32 SPI master.
- Fix `Timeout::wait()` implementation not waiting.
- Fix IWDG prescaler computation on STM32.
- Support Python 3.13 in modm_tools.

New device drivers:

- DW3310 Ultra-Wide Band driver as [`modm:driver:dw3110`][].

New development boards:

- WeAct Studio STM32C011F6 as [`modm:board:weact-c011f6`][].

Known bugs:

- STM32F723 is missing support to use built-in USB HS PHY. See [#1171][].
- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Andrey Kunitsyn ([@andryblack][])
- Christopher Durand ([@chris-durand][])
- Elias H. 🎉
- Frank Altheim ([@frnktank][]) 🎉
- Jan-Gerd Meß ([@jgmess-dlr][]) 🎉
- Kaelin Laundry ([@WasabiFan][])
- Michael Jossen ([@Javask][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Rasmus Kleist ([@rasmuskleist][])
- Vishwanath Martur ([@vishwamartur][]) 🎉

PR [#1248][] -> [2024q4][].

<details>
<summary>Detailed changelog</summary>

#### 2025-01-01: Add WeAct Studio STM32C011F6 board

PR [#1249][] -> [7ba2fbb][].  
Tested in hardware by [@salkinium][].

#### 2024-12-30: Add RTC peripheral driver for STM32

PR [#1242][] -> [f402893][].  
Tested in hardware by [@salkinium][].

#### 2024-12-01: Deprecate Protothreads and Resumable Functions

PR [#1232][] -> [e92dc1d][].  
Tested in hardware by [@salkinium][].

#### 2024-11-10: Add stack overflow check to fibers

Stack overflows lead to abandonment with the `fbr.stkof` assertion.

PR [#1219][] -> [ae74049][].  
Tested in hardware by [@salkinium][].

#### 2024-11-05: Add driver for DW3110

PR [#1210][] -> [e579250][].  
Tested in hardware by [@Javask][] and [@rleh][].

</details>


## 2024-10-01: 2024q3 release

This release covers everything from 2024-07-01 and has been tested with avr-gcc
v12.2.0 from Upstream and arm-none-eabi-gcc v12.2.1 from xpack.

Breaking changes:

- Deprecate `modm::allocator::Dynamic` in favor of `std::allocator`.
- STM32 FDCAN queue mode is switched from queue to FIFO mode.

Features:

- Add empty polyfill for fibers when module is not selected.
- Replace modm containers implementation with libstdc++.
- Add support for a custom allocator in the `modm:ui` module.
- Add IWDG driver for STM32H7.
- Add FDCAN driver for STM32H7.
- Support for STM32C0 devices.

Integrated Projects:

- ETL upgraded to v20.38.17.
- STM32F3 headers upgraded to v2.3.8.
- STM32F7 headers upgraded to v1.2.9.
- STM32F4 headers upgraded to v2.6.10.
- STM32G4 headers upgraded to v1.2.4.
- STM32C0 headers upgraded to v1.2.0.
- STM32U0 headers added at v1.1.0.

Fixes:

- Fix `modm::GraphicDisplay::clearPixel()` implementation.
- Fix wrong ADC channel selection on STM32C0/G0/F0.
- Fix fiber poll timeout when yield takes too long.
- Fix infinite loop in fiber poll when duration is 0.
- Ensure fiber poll minimum duration is 1µs/1ms.
- Add missing device definitions to CMSIS-DSP headers.
- Fix zero initialization of FDCAN message RAM leading to wrong CAN filters.

New development boards:

- NUCLEO-C031C6 as [`modm:board:nucleo-c031c6`][].

Known bugs:

- STM32F723 is missing support to use built-in USB HS PHY. See [#1171][].
- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- Compiling Protothreads and Resumable Functions is broken on GCC13. See [#1012][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Caleb Chalmers ([@calebchalmers][]) 🎉
- Christopher Durand ([@chris-durand][])
- Jörg Ebeling ([@Apehaenger][]) 🎉
- Kaelin Laundry ([@WasabiFan][])
- Marco Miralles ([@minco3][]) 🎉
- Matthew Arnold ([@MatthewMArnold][]) 🎉
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])

PR [#1209][] -> [2024q3][].

<details>
<summary>Detailed changelog</summary>

#### 2024-09-26: Add support for STM32C0

PR [#1188][] -> [a7cfe65][].  
Tested in hardware by [@Apehaenger][] and [@salkinium][].

#### 2024-09-25: Add FDCAN driver for STM32H7

Queue Mode will send CAN frames in priority order according to their
arbitration ID. This is inconsistent with modm's software-managed queue
which is a strict FIFO. To make the behavior of the driver consistent
with an end-to-end FIFO order, we disable Queue Mode by default.

There is a new lbuild option, `tx_hw_queue_mode`, which allows the user
to opt back into the old behavior if desired. This is mostly intended
for if they also set `buffer.tx` to zero and optionally increase
`message_ram.tx_fifo_elements`.

PR [#1206][] -> [3614dc0][].  
Tested in hardware by [@WasabiFan][] and [@chris-durand][].

#### 2024-08-22: Add IWDG driver for STM32H7

PR [#1204][] -> [5ae26dd][].  
Tested in hardware by [@salkinium][].

#### 2024-08-13: Fix fiber poll functions

PR [#1196][] -> [1319de9][].  
Tested in hardware by [@salkinium][].

#### 2024-08-08: Add custom allocator to `modm:ui` module

Add support for custom allocators to all related classes.

PR [#1184][] -> [31bbf48][].  
Tested by [@MatthewMArnold][].

#### 2024-07-21: Replace modm containers with libstdc++

Backwards compatible wrapping of standard containers:

- `modm::Pair` -> `std::pair`.
- `modm::DynamicArray` -> `std::vector`.
- `modm::DoublyLinkedList` -> `std::list`.
- `modm::LinkedList` -> `std::list`.

PR [#1195][] -> [5fcd015][].  
Tested by [@chris-durand][].

#### 2024-07-07: Fiber polyfill

Empty implementations for `modm::this_fiber::yield()` and
`modm::this_fiber::get_id()`.

PR [#1172][] -> [6a6802a][].  
Tested in hardware by [@salkinium][].

</details>


## 2024-07-01: 2024q2 release

This release covers everything from 2024-04-01 and has been tested with avr-gcc
v12.2.0 from Upstream and arm-none-eabi-gcc v12.2.1 from xpack.

Breaking changes:

- The STM32 UART peripheral moves the buffer configuration from lbuild to C++.
- Renames `modm::fiber::yield()` to `modm::this_fiber::yield()`.
- Renames `modm::fiber::sleep()` to `modm::this_fiber::sleep_for()`.

Features:

- Added `:platform:cortex-m:linkerscript.flash_reserved` option to reserve space
  at the end of FLASH.
- Add DMA capabilities to STM32F0/G0 ADC.
- Implement full atomics interface for AVR and STM32.
- Implement C++ concurrency interface for fibers.
- Add fiber stack overflow detection on ARMv8-M.

Integrated Projects:

- nlohmann/json added at v3.11.3.

Fixes:

- Communicate `:platform:cortex-m:linkerscript.flash_offset` to dfu-util tool.
- Fix flash section erasing on STM32G4.
- Fix static initialization guard implementation.

New device drivers:

- AS5600 absolute encoder driver as [`modm:driver:as5600`][].

Known bugs:

- STM32F723 is missing support to use built-in USB HS PHY. See [#1171][].
- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- Compiling Protothreads and Resumable Functions is broken on GCC13. See [#1012][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Akos Becsey ([@becseya][]) 🎉
- Christopher Durand ([@chris-durand][])
- Daniel Waldhäusl
- Dima Barsky ([@kapacuk][])
- Hannes Ellinger ([@el-han][]) 🎉
- Henrik Hose ([@hshose][])
- Niklas Hauser ([@salkinium][])
- Thomas Sommer ([@TomSaw][])

PR [#1175][] -> [2024q2][].

<details>
<summary>Detailed changelog</summary>

#### 2024-06-24: Move buffer configuration from lbuild to C++ for STM32

The buffer configuration is now implemented in C++.
Please replace any `modm::platform::U(s)artN` type with:

```cpp
using namespace modm::platform;
// Using only hardware buffers for Tx and Rx (both 1 symbol)
using UartN = BufferedUart<U(s)artHalN>;
// using only TX software buffer
using UartN = BufferedUart<U(s)artHalN, UartTxBuffer<512>>;
// using only RX software buffer
using UartN = BufferedUart<U(s)artHalN, UartRxBuffer<256>>;
// using both TX and RX software buffers
using UartN = BufferedUart<U(s)artHalN, UartTxBuffer<512>, UartRxBuffer<256>>;
```

PR [#1156][] -> [cf7769b][].  
Tested in hardware by [@kapacuk][] and [@salkinium][].

#### 2024-06-17: Add AS5600 absolute encoder driver

PR [#1166][] -> [55c88ba][].  
Tested in hardware by [@tomsaw][].

#### 2024-06-16: Add fiber stack overflow detection on ARMv8-M

PR [#1168][] -> [6be3199][].  
Tested in hardware by [@salkinium][].

#### 2024-05-20: Implement concurrency interface for fibers

PR [#1026][] -> [39a9f4d][].  
Tested in hardware by [@salkinium][].

#### 2024-05-20: Implement all atomics for AVR and STM32

PR [#1164][] -> [8a924f9][].  
Tested in hardware by [@salkinium][].

#### 2024-05-19: Add DMA capabilities to STM32F0/G0 ADC

PR [#1136][] -> [901a3dc][].  
Tested in hardware by [@victorandrehc][].

#### 2024-05-19: Fix STM32G4 flash erase

PR [#1146][] -> [71becdc][].  
Tested in hardware by [@hshose][].

</details>


## 2024-04-01: 2024q1 release

This release covers everything from 2024-01-01 and has been tested with avr-gcc
v12.2.0 from Upstream and arm-none-eabi-gcc v12.2.1 from xpack.

Breaking changes:

- TinyUSB v0.16 implements a DFU class in addition to a DFU *runtime* class.
  Therefore the `modm:tinyusb:config:device.dfu` option was renamed to
  `device.dfu_rt` to align with the TinyUSB naming.
- TinyUSB v0.16 improves support for using two USB ports at the same time. A
  differnt port can now be chosen for device and host classes. In addition, the
  HS peripheral may be operated in FS mode, therefore the `modm:tinyusb:speed`
  option was renamed to `modm:tinyusb:max-speed` since it now has a different
  meaning.
- Remove the separate `hosted-rpi` Raspberry Pi target in favor of plain
  `hosted-linux`. Its GPIO implementation based on wiringPi is removed.

Features:

- Add USB High-Speed support to all development boards with ULPI interface.
- Catch accidental use of Newlib's printf implementation.
- Fibers are now implemented for ARM64, albeit only on Linux and macOS.
- Add BDMA driver for STM32H7.
- DMA support for ADC driver on STM32F3 and STM32G4.
- Support for ADC conversion sequences on STM32F3 and STM32G4.
- Add Prescaler+Counter constexpr algorithm and use it in `Iwdg::initialize()`.
- Add PWM modes, break input and comparator to Timer driver on STM32.
- CMake generator now works with multiple lbuild repositories.
- Allow setting I2C interrupt priority for STM32 and SAMx7x.

Integrated Projects:

- TinyUSB upgraded to v0.16.0.
- STM32G0 headers upgraded to v1.4.4.
- STM32G4 headers upgraded to v1.2.3.
- STM32H5 headers upgraded to v1.2.0.
- STM32H7 headers upgraded to v1.10.4.
- STM32L5 headers upgraded to v1.0.6.
- STM32U5 headers upgraded to v1.4.0.
- STM32WB headers upgraded to v1.12.1.

Fixes:

- Fix `Rcc::enable()` for STM32H7 comparator.
- Fix Timer 23 and 24 counter size on STM32H7.
- Fix ADC asynchronous clock on STM32H7.
- Fix DMA enable on STM32G0.
- Fix reconfiguring DMAMUX requests.
- Fix ADC sampling time configuration on STM32F3.
- Separate ULPI clock from USB clock on STM32 to allow using OTGHS in FS mode.
- Stack alignment underneath promise in fiber tasks.
- Move `Iwdg` driver to `modm::platform::Iwdg` namespace.
- Fix flash page size for large F103, F105 and F107 devices.

New development boards:

- DISCO-F401VC as [`modm:disco-f401vc`][].
- NUCLEO-G070RB as [`modm:nucleo-g070rb`][].
- DISCO-F411VE as [`modm:disco-f411ve`][].

New device drivers:

- AS5047 absolute encoder driver as [`modm:driver:as5047`][].

Known bugs:

- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- Compiling Protothreads and Resumable Functions is broken on GCC13. See [#1012][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Carl Treudler ([@cajt][])
- Christopher Durand ([@chris-durand][])
- Daniel Waldhäusl
- Dima Barsky ([@kapacuk][]) 🎉
- Henrik Hose ([@hshose][])
- Michael Jossen ([@Javask][]) 🎉
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Thomas Sommer ([@TomSaw][])
- Victor Costa ([@victorandrehc][])

PR [#1153][] -> [2024q1][].

<details>
<summary>Detailed changelog</summary>

#### 2024-03-15: Allow I2C interrupt priority to be set

PR [#1143][] -> [734de07][] and PR [#1148][] -> [e1d8a17][].  

#### 2024-03-09: Adapt CMake generator to multiple lbuild repositories

PR [#1140][] -> [1a89fbe][].  
Tested in hardware by [@Javask][].

#### 2024-03-08: Extend Timer features for STM32G0

PR [#1134][] -> [a371df6][].  
Tested in hardware by [@victorandrehc][].

#### 2024-03-08: Add AS5047 absolute encoder driver

PR [#1138][] -> [dbfd93b][].  
Tested in hardware by [@hshose][].

#### 2024-03-06: Add DISCO-F411VE board support

PR [#1135][] -> [009bb06][].  
Tested in hardware by [@tomsaw][].

#### 2024-02-06: Use Prescaler+Counter algorithm for `Iwdg::initialize()`

PR [#1127][] -> [23036e3][].  
Tested in hardware by [@salkinium][].

#### 2024-02-05: Add DMA and conversion sequence support to STM32F3/G4 ADC

PR [#1126][] -> [fe4cbc5][].  
Tested in hardware by [@chris-durand][].

#### 2024-02-02: Add NUCLEO-G070RB board support

PR [#1125][] -> [6de70ba][].  
Tested in hardware by [@chris-durand][].

#### 2024-02-01: Add BDMA driver for STM32H7

PR [#1115][] -> [2e40ab4][].  
Tested in hardware by [@chris-durand][].

#### 2024-01-21: Implement Fibers for ARM64

New targets with `-arm64` suffix, `-x86_64` is implicit for backwards
compatibility:

- `hosted-linux-arm64`
- `hosted-darwin-arm64`

Removed `hosted-rpi` target, as wiringPi is deprecated and thus the target lost
its only peripheral.

PR [#1113][] -> [623a13b][].  
Tested in hardware by [@salkinium][] (Apple Silicon M2) and [@rleh][] (Raspberry Pi).

#### 2024-01-14: Catch Newlib's printf usage

This previously lead to cryptic linking failures due to a missing heap
implementation. Now any use of `printf` without including the `modm:printf`
module will lead to a linking failure with a proper error description.

PR [#1120][] -> [7318c28][].  
Tested by [@salkinium][].

#### 2024-01-05: Upgrade TinyUSB to v0.16.0

PR [#1116][] -> [1f210c1][].  
Tested in hardware by [@salkinium][] with **high** impact on TinyUSB configuration.

#### 2024-01-05: Add DISCO-F401VC board support

PR [#1117][] -> [2381c61][].  
Tested in hardware by [@cajt][].

#### 2024-01-04: Miscellaneous fixes for STM32H7 and STM32G0

PR [#1114][] -> [8bcbe25][].  
Tested in hardware by [@chris-durand][].

</details>


## 2024-01-01: 2023q4 release

This release covers everything from 2023-10-01 and has been tested with avr-gcc
v12.2.0 from Upstream and arm-none-eabi-gcc v12.2.1 from xpack.

Features:

- STM32H7 SPI driver with DMA support.

Integrated Projects:

- ETL upgraded to v20.38.10.
- LVGL upgraded to v8.3.11.
- Nanopb upgraded to v0.4.8.
- STM32G0 headers upgraded to v1.4.3.
- STM32F4 headers upgraded to v2.6.9.
- STM32U5 headers upgraded to v1.3.1.

Fixes:

- Fix SPI clocks on Nucleo-H723ZG boards.
- Do not require protothreads to use SPI with fibers.
- Place main stack in DMA-able SRAM on STM32H7.

New device drivers:

- BMI088 IMU driver as [`modm:driver:bmi088`][].

Known bugs:

- Fibers are not implemented for ARM64 targets. See [#1111][].
- OpenOCD cannot enable SWO on STM32H7 targets. See [#1079][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Christopher Durand ([@chris-durand][])
- Jens Böckmann ([@jensboe][]) 🎉
- Niklas Hauser ([@salkinium][])
- Sergey Pluzhnikov ([@ser-plu][])

PR [#1112][] -> [2023q4][].

<details>
<summary>Detailed changelog</summary>

#### 2023-10-04: Add STM32H7 SPI driver with DMA support

PR [#1052][] -> [53796b0][].  
Tested in hardware by [@chris-durand][].

#### 2023-10-05: Add BMI088 driver

PR [#1052][] -> [a771042][].  
Tested in hardware by [@chris-durand][].

</details>


## 2023-10-01: 2023q3 release

This release covers everything from 2023-07-01 and has been tested with avr-gcc
v12.2.0 from Upstream and arm-none-eabi-gcc v12.2.1 from xpack.

Features:

- STM32G0 FD-CAN driver.
- Redirect printf to logger in BSPs that support it.

Integrated Projects:

- CMSIS-DSP upgraded to v1.15.0.
- ETL upgraded to v20.38.2.
- LVGL upgraded to v8.3.10.
- STM32C0 headers upgraded to v1.1.0.
- STM32H5 headers upgraded to v1.1.0.
- STM32L4 headers upgraded to v1.7.3.
- STM32U5 headers upgraded to v1.3.0.

Fixes:

- Place `.data` section in DMA-able memory on STM32H7.
- Correct identification register indices for HMC58x3 drivers.
- Fix spurious EXTI interrupt with shared IRQ.

New device drivers:

- IIM-42652 IMU family driver as [`modm:driver:ixm42xxx`][].
- Stacked SPI Flash driver as [`modm:driver:block.device:spi.stack.flash`][].
- SX128x LoRa driver as [`modm:driver:sx128x`][].
- QMC5883L magnetometer driver as [`modm:driver:qmc5883l`][].

Known bugs:

- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Alexander Solovets ([@mbait][]) 🎉
- Christopher Durand ([@chris-durand][])
- Klaus Schnass ([@klsc-zeat][]) 🎉
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Rasmus Kleist ([@rasmuskleist][])

PR [#1088][] -> [2023q3][].

<details>
<summary>Detailed changelog</summary>

#### 2023-09-11: Add QMC5883L magnetometer driver

PR [#1063][] -> [7f30961][].  
Tested in hardware by [@mbait][].

#### 2023-09-02: Fix EXTI interrupts

PR [#1066][] -> [c9e5227][].  
Tested in hardware by [@chris-durand][].

#### 2023-08-15: Add SX128x LoRa driver

PR [#1050][] -> [517bd84][].  
Tested in hardware by [@rasmuskleist][].

#### 2023-08-13: Add Stacked SPI Flash driver

PR [#1054][] -> [ba23833][].  
Tested in hardware by [@rasmuskleist][].

#### 2023-07-27: Add ADC driver for STM32H7

Also adds support for injected conversions.

PR [#1049][] -> [4d69227][].  
Tested in hardware by [@chris-durand][].

#### 2023-07-26: Fix ADC driver for STM32G0

PR [#1053][] -> [5d03d53][].  
Tested in hardware by [@chris-durand][].

#### 2023-07-21: Add CAN driver for STM32G0

PR [#1051][] -> [a05cc62][].  
Tested in hardware by [@klsc-zeat][].

#### 2023-07-19: Add IIM-42652 IMU driver

PR [#1040][] -> [8012d82][].  
Tested in hardware by [@rasmuskleist][].

#### 2023-07-10: Place `.data` section into D1_SRAM on STM32H7

PR [#1048][] -> [027811f][].  
Tested in hardware by [@chris-durand][].

</details>


## 2023-07-01: 2023q2 release

This release covers everything from 2023-04-05 and has been tested with avr-gcc
v12.2.0 from Upstream and arm-none-eabi-gcc v12.2.1 from xpack.

Breaking changes:

- GCC12 requirement for C++23.
- `-fsingle-precision-constant` default compile flag has been removed.
- Removed deprecated `Timer::setPeriod(uint32_t)` in favor of`std::chrono` units.

Features:

- SAMx7x DAC, ADC, DMA, and CAN drivers.
- Enabled C++23 and C23.
- STM32 IWDG driver.
- Fibers are now backward compatible with protothreads and resumable functions.
- Support for STM32G0B/C devices with shared interrupts.

Integrated Projects:

- LVGL upgraded to v8.3.7.
- Pico-SDK upgraded to v1.5.1.
- STM32F1 headers upgraded to v4.3.4.
- STM32F2 headers upgraded to v2.2.6.
- STM32L1 headers upgraded to v2.3.3.
- CMSIS-DSP upgraded to v1.14.4.
- SAMx7x upgraded to v3.0.
- TinyUSB upgraded to v0.15.0.

Fixes:

- Moving average type selection.
- SysTick clock access from both cores on RP2040.
- FDCAN driver on STM32 tx message queue.
- STM32 I2C NACK flag is acknowledged for instances >1.
- Fix arithmetic overflow in `Timer::setPeriod` on STM32.
- Validate calculated CRC on MS5611 driver.

New development boards:

- Adafruit Feather-M4 as [`modm:feather-m4`][].

New device drivers:

- MAX31865 temperature sensor as [`modm:driver:max31865`][].
- Internal cycle counter as [`modm:driver:cycle_counter`][].
- MCP3008 ADC driver as [`modm:driver:mcp3008`][].

Known bugs:

- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Christopher Durand ([@chris-durand][])
- Daniel Waldhäusl 🎉
- Henrik Hose ([@hshose][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Rasmus Kleist ([@rasmuskleist][])
- Sascha Schade ([@strongly-typed][])
- Sergey Pluzhnikov ([@ser-plu][])
- Thomas Rush ([@tarush53][])
- Victor Costa ([@victorandrehc][])
- Vivien Henry ([@lukh][])

PR [#1044][] -> [2023q2][].

<details>
<summary>Detailed changelog</summary>

#### 2023-06-20: Extend support for ELF2UF2 tool to STM32 and SAM

PR [#1038][] -> [b05df3e][].  
Tested in hardware by [@tarush53][].

#### 2023-06-09: Remove `-fsingle-precision-constant` compile flag

PR [#1037][] -> [2384756][] with medium-impact in floating point variables.  
Tested in hardware by [@salkinium][].

#### 2023-06-08: Add Adafruit Feather-M4 board support

PR [#1032][] -> [81b86be][].  
Tested in hardware by [@tarush53][].

#### 2023-06-07: Add support for STM32G0B/C devices

PR [#1036][] -> [768d749][].  
Tested in hardware by [@chris-durand][].

#### 2023-06-01: Add MCP3008 ADC driver

PR [#1028][] -> [eda224e][].  
Tested in hardware by [@chris-durand][].

#### 2023-05-19: Add complementary channels to TIM driver on STM32

PR [#1018][] -> [45ae68a][].  
Tested in hardware by [@ser-plu][].

#### 2023-05-15: Implement Protothreads/Resumables using Fibers

PR [#1001][] -> [45ae68a][].  
Tested in hardware by [@salkinium][].

#### 2023-05-13: Fix FDCAN transmission queue on STM32

PR [#1017][] -> [9d33843][].  
Tested in hardware by [@ser-plu][], [@chris-durand][], and [@rleh][].

#### 2023-05-09: Add MCAN driver for SAMx7x

PR [#955][] -> [bfafcd3][].  
Tested in hardware by [@rleh][].

#### 2023-05-05: Add IWDG driver for STM32

PR [#1009][] -> [d772940][].  
Tested in hardware by Daniel Waldhäusl.

#### 2023-05-03: Fix RP2040 multicore access to modm::Clock

PR [#1010][] -> [389a9c3][].  
Tested in hardware by [@salkinium][].

#### 2023-05-02: Add MAX31865 temperature sensor

PR [#993][] -> [65bbccf][].  
Tested in hardware by [@hshose][].

#### 2023-04-19: Add ADC driver for SAMx7x

PR [#998][] -> [c7c4c57][].  
Tested in hardware by [@chris-durand][].

#### 2023-04-12: Add DAC and DMA driver for SAMx7x

PR [#987][] -> [94580b4][].  
Tested in hardware by [@chris-durand][].

#### 2023-04-08: Fix STM32 SPI configuration while running

PR [#994][] -> [972b74b][].  
Tested in hardware by [@chris-durand][].

</details>


## 2023-04-06: 2023q1 release

This release covers everything from 2023-01-01 and has been tested with avr-gcc
v12.2.0 from Upstream and arm-none-eabi-gcc 12.2.rel1 from Arm.


Breaking changes:

- SAMV71 Xplained Ultra button polarity.

Features:

- External main clock on SAMx7x.
- SAMx7x SPI driver.
- SAM GpioInverted.
- CANFD large frame support.
- SAM SoftwareGpioPort.
- SAMx7x Timer/counter driver.
- SAMx7x PWM generator driver.
- GCC 12.
- Ability to coredump from GDB directly.
- JLink support.
- Support for STM32U5 devices.
- Repetition Counter on STM32 Advanced Control Timers.
- ADC scan mode, DMA mode and external trigger for STM32F1/F2/F37/F4/F7/L1.
- SAMx7x I2C driver.

Integrated Projects:

- ETL upgraded to v20.35.14.

Fixes:

- Multiple fixes for I²C NACK handling on STM32.
- On Nucleo-F103RB GpioB4 is now usable.
- Systick frequency on SAMx7x.
- Fix static member variable initialization.

New development boards:

- Nucleo-U575ZI-Q as [`modm:nucleo-u575zi-q`][].
- SAME70 Xplained as [`modm:board:same70-xplained`][].

New device drivers:

- LSM6DSO imu as [`modm:driver:lsm6dso`][].
- MS5837 pressure/temperature sensor as [`modm:driver:ms5837`][].
- AT24MAC402 I2C Eeprom as [`modm:driver:at24mac402`][].

Known bugs:

- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Christopher Durand ([@chris-durand][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Victor Costa ([@victorandrehc][]) 🎉
- Sascha Schade ([@strongly-typed][])
- Vivien Henry ([@lukh][])
- Luiz Gili ([@lgili][]) 🎉
- Mattis Kieffer ([@mat-kie][]) 🎉
- Rasmus Kleist ([@rasmuskleist][])
- Sebastian Birke ([@se-bi][])

PR [#995][] -> [2023q1][].

<details>
<summary>Detailed changelog</summary>

#### 2023-04-08: Fix static member variable initialization

Fixes `__cxa_guard_acquire` to construct a static member variable only once!

PR [#995][] -> 2023q1.  
Tested in hardware by [@salkinium][].

#### 2023-04-06: Add SAMx7x I2C driver

Including an unittest and examples.

PR [#954][] -> [d1938eb][].  
Tested in hardware by [@chris-durand][].

#### 2023-04-06: Add AT24MAC402 I2C EEPROM driver

This also adds generic support for I2C eeproms with 8 bit addressing.

PR [#954][] -> [d1938eb][].  
Tested in hardware by [@chris-durand][].

#### 2023-04-01: Add ADC DMA mode and external trigger for STM32F1/F2/F37/F4/F7/L1

PR [#982][] -> [04ed0a5][].  
Tested in hardware by [@victorandrehc][].

#### 2023-03-27: Fix systick frequency on SAMx7x

PR [#986][] -> [589aea7][].  
Tested in hardware by [@chris-durand][].

#### 2023-03-19: Add support for Repetition Counter on STM32 Advanced Control Timers

PR [#981][] -> [740fd51][].  
Tested in hardware by [@victorandrehc][].

#### 2023-03-14: Add BSP for SAM E70 Xplained with multiple examples

PR [#969][] -> [a38feca][].  
Tested in hardware by [@lgili][].

#### 2023-03-14: Separate the rx handling part of the XPCC dispatcher

PR [#970][] -> [2273bae][].  
Tested in hardware by [@se-bi][].

#### 2023-03-13: Add STM32U5 support

Support for all devices of the new STM32U5 family with Cortex-M33 core.
UART and RCC platform drivers are adapted and a BSP for the Nucleo-U575ZI-Q
is also included.

PR [#843][] -> [8a3a20b][].  
Tested in hardware by [@rleh][].

#### 2023-03-13: Add ADC scan mode supprot for STM32F1/F2/F37/F4/F7/L1

PR [#976][] -> [08cd479][].  
Tested in hardware by [@victorandrehc][].

#### 2023-03-06: Refactor tooling and add JLink support

- Refactor modm_tools module and debug tooling
- Add JLink debug probe support
- Add ITM and RTT on NUCLEO-64 board

PR [#965][] -> [241b0d1][].  
Tested in hardware by [@salkinium][].

#### 2023-03-06: Enable GpioB4 on Nucleo-F103RB

PR [#967][] -> [416ced6][].  
Tested in hardware by [@strongly-typed][].

#### 2023-02-28: Always inline DMA IRQ handler to reduce IRQ latency on STM32

PR [#964][] -> [d982a85][].  
Tested in hardware by [@strongly-typed][].

#### 2023-02-20: Add ability to coredump from GDB directly

PR [#961][] -> [eb2748e][].  
Tested in hardware by [@salkinium][].

#### 2023-02-18: GCC 12 update

- Adapt code and build system to GCC12
- Split AVR Mega Pro unittests into three
- Fix function call in ADC examples

PR [#940][] -> [923f9c1][].  
Tested in hardware by [@salkinium][].

#### 2023-02-15: Add Nucleo-H723ZG OpenOCD config

PR [#960][] -> [3cee015][].  
Tested in hardware by [@mat-kie][] and [@rleh][].

#### 2023-02-07: Add support for PWM generator on SAMx7x

PR [#957][] -> [190bc78][].  
Tested in hardware by [@chris-durand][].

#### 2023-02-06: Add support for timer/counter on SAMx7x

PR [#956][] -> [95713ee][].  
Tested in hardware by [@chris-durand][].

#### 2023-02-05: Add MS5837 pressure/temperature sensor driver

PR [#942][] -> [8179e6b][].  
Tested in hardware by [@lukh][].

#### 2023-02-04: Add support for SoftwareGpioPort on SAM

Also adds support for inverted pins in GpioSet.

PR [#952][] -> [afdb5ba][].  
Tested in hardware by [@chris-durand][].

#### 2023-02-04: Add CANFD large frame support

PR [#882][] -> [e4b1a4a][].  
Tested in hardware by [@rasmuskleist][] / [@twast92][].

#### 2023-02-04: Multiple fixes for I²C on STM32

- Fix stm32-extended I2C driver NACK handling
- Start next I2C transaction also when previous failed with NACK
- Do not set invalid I2C_CR1_NOSTRETCH bit in master mode

PR [#947][] -> [ba61a34][] and PR [#951][] -> [c347f00][].  
Tested in hardware by [@chris-durand][].

#### 2023-02-01: Add ST LSM6DSO imu driver

PR [#950][] -> [13ea578][].  
Tested in hardware by [@rleh][].

#### 2023-01-16: Add PLL disable function on STM32

PR [#944][] -> [0f0505f][].  
Tested in hardware by [@chris-durand][].

#### 2023-01-12: Add support for GpioInverted on SAM

PR [#941][] -> [4f50d00][].  
Tested in hardware by [@chris-durand][].

#### 2023-01-12: Add SPI support for SAMx7x

PR [#938][] -> [c93dd2c][].  
Tested in hardware by [@chris-durand][].

#### 2023-01-03: Add external main clock support on SAMx7x

PR [#939][] -> [0259ad2][].  
Tested in hardware by [@chris-durand][].

</details>


## 2023-01-01: 2022q4 release

This release covers everything from 2022-10-01 and has been tested with avr-gcc
v10.2.0 from Upstream and arm-none-eabi-gcc 10.3-2022.07 from Arm.

Breaking changes:

- None.

Features:

- Basic ADC support for SAMx7x devices.

Integrated Projects:

- printf upgraded to v6.1.0.
- CMSIS-DSP upgraded to v1.14.2.
- TinyUSB upgraded to v0.14.0.
- FreeRTOS upgraded to 202212.
- FatFS upgraded to v0.15.
- LVGL upgraded to v8.3.4.
- NanoPB upgraded to v0.4.7.
- ETL upgraded to v20.35.6.
- STM32L5 headers upgraded to v1.12.0.
- STM32H7 headers upgraded to v1.10.3.

Fixes:

- STM32G4 ADC channel mapping.
- Initialize frame buffer memory in MonochromeGraphicDisplay.
- Only configure BDTR register for timers with complementary PWM.
- Fix SAMx7x b-variant USART defines.

New development boards:

- None.

New device drivers:

- None.

Known bugs:

- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Christopher Durand ([@chris-durand][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Sergey Pluzhnikov ([@ser-plu][]) 🎉

PR [#937][] -> [2022q4][].

<details>
<summary>Detailed changelog</summary>

#### 2022-12-04: Add basic SAMx7x ADC driver

PR [#935][] -> [7330500][].  
Tested in hardware by [@chris-durand][].

</details>


## 2022-10-01: 2022q3 release

This release covers everything from 2022-07-01 and has been tested with avr-gcc
v10.2.0 from Upstream and arm-none-eabi-gcc 10.3-2022.07 from Arm.

Breaking changes:

- `Uart` peripheral renamed to `Usart` on SAMG5 devices for consistency.
- `GCLK` peripheral has been refactored for all SAM devices.

Features:

- RP2040 external flash size option.
- RP2040 ADC driver.
- Resolution configuration for DS18B20 driver.
- Use GPIO signal to configure STM32 Timers.
- Support for SAMx5x and SAMx7x devices.

Integrated Projects:

- printf upgraded to v6.0.0.
- LVGL upgraded to v8.3.2.
- ETL upgraded to v20.34.0.
- Pico-SDK upgraded to v1.4.0.
- STM32G0 headers upgraded to v1.4.2.
- STM32F7 headers upgraded to v1.2.8.

Fixes:

- SpiMaster compilation with GCC11.
- Using RTT with multiple channels.
- Relocation of lbuild outpath in `modm:build:make` module.
- Deadlock RP2040 DMA driver due to counter overflow.
- Fix compilation of moving average for floating-point type.
- SAMD `setInput(InputType)` does not always reset to floating anymore.

New development boards:

- Feather-RP2040 as [`modm:board:feather-rp2040`][].
- ThingPlus-RP2040 as [`modm:board:thingplus-rp2040`][].
- SAMV71 Xplained Ultra as [`modm:board:samv71-xplained-ultra`][].
- SAME54 Xplained Pro as [`modm:board:same54-xplained-pro`][].
- SAMD21 Xplained Pro as [`modm:board:samd21-xplained-pro`][].

New device drivers:

- ADS7828 ADC as [`modm:driver:ads7828`][].
- MCP9902/3/4 temperature sensor as [`modm:driver:mcp990x`][].
- ST7789 display driver as [`modm:driver:st7789`][].

Known bugs:

- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Artiom ([@Artiom9][]) 🎉
- Christopher Durand ([@chris-durand][])
- Jonas Kazem Andersen ([@JKazem][])
- Lucas Mösch ([@lmoesch][])
- Niklas Hauser ([@salkinium][])
- Nikolay Semenov ([@cocasema][])
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Steven Macías ([@StevenMacias][])

PR [#917][] -> [2022q3][].

<details>
<summary>Detailed changelog</summary>

#### 2022-09-30: Add SAMx5x/x7x device support

Also adds SAMV71 Xplained Ultra and SAME54 Xplained Pro board support packages
and examples. For consistency with other SAM devices, the SAMG `Uart` peripheral
has been renamed to `Usart` in a breaking change. The `GCLK` peripheral has been
refactored for consistency across and to remove hard-coded design choices.

PR [#827][] -> [8230fef][].  
Tested in hardware by [@chris-durand][] with **high impact** on SAM devices.

#### 2022-08-23: Add ST7789 display driver

PR [#902][] -> [516b2b3][].  
Tested in hardware by [@cocasema][].

#### 2022-08-18: Add ThingPlus-RP2040 BSP

PR [#900][] -> [874c8d6][].  
Tested in hardware by [@cocasema][].

#### 2022-08-18: Add RP2040 ADC driver

PR [#899][] -> [490e868][].  
Tested in hardware by [@cocasema][].

#### 2022-08-17: Add Feather-RP2040 BSP

Also adds an option to set the flash size of the external flash chip.

PR [#898][] -> [cceb801][].  
Tested in hardware by [@cocasema][].

#### 2022-08-09: Add MCP9902/3/4 temperature sensor

PR [#894][] -> [0fd53a8][].  
Tested in hardware by [@chris-durand][].

#### 2022-07-23: Add Nanopb with SCons integration

PR [#657][] -> [6b5b4ce][].  
Tested in hardware by [@lmoesch][].

#### 2022-07-17: Add ADS7828 ADC driver

PR [#887][] -> [0cd2bc9][].  
Tested in hardware by [@JKazem][].

</details>


## 2022-07-01: 2022q2 release

This release covers everything from 2022-04-01 and has been tested with avr-gcc
v11.2.0 from upstream and arm-none-eabi-gcc 10.3-2021.10 from Arm.

Breaking changes:

- None.

Features:

- Custom OpenOCD binary path.
- IRQ handlers for RP2040.
- Expose transmission complete flag on STM32 UART.
- Half transfer handler for STM32 DMA.
- Timer `SlaveModeTrigger::Internal0`/`Internal3` for STM32F4.
- UI Button group refactoring.
- MovingAverage filter refactoring.
- Support for std::chrono in STM32 timer API.

Integrated Projects:

- ETL upgraded to v20.29.3.
- CrashCatcher updated to latest version.

Fixes:

- Fix STM32F7 linker script issue causing memory corruption on some devices.
- STM32H7 RCC clock output.
- CAN system clock frequencies for Nucleo-F446RE/Nucleo-F446ZE boards.
- Cortex-M ITM when `buffer.tx` option not set.
- `Rcc::disable()` on STM32 disabling unrelated clocks.
- Fix `GpioSampler` difference computation.
- Fix missing DMAable capability for DTCM RAM on STM32F7.

New development boards:

- Support for revision B-02 of the DISCO-F469NI development board as
  `modm:disco-f469ni:b-02`.

New device drivers:

- MAX31855 thermocouple-to-digital converter as `modm:driver:max31855`
- ADS101X ADC as `modm:driver:ads101x`
- MS5611 pressure sensor as `modm:driver:ms5611`

Known bugs:

- Cannot set breakpoints on specific lines in debug profile. See [#777][].
- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special thank you to our first timers 🎉:

- Christopher Durand ([@chris-durand][])
- Jonas Kazem Andersen ([@JKazem][]) 🎉
- Niklas Hauser ([@salkinium][])
- Nikolay Semenov ([@cocasema][]) 🎉
- Raphael Lehmann ([@rleh][])
- Rasmus Kleist ([@rasmuskleist][])
- Sarah Vilete ([@sarahvilete][]) 🎉
- Sascha Schade ([@strongly-typed][])
- Sebastian Birke ([@se-bi][])
- Sebastian Tibor Bakonyvari ([@twast92][]) 🎉
- Thomas Rush ([@tarush53][]) 🎉
- Thomas Sommer ([@TomSaw][])
- Vivien Henry ([@lukh][])
- xgzeng 🎉

PR [#875][] -> [2022q2][].

<details>
<summary>Detailed changelog</summary>

#### 2022-06-31: Add support for std::chrono in STM32 timer API

PR [#873][] -> [c949daf][].

#### 2022-06-08: MovingAverage filter refactoring

And `reset()` function added.

PR [#872][] -> [7b5827f][].  
Tested by [@TomSaw][].

#### 2022-05-31: Fix Cortex-M ITM

ITM was previously not working when buffer.tx option was not set.

PR [#866][] -> [90774be][].  
Tested in hardware by [@xgzeng][].

#### 2022-05-21: UI Button group refactoring

PR [#864][] -> [55d5911][].  
Tested by [@TomSaw][].

#### 2022-05-11: Add support for revision b-02 of DISCO-F469NI development board

PR [#862][] -> [4885c53][].  
Tested in hardware by [@se-bi][], [@rleh][] and [@salkinium][].

#### 2022-05-08: Fix missing CAN system clock frequencies for Nucleo-F446RE/Nucleo-F446ZE boards

PR [#861][] -> [87b6405][].  
Tested in hardware by [@strongly-typed][].

#### 2022-05-07: Add Timer `SlaveModeTrigger::Internal0`/`Internal3` for STM32F4

PR [#859][] -> [c7bd876][].

#### 2022-05-04: Add half transfer handler for STM32 DMA

PR [#858][] -> [dab6c79][].

#### 2022-05-03: Add MS5611 pressure sensor driver

PR [#851][] -> [ab9bcee][].  
Tested in hardware by [@rasmuskleist][].

#### 2022-05-01: Expose transmission complete flag on STM32 UART

PR [#856][] -> [0e3d280][].  
Tested in hardware by [@strongly-typed][].

#### 2022-05-01: Add ADS101X ADC driver

PR [#854][] -> [596eafa][].  
Tested in hardware by [@JKazem][].

#### 2022-04-30: Fix STM32H7 RCC clock output

PR [#853][] -> [6e7c12f][].  
Tested in hardware by [@chris-durand][].

#### 2022-04-22: Add MAX31855 thermocouple-to-digital converter driver

PR [#850][] -> [2e34b11][].  
Tested in hardware by [@rasmuskleist][] / [@sarahvilete][].

#### 2022-04-18: Implement IRQ handlers for RP2040

PR [#848][] -> [599e0ba][].  
Tested in hardware by [@cocasema][].

#### 2022-04-13: Add support for custom OpenOCD binary path

PR [#846][] -> [98a2483][].  
Tested in hardware by [@cocasema][].

</details>


## 2022-04-01: 2022q1 release

This release covers everything from 2022-01-01 and has been tested with avr-gcc
v11.2.0 from upstream and arm-none-eabi-gcc 10.3-2021.10 from Arm.

Breaking changes:

- Removed all functions marked deprecated for >1 year.

Features:

- STM32L5 support.
- Raspberry Pi PR2040 support.
- Microchip SAM timer driver.
- Improved project and Doxygen documentation.
- STM32G4 internal flash driver.
- TinyUSB on STM32G4.

Integrated Projects:

- ETL upgraded to v20.27.1.
- TinyUSB upgraded to v0.13.0.
- LVGL upgraded to v8.2.0.

Fixes:

- Issues when using TinyUSB and FreeRTOS together solved.
- Fix TinyUSB crash when reading device descriptor.
- TinyUSB correctly chooses fullspeed port on STM32 by default.
- Fix SPI bug in handling of CPHA/CPOL on Microchip SAM.
- Read unique ID correctly on SAMG55.
- Fix GPIO peripheral connect method on Microchip SAM.
- Heap allocator defaults to Newlib on devices with one continuous RAM section.
- FreeRTOS now always supports static allocation.

New development boards:

- Support for newer revision (B-03) of the DISCO-F469NI development board
  as [`modm:disco-f469ni:b-03`][].
- Nucleo-L552ZE-Q as [`modm:board:nucleo-l552ze-q`][].
- RP-PICO as [`modm:board:rp-pico`][].

New device drivers:

- ADIS16470 inertial measurement unit driver as [`modm:driver:adis16470`][].

Known bugs:

- Cannot set breakpoints on specific lines in debug profile. See [#777][].
- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special thank you to our first timers 🎉:

- Andrey Kunitsyn ([@andryblack][])
- Christopher Durand ([@chris-durand][])
- Jeff McBride ([@mcbridejc][])
- Kaelin Laundry ([@WasabiFan][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Rasmus Kleist ([@rasmuskleist][]) 🎉
- Steven Macías ([@StevenMacias][])
- Thomas Sommer ([@TomSaw][])

PR [#842][] -> [2022q1][].

<details>
<summary>Detailed changelog</summary>

#### 2022-03-17: Enable flash driver for STM32G4

PR [#838][] -> [f7dff92][].  
Tested in hardware by [@rasmuskleist][].

#### 2022-02-28: I²C driver for RP2040

PR [#830][] -> [21ba120][].  
Tested in hardware by [@andryblack][] and [@rleh][].

#### 2022-02-14: Add configuration version for DISCO-F469NI

PR [#819][] -> [b18385c][].

#### 2022-02-09: Add driver for SAMG timer channels

PR [#823][] -> [f5cdf6a][].  
Tested in hardware by [@mcbridejc][].

#### 2022-02-09: Fix GPIO peripheral connect method on Atmel SAM

PR [#822][] -> [c868f59][].  
Tested in hardware by [@mcbridejc][].

#### 2022-02-08: Read unique ID correctly for SAMG55

PR [#824][] -> [845840e][].  
Tested in hardware by [@mcbridejc][].

#### 2022-02-08: Fix SPI bug in handling of CPHA/CPOL

PR [#821][] -> [ac46099][].  
Tested in hardware by [@mcbridejc][].

#### 2022-01-31: Fix issues when using TinyUSB and FreeRTOS together

PR [#816][] -> [3f3ff3d][].  
Tested in hardware by [@rleh][].

#### 2022-01-24: Add ADIS16470 inertial measurement unit driver

PR [#805][] -> [b153186][].  
Tested in hardware by [@rleh][].

#### 2022-01-24: Add Raspberry Pi RP2040 support

Support for the Raspberry Pi microcontroller RP2040 with two ARM Cortex M0+
cores.
This includes support platform drivers for clock, DMA, GPIO, UART, SPI,
USB (TinyUSB) and a board support package for the Raspberry Pi _Pico_
development board.

PR [#806][] -> [1c9c0b6][].  
Tested in hardware by [@andryblack][], [@rleh][] and [@salkinium][].

#### 2022-01-19: Add STM32L5 support

Support for all devices of the new STM32L5 family with Cortex-M33 core.
ADC, DMA, FreeRTOS and RCC platform drivers are adapted and a BSP for the
Nucleo-L552ZE-Q is also included.

PR [#800][] -> [187ddd8][].  
Tested in hardware by [@chris-durand][].

</details>


## 2022-01-01: 2021q4 release

This release covers everything from 2021-10-01 and has been tested with avr-gcc
v10.2.0 from Upstream and arm-none-eabi-gcc 10.3-2021.10 from Arm.

Breaking changes:

- `modm:driver:encoder_input.bitbang` has changed its API.
- `modm::Saturated` class has been completely refactored.

Features:

- STM32F1 internal flash driver.
- Use FreeRTOS with static memory by default.
- SAMG UART driver.
- SAMG ADC driver.
- STM32F4 Ethernet support via FreeRTOS+TCP.
- STM32F4 and STM32F7 DMA support.
- VSCode IDE support via `modm:ide:vscode`.
- Experimental support for fibers.
- Vector table remap into SRAM on Cortex-M0+ and STM32F0.
- STM32H7 DMA driver.

Integrated Projects:

- ETL added at v20.22.0.
- TinyUSB upgraded to v0.12.0.
- FreeRTOS upgraded to 202112.00.
- LVGL upgraded to v8.1.0.

Fixes:

- Remove heap dependency for static virtual destructors.
- Correct STM32G4/L4+ voltage scaling and boost mode.
- Move main stack to DMA-able memory for STM32F4.
- Linkerscript alignment issues for copy sections.
- Zero SRAM after uploading to prevent false positive RTT identifier.
- Off-by-One error in EXTI IRQ handler.
- DMA data fixes for STM32G0, L4, H7 and WL.
- Do not reset STM32 Advanced Timer RCR during configuration.

New development boards:

- NUCLEO-L053R8 as [`modm:board:nucleo-l053r8`][].

New device drivers:

- TMP12{1,3,5} temperature sensor as [`modm:driver:tmp12x`][].
- Encoder Input via STM32 Timer as [`modm:driver:encoder_input`][].
- MCP7941X RTC driver with EUI-48/64 and EEPROM as [`modm:driver:mcp7941x`][].
- ADS816X ADC diver as [`modm:driver:ads816x`][].

Known bugs:

- Cannot set breakpoints on specific lines in debug profile. See [#777][].
- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special thank you to our first timers 🎉:

- Andrey Kunitsyn ([@andryblack][]) 🎉
- Christopher Durand ([@chris-durand][])
- Jacob Schultz Andersen ([@jasa][])
- Jeff McBride ([@mcbridejc][])
- Kaelin Laundry ([@WasabiFan][])
- Niklas Hauser ([@salkinium][])
- Odin Holmes ([@odinthenerd][]) 🎉
- Pavel Pletenev ([@ASMfreaK][])
- Raphael Lehmann ([@rleh][])
- Sebastian Birke ([@se-bi][])
- Steven Macías ([@StevenMacias][]) 🎉
- Thomas Sommer ([@TomSaw][])

PR [#797][] -> [2021q4][].

<details>
<summary>Detailed changelog</summary>

#### 2021-12-31: Add ADS816X ADC driver

PR [#796][] -> [3ba71c9][].  
Tested in hardware by [@rleh][].

#### 2021-12-31: Add STM32H7 DMA driver

PR [#772][] -> [e3c0321][].  
Tested in hardware by [@chris-durand][].

#### 2021-12-19: Add MCP7941X RTC driver

PR [#748][] -> [5a9ad25][].  
Tested in hardware by [@rleh][].

#### 2021-12-14: Refactor modm::Saturated

PR [#780][] -> [c0a8c51][].  
Tested in hardware by [@TomSaw][] with **high impact** on API.

#### 2021-11-18: Add vector table remap on Cortex-M0+ and STM32F0

PR [#773][] -> [fdbb45b][].  
Tested in hardware by [@chris-durand][].

#### 2021-11-15: Add encoder input driver via STM32 timers

PR [#775][] -> [d46c09d][].  
Tested in hardware by [@TomSaw][].

#### 2021-10-29: Add basic support for fibers

You must enable the hidden repository option `modm:__fibers` to use them.

PR [#743][] -> [3936a28][].  
Tested in hardware by [@salkinium][].

#### 2021-10-29: Add VSCode IDE integration

PR [#764][] -> [6b4d656][].  
Tested by [@rleh][] and [@salkinium][].

#### 2021-10-28: Add DMA driver for STM32F4 and STM32F7

PR [#629][] -> [5dcdf1d][].  
Tested in hardware by [@rleh][].

#### 2021-10-25: Fix linkerscript alignment issues

This fixes copying data sections with the wrong alignment.

PR [#763][] -> [b78acd5][].  
Tested in hardware by [@salkinium][] with **high impact** on `.fastcode` section.

#### 2021-10-23: Add SAMG ADC driver

PR [#753][] -> [82bc4a9][].  
Tested in hardware by [@mcbridejc][].

#### 2021-10-22: Add SAMG UART driver

PR [#761][] -> [6e9f000][].  
Tested in hardware by [@mcbridejc][].

#### 2021-10-21: Add NUCLEO-L053R8 board and example

PR [#756][] -> [0d6a937][].  
Tested in hardware by [@salkinium][].

#### 2021-10-21: Add TMP12x temperature sensor driver

PR [#757][] -> [624ce10][].  
Tested in hardware by [@chris-durand][].

#### 2021-10-19: FreeRTOS with static memory

Adds static allocation support when used without `modm:platform:heap` module.

PR [#750][] -> [9e50a16][].  
Tested in hardware by [@andryblack][] and [@salkinium][].

#### 2021-10-14: Weak operator delete

Static virtual C++ destructors can emit operator delete, this marks the
operators as weak which prevents pulling in Newlib.

PR [#747][] -> [387a625][].  
Tested in hardware by [@delphi][] and [@salkinium][].

#### 2021-10-12: Add ETL module

PR [#667][] -> [2ef7a29][].  
Tested in hardware by [@rleh][] and [@salkinium][].

#### 2021-10-10: Add STM32F1 flash driver

PR [#745][] -> [f4c7492][].  
Tested in hardware by [@delphi][].

</details>


## 2021-10-01: 2021q3 release

This release covers everything from 2021-07-01 and has been tested with avr-gcc
v10.2.0 from Upstream and arm-none-eabi-gcc 10.3-2021.07 from Arm.

Breaking changes:

- STM32 EXTI configuration moved into separate `modm:platform:exti` module.
- STM32F3 ADC flags API made consistent with rest of ADC implementations.
- AVR SPI mode 1/2 was swapped.
- Interface SPI mode 3/4 was swapped.
- Configuration of CMSIS-DSP module is now done via `<arm_math_local.h>` file.

Features:

- STM32H7 support.
- SAMG55 support with USB and SPI drivers.
- SAMV70 support.
- STM32F1 ADC calibration.
- Adding silicon revision to `modm:target` option with `/revN` suffix.
- `modm_initialize_platform()` hook called right after startup.
- Strict IRQ name validation: Never wonder again why your IRQ isn't called!
- Much faster lbuild generation of `modm:platform:gpio` due to fewer files.
- New `modm:platform:exti` module for STM32 with optional IRQ handlers.

Integrated Projects:

- LVGL upgraded to v8.0.2.
- TinyUSB upgraded to v0.11.0.
- FreeRTOS upgraded to 202107.
- CMSIS-DSP upgraded to v5.8.0.

Fixes:

- Longer modm::delay_ms implementation.
- Lower C++ binary size due to not using `atexit` function.
- SPI mode 3/4 was swapped in interface, mode 1/2 swapped on AVR.
- Enable FPU in assembly before startup script.
- Fix inconsistent flags API for STM32F3 ADC.
- Refactored GpioConnector to remove `template< Peripheral _ >` signal
  boilerplate.

New development boards:

- NUCLEO-H743ZI as [`modm:board:nucleo-h743zi`][].
- NUCLEO-H723ZG as [`modm:board:nucleo-h723zg`][].
- Smart Response XE as [`modm:board:srxe`][].
- SAM G55 Xplained Pro as [`modm:board:samg55-xplained-pro`][].
- DevEBox STM32H750VB as [`modm:board:devebox-stm32h750vb`][].

New device drivers:

- ST7586S display as [`modm:driver:st7586s`][].

Known bugs:

- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Christopher Durand ([@chris-durand][])
- Daniel Krebs ([@daniel-k][])
- Henrik Hose ([@hshose][]) 🎉
- Jakob Riepler ([@XDjackieXD][]) 🎉
- Jeff McBride ([@mcbridejc][])
- Niklas Hauser ([@salkinium][])
- Thomas Sommer ([@TomSaw][])
- Tomasz Wasilczyk ([@twasilczyk][]) 🎉
- Valeriy Osipov ([@SgtPepperFTW][]) 🎉

PR [#742][] -> [2021q3][].

<details>
<summary>Detailed changelog</summary>

#### 2021-09-30: Upgrade CMSIS-DSP to v5.8.0

The `:cmsis:dsp` module options were removed in favor of letting the user
define them freely using a `<arm_math_local.h>` config file.

PR [#742][] -> [12bb41b][].  
Tested in hardware by [@salkinium][] with **medium impact** on config.

#### 2021-09-29: Refactor GPIO implementations

New implementation generates fewer files, which speeds up `lbuild build`
significantly for devices with many pins. EXTI implementation was moved into
its own module with an optional IRQ handler abstraction. Refactored signals
implementation to remove dragging around `template< Peripheral _ >` boilerplate.

PR [#686][] -> [30e24e6][].  
Tested in hardware by [@salkinium][] with **high impact** on EXTI code.

#### 2021-09-22: Add SAMV70 support

On custom hardware.

PR [#681][] -> [9036666][].  
Tested in hardware by [@twasilczyk][].

#### 2021-09-17: Strict IRQ name validation

Validates `MODM_ISR(name)` at compile time to you never declare the wrong
IRQ that won't get called.

PR [#685][] -> [6057873][].  
Tested in hardware by [@salkinium][] with low impact on `MODM_ISR(name)`.

#### 2021-09-16: Add DevEBox STM32H750VB board and example

PR [#678][] -> [b4eddeb][].  
Tested in hardware by [@hshose][].

#### 2021-09-10: Add SAMG55 SPI driver

PR [#680][] -> [f4d5d6c][].  
Tested in hardware by [@mcbridejc][].

#### 2021-09-09: Add SAMG55 USB driver via TinyUSB

PR [#679][] -> [93bba13][].  
Tested in hardware by [@mcbridejc][].

#### 2021-09-09: Add SAMG55 support

Also adds SAM G55 Xplained Pro board and example.

PR [#676][] -> [c148bf8][].  
Tested in hardware by [@mcbridejc][].

#### 2021-09-07: Add ST7586S display driver

PR [#673][] -> [2c22fae][].  
Tested in hardware by [@twasilczyk][].

#### 2021-08-23: Smart Response XE board and example

Adds support for the ATmega128RFA1 and the Smart Response XE board.

PR [#669][] -> [a173bde][].  
Tested in hardware by [@twasilczyk][].

#### 2021-07-15: Add STM32H7 support

Also adds NUCLEO-H743ZI and NUCLEO-H723ZG boards and examples.

PR [#652][] -> [80ed738][].  
Tested in hardware [@chris-durand][] and [@salkinium][].

</details>


## 2021-07-01: 2021q2 release

This release covers everything from 2021-04-01 and has been tested with avr-gcc
v10.1.0 from Upstream and arm-none-eabi-gcc 2020q4 from Arm.

Breaking changes:

- TinyUSB updated from v0.8.0 to v0.10.1 with breaking changes to their APIs.
- FreeRTOS configuration must be done by the user via the headers
  `<FreeRTOSConfigLocal.h>` and `<FreeRTOSIPConfigLocal.h>`.
- `modm::GraphicDisplay` API changed due to change in color management.
- New color types and API.
- New CMake build system has different API without top-level Makefile.

Features:

- STM32L0 support.
- Real-Time Transport (RTT) support via OpenOCD v0.11.
- FDCAN driver for STM32G4 (only for standard messages).
- DMA support for all STM32 devices, except F2/F4/F7.
- Better graphical display and color support.
- New CMake build system for better IDE integration.
- Top-level build scripts relicensed as BSD to allow easier adaptation.
- LPUART driver for STM32.
- DAC driver with DMA support for STM32.
- Non-allocating util classes `modm::inplace_any` and `modm::inplace_function`.

Integrated Projects:

- LVGL added at v8.0.1.
- Petit FatFs added at v0.03a.
- FatFs upgraded to v0.14b.
- TinyUSB upgraded to v0.10.1.
- FreeRTOS upgraded to 202012 LTS.

Fixes:

- OpenOCD ITM configuration for logging.
- Much more accurate nanosecond delay.
- realloc with NULL pointer calls malloc when using TLSF allocator.

New development boards:

- NUCLEO-L031K6 as [`modm:board:nucleo-l031k6`][].
- NUCLEO-F072RB as [`modm:board:nucleo-f072rb`][].
- NUCLEO-L496ZG-P as [`modm:board:nucleo-l496zg-p`][].
- NUCLEO-F091RC as [`modm:board:nucleo-f091rc`][].

New device drivers:

- SH1106 display as [`modm:driver:sh1106`][].
- STTS22H thermometer as [`modm:driver:stts22h`][].

Known bugs:

- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors:

- Christopher Durand ([@chris-durand][])
- Jacob Schultz Andersen ([@jasa][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Thomas Sommer ([@TomSaw][])

PR [#597][] -> [2021q2][].

<details>
<summary>Detailed changelog</summary>

#### 2021-06-16: More accurate modm::delay implementation

PR [#642][] -> [cc15b1a][].  
Tested in hardware by [@salkinium][].

#### 2021-06-07: Extend DMA driver for even more STM32 devices

PR [#632][] -> [8896b5b][].  
Tested in hardware by [@chris-durand][].

#### 2021-06-06: Add DAC driver with DMA support

PR [#632][] -> [9cbea26][].  
Tested in hardware by [@chris-durand][].

#### 2021-05-20: Refactor color implementation

PR [#616][] -> [a105072][] with **high impact** on color types.  
Tested by [@TomSaw][].

#### 2021-05-10: Add LPUART driver for STM32

PR [#614][] -> [897579e][].  
Tested in hardware by [@rleh][].

#### 2021-05-08: Add STTS22H temperature driver

PR [#544][] -> [9e7ec34][].  
Tested in hardware by [@chris-durand][].

#### 2021-05-08: New CMake build system

PR [#568][] -> [98b1337][] with **high impact** on CMake build systems.  
Tested by [@jasa][] and [@salkinium][].

#### 2021-05-07: Add SH1106 display driver

PR [#627][] -> [7d7490d][].  
Tested in hardware by [@TomSaw][].

#### 2021-04-22: Specialize modm::GraphicDisplay for monochrome and color

To enable optimizations for different color formats, the graphic display base
classes are refactored into monochrome and color classes.

PR [#604][] -> [295dbc3][] with medium impact on display drivers and graphics code.  
Tested in hardware by [@TomSaw][].

#### 2021-04-14: Adapt DMA driver for more STM32 devices

PR [#608][] -> [8ca2f35][].  
Tested in hardware by [@rleh][].

#### 2021-04-13: Add FDCAN driver for STM32G4

PR [#607][] -> [2d2199b][].  
Tested in hardware by [@chris-durand][].

#### 2021-04-12: Add RTT support via OpenOCD

PR [#610][] -> [1375ff1][].  
Tested in hardware by [@salkinium][].

#### 2021-04-11: Upgrade FreeRTOS to 202012 LTS

The default configuration modm provides changed, and now only provides the bare
minimum config and the remainder needs to be user-provided via the headers
`<FreeRTOSConfigLocal.h>` and `<FreeRTOSIPConfigLocal.h>`

PR [#566][] -> [1375ff1][] with **high impact** on configuration management.  
Tested in hardware by [@salkinium][].

#### 2021-04-06: Integrate Petit FatFs v0.03a and upgrade FatFs to v0.14a

PR [#566][] -> [1f5d06e][].  
Tested in hardware by [@salkinium][].

#### 2021-04-06: Upgrade TinyUSB to v0.9.0

TinyUSB is breaking their own API quite often, so existing applications must be
adapted. Any modm wrapper APIs are unaffected. See module docs for additional
customization via the `<tusb_config_local.h>` header.

PR [#566][] -> [1f5d06e][] with **high impact** on TinyUSB API.  
Tested in hardware by [@salkinium][].

#### 2021-04-06: Integrate LVGL v7.11 for Cortex-M

PR [#603][] -> [e0d1327][].  
Tested in hardware by [@rleh][] and [@salkinium][].

#### 2021-04-02: Add STM32L0 support

Also adds NUCLEO-L031K6 board and example.

PR [#600][] -> [0cf1c65][].  
Tested in hardware [@chris-durand][].

</details>


## 2021-04-01: 2021q1 release

This release covers everything from 2021-01-01 and has been tested with avr-gcc
v10.1.0 from Upstream and arm-none-eabi-gcc 2020q4 from Arm.

Breaking changes:

- `Uart::initialize()` arguments and behaviour changed on STM32.
- Complete rewrite of TCS34xx color sensor driver.

Features:

- Update AVR libstdc++ to C++20.
- Enable C++20 with GCC10.
- Ethernet support via FreeRTOS-TCP and LAN8720a.
- STM32: optional UART buffers per direction.
- Using relative paths in ELF files to easier archiving.
- Dark mode for Doxypress documentation.
- Makefile build system generator.
- Better Windows installation instructions.

Fixes:

- STM32F4/F7: Overdrive mode.
- STM32G4: TIM2 and TIM5 as 32-bit timer.
- STM32F0: ADC temperature calibration.
- STM32G4: ADC clock.
- SAMD21 Mini BSP fixes.
- Windows: Uploading via AvrDude.

New development boards:

- NUCLEO-F439ZI as [`modm:board:nucleo-f439zi`][].
- NUCLEO-F446ZE as [`modm:board:nucleo-f446ze`][].
- NUCLEO-F767ZI as [`modm:board:nucleo-f767zi`][].
- NUCLEO-L452RE as [`modm:board:nucleo-l452re`][].

New device drivers:

- MMC5603 compass as [`modm:driver:mmc5603`][].
- LAN8720a ethernet transceiver as [`modm:driver:lan8720a`][].
- STUSB4500 USB-PD controller as [`modm:driver:stusb4500`][].
- Bit-banged encoder input as [`modm:driver:encoder_input.bitbang`][].
- Touch2046/TSC2046 touchscreen controller as [`modm:driver:touch2046`][].

Known bugs:

- C++20 is not fully implemented by GCC10 yet, however modm does not use all
  features yet anyways. See [#326][].
- Nanosecond delay may be inaccurate. See [#495][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].
- `arm-none-eabi-gdb` TUI and GDBGUI interfaces are not supported on Windows.
  See [#591][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Cerem Cem ASLAN ([@ceremcem][]) 🎉
- Christopher Durand ([@chris-durand][])
- David Hebbeker ([@dhebbeker][])
- Jacob Schultz Andersen ([@jasa][]) 🎉
- Mike Wolfram ([@mikewolfram][])
- Nicolai Bruhn ([@nicoBruhn][]) 🎉
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Thomas Sommer ([@TomSaw][]) 🎉
- Vivien Henry ([@lukh][])

PR [#597][] -> [2021q1][].

<details>
<summary>Detailed changelog</summary>

#### 2021-03-31: Add Touch2046/TSC2046 touchscreen controller

Also adds NUCLEO-L452RE board and example.

PR [#600][] -> [b1e5588][].  
Tested by [@rleh][].

#### 2021-03-26: Add Makefile build system generator

PR [#557][] -> [df47974][].  
Tested by [@salkinium][].

#### 2021-03-22: Add Bit-banged encoder input driver

PR [#580][] -> [df47974][].  
Tested in hardware by [@TomSaw][].

#### 2021-03-16: Rewrite TCS34xx color sensors

Breaking changes: Entire API was rewritten.

PR [#578][] -> [850b554][] with **high impact** on TCS34xx driver.  
Tested in hardware by [@TomSaw][].

#### 2021-03-06: Add STUSB4500 USB-PD controller driver

PR [#574][] -> [1a11b08][].  
Tested in hardware by [@rleh][].

#### 2021-03-06: Add NUCLEO-F439ZI board and example

PR [#571][] -> [165adf0][].  
Tested in hardware by [@rleh][].

#### 2021-02-26: Refactor SCons build system

Adds relative paths in ELF file.

PR [#558][] -> [1fc3805][].  
Tested by [@salkinium][].

#### 2021-02-23: Refactor UART HAL

Makes UART buffers individually optional by setting their size to zero.
Breaking changes:

- `Uart::initialize(IrqPriority, Parity)` -> `Uart::initialize(Parity, WordLength)`.
- Word length is not automatically set to 9-bits when setting parity anymore.
- `UartHal::setLastBitClockPulse(LastBitClockPulse)` removed.
- `UartHal::setSpiClock(SpiClock)` -> `UartHal::setSpiClock(SpiClock, LastBitClockPulse)`.
- You must now manually call `UartHal::{en,dis}ableOperation()` before modifying UartHal.

PR [#564][] -> [62b63f5][] with **high impact** on STM32 targets.  
Tested in hardware by [@salkinium][].

#### 2021-02-18: Add Ethernet support via FreeRTOS-TCP and LAN8720a

Also adds NUCLEO-F767ZI board.

PR [#466][] -> [d8be0a2][].  
Tested in hardware by [@mikewolfram][].

#### 2021-01-14: Add MMC5603 compass driver

PR [#556][] -> [fb2ff58][].  
Tested in hardware by [@salkinium][].

#### 2021-01-14: Fix STM32F0 ADC temperature sensor

PR [#526][] -> [3ecad35][] with low impact on STM32F0 targets.  
Tested in hardware by [@chris-durand][].

#### 2021-01-10: Add NUCLEO-F446ZE board and example

PR [#533][] -> [02b1571][].  
Tested in hardware by [@chris-durand][].

#### 2021-01-10: Enable C++20

PR [#521][] -> [8c322a2][] with low impact on all targets.  
Tested in hardware by all.

#### 2021-01-10: Update avr libstdc++ submodule to C++20 version

PR [#535][] -> [038657c][] with low impact on AVR targets.  
Tested in hardware by [@chris-durand][].

</details>


## 2021-01-01: Virtual 2020q4 release

This is a virtual release only for reference that covers everything from
2020-10-01.

Breaking changes:

- SAMD GPIO connector API is rewritten.

Features:

- Added a `.clang-format` for automated code styling.
- Update FatFS from v0.09 to v0.13.

Fixes:

- STM32F3: Fix missing HsiDiv2 in PllSource.
- FreeRTOS: Fix SystemCoreClock linking.
- Proper lookup of all IOStream `operator<<` overloads.

New development boards:

- NUCLEO-F334R8 as [`modm:board:nucleo-f334r8`][].
- NUCLEO-G431KB as [`modm:board:nucleo-g431kb`][].
- NUCLEO-G431RB as [`modm:board:nucleo-g431rb`][].

No new device drivers.

Known bugs:

- Nanosecond delay may be inaccurate. See [#495][].
- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].

Many thanks to all our contributors:

- Christopher Durand ([@chris-durand][])
- Erik Henriksson ([@henrikssn][])
- Jeff McBride ([@mcbridejc][])
- Mike Wolfram ([@mikewolfram][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])

<details>
<summary>Detailed changelog</summary>

#### 2020-12-16: Add NUCLEO-G431RB board and example

PR [#490][] -> [195f7e1][].  
Tested in hardware by [@rleh][].

#### 2020-11-16: Add NUCLEO-G431KB board and example

PR [#499][] -> [276f5b3][].  
Tested in hardware by [@mcbridejc][].

#### 2020-11-04: Update FatFs to v0.13

PR [#497][] -> [7df2e7d][] with **medium impact** on all targets.  
Tested in hardware by [@salkinium][].

#### 2020-10-07: Rewrite of SAMD GPIO connector API

PR [#482][] -> [dc56af2][] with **high impact** on SAMD targets.  
Tested in hardware by [@henrikssn][].

#### 2020-10-06: Add NUCLEO-F334R8 board and example

PR [#489][] -> [85eec34][].  
Tested in hardware by [@rleh][].

</details>


## 2020-10-01: Virtual 2020q3 release

This is a virtual release only for reference that covers everything from
2020-07-01.

No breaking changes.

Features:

- SAMD21 support with GPIO, UART, External Interrupt.
- A rewritten AMNB protocol.
- RaspberryPi support with GPIO (via Linux/WiringPi).
- Better Windows support incl. CI.
- Compliance with CMSIS SystemCoreClock interface.
- TinyUSB integration!

Fixes:

- STM32F3: Fix `Adc::isConversionFinished()`.
- STM32: Add missing BDTR register to TIM14.
- STM32: Fix RCC clock enable for Ethernet.
- STM32L1: Fix CMSIS Header selection for -A variants.
- STM32F0/G0: Add support for remapped pins.
- FreeRTOS: Make malloc thread-safe.

New development boards:

- NUCLEO-F334R8 as [`modm:board:nucleo-f334r8`][].
- Feather-M0 as [`modm:board:feather-m0`][].
- SAMD21 Mini as [`modm:board:samd21-mini`][].
- Raspberry Pi v3 as [`modm:board:raspberrypi`][].
- DevEBox STM32F4xx as [`modm:board:devebox-stm32f4xx`][].
- STM32_F32VE as [`modm:board:stm32_f32ve`][].

New device drivers:

- LSM6DS33 compass and gyroscope as [`modm:driver:lsm6ds33`][].
- LIS3MDL compass as [`modm:driver:lis3mdl`][].
- GPIO Sampler (STM32-only) as [`modm:driver:gpio-sampler`][].
- IS31FL3733 LED matrix driver as [`modm:driver:is31fl3733`][].
- ILI9341 Parallel/SPI display driver as [`modm:driver:ili9341`][].

Known bugs:

- STM32F7: D-Cache not enabled by default. See [#485][].
- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Benjamin Carrick ([@nesos][])
- Christopher Durand ([@chris-durand][])
- delphi ([@delphi][])
- Erik Henriksson ([@henrikssn][]) 🎉
- Lukas Güldenstein ([@gueldenstone][]) 🎉
- Mike Wolfram ([@mikewolfram][])
- Niklas Hauser ([@salkinium][])
- Pavel Pletenev ([@ASMfreaK][])
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Vivien Henry ([@lukh][])

<details>
<summary>Detailed changelog</summary>

#### 2020-09-30: Integrate TinyUSB for STM32 and SAMD

PR [#478][] -> [3072005][].  
Tested in hardware by [@salkinium][].

#### 2020-09-19: Add ILI9341 Parallel/SPI display driver

PR [#437][] -> [43f32e6][].  
Tested in hardware by [@mikewolfram][] and [@delphi][].

#### 2020-09-18: Update FreeRTOS and make malloc thread-safe

PR [#475][] -> [cb82eec][] with low impact in ARM Cortex-M targets.  
Tested in hardware by [@strongly-typed][] and [@salkinium][].

#### 2020-09-18: Add GPIO remap support for STM32F0/G0

PR [#471][] -> [48d73dc][] with low impact on STM32 targets.  
Tested in hardware by [@chris-durand][] and [@salkinium][].

#### 2020-09-12: Add DevEBox STM32F4xx board and examples

PR [#462][] -> [8082f69][].  
Tested in hardware by [@strongly-typed][].

#### 2020-09-07: Add RaspberryPi support

Wraps `<wiringPi.h>` for GPIO driver.

PR [#444][] -> [d3496a3][].  
Tested in hardware by [@henrikssn][].

#### 2020-08-30: Add FreeRTOS+TCP module

PR [#448][] -> [821677b][].  
Tested in hardware by [@mikewolfram][].

#### 2020-08-15: Add IS31FL3733 LED matrix driver

PR [#445][] -> [9b6aeee][].  
Tested in hardware by [@salkinium][].

#### 2020-07-31: Add GPIO Sampler driver for STM32

PR [#96][] -> [9d8bbfa][].  
Tested in hardware by [@salkinium][].

#### 2020-07-20: Add rewrite of AMNB protocol

PR [#395][] -> [8820d6b][].  
Tested in hardware by [@salkinium][].

#### 2020-07-20: Add SAMD21 External Interrupt driver

PR [#436][] -> [cbce428][].  
Tested in hardware by [@henrikssn][].

#### 2020-07-08: Add SAMD21 basic UART driver

PR [#430][] -> [04688bc][].  
Tested in hardware by [@henrikssn][].

#### 2020-07-07: Add LIS3MDL compass driver

PR [#428][] -> [0994a55][].  
Tested in hardware by [@nesos][].

#### 2020-07-05: Add SAMD21 modm port

Also adds Feather-M0 and SAMD21 Mini BSPs.

PR [#194][] -> [d2d38a0][].  
Tested in hardware by [@salkinium][] and [@henrikssn][].

#### 2020-07-02: Add LSM6DS33 compass and gyroscope driver

PR [#426][] -> [e233708][].  
Tested in hardware by [@nesos][].

</details>


## 2020-07-01: Virtual 2020q2 release

This is a virtual release only for reference that covers everything from
2020-04-01.

Breaking changes:

- Move FCPU option to `modm:platform:core:f_cpu` lbuild option.
- `modm::Clock` reimplemented using `std::chrono`.
- ZeroMQ support removed as ZeroMQ is unmaintained.
- STM32 DMA driver rewritten for only STM32L4.

Features:

- `modm::delay()` is now `std::chrono` compatible.
- `modm::PreciseClock` with microsecond resolution.
- Containers derive from `std::iterator` to work with STL algorithms.
- Simple (stateless) CRC8, CRC16, CRC32 implementations.
- `.ramcode` linker section for Cortex-M.
- Use linkerscript via lbuild option.
- Simple Flash driver for STM32G0/F4.
- Basic DAC driver for STM32F4.

Fixes:

- Fix `<cmath>` in AVR libstdc++.
- Cortex-M: Explicitly set the stack pointer on startup, since some bootloaders
  forget to load the stackpointer from the image.
- TLSF `free()` ignores null pointers.
- STM32F0/F3: Correct Pll Source selection.

New development boards:

- NUCLEO-F303RE as [`modm:board:nucleo-f303re`][].
- Mega 2560 PRO as [`modm:board:mega-2560-pro`][].

New device drivers:

- LP503x LED driver as [`modm:driver:lp503x`][].
- Sx1276 LoRa Modem as [`modm:driver:sx1276`][].
- Bit-bang encoder output as [`modm:driver:encoder.output`][].

Known bugs:

- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Benjamin Carrick ([@nesos][]) 🎉
- Christopher Durand ([@chris-durand][])
- Felix Petriconi ([@FelixPetriconi][]) 🎉
- Jeff McBride ([@mcbridejc][]) 🎉
- Kaelin Laundry ([@WasabiFan][])
- Mike Wolfram ([@mikewolfram][])
- Niklas Hauser ([@salkinium][])
- Pavel Pletenev ([@ASMfreaK][])
- Philipp Graf ([@luxarf][]) 🎉
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Vivien Henry ([@lukh][]) 🎉

<details>
<summary>Detailed changelog</summary>

#### 2020-06-19: Add basic DAC driver for STM32F4

PR [#420][] -> [78d18f6][].  
Tested in hardware by [@mcbridejc][].

#### 2020-06-14: Add bit-banged encoder output

PR [#153][] -> [21af57b][].  
Tested in hardware by [@rleh][].

#### 2020-06-13: Add Sx1276 LoRa Modem driver

PR [#418][] -> [7d1f7cc][].  
Tested in hardware by [@nesos][].

#### 2020-06-11: Add Flash driver for STM32G0/F4

PR [#417][] -> [9e285db][].  
Tested in hardware by [@salkinium][].

#### 2020-05-12: Add LP503x LED driver

PR [#366][] -> [6e5ebf4][].  
Tested in hardware by [@chris-durand][].

#### 2020-05-12: Add NUCLEO-F746ZG board and example

PR [#396][] -> [c38550a][].  
Tested in hardware by [@FelixPetriconi][].

#### 2020-05-12: Add NUCLEO-F746ZG board and example

PR [#396][] -> [c38550a][].  
Tested in hardware by [@FelixPetriconi][].

#### 2020-05-08: Add DMA-capable SPI driver

PR [#400][] -> [80a9c66][] with low impact on STM32 targets.  
Tested in hardware by [@mikewolfram][].

#### 2020-05-06: Rewrite DMA implementation for STM32L4

The previous DMA implementation is replaced by a new STM32L4-only one.

PR [#371][] -> [0217a19][] with **high impact** on STM32 targets.  
Tested in hardware by [@mikewolfram][].

#### 2020-04-25: Add Mega 2560 PRO board and example

PR [#382][] -> [11ffe92][].  
Tested in hardware by [@chris-durand][].

#### 2020-04-16: Add NUCLEO-F303RE board and example

PR [#376][] -> [141aa71][].  
Tested in hardware by [@luxarf][].

#### 2020-04-09: Rewrite modm::Clock and add modm::PreciseClock

Highly efficient implementation via SysTick on Cortex-M and TC0 on AVR.
Breaking changes:

- `modm::Clock` now using `std::chrono` compatible interface.

PR [#217][] -> [c63a536][] with **high impact** on AVR and STM32 targets.  
Tested in hardware by [@salkinium][].

#### 2020-04-06: std::chrono compatible modm::delay

PR [#374][] -> [b010775][] with low impact on all targets.  
Tested in hardware by [@salkinium][].

</details>


## 2020-04-01: Virtual 2020q1 release

This is a virtual release only for reference that covers everything from
2020-01-01.

Breaking changes:

- `modm_assert()` arguments, behavior and assertion handler arguments.
- STM32: `Rcc::enablePll(PllFactors&)` arguments.

Features:

- Doxypress support for API docs generation.
- Support for C11/C++11 atomics on ARMv6-M.
- Make heap module optional with linker failure when accidentally calling malloc.

Fixes:

- I2C NACK handling on STM32.
- Static initialization guard for C++.

No new development boards.

New device drivers:

- CAT24AAxx I2C EEPROM as [`modm:driver:cat24aa`][].

Known bugs:

- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].

Many thanks to all our contributors:

- Christopher Durand ([@chris-durand][])
- David Hebbeker ([@dhebbeker][])
- Mike Wolfram ([@mikewolfram][])
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])

<details>
<summary>Detailed changelog</summary>

#### 2020-03-30: Add HX711 scale driver

PR [#372][] -> [d21e991][].  
Tested in hardware by [@strongly-typed][].

#### 2020-03-19: Move heap into own module

`modm:platform:heap` is optional and will cause the linker to fail if malloc is
called without this module.

PR [#364][] -> [b8648be][] with **medium impact** on Cortex-M targets.  
Tested in hardware by [@salkinium][].

#### 2020-03-19: Pass PLL configuration as struct

Breaking changes:

- Single arguments of `Rcc::enable()` now passed as struct.

PR [#361][] -> [e3ba913][] with **high impact** on STM32 targets.  
Tested in hardware by [@rleh][].

#### 2020-03-19: Refactor modm_assert interface and implementation

Breaking changes:

- `modm_assert` signature.
- Additional `modm_assert_*` functions with new behaviors.
- Assertion handler signature and arguments.

PR [#351][] -> [23ec952][] with **high impact** on all targets.  
Tested in hardware by [@salkinium][].

#### 2020-03-13: Implement C11 atomics on ARMv6-M

PR [#346][] -> [5332765][].  
Tested in hardware by [@salkinium][].

#### 2020-03-12: Add C++ RTTI and Exception support

As lbuild options in the `modm:stdc++` module.

PR [#343][] -> [4ff604f][].  
Tested in hardware by [@salkinium][].

#### 2020-01-20: Add CAT24AAxx I2C EEPROM driver

PR [#321][] -> [b721551][].  
Tested in hardware by [@mikewolfram][].

</details>


## 2020-01-01: Virtual 2019q4 release

This is a virtual release only for reference that covers everything from
2019-10-01.

Breaking changes:

- `modm:target` option requires extended identifiers.

Features:

- STM32G4 support!
- DFU programmer support.
- STM32G0: Add ADC driver.

Fixes:

- NUCLEO-F303K8: SystemClock for USART1 and I2C1.
- STM32: I2C NACK interrupt.

New development boards:

- NUCLEO-G474RE as [`modm:board:nucleo-g474re`][].
- Black Pill F401 as `modm:board:mini-f401`
- Black Pill F411 as `modm:board:mini-f411`

New device drivers:

- SK9822 LED driver (via APA102) as [`modm:driver:sk9822`][].

Known bugs:

- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].
- Generating modm on Windows creates paths with `\` that are not compatible with
  Unix. See [#310][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Benjamin Weps ([@nesos][])
- Mike Wolfram ([@mikewolfram][]) 🎉
- Niklas Hauser ([@salkinium][])
- Raphael Lehmann ([@rleh][])

<details>
<summary>Detailed changelog</summary>

#### 2019-12-19: Add STM32G0 ADC driver and SK9822 LED driver

PR [#318][] -> [fb21f62][].  
Tested in hardware by [@salkinium][].

#### 2019-10-20: Update of modm-devices

Breaking changes: `modm:target` option requires longer identifier, however, it
will give you a list of ambiguous targets to choose from.

PR [#306][] -> [62ccc26][] with **high impact** in all targets.  
Tested in hardware by [@salkinium][].

#### 2019-10-12: Add Mini-F4x1 STM32 boards and examples

PR [#302][] -> [64d177a][] with low impact in STM32 targets.  
Tested in hardware by [@rleh][].

#### 2019-10-09: Add STM32G4 support

Also adds NUCLEO-G474RE board and examples.

PR [#287][] -> [afaea7f][] with low impact in STM32 targets.  
Tested in hardware by [@rleh][].

</details>


## 2019-10-01: Virtual 2019q3 release

This is a virtual release only for reference that covers everything from
2019-07-01.

Breaking changes:

- Modularized CMSIS-DSP integration.
- Refactored CMake build script generator.
- Refactored NRF24 radio driver.
- Removal of deprecated TIPC XPCC backend.
- Removal of deprecated SDL display driver.

Features:

- Remove hardcoded OpenOCD programmer for some boards.
- AVR: size reporting.
- CMake: Support multi-repository builds.
- `HARDWARE_INIT` helper macro for linker section.

Fixes:

- STM32: Acknowledge external interrupt flags.
- STM32: Shared ADC interrupt.

New device drivers:

- BNO055 IMU driver as [`modm:driver:bno055`][].
- TLC594x PWM driver as [`modm:driver:tlc594x`][].
- APA102 RGB LED driver as [`modm:driver:apa102`][].
- SK6812 RGB LED driver as [`modm:driver:sk6812`][].

Known bugs:

- `lbuild build` and `lbuild clean` do not remove all previously generated files
  when the configuration changes. See [#285][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Benjamin Weps ([@nesos][])
- Carl Treudler ([@cajt][])
- Jörg Hoffmann ([@19joho66][]) 🎉
- Kaelin Laundry ([@WasabiFan][]) 🎉
- Linas Nikiperavicius ([@linasnikis][]) 🎉
- Niklas Hauser ([@salkinium][])
- Pavel Pletenev ([@ASMfreaK][])
- Sascha Schade ([@strongly-typed][])

<details>
<summary>Detailed changelog</summary>


#### 2019-08-07: Add APA102 and SK6812 LED drivers

PR [#267][] -> [72d5ae9][].  
Tested in hardware by [@salkinium][].

#### 2019-07-24: Refactor NRF24 radio driver

PR [#253][] -> [22867e0][].  
Tested in hardware by [@danielk][].

#### 2019-07-15: Refactor CMake build script generator

PR [#254][] -> [00471ca][].  
Tested in hardware by [@salkinium][].

#### 2019-07-15: Add TLC594x PWM driver

PR [#242][] -> [b570d07][].  
Tested in hardware by [@linasnikis][].

#### 2019-07-11: Add BNO055 IMU driver

PR [#191][] -> [a8edbe8][].  
Tested in hardware by [@salkinium][].

#### 2019-07-11: Modularize CMSIS-DSP

Breaking changes: You need to choose the required submodules.

PR [#241][] -> [022a60a][].  
Tested in hardware by [@salkinium][].

#### 2019-07-11: Remove hardcoding of OpenOCD programmer

PR [#240][] -> [afbd533][].  
Tested in hardware by [@salkinium][].

</details>


## 2019-07-01: Virtual 2019q2 release

This is a virtual release only for reference that covers everything from
2019-04-01.

Breaking changes:

- Upgrade to AWS a:FreeRTOS v10 with generic port to all Cortex-M devices.
- `modm::endl` does not flush the IOStream anymore.

Features:

- New printf implementation with better overall syntax support.
- Simple CRC32 implementation.
- Cortex-M: CrashCatcher integration for post-mortem debugging of HardFaults.
- Cortex-M: ITM driver with UART interface.
- Cortex-M: GNU Build ID integration.

Fixes:

- AVR: UART driver for some devices.

New development boards:

- Arduino NANO as [`modm:board:arduino-nano`][].
- NUCLEO-F446RE as [`modm:board:nucleo-f446re`][].

New device drivers:

- WS2812 RGB LED driver as [`modm:driver:ws2812`][].

Many thanks to all our contributors:

- Antal Szabó ([@Sh4rK][])
- Niklas Hauser ([@salkinium][])
- Pavel Pletenev ([@ASMfreaK][])
- Sascha Schade ([@strongly-typed][])
- Sebastian Birke ([@se-bi][])

<details>
<summary>Detailed changelog</summary>

#### 2019-06-06: Add NUCLEO-F446RE board and examples

PR [#228][] -> [9381fd0][].  
Tested in hardware by [@se-bi][].

#### 2019-06-06: Add GNU Build ID to firmware

PR [#219][] -> [a607613][].  
Tested in hardware by [@salkinium][].

#### 2019-05-26: Add ITM driver

PR [#218][] -> [47adfd6][].  
Tested in hardware by [@salkinium][].

#### 2019-05-14: Integrate CrashCatcher

Removes previous hard fault LED toggling in favor of much better solution.

PR [#210][] -> [4ab28fe][] with low impact on STM32 targets.  
Tested in hardware by [@salkinium][].

#### 2019-05-09: Upgrade to AWS a:FreeRTOS v10

Breaking changes: Previous port only worked on STM32F4 with our own patches.

PR [#198][] -> [66c0868][] with **high impact** on STM32F4 targets.  
Tested in hardware by [@salkinium][].

#### 2019-05-03: Refactor printf implementation

PR [#199][] -> [4ce1a47][] with low impact on all targets.  
Tested in hardware by [@salkinium][].

#### 2019-04-06: Add WS2812 RGB LED driver

PR [#190][] -> [a6b4186][].  
Tested in hardware by [@salkinium][].

</details>


## 2020-04-01: Virtual 2019q1 release

This is a virtual release only for reference that covers everything from
2019-01-01.

Breaking changes:

- All inheritable lbuild board configs are moved from `modm:board:*` to `modm:*`.
- Split `modm:platform:core` module into `modm:platform:cortex-m` module.
- Refactor SysTick and RCC module.

Features:

- Black Magic Probe upload support.
- STM32: RCC driver with enable()/disable() functions for clocks.
- Cortex-M: Add option to link with flash offset for bootloaders.
- STM32G0 support!

Fixes:

- HD44780: 4-bit initialization.
- NUCLEO-F303K8: Fix SystemClock for CAN.

New device drivers:

- PAT9125EL motion sensor driver as [`modm:driver:pat9125el`][].
- MAX7219 LED matrix driver as [`modm:driver:max7219`][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Christopher Durand ([@chris-durand][])
- Fabian Greif ([@dergraaf][])
- Niklas Hauser ([@salkinium][])
- Patrick Servello ([@patrick--][]) 🎉
- Pavel Pletenev ([@ASMfreaK][]) 🎉
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Sebastian Birke ([@se-bi][])
- Thomas Figueroa ([@OperativeF][]) 🎉
- Zawadniak Pedro ([@PDR5][]) 🎉

<details>
<summary>Detailed changelog</summary>


#### 2019-02-06: Add MAX7219 LED matrix driver

PR [#187][] -> [5dd598c][].  
Tested in hardware by [@dergraaf][].

#### 2019-03-26: Add MAX7219 LED matrix driver

PR [#187][] -> [5dd598c][].  
Tested in hardware by [@dergraaf][].

#### 2019-03-06: Add STM32G0 support

PR [#167][] -> [399a533][].  
Tested in hardware by [@salkinium][].

#### 2019-03-06: Refactor SysTick and RCC module

Breaking changes:

- `modm:platform:clock.cortex` -> `modm:platform:systick`.
- `Rcc::setFlashLatency(Frequency);` -> `Rcc::setFlashLatency<Frequency>();`.

PR [#180][] -> [c7b35ca][] with **high impact** on STM32 targets.  
Tested in hardware by [@salkinium][].

#### 2019-02-28: Add RCC driver

PR [#177][] -> [4a82a94][] with low impact on STM32 targets.  
Tested in hardware by [@salkinium][].

#### 2019-02-28: Move common Cortex-M code into own module

Breaking changes: Some options move to `modm:platform:cortex-m` module.

PR [#176][] -> [dee5ea2][] with **high impact** on STM32 targets.  
Tested in hardware by [@salkinium][].

#### 2019-02-20: Move lbuild board configs to repo namespace

Breaking changes: Config inheritance renamed from `modm:board:*` to `modm:*` .

PR [#171][] -> [564effa][] with **high impact** on all targets.  
Tested by [@salkinium][].

#### 2019-01-04: Add PAT9125EL motion sensor driver

PR [#136][] -> [4f25cdf][].  
Tested in hardware by [@chris-durand][].

</details>


## 2019-01-01: Virtual 2018q4 release

This is a virtual release only for reference that covers everything from
2018-10-01.

No breaking changes.

Features:

- SCons: Multi-repository build script generation.
- AVR: Add libstdc++
- Doxygen: Refactor Doxygen groups to match lbuild structure.
- STM32F0/F3/F7/L0: Add I2C driver.
- STM32L4: Add SPI (via USART) driver.
- STM32F0: Add ADC driver.

Fixes:

- STM32: Timer dead time register mask.
- STM32L4: ADC driver fixed for L4x2.

New device drivers:

- PCA9548A I2C multiplex driver as [`modm:driver:pca9548a`][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Antal Szabó ([@Sh4rK][])
- Benjamin Weps ([@nesos][]) 🎉
- Carl Treudler ([@cajt][])
- Christopher Durand ([@chris-durand][])
- Fabian Greif ([@dergraaf][])
- Jörg Hoffmann ([@19joho66][]) 🎉
- Kaelin Laundry ([@WasabiFan][]) 🎉
- Linas Nikiperavicius ([@linasnikis][]) 🎉
- Mike Wolfram ([@mikewolfram][]) 🎉
- Niklas Hauser ([@salkinium][])
- Niklas Meyer ([@Zweistein885][]) 🎉
- Patrick Servello ([@patrick--][]) 🎉
- Pavel Pletenev ([@ASMfreaK][]) 🎉
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Sebastian Birke ([@se-bi][])
- Thomas Figueroa ([@OperativeF][]) 🎉
- Zawadniak Pedro ([@PDR5][]) 🎉

<details>
<summary>Detailed changelog</summary>

#### 2019-11-26: Add PCA9548A I2C multiplex driver

PR [#81][] -> [77ae899][].  
Tested in hardware by [@strongly-typed][].

#### 2019-11-26: Add ADC driver for STM32F0

PR [#132][] -> [af2b352][].  
Tested in hardware by [@cajt][].

#### 2019-11-10: Add USART-SPI driver for STM32L4

PR [#122][] -> [544f6d3][].  
Tested in hardware by [@chris-durand][].

#### 2019-11-06: Add I2C driver for STM32F0/F3/F7/L0

PR [#118][] -> [e46e7df][].  
Tested in hardware by [@chris-durand][].

#### 2019-10-15: Refactor Doxygen groups to match lbuild structure

PR [#102][] -> [feb1f3c][].  
Tested by [@salkinium][].

#### 2019-10-10: Add libstdc++ subset for AVR

PR [#82][] -> [eba68a4][].  
Tested in hardware by [@chris-durand][].

</details>


## 2018-10-01: Virtual 2018q3 release

This is a virtual release only for reference that covers everything from
2018-07-01.

Breaking changes:

- Move build script generator modules from `modm:build.*` to `modm:build:*` .
- Move XPCC generator to own module `modm:communication:xpcc:generator`.

Features:

- Generate LED tables via lbuild.
- STM32F3/L4: Add comparator driver.
- Enable lbuild module for SAB2.
- OpenOCD customization via `openocd.cfg` file.
- Improved GDB TUI debugging with automatic background OpenOCD start/stop.
- A new Homepage!
- A lot of new module documentation.

Fixes:

- STM32: Compilation of ADC driver.
- ELF debug section cleanup.

New development boards:

- NUCLEO-F042K6 as [`modm:board:nucleo-f042k6`][].

Many thanks to all our contributors.
A special shoutout to first timers 🎉:

- Amarok McLion ([@amarokmclion][]) 🎉
- Antal Szabó ([@Sh4rK][])
- Benjamin Weps ([@nesos][]) 🎉
- Carl Treudler ([@cajt][])
- Christopher Durand ([@chris-durand][])
- Fabian Greif ([@dergraaf][])
- Jörg Hoffmann ([@19joho66][]) 🎉
- Kaelin Laundry ([@WasabiFan][]) 🎉
- Linas Nikiperavicius ([@linasnikis][]) 🎉
- Niklas Hauser ([@salkinium][])
- Niklas Meyer ([@Zweistein885][]) 🎉
- Patrick Servello ([@patrick--][]) 🎉
- Pavel Pletenev ([@ASMfreaK][]) 🎉
- Raphael Lehmann ([@rleh][])
- Sascha Schade ([@strongly-typed][])
- Sascha Schade (strongly-typed) 🎉
- Sebastian Birke ([@se-bi][]) 🎉
- Thomas Figueroa ([@OperativeF][]) 🎉
- Zawadniak Pedro ([@PDR5][]) 🎉

<details>
<summary>Detailed changelog</summary>

#### 2019-08-08: Move XPCC generator to own module

PR [#58][] -> [cbbf3f6][].  
Tested by [@salkinium][].

#### 2019-07-28: Add NUCLEO-F042K6 board

PR [#43][] -> [fd7b7a3][].  
Tested in hardware by [@cajt][].

#### 2019-07-17: Add STM32F3/L4 comparator driver.

PR [#41][] -> [10fdc3f][].  
Tested in hardware by [@rleh][].

</details>


<!--/releases-->

## 2018q2 release

The predecessor to modm was [xpcc](https://github.com/roboterclubaachen/xpcc),
please check the [xpcc changelog][xpcc_changelog] for releases up to 2018q2.

During the transition from xpcc to modm from 2016 to 2018 there were many
breaking changes with an overview available in the [porting guide from xpcc to
modm][porting_guide].

Please note that contributions from xpcc were continuously ported to modm.

[porting_guide]: https://github.com/modm-io/modm/blob/c45d0a68/docs/porting_xpcc_to_modm.md
[xpcc_changelog]: https://github.com/roboterclubaachen/xpcc/blob/develop/CHANGELOG.md

<!--links-->

[2021q1]: https://github.com/modm-io/modm/releases/tag/2021q1
[2021q2]: https://github.com/modm-io/modm/releases/tag/2021q2
[2021q3]: https://github.com/modm-io/modm/releases/tag/2021q3
[2021q4]: https://github.com/modm-io/modm/releases/tag/2021q4
[2022q1]: https://github.com/modm-io/modm/releases/tag/2022q1
[2022q2]: https://github.com/modm-io/modm/releases/tag/2022q2
[2022q3]: https://github.com/modm-io/modm/releases/tag/2022q3
[2022q4]: https://github.com/modm-io/modm/releases/tag/2022q4
[2023q1]: https://github.com/modm-io/modm/releases/tag/2023q1
[2023q2]: https://github.com/modm-io/modm/releases/tag/2023q2
[2023q3]: https://github.com/modm-io/modm/releases/tag/2023q3
[2023q4]: https://github.com/modm-io/modm/releases/tag/2023q4
[2024q1]: https://github.com/modm-io/modm/releases/tag/2024q1
[2024q2]: https://github.com/modm-io/modm/releases/tag/2024q2
[2024q3]: https://github.com/modm-io/modm/releases/tag/2024q3
[2024q4]: https://github.com/modm-io/modm/releases/tag/2024q4
[2025q1]: https://github.com/modm-io/modm/releases/tag/2025q1
[2025q2]: https://github.com/modm-io/modm/releases/tag/2025q2
[2025q3]: https://github.com/modm-io/modm/releases/tag/2025q3
[2025q4]: https://github.com/modm-io/modm/releases/tag/2025q4
[2026q1]: https://github.com/modm-io/modm/releases/tag/2026q1
[2026q2]: https://github.com/modm-io/modm/releases/tag/2026q2
[2026q3]: https://github.com/modm-io/modm/releases/tag/2026q3
[2026q4]: https://github.com/modm-io/modm/releases/tag/2026q4

[@19joho66]: https://github.com/19joho66
[@ASMfreaK]: https://github.com/ASMfreaK
[@Apehaenger]: https://github.com/Apehaenger
[@Artiom9]: https://github.com/Artiom9
[@FelixPetriconi]: https://github.com/FelixPetriconi
[@JKazem]: https://github.com/JKazem
[@Javask]: https://github.com/Javask
[@JeyRunner]: https://github.com/JeyRunner
[@MatthewMArnold]: https://github.com/MatthewMArnold
[@OperativeF]: https://github.com/OperativeF
[@PDR5]: https://github.com/PDR5
[@SgtPepperFTW]: https://github.com/SgtPepperFTW
[@Sh4rK]: https://github.com/Sh4rK
[@StevenMacias]: https://github.com/StevenMacias
[@Tecnologic]: https://github.com/Tecnologic
[@TomSaw]: https://github.com/TomSaw
[@TudorFanaru18]: https://github.com/TudorFanaru18
[@WasabiFan]: https://github.com/WasabiFan
[@XDjackieXD]: https://github.com/XDjackieXD
[@Zweistein885]: https://github.com/Zweistein885
[@amarokmclion]: https://github.com/amarokmclion
[@andryblack]: https://github.com/andryblack
[@becseya]: https://github.com/becseya
[@bid-p]: https://github.com/bid-p
[@cajt]: https://github.com/cajt
[@calebchalmers]: https://github.com/calebchalmers
[@ceremcem]: https://github.com/ceremcem
[@chris-durand]: https://github.com/chris-durand
[@cocasema]: https://github.com/cocasema
[@daniel-k]: https://github.com/daniel-k
[@danielk]: https://github.com/danielk
[@delphi]: https://github.com/delphi
[@dergraaf]: https://github.com/dergraaf
[@dhebbeker]: https://github.com/dhebbeker
[@dokee39]: https://github.com/dokee39
[@el-han]: https://github.com/el-han
[@frnktank]: https://github.com/frnktank
[@gueldenstone]: https://github.com/gueldenstone
[@henrikssn]: https://github.com/henrikssn
[@hshose]: https://github.com/hshose
[@jasa]: https://github.com/jasa
[@jensboe]: https://github.com/jensboe
[@jgmess-dlr]: https://github.com/jgmess-dlr
[@joelsa]: https://github.com/joelsa
[@kapacuk]: https://github.com/kapacuk
[@kikass13]: https://github.com/kikass13
[@klsc-zeat]: https://github.com/klsc-zeat
[@lgili]: https://github.com/lgili
[@linasnikis]: https://github.com/linasnikis
[@lmoesch]: https://github.com/lmoesch
[@lukh]: https://github.com/lukh
[@luxarf]: https://github.com/luxarf
[@marinauterion]: https://github.com/marinauterion
[@maschull106]: https://github.com/maschull106
[@mat-kie]: https://github.com/mat-kie
[@mbait]: https://github.com/mbait
[@mcbridejc]: https://github.com/mcbridejc
[@mikewolfram]: https://github.com/mikewolfram
[@minco3]: https://github.com/minco3
[@nesos]: https://github.com/nesos
[@nicoBruhn]: https://github.com/nicoBruhn
[@odinthenerd]: https://github.com/odinthenerd
[@patrick--]: https://github.com/patrick--
[@rasmuskleist]: https://github.com/rasmuskleist
[@rleh]: https://github.com/rleh
[@salkinium]: https://github.com/salkinium
[@sarahvilete]: https://github.com/sarahvilete
[@se-bi]: https://github.com/se-bi
[@ser-plu]: https://github.com/ser-plu
[@strongly-typed]: https://github.com/strongly-typed
[@tarush53]: https://github.com/tarush53
[@tomsaw]: https://github.com/tomsaw
[@twasilczyk]: https://github.com/twasilczyk
[@twast92]: https://github.com/twast92
[@victorandrehc]: https://github.com/victorandrehc
[@vishwamartur]: https://github.com/vishwamartur
[@xgzeng]: https://github.com/xgzeng

[`modm:board:arduino-nano`]: https://modm.io/reference/module/modm-board-arduino-nano
[`modm:board:devebox-stm32f4xx`]: https://modm.io/reference/module/modm-board-devebox-stm32f4xx
[`modm:board:devebox-stm32h750vb`]: https://modm.io/reference/module/modm-board-devebox-stm32h750vb
[`modm:board:disco-f723ie`]: https://modm.io/reference/module/modm-board-disco-f723ie
[`modm:board:disco-g071rb`]: https://modm.io/reference/module/modm-board-disco-g071rb
[`modm:board:feather-m0`]: https://modm.io/reference/module/modm-board-feather-m0
[`modm:board:feather-rp2040`]: https://modm.io/reference/module/modm-board-feather-rp2040
[`modm:board:hosted`]: https://modm.io/reference/module/modm-board-hosted
[`modm:board:mega-2560-pro`]: https://modm.io/reference/module/modm-board-mega-2560-pro
[`modm:board:nucleo-c031c6`]: https://modm.io/reference/module/modm-board-nucleo-c031c6
[`modm:board:nucleo-c5a3zg`]: https://modm.io/reference/module/modm-board-nucleo-c5a3zg
[`modm:board:nucleo-f042k6`]: https://modm.io/reference/module/modm-board-nucleo-f042k6
[`modm:board:nucleo-f072rb`]: https://modm.io/reference/module/modm-board-nucleo-f072rb
[`modm:board:nucleo-f091rc`]: https://modm.io/reference/module/modm-board-nucleo-f091rc
[`modm:board:nucleo-f303re`]: https://modm.io/reference/module/modm-board-nucleo-f303re
[`modm:board:nucleo-f334r8`]: https://modm.io/reference/module/modm-board-nucleo-f334r8
[`modm:board:nucleo-f439zi`]: https://modm.io/reference/module/modm-board-nucleo-f439zi
[`modm:board:nucleo-f446re`]: https://modm.io/reference/module/modm-board-nucleo-f446re
[`modm:board:nucleo-f446ze`]: https://modm.io/reference/module/modm-board-nucleo-f446ze
[`modm:board:nucleo-f767zi`]: https://modm.io/reference/module/modm-board-nucleo-f767zi
[`modm:board:nucleo-g431kb`]: https://modm.io/reference/module/modm-board-nucleo-g431kb
[`modm:board:nucleo-g431rb`]: https://modm.io/reference/module/modm-board-nucleo-g431rb
[`modm:board:nucleo-g474re`]: https://modm.io/reference/module/modm-board-nucleo-g474re
[`modm:board:nucleo-g564re`]: https://modm.io/reference/module/modm-board-nucleo-g564re
[`modm:board:nucleo-h723zg`]: https://modm.io/reference/module/modm-board-nucleo-h723zg
[`modm:board:nucleo-h743zi`]: https://modm.io/reference/module/modm-board-nucleo-h743zi
[`modm:board:nucleo-h745zi-q`]: https://modm.io/reference/module/modm-board-nucleo-h745zi-q
[`modm:board:nucleo-h7a3zi-q`]: https://modm.io/reference/module/modm-board-nucleo-h7a3zi-q
[`modm:board:nucleo-h7s3l8`]: https://modm.io/reference/module/modm-board-nucleo-h7s3l8
[`modm:board:nucleo-l031k6`]: https://modm.io/reference/module/modm-board-nucleo-l031k6
[`modm:board:nucleo-l053r8`]: https://modm.io/reference/module/modm-board-nucleo-l053r8
[`modm:board:nucleo-l452re`]: https://modm.io/reference/module/modm-board-nucleo-l452re
[`modm:board:nucleo-l496zg-p`]: https://modm.io/reference/module/modm-board-nucleo-l496zg-p
[`modm:board:nucleo-l4r5zi`]: https://modm.io/reference/module/modm-board-nucleo-l4r5zi
[`modm:board:nucleo-l552ze-q`]: https://modm.io/reference/module/modm-board-nucleo-l552ze-q
[`modm:board:nucleo-u5a5zj-q`]: https://modm.io/reference/module/modm-board-nucleo-u5a5zj-q
[`modm:board:raspberrypi`]: https://modm.io/reference/module/modm-board-raspberrypi
[`modm:board:rp-pico2`]: https://modm.io/reference/module/modm-board-rp-pico2
[`modm:board:rp-pico`]: https://modm.io/reference/module/modm-board-rp-pico
[`modm:board:samd21-mini`]: https://modm.io/reference/module/modm-board-samd21-mini
[`modm:board:samd21-xplained-pro`]: https://modm.io/reference/module/modm-board-samd21-xplained-pro
[`modm:board:same54-xplained-pro`]: https://modm.io/reference/module/modm-board-same54-xplained-pro
[`modm:board:same70-xplained`]: https://modm.io/reference/module/modm-board-same70-xplained
[`modm:board:samg55-xplained-pro`]: https://modm.io/reference/module/modm-board-samg55-xplained-pro
[`modm:board:samv71-xplained-ultra`]: https://modm.io/reference/module/modm-board-samv71-xplained-ultra
[`modm:board:srxe`]: https://modm.io/reference/module/modm-board-srxe
[`modm:board:stm32_f32ve`]: https://modm.io/reference/module/modm-board-stm32_f32ve
[`modm:board:thingplus-rp2040`]: https://modm.io/reference/module/modm-board-thingplus-rp2040
[`modm:board:weact-c011f6`]: https://modm.io/reference/module/modm-board-weact-c011f6
[`modm:board:weact-g030f6`]: https://modm.io/reference/module/modm-board-weact-g030f6
[`modm:board:weact-g0b1cb`]: https://modm.io/reference/module/modm-board-weact-g0b1cb
[`modm:board:weact-h7r3z8`]: https://modm.io/reference/module/modm-board-weact-h7r3z8
[`modm:disco-f401vc`]: https://modm.io/reference/module/modm-disco-f401vc
[`modm:disco-f411ve`]: https://modm.io/reference/module/modm-disco-f411ve
[`modm:disco-f469ni:b-03`]: https://modm.io/reference/module/modm-disco-f469ni-b-03
[`modm:driver:adis16470`]: https://modm.io/reference/module/modm-driver-adis16470
[`modm:driver:ads7828`]: https://modm.io/reference/module/modm-driver-ads7828
[`modm:driver:ads816x`]: https://modm.io/reference/module/modm-driver-ads816x
[`modm:driver:ads868x`]: https://modm.io/reference/module/modm-driver-ads868x
[`modm:driver:adxl345`]: https://modm.io/reference/module/modm-driver-adxl345
[`modm:driver:apa102`]: https://modm.io/reference/module/modm-driver-apa102
[`modm:driver:as5047`]: https://modm.io/reference/module/modm-driver-as5047
[`modm:driver:as5600`]: https://modm.io/reference/module/modm-driver-as5600
[`modm:driver:at21csx1`]: https://modm.io/reference/module/modm-driver-at21csx1
[`modm:driver:at24mac402`]: https://modm.io/reference/module/modm-driver-at24mac402
[`modm:driver:block.device:spi.stack.flash`]: https://modm.io/reference/module/modm-driver-block-device-spi-stack-flash
[`modm:driver:bmi088`]: https://modm.io/reference/module/modm-driver-bmi088
[`modm:driver:bmi270`]: https://modm.io/reference/module/modm-driver-bmi270
[`modm:driver:bmp581`]: https://modm.io/reference/module/modm-driver-bmp581
[`modm:driver:bno055`]: https://modm.io/reference/module/modm-driver-bno055
[`modm:driver:cat24aa`]: https://modm.io/reference/module/modm-driver-cat24aa
[`modm:driver:cycle_counter`]: https://modm.io/reference/module/modm-driver-cycle_counter
[`modm:driver:dw3110`]: https://modm.io/reference/module/modm-driver-dw3110
[`modm:driver:encoder.output`]: https://modm.io/reference/module/modm-driver-encoder-output
[`modm:driver:encoder_input.bitbang`]: https://modm.io/reference/module/modm-driver-encoder_input-bitbang
[`modm:driver:encoder_input`]: https://modm.io/reference/module/modm-driver-encoder_input
[`modm:driver:gpio-sampler`]: https://modm.io/reference/module/modm-driver-gpio-sampler
[`modm:driver:ili9341`]: https://modm.io/reference/module/modm-driver-ili9341
[`modm:driver:is31fl3733`]: https://modm.io/reference/module/modm-driver-is31fl3733
[`modm:driver:iwr6843aop`]: https://modm.io/reference/module/modm-driver-iwr6843aop
[`modm:driver:ixm42xxx`]: https://modm.io/reference/module/modm-driver-ixm42xxx
[`modm:driver:lan8720a`]: https://modm.io/reference/module/modm-driver-lan8720a
[`modm:driver:lis3mdl`]: https://modm.io/reference/module/modm-driver-lis3mdl
[`modm:driver:logic_analyzer`]: https://modm.io/reference/module/modm-driver-logic_analyzer
[`modm:driver:lp503x`]: https://modm.io/reference/module/modm-driver-lp503x
[`modm:driver:lsm6ds33`]: https://modm.io/reference/module/modm-driver-lsm6ds33
[`modm:driver:lsm6dso`]: https://modm.io/reference/module/modm-driver-lsm6dso
[`modm:driver:ltc2497`]: https://modm.io/reference/module/modm-driver-ltc2497
[`modm:driver:ltc2499`]: https://modm.io/reference/module/modm-driver-ltc2499
[`modm:driver:max14661`]: https://modm.io/reference/module/modm-driver-max14661
[`modm:driver:max31865`]: https://modm.io/reference/module/modm-driver-max31865
[`modm:driver:max7219`]: https://modm.io/reference/module/modm-driver-max7219
[`modm:driver:mc33xs2410`]: https://modm.io/reference/module/modm-driver-mc33xs2410
[`modm:driver:mcp23x08`]: https://modm.io/reference/module/modm-driver-mcp23x08
[`modm:driver:mcp3008`]: https://modm.io/reference/module/modm-driver-mcp3008
[`modm:driver:mcp7941x`]: https://modm.io/reference/module/modm-driver-mcp7941x
[`modm:driver:mcp990x`]: https://modm.io/reference/module/modm-driver-mcp990x
[`modm:driver:mmc5603`]: https://modm.io/reference/module/modm-driver-mmc5603
[`modm:driver:ms5837`]: https://modm.io/reference/module/modm-driver-ms5837
[`modm:driver:pat9125el`]: https://modm.io/reference/module/modm-driver-pat9125el
[`modm:driver:pca9548a`]: https://modm.io/reference/module/modm-driver-pca9548a
[`modm:driver:pcal6524`]: https://modm.io/reference/module/modm-driver-pcal6524
[`modm:driver:qmc5883l`]: https://modm.io/reference/module/modm-driver-qmc5883l
[`modm:driver:sh1106`]: https://modm.io/reference/module/modm-driver-sh1106
[`modm:driver:sk6812`]: https://modm.io/reference/module/modm-driver-sk6812
[`modm:driver:sk9822`]: https://modm.io/reference/module/modm-driver-sk9822
[`modm:driver:st7586s`]: https://modm.io/reference/module/modm-driver-st7586s
[`modm:driver:st7789`]: https://modm.io/reference/module/modm-driver-st7789
[`modm:driver:stts22h`]: https://modm.io/reference/module/modm-driver-stts22h
[`modm:driver:stusb4500`]: https://modm.io/reference/module/modm-driver-stusb4500
[`modm:driver:sx1276`]: https://modm.io/reference/module/modm-driver-sx1276
[`modm:driver:sx128x`]: https://modm.io/reference/module/modm-driver-sx128x
[`modm:driver:tlc594x`]: https://modm.io/reference/module/modm-driver-tlc594x
[`modm:driver:tmp12x`]: https://modm.io/reference/module/modm-driver-tmp12x
[`modm:driver:touch2046`]: https://modm.io/reference/module/modm-driver-touch2046
[`modm:driver:usb3803`]: https://modm.io/reference/module/modm-driver-usb3803
[`modm:driver:vl53:vl53l5cx`]: https://modm.io/reference/module/modm-driver-vl53-vl53l5cx
[`modm:driver:vl53:vl53lmz`]: https://modm.io/reference/module/modm-driver-vl53-vl53lmz
[`modm:driver:ws2812`]: https://modm.io/reference/module/modm-driver-ws2812
[`modm:feather-m4`]: https://modm.io/reference/module/modm-feather-m4
[`modm:nrf51422-dk`]: https://modm.io/reference/module/modm-nrf51422-dk
[`modm:nrf52840-dk`]: https://modm.io/reference/module/modm-nrf52840-dk
[`modm:nrf5340-dk`]: https://modm.io/reference/module/modm-nrf5340-dk
[`modm:nucleo-f207zg`]: https://modm.io/reference/module/modm-nucleo-f207zg
[`modm:nucleo-f722ze`]: https://modm.io/reference/module/modm-nucleo-f722ze
[`modm:nucleo-g070rb`]: https://modm.io/reference/module/modm-nucleo-g070rb
[`modm:nucleo-h503rb`]: https://modm.io/reference/module/modm-nucleo-h503rb
[`modm:nucleo-h533re`]: https://modm.io/reference/module/modm-nucleo-h533re
[`modm:nucleo-h563zi`]: https://modm.io/reference/module/modm-nucleo-h563zi
[`modm:nucleo-h743zi2`]: https://modm.io/reference/module/modm-nucleo-h743zi2
[`modm:nucleo-h753zi`]: https://modm.io/reference/module/modm-nucleo-h753zi
[`modm:nucleo-u083rc`]: https://modm.io/reference/module/modm-nucleo-u083rc
[`modm:nucleo-u385rg-q`]: https://modm.io/reference/module/modm-nucleo-u385rg-q
[`modm:nucleo-u575zi-q`]: https://modm.io/reference/module/modm-nucleo-u575zi-q
[`modm:platform:ubsan`]: https://modm.io/reference/module/modm-platform-ubsan
[`modm:weact-h503cb`]: https://modm.io/reference/module/modm-weact-h503cb
[`modm:weact-h503rb`]: https://modm.io/reference/module/modm-weact-h503rb
[`modm:weact-h523ce`]: https://modm.io/reference/module/modm-weact-h523ce
[`modm:weact-h562rg`]: https://modm.io/reference/module/modm-weact-h562rg
[`modm:weact-u585ci`]: https://modm.io/reference/module/modm-weact-u585ci

[#1001]: https://github.com/modm-io/modm/pull/1001
[#1009]: https://github.com/modm-io/modm/pull/1009
[#1010]: https://github.com/modm-io/modm/pull/1010
[#1012]: https://github.com/modm-io/modm/pull/1012
[#1017]: https://github.com/modm-io/modm/pull/1017
[#1018]: https://github.com/modm-io/modm/pull/1018
[#1026]: https://github.com/modm-io/modm/pull/1026
[#1028]: https://github.com/modm-io/modm/pull/1028
[#102]: https://github.com/modm-io/modm/pull/102
[#1032]: https://github.com/modm-io/modm/pull/1032
[#1036]: https://github.com/modm-io/modm/pull/1036
[#1037]: https://github.com/modm-io/modm/pull/1037
[#1038]: https://github.com/modm-io/modm/pull/1038
[#1040]: https://github.com/modm-io/modm/pull/1040
[#1044]: https://github.com/modm-io/modm/pull/1044
[#1048]: https://github.com/modm-io/modm/pull/1048
[#1049]: https://github.com/modm-io/modm/pull/1049
[#1050]: https://github.com/modm-io/modm/pull/1050
[#1051]: https://github.com/modm-io/modm/pull/1051
[#1052]: https://github.com/modm-io/modm/pull/1052
[#1053]: https://github.com/modm-io/modm/pull/1053
[#1054]: https://github.com/modm-io/modm/pull/1054
[#1063]: https://github.com/modm-io/modm/pull/1063
[#1066]: https://github.com/modm-io/modm/pull/1066
[#1079]: https://github.com/modm-io/modm/pull/1079
[#1088]: https://github.com/modm-io/modm/pull/1088
[#1111]: https://github.com/modm-io/modm/pull/1111
[#1112]: https://github.com/modm-io/modm/pull/1112
[#1113]: https://github.com/modm-io/modm/pull/1113
[#1114]: https://github.com/modm-io/modm/pull/1114
[#1115]: https://github.com/modm-io/modm/pull/1115
[#1116]: https://github.com/modm-io/modm/pull/1116
[#1117]: https://github.com/modm-io/modm/pull/1117
[#1118]: https://github.com/modm-io/modm/pull/1118
[#1120]: https://github.com/modm-io/modm/pull/1120
[#1125]: https://github.com/modm-io/modm/pull/1125
[#1126]: https://github.com/modm-io/modm/pull/1126
[#1127]: https://github.com/modm-io/modm/pull/1127
[#1134]: https://github.com/modm-io/modm/pull/1134
[#1135]: https://github.com/modm-io/modm/pull/1135
[#1136]: https://github.com/modm-io/modm/pull/1136
[#1138]: https://github.com/modm-io/modm/pull/1138
[#1140]: https://github.com/modm-io/modm/pull/1140
[#1143]: https://github.com/modm-io/modm/pull/1143
[#1146]: https://github.com/modm-io/modm/pull/1146
[#1148]: https://github.com/modm-io/modm/pull/1148
[#1153]: https://github.com/modm-io/modm/pull/1153
[#1156]: https://github.com/modm-io/modm/pull/1156
[#1164]: https://github.com/modm-io/modm/pull/1164
[#1166]: https://github.com/modm-io/modm/pull/1166
[#1168]: https://github.com/modm-io/modm/pull/1168
[#1171]: https://github.com/modm-io/modm/pull/1171
[#1172]: https://github.com/modm-io/modm/pull/1172
[#1175]: https://github.com/modm-io/modm/pull/1175
[#1184]: https://github.com/modm-io/modm/pull/1184
[#1188]: https://github.com/modm-io/modm/pull/1188
[#118]: https://github.com/modm-io/modm/pull/118
[#1195]: https://github.com/modm-io/modm/pull/1195
[#1196]: https://github.com/modm-io/modm/pull/1196
[#1204]: https://github.com/modm-io/modm/pull/1204
[#1206]: https://github.com/modm-io/modm/pull/1206
[#1209]: https://github.com/modm-io/modm/pull/1209
[#1210]: https://github.com/modm-io/modm/pull/1210
[#1219]: https://github.com/modm-io/modm/pull/1219
[#122]: https://github.com/modm-io/modm/pull/122
[#1232]: https://github.com/modm-io/modm/pull/1232
[#1239]: https://github.com/modm-io/modm/pull/1239
[#1242]: https://github.com/modm-io/modm/pull/1242
[#1248]: https://github.com/modm-io/modm/pull/1248
[#1249]: https://github.com/modm-io/modm/pull/1249
[#1252]: https://github.com/modm-io/modm/pull/1252
[#1255]: https://github.com/modm-io/modm/pull/1255
[#1260]: https://github.com/modm-io/modm/pull/1260
[#1264]: https://github.com/modm-io/modm/pull/1264
[#1274]: https://github.com/modm-io/modm/pull/1274
[#1275]: https://github.com/modm-io/modm/pull/1275
[#1279]: https://github.com/modm-io/modm/pull/1279
[#1281]: https://github.com/modm-io/modm/pull/1281
[#1282]: https://github.com/modm-io/modm/pull/1282
[#1284]: https://github.com/modm-io/modm/pull/1284
[#1285]: https://github.com/modm-io/modm/pull/1285
[#1290]: https://github.com/modm-io/modm/pull/1290
[#1293]: https://github.com/modm-io/modm/pull/1293
[#1296]: https://github.com/modm-io/modm/pull/1296
[#1300]: https://github.com/modm-io/modm/pull/1300
[#1306]: https://github.com/modm-io/modm/pull/1306
[#1311]: https://github.com/modm-io/modm/pull/1311
[#1317]: https://github.com/modm-io/modm/pull/1317
[#1318]: https://github.com/modm-io/modm/pull/1318
[#1320]: https://github.com/modm-io/modm/pull/1320
[#1321]: https://github.com/modm-io/modm/pull/1321
[#1322]: https://github.com/modm-io/modm/pull/1322
[#1323]: https://github.com/modm-io/modm/pull/1323
[#1324]: https://github.com/modm-io/modm/pull/1324
[#1326]: https://github.com/modm-io/modm/pull/1326
[#1327]: https://github.com/modm-io/modm/pull/1327
[#1329]: https://github.com/modm-io/modm/pull/1329
[#132]: https://github.com/modm-io/modm/pull/132
[#1330]: https://github.com/modm-io/modm/pull/1330
[#1331]: https://github.com/modm-io/modm/pull/1331
[#1332]: https://github.com/modm-io/modm/pull/1332
[#1333]: https://github.com/modm-io/modm/pull/1333
[#1336]: https://github.com/modm-io/modm/pull/1336
[#1339]: https://github.com/modm-io/modm/pull/1339
[#1340]: https://github.com/modm-io/modm/pull/1340
[#1341]: https://github.com/modm-io/modm/pull/1341
[#1342]: https://github.com/modm-io/modm/pull/1342
[#1345]: https://github.com/modm-io/modm/pull/1345
[#1347]: https://github.com/modm-io/modm/pull/1347
[#1348]: https://github.com/modm-io/modm/pull/1348
[#1349]: https://github.com/modm-io/modm/pull/1349
[#1351]: https://github.com/modm-io/modm/pull/1351
[#1353]: https://github.com/modm-io/modm/pull/1353
[#1354]: https://github.com/modm-io/modm/pull/1354
[#1356]: https://github.com/modm-io/modm/pull/1356
[#1358]: https://github.com/modm-io/modm/pull/1358
[#1360]: https://github.com/modm-io/modm/pull/1360
[#1361]: https://github.com/modm-io/modm/pull/1361
[#1362]: https://github.com/modm-io/modm/pull/1362
[#136]: https://github.com/modm-io/modm/pull/136
[#1372]: https://github.com/modm-io/modm/pull/1372
[#1375]: https://github.com/modm-io/modm/pull/1375
[#1378]: https://github.com/modm-io/modm/pull/1378
[#1382]: https://github.com/modm-io/modm/pull/1382
[#1383]: https://github.com/modm-io/modm/pull/1383
[#1386]: https://github.com/modm-io/modm/pull/1386
[#1387]: https://github.com/modm-io/modm/pull/1387
[#1388]: https://github.com/modm-io/modm/pull/1388
[#1389]: https://github.com/modm-io/modm/pull/1389
[#1393]: https://github.com/modm-io/modm/pull/1393
[#1394]: https://github.com/modm-io/modm/pull/1394
[#1395]: https://github.com/modm-io/modm/pull/1395
[#1396]: https://github.com/modm-io/modm/pull/1396
[#1397]: https://github.com/modm-io/modm/pull/1397
[#1399]: https://github.com/modm-io/modm/pull/1399
[#1400]: https://github.com/modm-io/modm/pull/1400
[#1401]: https://github.com/modm-io/modm/pull/1401
[#1402]: https://github.com/modm-io/modm/pull/1402
[#1403]: https://github.com/modm-io/modm/pull/1403
[#1404]: https://github.com/modm-io/modm/pull/1404
[#1406]: https://github.com/modm-io/modm/pull/1406
[#1407]: https://github.com/modm-io/modm/pull/1407
[#1408]: https://github.com/modm-io/modm/pull/1408
[#1410]: https://github.com/modm-io/modm/pull/1410
[#1411]: https://github.com/modm-io/modm/pull/1411
[#1412]: https://github.com/modm-io/modm/pull/1412
[#1415]: https://github.com/modm-io/modm/pull/1415
[#1416]: https://github.com/modm-io/modm/pull/1416
[#1418]: https://github.com/modm-io/modm/pull/1418
[#1419]: https://github.com/modm-io/modm/pull/1419
[#1420]: https://github.com/modm-io/modm/pull/1420
[#1421]: https://github.com/modm-io/modm/pull/1421
[#1423]: https://github.com/modm-io/modm/pull/1423
[#1424]: https://github.com/modm-io/modm/pull/1424
[#1425]: https://github.com/modm-io/modm/pull/1425
[#1426]: https://github.com/modm-io/modm/pull/1426
[#1427]: https://github.com/modm-io/modm/pull/1427
[#1428]: https://github.com/modm-io/modm/pull/1428
[#1429]: https://github.com/modm-io/modm/pull/1429
[#1431]: https://github.com/modm-io/modm/pull/1431
[#1432]: https://github.com/modm-io/modm/pull/1432
[#1433]: https://github.com/modm-io/modm/pull/1433
[#1434]: https://github.com/modm-io/modm/pull/1434
[#1435]: https://github.com/modm-io/modm/pull/1435
[#1436]: https://github.com/modm-io/modm/pull/1436
[#1437]: https://github.com/modm-io/modm/pull/1437
[#1438]: https://github.com/modm-io/modm/pull/1438
[#1439]: https://github.com/modm-io/modm/pull/1439
[#1440]: https://github.com/modm-io/modm/pull/1440
[#1441]: https://github.com/modm-io/modm/pull/1441
[#1443]: https://github.com/modm-io/modm/pull/1443
[#1444]: https://github.com/modm-io/modm/pull/1444
[#1445]: https://github.com/modm-io/modm/pull/1445
[#1446]: https://github.com/modm-io/modm/pull/1446
[#1447]: https://github.com/modm-io/modm/pull/1447
[#1448]: https://github.com/modm-io/modm/pull/1448
[#1449]: https://github.com/modm-io/modm/pull/1449
[#1450]: https://github.com/modm-io/modm/pull/1450
[#1451]: https://github.com/modm-io/modm/pull/1451
[#1452]: https://github.com/modm-io/modm/pull/1452
[#1454]: https://github.com/modm-io/modm/pull/1454
[#1455]: https://github.com/modm-io/modm/pull/1455
[#1456]: https://github.com/modm-io/modm/pull/1456
[#1457]: https://github.com/modm-io/modm/pull/1457
[#1458]: https://github.com/modm-io/modm/pull/1458
[#1459]: https://github.com/modm-io/modm/pull/1459
[#1460]: https://github.com/modm-io/modm/pull/1460
[#1461]: https://github.com/modm-io/modm/pull/1461
[#1462]: https://github.com/modm-io/modm/pull/1462
[#1463]: https://github.com/modm-io/modm/pull/1463
[#1464]: https://github.com/modm-io/modm/pull/1464
[#1465]: https://github.com/modm-io/modm/pull/1465
[#1466]: https://github.com/modm-io/modm/pull/1466
[#1467]: https://github.com/modm-io/modm/pull/1467
[#1468]: https://github.com/modm-io/modm/pull/1468
[#1469]: https://github.com/modm-io/modm/pull/1469
[#1470]: https://github.com/modm-io/modm/pull/1470
[#1471]: https://github.com/modm-io/modm/pull/1471
[#1472]: https://github.com/modm-io/modm/pull/1472
[#1473]: https://github.com/modm-io/modm/pull/1473
[#1474]: https://github.com/modm-io/modm/pull/1474
[#153]: https://github.com/modm-io/modm/pull/153
[#167]: https://github.com/modm-io/modm/pull/167
[#171]: https://github.com/modm-io/modm/pull/171
[#176]: https://github.com/modm-io/modm/pull/176
[#177]: https://github.com/modm-io/modm/pull/177
[#180]: https://github.com/modm-io/modm/pull/180
[#187]: https://github.com/modm-io/modm/pull/187
[#190]: https://github.com/modm-io/modm/pull/190
[#191]: https://github.com/modm-io/modm/pull/191
[#194]: https://github.com/modm-io/modm/pull/194
[#198]: https://github.com/modm-io/modm/pull/198
[#199]: https://github.com/modm-io/modm/pull/199
[#210]: https://github.com/modm-io/modm/pull/210
[#217]: https://github.com/modm-io/modm/pull/217
[#218]: https://github.com/modm-io/modm/pull/218
[#219]: https://github.com/modm-io/modm/pull/219
[#228]: https://github.com/modm-io/modm/pull/228
[#240]: https://github.com/modm-io/modm/pull/240
[#241]: https://github.com/modm-io/modm/pull/241
[#242]: https://github.com/modm-io/modm/pull/242
[#253]: https://github.com/modm-io/modm/pull/253
[#254]: https://github.com/modm-io/modm/pull/254
[#267]: https://github.com/modm-io/modm/pull/267
[#285]: https://github.com/modm-io/modm/pull/285
[#287]: https://github.com/modm-io/modm/pull/287
[#302]: https://github.com/modm-io/modm/pull/302
[#306]: https://github.com/modm-io/modm/pull/306
[#310]: https://github.com/modm-io/modm/pull/310
[#318]: https://github.com/modm-io/modm/pull/318
[#321]: https://github.com/modm-io/modm/pull/321
[#326]: https://github.com/modm-io/modm/pull/326
[#343]: https://github.com/modm-io/modm/pull/343
[#346]: https://github.com/modm-io/modm/pull/346
[#351]: https://github.com/modm-io/modm/pull/351
[#361]: https://github.com/modm-io/modm/pull/361
[#364]: https://github.com/modm-io/modm/pull/364
[#366]: https://github.com/modm-io/modm/pull/366
[#371]: https://github.com/modm-io/modm/pull/371
[#372]: https://github.com/modm-io/modm/pull/372
[#374]: https://github.com/modm-io/modm/pull/374
[#376]: https://github.com/modm-io/modm/pull/376
[#382]: https://github.com/modm-io/modm/pull/382
[#395]: https://github.com/modm-io/modm/pull/395
[#396]: https://github.com/modm-io/modm/pull/396
[#400]: https://github.com/modm-io/modm/pull/400
[#417]: https://github.com/modm-io/modm/pull/417
[#418]: https://github.com/modm-io/modm/pull/418
[#41]: https://github.com/modm-io/modm/pull/41
[#420]: https://github.com/modm-io/modm/pull/420
[#426]: https://github.com/modm-io/modm/pull/426
[#428]: https://github.com/modm-io/modm/pull/428
[#430]: https://github.com/modm-io/modm/pull/430
[#436]: https://github.com/modm-io/modm/pull/436
[#437]: https://github.com/modm-io/modm/pull/437
[#43]: https://github.com/modm-io/modm/pull/43
[#444]: https://github.com/modm-io/modm/pull/444
[#445]: https://github.com/modm-io/modm/pull/445
[#448]: https://github.com/modm-io/modm/pull/448
[#462]: https://github.com/modm-io/modm/pull/462
[#466]: https://github.com/modm-io/modm/pull/466
[#471]: https://github.com/modm-io/modm/pull/471
[#475]: https://github.com/modm-io/modm/pull/475
[#478]: https://github.com/modm-io/modm/pull/478
[#482]: https://github.com/modm-io/modm/pull/482
[#485]: https://github.com/modm-io/modm/pull/485
[#489]: https://github.com/modm-io/modm/pull/489
[#490]: https://github.com/modm-io/modm/pull/490
[#495]: https://github.com/modm-io/modm/pull/495
[#497]: https://github.com/modm-io/modm/pull/497
[#499]: https://github.com/modm-io/modm/pull/499
[#521]: https://github.com/modm-io/modm/pull/521
[#526]: https://github.com/modm-io/modm/pull/526
[#533]: https://github.com/modm-io/modm/pull/533
[#535]: https://github.com/modm-io/modm/pull/535
[#544]: https://github.com/modm-io/modm/pull/544
[#556]: https://github.com/modm-io/modm/pull/556
[#557]: https://github.com/modm-io/modm/pull/557
[#558]: https://github.com/modm-io/modm/pull/558
[#564]: https://github.com/modm-io/modm/pull/564
[#566]: https://github.com/modm-io/modm/pull/566
[#568]: https://github.com/modm-io/modm/pull/568
[#571]: https://github.com/modm-io/modm/pull/571
[#574]: https://github.com/modm-io/modm/pull/574
[#578]: https://github.com/modm-io/modm/pull/578
[#580]: https://github.com/modm-io/modm/pull/580
[#58]: https://github.com/modm-io/modm/pull/58
[#591]: https://github.com/modm-io/modm/pull/591
[#597]: https://github.com/modm-io/modm/pull/597
[#600]: https://github.com/modm-io/modm/pull/600
[#603]: https://github.com/modm-io/modm/pull/603
[#604]: https://github.com/modm-io/modm/pull/604
[#607]: https://github.com/modm-io/modm/pull/607
[#608]: https://github.com/modm-io/modm/pull/608
[#610]: https://github.com/modm-io/modm/pull/610
[#614]: https://github.com/modm-io/modm/pull/614
[#616]: https://github.com/modm-io/modm/pull/616
[#627]: https://github.com/modm-io/modm/pull/627
[#629]: https://github.com/modm-io/modm/pull/629
[#632]: https://github.com/modm-io/modm/pull/632
[#642]: https://github.com/modm-io/modm/pull/642
[#652]: https://github.com/modm-io/modm/pull/652
[#657]: https://github.com/modm-io/modm/pull/657
[#667]: https://github.com/modm-io/modm/pull/667
[#669]: https://github.com/modm-io/modm/pull/669
[#673]: https://github.com/modm-io/modm/pull/673
[#676]: https://github.com/modm-io/modm/pull/676
[#678]: https://github.com/modm-io/modm/pull/678
[#679]: https://github.com/modm-io/modm/pull/679
[#680]: https://github.com/modm-io/modm/pull/680
[#681]: https://github.com/modm-io/modm/pull/681
[#685]: https://github.com/modm-io/modm/pull/685
[#686]: https://github.com/modm-io/modm/pull/686
[#742]: https://github.com/modm-io/modm/pull/742
[#743]: https://github.com/modm-io/modm/pull/743
[#745]: https://github.com/modm-io/modm/pull/745
[#747]: https://github.com/modm-io/modm/pull/747
[#748]: https://github.com/modm-io/modm/pull/748
[#750]: https://github.com/modm-io/modm/pull/750
[#753]: https://github.com/modm-io/modm/pull/753
[#756]: https://github.com/modm-io/modm/pull/756
[#757]: https://github.com/modm-io/modm/pull/757
[#761]: https://github.com/modm-io/modm/pull/761
[#763]: https://github.com/modm-io/modm/pull/763
[#764]: https://github.com/modm-io/modm/pull/764
[#772]: https://github.com/modm-io/modm/pull/772
[#773]: https://github.com/modm-io/modm/pull/773
[#775]: https://github.com/modm-io/modm/pull/775
[#777]: https://github.com/modm-io/modm/pull/777
[#780]: https://github.com/modm-io/modm/pull/780
[#796]: https://github.com/modm-io/modm/pull/796
[#797]: https://github.com/modm-io/modm/pull/797
[#800]: https://github.com/modm-io/modm/pull/800
[#805]: https://github.com/modm-io/modm/pull/805
[#806]: https://github.com/modm-io/modm/pull/806
[#816]: https://github.com/modm-io/modm/pull/816
[#817]: https://github.com/modm-io/modm/pull/817
[#819]: https://github.com/modm-io/modm/pull/819
[#81]: https://github.com/modm-io/modm/pull/81
[#821]: https://github.com/modm-io/modm/pull/821
[#822]: https://github.com/modm-io/modm/pull/822
[#823]: https://github.com/modm-io/modm/pull/823
[#824]: https://github.com/modm-io/modm/pull/824
[#827]: https://github.com/modm-io/modm/pull/827
[#82]: https://github.com/modm-io/modm/pull/82
[#830]: https://github.com/modm-io/modm/pull/830
[#838]: https://github.com/modm-io/modm/pull/838
[#842]: https://github.com/modm-io/modm/pull/842
[#843]: https://github.com/modm-io/modm/pull/843
[#846]: https://github.com/modm-io/modm/pull/846
[#848]: https://github.com/modm-io/modm/pull/848
[#850]: https://github.com/modm-io/modm/pull/850
[#851]: https://github.com/modm-io/modm/pull/851
[#853]: https://github.com/modm-io/modm/pull/853
[#854]: https://github.com/modm-io/modm/pull/854
[#856]: https://github.com/modm-io/modm/pull/856
[#858]: https://github.com/modm-io/modm/pull/858
[#859]: https://github.com/modm-io/modm/pull/859
[#860]: https://github.com/modm-io/modm/pull/860
[#861]: https://github.com/modm-io/modm/pull/861
[#862]: https://github.com/modm-io/modm/pull/862
[#864]: https://github.com/modm-io/modm/pull/864
[#866]: https://github.com/modm-io/modm/pull/866
[#872]: https://github.com/modm-io/modm/pull/872
[#873]: https://github.com/modm-io/modm/pull/873
[#875]: https://github.com/modm-io/modm/pull/875
[#882]: https://github.com/modm-io/modm/pull/882
[#887]: https://github.com/modm-io/modm/pull/887
[#894]: https://github.com/modm-io/modm/pull/894
[#898]: https://github.com/modm-io/modm/pull/898
[#899]: https://github.com/modm-io/modm/pull/899
[#900]: https://github.com/modm-io/modm/pull/900
[#902]: https://github.com/modm-io/modm/pull/902
[#917]: https://github.com/modm-io/modm/pull/917
[#935]: https://github.com/modm-io/modm/pull/935
[#937]: https://github.com/modm-io/modm/pull/937
[#938]: https://github.com/modm-io/modm/pull/938
[#939]: https://github.com/modm-io/modm/pull/939
[#940]: https://github.com/modm-io/modm/pull/940
[#941]: https://github.com/modm-io/modm/pull/941
[#942]: https://github.com/modm-io/modm/pull/942
[#944]: https://github.com/modm-io/modm/pull/944
[#947]: https://github.com/modm-io/modm/pull/947
[#950]: https://github.com/modm-io/modm/pull/950
[#951]: https://github.com/modm-io/modm/pull/951
[#952]: https://github.com/modm-io/modm/pull/952
[#954]: https://github.com/modm-io/modm/pull/954
[#955]: https://github.com/modm-io/modm/pull/955
[#956]: https://github.com/modm-io/modm/pull/956
[#957]: https://github.com/modm-io/modm/pull/957
[#960]: https://github.com/modm-io/modm/pull/960
[#961]: https://github.com/modm-io/modm/pull/961
[#964]: https://github.com/modm-io/modm/pull/964
[#965]: https://github.com/modm-io/modm/pull/965
[#967]: https://github.com/modm-io/modm/pull/967
[#969]: https://github.com/modm-io/modm/pull/969
[#96]: https://github.com/modm-io/modm/pull/96
[#970]: https://github.com/modm-io/modm/pull/970
[#976]: https://github.com/modm-io/modm/pull/976
[#981]: https://github.com/modm-io/modm/pull/981
[#982]: https://github.com/modm-io/modm/pull/982
[#986]: https://github.com/modm-io/modm/pull/986
[#987]: https://github.com/modm-io/modm/pull/987
[#993]: https://github.com/modm-io/modm/pull/993
[#994]: https://github.com/modm-io/modm/pull/994
[#995]: https://github.com/modm-io/modm/pull/995
[#998]: https://github.com/modm-io/modm/pull/998

[0030511]: https://github.com/modm-io/modm/commit/0030511
[00471ca]: https://github.com/modm-io/modm/commit/00471ca
[009bb06]: https://github.com/modm-io/modm/commit/009bb06
[0217a19]: https://github.com/modm-io/modm/commit/0217a19
[022a60a]: https://github.com/modm-io/modm/commit/022a60a
[0259ad2]: https://github.com/modm-io/modm/commit/0259ad2
[027811f]: https://github.com/modm-io/modm/commit/027811f
[02b1571]: https://github.com/modm-io/modm/commit/02b1571
[038657c]: https://github.com/modm-io/modm/commit/038657c
[03bfac6]: https://github.com/modm-io/modm/commit/03bfac6
[04688bc]: https://github.com/modm-io/modm/commit/04688bc
[04ed0a5]: https://github.com/modm-io/modm/commit/04ed0a5
[05f4415]: https://github.com/modm-io/modm/commit/05f4415
[06a1618]: https://github.com/modm-io/modm/commit/06a1618
[07d6c32]: https://github.com/modm-io/modm/commit/07d6c32
[08a6a20]: https://github.com/modm-io/modm/commit/08a6a20
[08cd479]: https://github.com/modm-io/modm/commit/08cd479
[096405b]: https://github.com/modm-io/modm/commit/096405b
[0994a55]: https://github.com/modm-io/modm/commit/0994a55
[0b4d7eb]: https://github.com/modm-io/modm/commit/0b4d7eb
[0b97252]: https://github.com/modm-io/modm/commit/0b97252
[0cc17e7]: https://github.com/modm-io/modm/commit/0cc17e7
[0cce4ed]: https://github.com/modm-io/modm/commit/0cce4ed
[0cd2bc9]: https://github.com/modm-io/modm/commit/0cd2bc9
[0cf1c65]: https://github.com/modm-io/modm/commit/0cf1c65
[0d6a937]: https://github.com/modm-io/modm/commit/0d6a937
[0e3d280]: https://github.com/modm-io/modm/commit/0e3d280
[0f0505f]: https://github.com/modm-io/modm/commit/0f0505f
[0fd53a8]: https://github.com/modm-io/modm/commit/0fd53a8
[10da533]: https://github.com/modm-io/modm/commit/10da533
[10eff63]: https://github.com/modm-io/modm/commit/10eff63
[10fdc3f]: https://github.com/modm-io/modm/commit/10fdc3f
[11ffe92]: https://github.com/modm-io/modm/commit/11ffe92
[12bb41b]: https://github.com/modm-io/modm/commit/12bb41b
[1319de9]: https://github.com/modm-io/modm/commit/1319de9
[131aab2]: https://github.com/modm-io/modm/commit/131aab2
[1375ff1]: https://github.com/modm-io/modm/commit/1375ff1
[13e35ea]: https://github.com/modm-io/modm/commit/13e35ea
[13ea578]: https://github.com/modm-io/modm/commit/13ea578
[141aa71]: https://github.com/modm-io/modm/commit/141aa71
[16385fa]: https://github.com/modm-io/modm/commit/16385fa
[165adf0]: https://github.com/modm-io/modm/commit/165adf0
[185de94]: https://github.com/modm-io/modm/commit/185de94
[187ddd8]: https://github.com/modm-io/modm/commit/187ddd8
[190bc78]: https://github.com/modm-io/modm/commit/190bc78
[195f7e1]: https://github.com/modm-io/modm/commit/195f7e1
[1a11b08]: https://github.com/modm-io/modm/commit/1a11b08
[1a89fbe]: https://github.com/modm-io/modm/commit/1a89fbe
[1aea2a1]: https://github.com/modm-io/modm/commit/1aea2a1
[1c2f0e0]: https://github.com/modm-io/modm/commit/1c2f0e0
[1c9c0b6]: https://github.com/modm-io/modm/commit/1c9c0b6
[1e08970]: https://github.com/modm-io/modm/commit/1e08970
[1e43880]: https://github.com/modm-io/modm/commit/1e43880
[1f210c1]: https://github.com/modm-io/modm/commit/1f210c1
[1f5d06e]: https://github.com/modm-io/modm/commit/1f5d06e
[1f69361]: https://github.com/modm-io/modm/commit/1f69361
[1fc3805]: https://github.com/modm-io/modm/commit/1fc3805
[20890c5]: https://github.com/modm-io/modm/commit/20890c5
[20a9705]: https://github.com/modm-io/modm/commit/20a9705
[20ed534]: https://github.com/modm-io/modm/commit/20ed534
[211f24e]: https://github.com/modm-io/modm/commit/211f24e
[218d227]: https://github.com/modm-io/modm/commit/218d227
[21af57b]: https://github.com/modm-io/modm/commit/21af57b
[21ba120]: https://github.com/modm-io/modm/commit/21ba120
[2273bae]: https://github.com/modm-io/modm/commit/2273bae
[22867e0]: https://github.com/modm-io/modm/commit/22867e0
[23036e3]: https://github.com/modm-io/modm/commit/23036e3
[2381c61]: https://github.com/modm-io/modm/commit/2381c61
[2384756]: https://github.com/modm-io/modm/commit/2384756
[23ec952]: https://github.com/modm-io/modm/commit/23ec952
[241b0d1]: https://github.com/modm-io/modm/commit/241b0d1
[2711b89]: https://github.com/modm-io/modm/commit/2711b89
[276f5b3]: https://github.com/modm-io/modm/commit/276f5b3
[295dbc3]: https://github.com/modm-io/modm/commit/295dbc3
[2a4114c]: https://github.com/modm-io/modm/commit/2a4114c
[2c0c21b]: https://github.com/modm-io/modm/commit/2c0c21b
[2c22fae]: https://github.com/modm-io/modm/commit/2c22fae
[2d2199b]: https://github.com/modm-io/modm/commit/2d2199b
[2e34b11]: https://github.com/modm-io/modm/commit/2e34b11
[2e40ab4]: https://github.com/modm-io/modm/commit/2e40ab4
[2ec66cf]: https://github.com/modm-io/modm/commit/2ec66cf
[2ef7a29]: https://github.com/modm-io/modm/commit/2ef7a29
[3072005]: https://github.com/modm-io/modm/commit/3072005
[30e24e6]: https://github.com/modm-io/modm/commit/30e24e6
[3138dba]: https://github.com/modm-io/modm/commit/3138dba
[31bbf48]: https://github.com/modm-io/modm/commit/31bbf48
[32797fe]: https://github.com/modm-io/modm/commit/32797fe
[32e9bd6]: https://github.com/modm-io/modm/commit/32e9bd6
[353f327]: https://github.com/modm-io/modm/commit/353f327
[36130b9]: https://github.com/modm-io/modm/commit/36130b9
[3614dc0]: https://github.com/modm-io/modm/commit/3614dc0
[37b1859]: https://github.com/modm-io/modm/commit/37b1859
[387a625]: https://github.com/modm-io/modm/commit/387a625
[389a9c3]: https://github.com/modm-io/modm/commit/389a9c3
[3936a28]: https://github.com/modm-io/modm/commit/3936a28
[399a533]: https://github.com/modm-io/modm/commit/399a533
[39a9f4d]: https://github.com/modm-io/modm/commit/39a9f4d
[3ba71c9]: https://github.com/modm-io/modm/commit/3ba71c9
[3cee015]: https://github.com/modm-io/modm/commit/3cee015
[3db0a3d]: https://github.com/modm-io/modm/commit/3db0a3d
[3db3bcd]: https://github.com/modm-io/modm/commit/3db3bcd
[3ecad35]: https://github.com/modm-io/modm/commit/3ecad35
[3ef09a0]: https://github.com/modm-io/modm/commit/3ef09a0
[3f132ff]: https://github.com/modm-io/modm/commit/3f132ff
[3f3ff3d]: https://github.com/modm-io/modm/commit/3f3ff3d
[40bb0d2]: https://github.com/modm-io/modm/commit/40bb0d2
[40d479e]: https://github.com/modm-io/modm/commit/40d479e
[416ced6]: https://github.com/modm-io/modm/commit/416ced6
[42ae970]: https://github.com/modm-io/modm/commit/42ae970
[42de62a]: https://github.com/modm-io/modm/commit/42de62a
[434ca5c]: https://github.com/modm-io/modm/commit/434ca5c
[43f32e6]: https://github.com/modm-io/modm/commit/43f32e6
[45ae68a]: https://github.com/modm-io/modm/commit/45ae68a
[45f0685]: https://github.com/modm-io/modm/commit/45f0685
[47adfd6]: https://github.com/modm-io/modm/commit/47adfd6
[47f5a5b]: https://github.com/modm-io/modm/commit/47f5a5b
[4885c53]: https://github.com/modm-io/modm/commit/4885c53
[48c9cf6]: https://github.com/modm-io/modm/commit/48c9cf6
[48d73dc]: https://github.com/modm-io/modm/commit/48d73dc
[490e868]: https://github.com/modm-io/modm/commit/490e868
[49ff853]: https://github.com/modm-io/modm/commit/49ff853
[4a82a94]: https://github.com/modm-io/modm/commit/4a82a94
[4ab28fe]: https://github.com/modm-io/modm/commit/4ab28fe
[4c0d1be]: https://github.com/modm-io/modm/commit/4c0d1be
[4ce1a47]: https://github.com/modm-io/modm/commit/4ce1a47
[4d55600]: https://github.com/modm-io/modm/commit/4d55600
[4d69227]: https://github.com/modm-io/modm/commit/4d69227
[4f25cdf]: https://github.com/modm-io/modm/commit/4f25cdf
[4f50d00]: https://github.com/modm-io/modm/commit/4f50d00
[4f6abdf]: https://github.com/modm-io/modm/commit/4f6abdf
[4fcec7b]: https://github.com/modm-io/modm/commit/4fcec7b
[4fdd2a1]: https://github.com/modm-io/modm/commit/4fdd2a1
[4ff604f]: https://github.com/modm-io/modm/commit/4ff604f
[50d0d82]: https://github.com/modm-io/modm/commit/50d0d82
[51546f4]: https://github.com/modm-io/modm/commit/51546f4
[516b2b3]: https://github.com/modm-io/modm/commit/516b2b3
[517bd84]: https://github.com/modm-io/modm/commit/517bd84
[5206b98]: https://github.com/modm-io/modm/commit/5206b98
[5229a44]: https://github.com/modm-io/modm/commit/5229a44
[5332765]: https://github.com/modm-io/modm/commit/5332765
[53796b0]: https://github.com/modm-io/modm/commit/53796b0
[544f6d3]: https://github.com/modm-io/modm/commit/544f6d3
[544fa2d]: https://github.com/modm-io/modm/commit/544fa2d
[55adcde]: https://github.com/modm-io/modm/commit/55adcde
[55b73ef]: https://github.com/modm-io/modm/commit/55b73ef
[55c88ba]: https://github.com/modm-io/modm/commit/55c88ba
[55d5911]: https://github.com/modm-io/modm/commit/55d5911
[564effa]: https://github.com/modm-io/modm/commit/564effa
[584f5e3]: https://github.com/modm-io/modm/commit/584f5e3
[589aea7]: https://github.com/modm-io/modm/commit/589aea7
[596eafa]: https://github.com/modm-io/modm/commit/596eafa
[599e0ba]: https://github.com/modm-io/modm/commit/599e0ba
[5a9ad25]: https://github.com/modm-io/modm/commit/5a9ad25
[5ae26dd]: https://github.com/modm-io/modm/commit/5ae26dd
[5d03d53]: https://github.com/modm-io/modm/commit/5d03d53
[5dcdf1d]: https://github.com/modm-io/modm/commit/5dcdf1d
[5dd598c]: https://github.com/modm-io/modm/commit/5dd598c
[5f8a558]: https://github.com/modm-io/modm/commit/5f8a558
[5fcd015]: https://github.com/modm-io/modm/commit/5fcd015
[6057873]: https://github.com/modm-io/modm/commit/6057873
[623a13b]: https://github.com/modm-io/modm/commit/623a13b
[624ce10]: https://github.com/modm-io/modm/commit/624ce10
[62b63f5]: https://github.com/modm-io/modm/commit/62b63f5
[62ccc26]: https://github.com/modm-io/modm/commit/62ccc26
[64d177a]: https://github.com/modm-io/modm/commit/64d177a
[65bbccf]: https://github.com/modm-io/modm/commit/65bbccf
[666f20f]: https://github.com/modm-io/modm/commit/666f20f
[66c0868]: https://github.com/modm-io/modm/commit/66c0868
[6a6802a]: https://github.com/modm-io/modm/commit/6a6802a
[6b4d656]: https://github.com/modm-io/modm/commit/6b4d656
[6b5b4ce]: https://github.com/modm-io/modm/commit/6b5b4ce
[6be3199]: https://github.com/modm-io/modm/commit/6be3199
[6c23e5e]: https://github.com/modm-io/modm/commit/6c23e5e
[6de70ba]: https://github.com/modm-io/modm/commit/6de70ba
[6e5ebf4]: https://github.com/modm-io/modm/commit/6e5ebf4
[6e7c12f]: https://github.com/modm-io/modm/commit/6e7c12f
[6e9f000]: https://github.com/modm-io/modm/commit/6e9f000
[7173477]: https://github.com/modm-io/modm/commit/7173477
[71becdc]: https://github.com/modm-io/modm/commit/71becdc
[72d5ae9]: https://github.com/modm-io/modm/commit/72d5ae9
[7318c28]: https://github.com/modm-io/modm/commit/7318c28
[7330500]: https://github.com/modm-io/modm/commit/7330500
[734de07]: https://github.com/modm-io/modm/commit/734de07
[740fd51]: https://github.com/modm-io/modm/commit/740fd51
[7548c0f]: https://github.com/modm-io/modm/commit/7548c0f
[768d749]: https://github.com/modm-io/modm/commit/768d749
[77ae899]: https://github.com/modm-io/modm/commit/77ae899
[78a900e]: https://github.com/modm-io/modm/commit/78a900e
[78d18f6]: https://github.com/modm-io/modm/commit/78d18f6
[79b644f]: https://github.com/modm-io/modm/commit/79b644f
[7b5827f]: https://github.com/modm-io/modm/commit/7b5827f
[7b8f2cc]: https://github.com/modm-io/modm/commit/7b8f2cc
[7ba2fbb]: https://github.com/modm-io/modm/commit/7ba2fbb
[7cafd17]: https://github.com/modm-io/modm/commit/7cafd17
[7d1f7cc]: https://github.com/modm-io/modm/commit/7d1f7cc
[7d7490d]: https://github.com/modm-io/modm/commit/7d7490d
[7d9070d]: https://github.com/modm-io/modm/commit/7d9070d
[7d99e46]: https://github.com/modm-io/modm/commit/7d99e46
[7df2e7d]: https://github.com/modm-io/modm/commit/7df2e7d
[7f30961]: https://github.com/modm-io/modm/commit/7f30961
[8012d82]: https://github.com/modm-io/modm/commit/8012d82
[8082f69]: https://github.com/modm-io/modm/commit/8082f69
[80a9c66]: https://github.com/modm-io/modm/commit/80a9c66
[80ed738]: https://github.com/modm-io/modm/commit/80ed738
[8179e6b]: https://github.com/modm-io/modm/commit/8179e6b
[81b86be]: https://github.com/modm-io/modm/commit/81b86be
[821677b]: https://github.com/modm-io/modm/commit/821677b
[8230fef]: https://github.com/modm-io/modm/commit/8230fef
[82bc4a9]: https://github.com/modm-io/modm/commit/82bc4a9
[834fd05]: https://github.com/modm-io/modm/commit/834fd05
[845840e]: https://github.com/modm-io/modm/commit/845840e
[850b554]: https://github.com/modm-io/modm/commit/850b554
[8515ab5]: https://github.com/modm-io/modm/commit/8515ab5
[85eec34]: https://github.com/modm-io/modm/commit/85eec34
[8624372]: https://github.com/modm-io/modm/commit/8624372
[874c8d6]: https://github.com/modm-io/modm/commit/874c8d6
[87b6405]: https://github.com/modm-io/modm/commit/87b6405
[8820d6b]: https://github.com/modm-io/modm/commit/8820d6b
[8896b5b]: https://github.com/modm-io/modm/commit/8896b5b
[88c4188]: https://github.com/modm-io/modm/commit/88c4188
[897579e]: https://github.com/modm-io/modm/commit/897579e
[89f387f]: https://github.com/modm-io/modm/commit/89f387f
[8a3a20b]: https://github.com/modm-io/modm/commit/8a3a20b
[8a924f9]: https://github.com/modm-io/modm/commit/8a924f9
[8bcbe25]: https://github.com/modm-io/modm/commit/8bcbe25
[8c322a2]: https://github.com/modm-io/modm/commit/8c322a2
[8ca2f35]: https://github.com/modm-io/modm/commit/8ca2f35
[8dcc5e2]: https://github.com/modm-io/modm/commit/8dcc5e2
[901a3dc]: https://github.com/modm-io/modm/commit/901a3dc
[9036666]: https://github.com/modm-io/modm/commit/9036666
[90774be]: https://github.com/modm-io/modm/commit/90774be
[911d4a9]: https://github.com/modm-io/modm/commit/911d4a9
[91dabcb]: https://github.com/modm-io/modm/commit/91dabcb
[923f9c1]: https://github.com/modm-io/modm/commit/923f9c1
[92b7e2d]: https://github.com/modm-io/modm/commit/92b7e2d
[9381fd0]: https://github.com/modm-io/modm/commit/9381fd0
[93bba13]: https://github.com/modm-io/modm/commit/93bba13
[93c4805]: https://github.com/modm-io/modm/commit/93c4805
[94580b4]: https://github.com/modm-io/modm/commit/94580b4
[95713ee]: https://github.com/modm-io/modm/commit/95713ee
[96eb252]: https://github.com/modm-io/modm/commit/96eb252
[972b74b]: https://github.com/modm-io/modm/commit/972b74b
[98a2483]: https://github.com/modm-io/modm/commit/98a2483
[98b1337]: https://github.com/modm-io/modm/commit/98b1337
[9b6aeee]: https://github.com/modm-io/modm/commit/9b6aeee
[9b965c9]: https://github.com/modm-io/modm/commit/9b965c9
[9b97f96]: https://github.com/modm-io/modm/commit/9b97f96
[9bd4c03]: https://github.com/modm-io/modm/commit/9bd4c03
[9c6d656]: https://github.com/modm-io/modm/commit/9c6d656
[9cbd3e6]: https://github.com/modm-io/modm/commit/9cbd3e6
[9cbea26]: https://github.com/modm-io/modm/commit/9cbea26
[9d33843]: https://github.com/modm-io/modm/commit/9d33843
[9d4cf91]: https://github.com/modm-io/modm/commit/9d4cf91
[9d8bbfa]: https://github.com/modm-io/modm/commit/9d8bbfa
[9e285db]: https://github.com/modm-io/modm/commit/9e285db
[9e50a16]: https://github.com/modm-io/modm/commit/9e50a16
[9e7ec34]: https://github.com/modm-io/modm/commit/9e7ec34
[a05cc62]: https://github.com/modm-io/modm/commit/a05cc62
[a105072]: https://github.com/modm-io/modm/commit/a105072
[a173bde]: https://github.com/modm-io/modm/commit/a173bde
[a32b2e9]: https://github.com/modm-io/modm/commit/a32b2e9
[a371df6]: https://github.com/modm-io/modm/commit/a371df6
[a38feca]: https://github.com/modm-io/modm/commit/a38feca
[a40f206]: https://github.com/modm-io/modm/commit/a40f206
[a50e1cc]: https://github.com/modm-io/modm/commit/a50e1cc
[a607613]: https://github.com/modm-io/modm/commit/a607613
[a6b4186]: https://github.com/modm-io/modm/commit/a6b4186
[a771042]: https://github.com/modm-io/modm/commit/a771042
[a7cfe65]: https://github.com/modm-io/modm/commit/a7cfe65
[a8edbe8]: https://github.com/modm-io/modm/commit/a8edbe8
[a9e16a6]: https://github.com/modm-io/modm/commit/a9e16a6
[a9e4bc2]: https://github.com/modm-io/modm/commit/a9e4bc2
[aa3d258]: https://github.com/modm-io/modm/commit/aa3d258
[ab9bcee]: https://github.com/modm-io/modm/commit/ab9bcee
[ac46099]: https://github.com/modm-io/modm/commit/ac46099
[acaa7ff]: https://github.com/modm-io/modm/commit/acaa7ff
[ad3124a]: https://github.com/modm-io/modm/commit/ad3124a
[ae74049]: https://github.com/modm-io/modm/commit/ae74049
[aeee675]: https://github.com/modm-io/modm/commit/aeee675
[af2b352]: https://github.com/modm-io/modm/commit/af2b352
[afaea7f]: https://github.com/modm-io/modm/commit/afaea7f
[afbd533]: https://github.com/modm-io/modm/commit/afbd533
[afdb5ba]: https://github.com/modm-io/modm/commit/afdb5ba
[b010775]: https://github.com/modm-io/modm/commit/b010775
[b05df3e]: https://github.com/modm-io/modm/commit/b05df3e
[b153186]: https://github.com/modm-io/modm/commit/b153186
[b18385c]: https://github.com/modm-io/modm/commit/b18385c
[b1e5588]: https://github.com/modm-io/modm/commit/b1e5588
[b4678bf]: https://github.com/modm-io/modm/commit/b4678bf
[b4c85bf]: https://github.com/modm-io/modm/commit/b4c85bf
[b4eddeb]: https://github.com/modm-io/modm/commit/b4eddeb
[b570d07]: https://github.com/modm-io/modm/commit/b570d07
[b721551]: https://github.com/modm-io/modm/commit/b721551
[b78acd5]: https://github.com/modm-io/modm/commit/b78acd5
[b7b6ae1]: https://github.com/modm-io/modm/commit/b7b6ae1
[b8648be]: https://github.com/modm-io/modm/commit/b8648be
[b86fb78]: https://github.com/modm-io/modm/commit/b86fb78
[b972e2c]: https://github.com/modm-io/modm/commit/b972e2c
[ba23833]: https://github.com/modm-io/modm/commit/ba23833
[ba61a34]: https://github.com/modm-io/modm/commit/ba61a34
[bba5af3]: https://github.com/modm-io/modm/commit/bba5af3
[bca2d4d]: https://github.com/modm-io/modm/commit/bca2d4d
[be79d14]: https://github.com/modm-io/modm/commit/be79d14
[bfafcd3]: https://github.com/modm-io/modm/commit/bfafcd3
[c0a8c51]: https://github.com/modm-io/modm/commit/c0a8c51
[c148bf8]: https://github.com/modm-io/modm/commit/c148bf8
[c347f00]: https://github.com/modm-io/modm/commit/c347f00
[c38550a]: https://github.com/modm-io/modm/commit/c38550a
[c63a536]: https://github.com/modm-io/modm/commit/c63a536
[c7b35ca]: https://github.com/modm-io/modm/commit/c7b35ca
[c7bd876]: https://github.com/modm-io/modm/commit/c7bd876
[c7c4c57]: https://github.com/modm-io/modm/commit/c7c4c57
[c868f59]: https://github.com/modm-io/modm/commit/c868f59
[c93dd2c]: https://github.com/modm-io/modm/commit/c93dd2c
[c949daf]: https://github.com/modm-io/modm/commit/c949daf
[c9e5227]: https://github.com/modm-io/modm/commit/c9e5227
[cb82eec]: https://github.com/modm-io/modm/commit/cb82eec
[cb9cff4]: https://github.com/modm-io/modm/commit/cb9cff4
[cbbf3f6]: https://github.com/modm-io/modm/commit/cbbf3f6
[cbce428]: https://github.com/modm-io/modm/commit/cbce428
[cc15b1a]: https://github.com/modm-io/modm/commit/cc15b1a
[cceb801]: https://github.com/modm-io/modm/commit/cceb801
[cd33901]: https://github.com/modm-io/modm/commit/cd33901
[cf1ad9c]: https://github.com/modm-io/modm/commit/cf1ad9c
[cf7769b]: https://github.com/modm-io/modm/commit/cf7769b
[cfa4ec3]: https://github.com/modm-io/modm/commit/cfa4ec3
[d0fcb0d]: https://github.com/modm-io/modm/commit/d0fcb0d
[d1938eb]: https://github.com/modm-io/modm/commit/d1938eb
[d211cfe]: https://github.com/modm-io/modm/commit/d211cfe
[d21e991]: https://github.com/modm-io/modm/commit/d21e991
[d2d38a0]: https://github.com/modm-io/modm/commit/d2d38a0
[d3496a3]: https://github.com/modm-io/modm/commit/d3496a3
[d46c09d]: https://github.com/modm-io/modm/commit/d46c09d
[d532cbc]: https://github.com/modm-io/modm/commit/d532cbc
[d772940]: https://github.com/modm-io/modm/commit/d772940
[d8be0a2]: https://github.com/modm-io/modm/commit/d8be0a2
[d982a85]: https://github.com/modm-io/modm/commit/d982a85
[d99b6e5]: https://github.com/modm-io/modm/commit/d99b6e5
[dab6c79]: https://github.com/modm-io/modm/commit/dab6c79
[dbfd93b]: https://github.com/modm-io/modm/commit/dbfd93b
[dc56af2]: https://github.com/modm-io/modm/commit/dc56af2
[dee5ea2]: https://github.com/modm-io/modm/commit/dee5ea2
[df47974]: https://github.com/modm-io/modm/commit/df47974
[e0d1327]: https://github.com/modm-io/modm/commit/e0d1327
[e14d24d]: https://github.com/modm-io/modm/commit/e14d24d
[e1d8a17]: https://github.com/modm-io/modm/commit/e1d8a17
[e233708]: https://github.com/modm-io/modm/commit/e233708
[e3057b8]: https://github.com/modm-io/modm/commit/e3057b8
[e39bca4]: https://github.com/modm-io/modm/commit/e39bca4
[e3ba913]: https://github.com/modm-io/modm/commit/e3ba913
[e3c0321]: https://github.com/modm-io/modm/commit/e3c0321
[e46e7df]: https://github.com/modm-io/modm/commit/e46e7df
[e4b1a4a]: https://github.com/modm-io/modm/commit/e4b1a4a
[e579250]: https://github.com/modm-io/modm/commit/e579250
[e8cec49]: https://github.com/modm-io/modm/commit/e8cec49
[e92dc1d]: https://github.com/modm-io/modm/commit/e92dc1d
[ea82625]: https://github.com/modm-io/modm/commit/ea82625
[eb2748e]: https://github.com/modm-io/modm/commit/eb2748e
[eba68a4]: https://github.com/modm-io/modm/commit/eba68a4
[eda224e]: https://github.com/modm-io/modm/commit/eda224e
[f402893]: https://github.com/modm-io/modm/commit/f402893
[f4c7492]: https://github.com/modm-io/modm/commit/f4c7492
[f4d5d6c]: https://github.com/modm-io/modm/commit/f4d5d6c
[f5cdf6a]: https://github.com/modm-io/modm/commit/f5cdf6a
[f7dff92]: https://github.com/modm-io/modm/commit/f7dff92
[fb02732]: https://github.com/modm-io/modm/commit/fb02732
[fb21f62]: https://github.com/modm-io/modm/commit/fb21f62
[fb2ff58]: https://github.com/modm-io/modm/commit/fb2ff58
[fd0b8a9]: https://github.com/modm-io/modm/commit/fd0b8a9
[fd7b7a3]: https://github.com/modm-io/modm/commit/fd7b7a3
[fdbb45b]: https://github.com/modm-io/modm/commit/fdbb45b
[fde8214]: https://github.com/modm-io/modm/commit/fde8214
[fe4cbc5]: https://github.com/modm-io/modm/commit/fe4cbc5
[feb1f3c]: https://github.com/modm-io/modm/commit/feb1f3c
[ffd7fdf]: https://github.com/modm-io/modm/commit/ffd7fdf

<!--/links-->
