# PillOS for SAMD21 (Arduino Zero / XIAO SAMD21)

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)
![Platform: SAMD21G18A](https://img.shields.io/badge/Platform-SAMD21G18A-blue.svg)
![Language: C11](https://img.shields.io/badge/Language-C11-orange.svg)
![Kernel: preemptive round-robin](https://img.shields.io/badge/Kernel-preemptive%20round--robin-green.svg)

**PillOS on the Microchip SAMD21G18A (Arduino Zero, Seeed XIAO SAMD21).**
Bare metal — no ASF, no Arduino core, no CMSIS pack — with a preemptive
kernel, interactive SERCOM shell, heartbeat LED, and optional OLED
dashboard. One port in the [PillOS family](https://github.com/fairooz-rubayet/PillOS);
shared kernel/shell core, SAMD21-specific board layer. See
[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

```
[boot] PillOS 1.0.0 starting
[boot] core clock: 8 MHz
[boot] UART1 console ready (115200 baud, 8N1)
[boot] kernel ready (1 ms tick, 10 ms time slice)
[boot] shell task created
[boot] led task created (PA17 LED, blinking)
[boot] no OLED found (optional - continuing without)
[boot] oled task created
[boot] 4 tasks ready - starting scheduler

   ____  _ _ _    ___  ____   ___
  |  _ \ (_) | |  / _ \/ ___| / _ \
  | |_) | | | | | | | \___ \| | | |
  |  __/ | | | |_| |_| |___) | |_| |
  |_|    |_|_|_|  \___/|____/ \___/

PillOS 1.0.0 - tiny OS for SAMD21G18A (Arduino Zero / XIAO SAMD21) (Cortex-M0+ @ 8 MHz)
Type 'help' for commands.

pill>
```

## Features

- **Preemptive round-robin kernel** (Cortex-M0+): SysTick slices, PendSV
  switches on PSP in Thumb-1-safe assembly, blocking delays, yield.
  Stack high-water marks visible via `tasks`.
- **Interactive SERCOM0 shell:** Tab completion, arrow-key history,
  backspace editing; `help about version info tasks mem uptime led echo
  calc clear oled reboot`.
- **Demo tasks:** PA17 heartbeat LED + SSD1306 OLED dashboard over
  bit-banged I2C (PA08/PA09, direction-switched open-drain emulation).
- **Crystal-free clocking:** internal OSC8M 8 MHz → GCLK0 → SERCOM0.
  Boots identically on every SAMD21 variant/board, nothing to configure.
- **Host-tested portable modules** (calc + ring buffer): 52 checks.

### Size (measured reference build)

| Region | Used | Total | |
|---|---|---|---|
| Flash | 19,528 B | 256 KiB | 7.5% |
| RAM | 14,736 B | 32 KiB | 45% (incl. the 12 KiB stack-pool reservation) |

## Hardware & wiring

| Part | Notes |
|---|---|
| SAMD21G18A board | Arduino Zero, Seeed XIAO SAMD21, generic G18A breakout |
| SWD probe | CMSIS-DAP / Zero's onboard EDBG (flashing, see below) |
| USB-TTL adapter (3.3 V) | console: PA10 (TX) / PA11 (RX) |
| SSD1306 OLED (optional) | I2C addr `0x3C` on PA08/PA09 |

**Console:** SERCOM0 on **PA10 (TX) / PA11 (RX)** — the Zero's D1/D0
Serial1 pins — → USB-TTL adapter, GND common, **115200 8N1**.

**OLED (optional):** VCC→3.3 V, GND→GND, SCL→PA08, SDA→PA09.

> **Bootloader note:** PillOS links at flash `0x0` and overwrites any
> factory SAM-BA/UF2 bootloader (first 8 KiB on Zero/XIAO). Flash over
> SWD after a chip erase (`tools\flash.ps1`). To keep your bootloader,
> set `FLASH ORIGIN = 0x2000, LENGTH = 248K` in
> [`firmware/samd21.ld`](firmware/samd21.ld) and use your normal UF2 flow.

## Quick start

1. Toolchain: `winget install Arm.GnuArmEmbeddedToolchain` (Windows) /
   `apt install gcc-arm-none-eabi` / `brew install --cask gcc-arm-embedded`.
   Or grab `PillOS.bin`/`.hex` from the
   [latest GitHub Release](../../releases).
2. Build: `python tools/build.py` | `make` |
   `cmake -S . -B build && cmake --build build`.
3. Flash via SWD: `powershell .\tools\flash.ps1` (pyOCD,
   `atsamd21g18a`, erases first) or `make flash`.
4. Serial terminal **115200 8N1** on PA10/PA11, reset, type `help`.

Try: `calc (2+3)*4-10/3`, `led blink 200`, `tasks`, `info`.

## Clocks (why 8 MHz?)

SAMD21's DFLL48M needs a 32.768 kHz reference (XOSC32K crystal or USB
SOF) to close the loop at 48 MHz — present on Zero/XIAO but sourced
differently per board. PillOS deliberately runs from the internal
OSC8M (8 MHz, GCLK0) so **every** SAMD21 board boots the same image
with zero configuration. 8 MHz Cortex-M0+ is plenty for the shell and
tasks here. The 48 MHz DFLL upgrade (XOSC32K → GCLK1 → DFLL closed
loop → GCLK0) is a contained change in `board.c` if you want it;
`SystemCoreClock` and the SERCOM baud formula follow automatically.

## Configuration

All tunables in [`firmware/config.h`](firmware/config.h). UART pins are
PA10/PA11 in `uart.c` (PMUX function C); OLED pins PA08/PA09 in
`i2c_bitbang.c`; LED PA17 in `board.c`.

## Project structure

```
firmware/
├── config.h            tunables + chip identity
├── main.c              boot: clocks → SERCOM → tasks → scheduler
├── kernel.c/.h         scheduling policy (shared across ports)
├── port.c/.h           Cortex-M0+ PendSV/SysTick port (Thumb-1 safe)
├── board.c/.h          OSC8M/GCLK0 clocks, PA17 LED, newlib stubs
├── uart.c/.h           SERCOM0 USART (PA10/PA11), RX ring, printf
├── shell.c/.h          interactive shell + commands
├── calc.c/.h ringbuf.h portable, host-tested modules
├── apps.c/.h           LED task + OLED dashboard task
├── oled.c/.h           SSD1306 driver + 3×5 font
├── i2c_bitbang.c/.h    software I2C (direction-switched OD) PA08/PA09
├── samd21_regs.h       minimal register map (verified vs device headers)
├── startup_samd21.c    vector table (IRQ9 = SERCOM0), VTOR, reset
└── samd21.ld           linker script (256 KiB / 32 KiB)
tests/host_test.c       PC tests (52 checks)
docs/ARCHITECTURE.md    how it works + how to extend
```

## Limitations (honest list)

- Runs at 8 MHz by design (see Clocks above). No DFLL/USB clock tree.
- Bare-metal image at `0x0` replaces the factory bootloader (relocatable
  via linker ORIGIN if you want it back).
- No heap/filesystem/networking in the kernel; shell owns the console;
  tasks that return park forever.
  Details in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Testing

```sh
gcc -std=c11 -Wall -Wextra -I firmware tests/host_test.c firmware/calc.c -o host_test
./host_test
```

## License

MIT — see [LICENSE](LICENSE).
