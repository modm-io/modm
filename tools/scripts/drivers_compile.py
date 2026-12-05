#!/usr/bin/env python3
# Copyright (c) 2026, Niklas Hauser
#
# This file is part of the modm project.
#
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at http://mozilla.org/MPL/2.0/.

"""
Compiles every modm:driver module that is available for one board, and
explicitly instantiates every class template in their headers with dummy
peripherals. An explicit instantiation compiles all non-template member
functions, so driver code that no example uses is compiled too.

The template arguments are guessed from the parameter names (I2cMaster,
SpiMaster, Cs, ...). Templates the guess cannot handle are listed as skipped,
add them to OVERRIDES to compile them.
"""

import os
import re
import sys
import json
import shutil
import argparse
import subprocess
from pathlib import Path
from multiprocessing.pool import ThreadPool

repo_dir = Path(__file__).absolute().parents[2]
build_dir = repo_dir / "build" / "drivers_compile"
# The arguments below are for this board only
board = "modm:nucleo-g474re"

I2C = "modm::platform::I2cMaster1"
SPI = "modm::platform::SpiMaster1"
UART = "modm::platform::BufferedUart<modm::platform::UsartHal1>"
PIN = "modm::platform::GpioA0"
PORT = "modm::platform::GpioPort<modm::platform::GpioA0, 8>"
# Template parameter name (lower case) -> argument
TYPES = {
    "i2cmaster": I2C,
    "spimaster": SPI, "spi": SPI,
    "uart": UART, "controluart": UART, "datauart": UART,
    "port": PORT, "data": PORT,
    "interface": "modm::TftMemoryBus16Bit", "memory": "modm::TftMemoryBus16Bit",
    "onewire": "modm::platform::BitBangOneWireMaster<modm::platform::GpioA0>",
    "nrf24phy": f"modm::Nrf24Phy<{SPI}, {PIN}, {PIN}>",
    "cfg": "DummyHx711Config", "pinset": "DummyDs1302Config",
    **{pin: PIN for pin in ("cs", "csn", "ce", "dc", "cd", "rst", "reset", "nreset",
       "rs", "rw", "rd", "wr", "e", "e1", "e2", "busy", "output", "signala", "signalb",
       "intpin", "pin", "xlat", "xblank", "vprog", "xerr", "backlight", "syncpin",
       "acccs", "gyrocs", "a0", "int", "cnvst", "rxf", "txe")},
}
# Non-type template parameters without default value
INTEGERS = ("int", "unsigned int", "uint8_t", "uint16_t", "uint32_t", "int32_t", "size_t", "std::size_t")
INTEGER = "8"
# Code added to the source file when the name is used in an argument
EXTRAS = {
    "TftMemoryBus16Bit": "#include <modm/driver/bus/tft_memory_bus.hpp>",
    "Ili9341SPIInterface": "#include <modm/driver/display/ili9341_spi.hpp>",
    "St7789SPIInterface": "#include <modm/driver/display/st7789/st7789_spi_interface.hpp>",
    "BdSpiFlash": "#include <modm/driver/storage/block_device_spiflash.hpp>",
    "BdHeap": "#include <modm/driver/storage/block_device_heap.hpp>",
    "DummyHx711Config": f"struct DummyHx711Config : modm::hx711::Config {{ using Sck = {PIN}; using Data = {PIN}; }};",
    "DummyDs1302Config": f"struct DummyDs1302Config {{ using Ce = {PIN}; using Sclk = {PIN}; using Io = {PIN}; }};",
}

# Class name -> list of template argument lists, an empty list skips the class
OVERRIDES = {
    "Mcp23x08": [[f"modm::Mcp23TransportI2c<{I2C}>"], [f"modm::Mcp23TransportSpi<{SPI}, {PIN}>"]],
    "Mcp23x17": [[f"modm::Mcp23TransportI2c<{I2C}>"], [f"modm::Mcp23TransportSpi<{SPI}, {PIN}>"]],
    "Bmi088": [[f"modm::Bmi088I2cTransport<{I2C}>"], [f"modm::Bmi088SpiTransport<{SPI}, {PIN}, {PIN}>"]],
    "Bmi270": [[f"modm::Bmi270I2cTransport<{I2C}>"], [f"modm::Bmi270SpiTransport<{SPI}, {PIN}>"]],
    "Bmp581": [[f"modm::Bmp581I2cTransport<{I2C}>"], [f"modm::Bmp581SpiTransport<{SPI}, {PIN}>"]],
    "Ixm42xxx": [[f"modm::Ixm42xxxTransportI2c<{I2C}>"], [f"modm::Ixm42xxxTransportSpi<{SPI}, {PIN}>"]],
    "L3gd20": [[f"modm::Lis3TransportI2c<{I2C}>"], [f"modm::Lis3TransportSpi<{SPI}, {PIN}>"]],
    "Lis302dl": [[f"modm::Lis3TransportI2c<{I2C}>"], [f"modm::Lis3TransportSpi<{SPI}, {PIN}>"]],
    "Lis3dsh": [[f"modm::Lis3TransportI2c<{I2C}>"], [f"modm::Lis3TransportSpi<{SPI}, {PIN}>"]],
    "Lsm6dso": [[f"modm::Lis3TransportI2c<{I2C}>"], [f"modm::Lis3TransportSpi<{SPI}, {PIN}>"]],
    "Max14661": [[f"modm::Max14661TransportI2c<{I2C}>"], [f"modm::Max14661TransportSpi<{SPI}, {PIN}>"]],
    "Pat9125el": [[f"modm::Pat9125elI2cTransport<{I2C}>"]],
    "Ili9341": [[f"modm::Ili9341SPIInterface<{SPI}, {PIN}, {PIN}>", PIN, PIN]],
    "St7789": [[f"modm::St7789SPIInterface<{SPI}, {PIN}, {PIN}, {PIN}>"]],
    "St7789Driver": [[f"modm::St7789SPIInterface<{SPI}, {PIN}, {PIN}, {PIN}>"]],
    "Tmp12x": [[SPI, PIN, "modm::Tmp121Temperature"]],
    "SiemensS75Common": [["modm::TftMemoryBus16Bit", PIN, "176", "136", "modm::Orientation::Portrait"]],
    "CanBitTimingMcp2515": [["8'000'000", "125'000"]],
    "DataTransmissionAdapter": [["2"]],
    "Lp503x": [[I2C, "30"]],
    "Ad7280a": [[SPI, PIN, PIN, "1"]],
    "TLC594X": [["16", SPI, PIN]],
    "EncoderInput": [["modm::platform::Timer2", PIN, "modm::platform::GpioA1"]],
    "BdMirror": [["modm::BdHeap<4096>", "modm::BdHeap<4096>"]],
    "BdSpiStackFlash": [[f"modm::BdSpiFlash<{SPI}, {PIN}, 4096>", "2"]],
    "BdHeap": [],  # initialize() and initialize(uint8_t*) static_assert opposite options
    "AdcSampler": [],  # AVR only
    "Sx128x": [[f"modm::Sx128xTransportSpi<{SPI}, {PIN}>", PIN, PIN],
               [f"modm::Sx128xTransportUart<{UART}>", PIN, PIN]],
}


def run(command, cwd):
    result = subprocess.run(command, shell=True, cwd=cwd, capture_output=True, text=True)
    return result.returncode, result.stdout + result.stderr


def class_templates(header):
    """Yields (qualified name, [(parameter declaration, has default)]) of all
    class templates in namespace scope."""
    text = re.sub(r"//[^\n]*|/\*.*?\*/", "", header.read_text(), flags=re.S)
    scope = []
    for token in re.finditer(r"namespace\s+([\w:]+)\s*\{|\{|\}|template\s*<", text):
        if token[0] == "}":
            if scope: scope.pop()
        elif token[0] == "{" or token[1]:
            scope.append(token[1])
        elif all(scope):
            # Find the closing bracket of the parameter list
            depth, pos = 1, token.end()
            while depth and pos < len(text):
                depth += {"<": 1, ">": -1}.get(text[pos], 0)
                pos += 1
            params = text[token.end():pos - 1].strip()
            if (decl := re.match(r"\s*(?:requires\b[^;{]*?)?\b(?:class|struct)\s+(\w+)\s*(?:final\s*)?[:{]", text[pos:])) and params:
                params = [p.strip() for p in re.split(r",(?![^<]*>)", params)]
                yield "::".join(scope + [decl[1]]), [(p.split("=")[0].strip(), "=" in p) for p in params]


def arguments(name, params):
    """Returns the list of argument lists for this class template, or the
    parameter that cannot be guessed."""
    if (override := OVERRIDES.get(name.split("::")[-1])) is not None:
        return override
    args = []
    for decl, has_default in params:
        if has_default: break
        kind, pname = decl.rsplit(maxsplit=1)
        if kind in ("class", "typename") and pname.lower() in TYPES:
            args.append(TYPES[pname.lower()])
        elif kind in INTEGERS:
            args.append(INTEGER)
        elif kind == "bool":
            args.append("true")
        else:
            return decl
    return [args]


def generate(modules):
    """Generates an lbuild project with all driver modules and a CompilationDB."""
    shutil.rmtree(build_dir, ignore_errors=True)
    build_dir.mkdir(parents=True)
    project = f"<library><extends>{board}</extends><modules>\n"
    project += "".join(f"<module>{m}</module>\n" for m in ["modm:build:compilation_db",
        "modm:platform:i2c:1", "modm:platform:spi:1", "modm:platform:uart:1",
        "modm:platform:1-wire.bitbang", "modm:platform:timer:2"] + modules)
    (build_dir / "project.xml").write_text(project + "</modules></library>\n")
    rc, output = run(f"lbuild -r {repo_dir}/repo.lb build", build_dir)
    if rc: sys.exit(output)


def main(jobs, filter):
    print(f"Discovering drivers for {board}")
    generate([])
    rc, output = run(f"lbuild -r {repo_dir}/repo.lb discover", build_dir)
    modules = sorted(m for m in set(re.findall(r"Module\((modm:driver:[\w.:]+)\)", output)) if re.search(filter, m))
    print(f"Generating {len(modules)} driver modules")
    generate(modules)

    skipped, instances = [], 0
    for header in sorted((build_dir / "modm/src/modm/driver").glob("**/*.hpp")):
        if header.stem.endswith("_impl"): continue
        lines = ["#include <modm/platform.hpp>", f"#include <{header.relative_to(build_dir / 'modm/src')}>"]
        for name, params in class_templates(header):
            args = arguments(name, params)
            if isinstance(args, str) or not args:
                skipped.append(f"{name} ({args or 'override'})")
                continue
            instantiations = [f"template class {name}<{', '.join(a)}>;" for a in args]
            lines += [d for n, d in EXTRAS.items() if n in "".join(instantiations)] + instantiations
            instances += len(args)
        if len(lines) > 2:
            source = build_dir / "drivers" / header.relative_to(build_dir / "modm/src/modm/driver").with_suffix(".cpp")
            source.parent.mkdir(parents=True, exist_ok=True)
            source.write_text("\n".join(lines) + "\n")

    run("python3 modm/tools/builder_compilation_db.py drivers", build_dir)
    commands = [c for c in json.loads((build_dir / "compile_commands.json").read_text())
                if c["file"].startswith(("drivers/", "modm/src/modm/driver/"))]
    print(f"Compiling {len(commands)} files with {instances} instantiations, skipping {len(skipped)} class templates:")
    print("\n".join(f"- {s}" for s in skipped))

    def compile(command):
        cmd = re.sub(r" -o \S+", " -o /dev/null", command["command"])
        return command["file"], *run(cmd, build_dir)
    with ThreadPool(jobs) as pool:
        results = pool.map(compile, commands)

    failures = [(f, o) for f, rc, o in results if rc]
    for file, output in failures:
        print("=" * 90 + f"\nFailed: {file}\n{output}")
    print("=" * 90 + f"\n{len(failures)} of {len(results)} files failed to compile:")
    for file, output in failures:
        error = next((l for l in output.splitlines() if "error" in l), "")
        print(f"- {file}: {error.replace(str(build_dir) + '/', '')}")
    return len(failures)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--filter", default="", help="Only compile driver modules matching this regex.")
    parser.add_argument("--jobs", default=os.cpu_count(), type=int, help="Number of parallel compile jobs.")
    args = parser.parse_args()
    sys.exit(main(args.jobs, args.filter))
