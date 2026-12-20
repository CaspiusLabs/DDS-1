# DDS-1 firmware

Firmware foundation for DDS-1 on the **WeAct Studio STM32H7xx Core Board
V1.2** with an **STM32H743VIT6** (Cortex-M7, 2 MB flash, 1 MB RAM).

This is the MCU foundation only: startup, linker script, clocks, MPU and
cache policy, fault handling, a minimal board support package (on-board LED
and K1 key) and a bring-up application. No display, touch, audio, MIDI, USB,
storage or synthesis code is included yet.

> [!IMPORTANT]
> **Hardware status:** this firmware has been built and checked statically.
> It has **not** yet been run on a WeAct board. See
> [Implementation status](#implementation-status) and the
> [bring-up checklist](docs/bringup-checklist.md).

## Contents

- [Required tools](#required-tools)
- [Getting the sources](#getting-the-sources)
- [Building](#building)
- [Flashing](#flashing)
- [What the firmware does](#what-the-firmware-does)
- [Architecture](#architecture)
- [Memory map](#memory-map)
- [DMA and cache policy](#dma-and-cache-policy)
- [Clock configuration](#clock-configuration)
- [Validation](#validation)
- [Implementation status](#implementation-status)
- [Known limitations](#known-limitations)
- [Next steps](#next-steps)
- [Third-party code](#third-party-code)

## Required tools

| Tool | Version used | Notes |
| --- | --- | --- |
| Arm GNU toolchain (`arm-none-eabi-gcc`) | 13.2.1 (13.2.rel1) | On `PATH`, or pass `-DARM_TOOLCHAIN_DIR=<dir>/bin` |
| CMake | 3.22 or newer (tested with 3.28) | |
| Ninja | any recent | Used by the presets |
| Python 3 | 3.8 or newer | Validation scripts; standard library only |
| Host C compiler (`cc`) | gcc or clang | Host unit tests only |
| ST-Link V2 or USB-C (DFU) | | Flashing |
| STM32CubeProgrammer or OpenOCD | | Flashing; not needed to build |

On Debian/Ubuntu: `sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi cmake ninja-build python3`.
On Windows and macOS, install the
[Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads),
CMake and Ninja, or use the toolchain bundled with STM32CubeCLT.

## Getting the sources

The STM32 drivers are Git submodules, pinned to tagged releases:

| Path | Repository | Version |
| --- | --- | --- |
| `Drivers/STM32H7xx_HAL_Driver` | [STMicroelectronics/stm32h7xx-hal-driver](https://github.com/STMicroelectronics/stm32h7xx-hal-driver) | v1.11.7 |
| `Drivers/CMSIS/Device/ST/STM32H7xx` | [STMicroelectronics/cmsis-device-h7](https://github.com/STMicroelectronics/cmsis-device-h7) | v1.10.8 |
| `Drivers/CMSIS/Core` | [STMicroelectronics/cmsis-core](https://github.com/STMicroelectronics/cmsis-core) | v5.9.0_20250520 |

```sh
git clone --recurse-submodules https://github.com/CaspiusLabs/DDS-1.git
# or, in an existing clone:
git submodule update --init firmware/Drivers
```

CMake stops with a clear message if the driver submodules are missing.

## Building

From `firmware/`:

```sh
cmake --preset debug          # or: release
cmake --build --preset debug
ctest --preset debug          # host-side validation, see below
```

Outputs in `build/<preset>/`:

| File | Contents |
| --- | --- |
| `dds1_firmware.elf` | Image with debug information (for the debugger and OpenOCD) |
| `dds1_firmware.hex` | Intel HEX |
| `dds1_firmware.bin` | Raw flash image, to be written at `0x08000000` |
| `dds1_firmware.map` | Linker map with cross reference |

Build types: `debug` uses `-Og -g3`, `release` uses `-O2 -g`. Warnings in
DDS-1 sources are errors (`-DDDS1_WARNINGS_AS_ERRORS=OFF` to relax during
development); third-party HAL sources are compiled with warnings off.

Without presets:

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug
```

**Clean build test:** `tools/clean_build_test.sh` deletes both build
directories, configures and builds Debug and Release from scratch, runs all
tests and checks the output files.

**IDE use:** the project is a plain CMake project. It can be opened in VS Code
with the STM32Cube or CMake Tools extensions, or in any IDE that imports CMake
projects (`compile_commands.json` is generated). Importing into STM32CubeIDE
has not been tried. No STM32CubeMX `.ioc` file is included: the drivers and
configuration are maintained by hand, and CubeMX is to be used for pin and
clock cross-checks, not for code generation into this tree.

## Flashing

> Flashing has **not** been tested with this firmware yet; the commands below
> are the standard ones for the STM32H743.

**ST-Link (SWD).** Connect the ST-Link to the WeAct 4-pin SWD header
(3V3, SWDIO = PA13, SWCLK = PA14, GND).

```sh
# STM32CubeProgrammer
STM32_Programmer_CLI -c port=SWD -w build/debug/dds1_firmware.elf -v -rst

# OpenOCD
openocd -f interface/stlink.cfg -f target/stm32h7x.cfg \
        -c "program build/debug/dds1_firmware.elf verify reset exit"
```

**USB DFU (ROM bootloader).** Hold BOOT0, press and release NRST, release
BOOT0, then:

```sh
STM32_Programmer_CLI -c port=USB1 -w build/debug/dds1_firmware.bin 0x08000000 -v -rst
# or
dfu-util -a 0 -s 0x08000000:leave -D build/debug/dds1_firmware.bin
```

**Debugging.** Any SWD debugger that reads the ELF works. With a debugger
attached, a fault or panic stops at a breakpoint inside
`platform_fault_entry()`; the fault record is in `platform_fault_record`
(`platform_fault.c`) and the boot state in `platform_boot_info`.

## What the firmware does

After reset, on the blue on-board LED (PE3):

| LED | Meaning |
| --- | --- |
| 10 fast blinks right after reset | The previous run ended in a fault or panic. The record is cleared after this indication, so it is shown once; if the board resets before the indication finishes, it is shown again |
| 1 Hz heartbeat (500 ms on / 500 ms off) | Running normally; platform self-test passed |
| On while K1 is held | K1 key (PC13) read correctly |
| N short blinks, long pause, repeating | Fault: 1 HardFault, 2 MemManage, 3 BusFault, 4 UsageFault, 5 NMI (e.g. HSE failure), 6 panic (clock setup failed, self-test failed, assert) |

At boot the platform self-test (`Platform/Src/platform_selftest.c`) checks
the device ID, the clock frequencies, flash wait states and VOS read back
from the hardware, that caches and MPU are on, that ITCM code was copied and
runs, and that each special RAM section was placed and zeroed as designed.

## Architecture

```text
firmware/
  CMakeLists.txt, CMakePresets.json
  cmake/              arm-none-eabi toolchain file, STM32H743 target flags
  startup/            ST startup file (vector table, Reset_Handler)
  linker/             STM32H743VITx_FLASH.ld
  Core/               STM32Cube-style entry: main.c, IRQ handlers, HAL config, MSP, syscalls
  Drivers/            STM32 HAL and CMSIS (submodules, unmodified)
  Platform/           MCU layer: clocks, MPU/cache, memory sections, faults, self-test
  BSP/DDS1/           board layer: pins, LED, key, time base
  App/                application (bring-up application for now)
  tools/              validation scripts and the clean build test
  tests/host/         host unit tests for hardware-independent code
  docs/               bring-up checklist
```

Layers and dependencies (each layer uses only the ones below it):

```text
  App          app_main(): application logic. Later: engines, UI, MIDI.
   |
  BSP/DDS1     bsp_init, bsp_led_*, bsp_key_pressed, bsp_millis/micros/delay.
   |           The only place that knows board pins (bsp_pins.h).
  Platform     platform_init, clocks, MPU/caches, DMA memory sections,
   |           cache maintenance, faults, boot info, self-test.
   |           Knows the STM32H743, not the board.
  Core         main(), Error_Handler, SysTick, HAL configuration.
   |
  Drivers      STM32H7 HAL + CMSIS (third party).
```

Boot sequence:

1. `Reset_Handler` (`startup/startup_stm32h743xx.s`): stack pointer,
   `ExitRun0Mode()` (LDO supply), `SystemInit()` (FPU, RCC reset, SRAM1-3
   clocks), `.data` copy, `.bss` zero, `platform_init_ram_sections()`
   (ITCM code copy, zeroing of the AXI/SRAM1-4 sections), constructors,
   `main()`.
2. `platform_init()`: read and clear the reset cause, capture a fault record
   left by the previous run, enable separate fault handlers and
   divide-by-zero trap, MPU, I-cache and D-cache, `HAL_Init()`
   (SysTick 1 kHz), clock tree, HSE clock security system, DWT cycle counter,
   boot info.
3. `bsp_init()`: LED pin (off) and K1 input.
4. `app_main()`: self-test, then the heartbeat loop.

Fault path: the naked fault handlers pick the exception frame from MSP or
PSP, switch to a dedicated 1 KB fault stack (`platform_fault_stack`) and call
`platform_fault_entry()`. It disables interrupts and the MPU, records the
frame (only if the hardware stacked it: no `MSTKERR`/`STKERR`, and it lies in
RAM) and the fault status registers, seals the record with a checksum and
writes the magic last. Because the fault code never runs on the main stack,
it works after a stack overflow and cannot overwrite the frame it records.

Future synthesis-engine integration goes into `App/` (engine code itself in
its own directory, e.g. `firmware/Engine/` or the existing `board/dds1` FM-1
API layer), using `DDS1_ITCM_CODE` for hot loops and `DDS1_DMA_D2` for the
SAI audio buffers. The startup file is ST's template with one added call;
`system_stm32h7xx.c` is used unmodified from the CMSIS submodule.

## Memory map

STM32H743VI memories (RM0433) and their DDS-1 use:

| Memory | Address | Size | Bus / domain | Cache | DDS-1 use |
| --- | --- | --- | --- | --- | --- |
| ITCM | `0x00000000` | 64 KB | CPU only (MDMA via AHBS) | - | `.itcm_text`: time-critical code (`DDS1_ITCM_CODE`) |
| Flash | `0x08000000` | 2 MB (2 banks) | AXI | WT (default) | Code, constants, init data |
| DTCM | `0x20000000` | 128 KB | CPU only (MDMA via AHBS) | - | `.data`, `.bss`, `.noinit`, heap (16 KB), stack (top of DTCM, at least 8 KB) |
| AXI SRAM | `0x24000000` | 480 KB | D1 AXI | write-back | `.axi_bss` (`DDS1_AXI_BSS`): large CPU data |
| AXI SRAM (top) | `0x24078000` | 32 KB | D1 AXI | **non-cacheable** (MPU) | `.dma_d1` (`DDS1_DMA_D1`): SDMMC1, MDMA buffers |
| SRAM1 | `0x30000000` | 128 KB | D2 AHB | **non-cacheable** (MPU) | `.dma_d2` (`DDS1_DMA_D2`): DMA1/DMA2 and USB buffers |
| SRAM2 + SRAM3 | `0x30020000` | 160 KB | D2 AHB | write-back | `.d2_bss` (`DDS1_D2_BSS`): general data |
| SRAM4 | `0x38000000` | 64 KB | D3 AHB | **non-cacheable** (MPU) | `.dma_d3` (`DDS1_DMA_D3`): BDMA buffers |
| Backup SRAM | `0x38800000` | 4 KB | D3 | - | unused |

The default `.data`/`.bss` go to DTCM: zero wait state, no cache effects, and
it keeps AXI SRAM free for large buffers. The stack grows down from the top
of DTCM; the lowest 32 bytes of the stack area are an MPU no-access guard, so
a stack overflow causes a MemManage fault instead of silent corruption.

MPU regions (`Platform/Src/platform_cache.c`):

| # | Base | Size | Attributes | Purpose |
| --- | --- | --- | --- | --- |
| 0 | `0x00000000` | 4 GB, subregions 3-6 only (`0x60000000-0xDFFFFFFF`) | no access, XN | Blocks speculative CPU reads to FMC/QSPI/external space (nothing is fitted there) |
| 1 | `0x24078000` | 32 KB | Normal, non-cacheable, shareable, XN | `.dma_d1` |
| 2 | `0x30000000` | 128 KB | Normal, non-cacheable, shareable, XN | `.dma_d2` |
| 3 | `0x38000000` | 64 KB | Normal, non-cacheable, shareable, XN | `.dma_d3` |
| 4 | `_stack_guard` | 32 B | no access, XN | Stack overflow guard |

Everything else uses the default memory map (`PRIVDEFENA`). The linker
script, `Platform/Inc/platform_memmap.h` and the MPU code describe the same
regions; link-time `ASSERT`s, `_Static_assert`s, `tools/check_elf.py` and the
boot self-test check that they agree.

## DMA and cache policy

Which DMA master can reach which memory (RM0433 bus-master-to-bus-slave
interconnect; encoded in `platform_dma_can_access()` and unit-tested):

| Master | ITCM | DTCM | AXI SRAM | SRAM1-3 | SRAM4 |
| --- | --- | --- | --- | --- | --- |
| DMA1 / DMA2 (SAI1, SPI2, USART2, ...) | no | **no** | yes | yes | yes |
| USB OTG internal DMA | no | **no** | yes | yes | yes |
| SDMMC1 internal DMA (microSD) | no | **no** | yes | **no** | **no** |
| BDMA (D3 peripherals only) | no | **no** | **no** | **no** | yes |
| MDMA | yes | yes | yes | yes | yes |

Rules:

1. **Never** put a DMA buffer in a normal global, static or local variable:
   those are in DTCM, which DMA1/DMA2, BDMA, SDMMC1 and USB cannot access.
2. Put DMA buffers in the non-cacheable DMA section that the DMA master can
   reach. No cache maintenance is then required, only the usual memory
   barrier (`platform_dma_prepare_tx()` issues a `DSB`).
3. If a DMA buffer must live in cacheable memory (`DDS1_AXI_BSS`,
   `DDS1_D2_BSS`), it must start on a 32-byte boundary and have a size that is
   a multiple of 32 bytes (`DDS1_CACHE_ALIGNED`, `DDS1_CACHE_ROUND_UP`), and:
   - memory to peripheral: `platform_dma_prepare_tx()` (D-cache clean) before
     starting the transfer;
   - peripheral to memory: `platform_dma_prepare_rx()` (invalidate) before
     starting, and `platform_dma_complete_rx()` (invalidate again) after
     completion, before the CPU reads the data.
   `platform_cache_invalidate()` panics on a non-aligned range, because
   invalidating a partially used cache line would discard unrelated data.
   `DDS1_ASSERT_CACHE_LINE_MULTIPLE(buf)` checks the size at compile time.
4. Do not share a cache line between a DMA buffer and CPU-only data. An RX
   buffer belongs to the DMA from `platform_dma_prepare_rx()` until
   `platform_dma_complete_rx()`; CPU writes to a cacheable RX buffer before
   `prepare_rx()` are discarded.
5. Invalid arguments are handled the same way by every helper: zero length
   is a no-op; a range that wraps the address space or exceeds `INT32_MAX`,
   or a misaligned range passed to an invalidating helper, panics
   (`PLATFORM_PANIC_CACHE_ARGS`). The checks also run with the D-cache off.
   Clean and clean+invalidate round out to whole lines, which never loses
   data. For non-cacheable buffers the helpers only issue a `DSB`.

Where future buffers go:

| Subsystem | DMA master | Section | Notes |
| --- | --- | --- | --- |
| Audio, SAI1 to PCM5102A | DMA1/DMA2 | `DDS1_DMA_D2` (SRAM1) | Double buffer, 2 x 128 frames x 2 ch x 32 bit = 2 KB; highest DMA priority |
| Display, SPI2 to ST7796 | DMA1/DMA2 | `DDS1_DMA_D2` (SRAM1) | Strip/tile render buffers, e.g. 2 x 25.6 KB (see display doc) |
| MIDI, USART2 RX/TX | DMA1/DMA2 | `DDS1_DMA_D2` (SRAM1) | Small ring buffers |
| USB device and host (OTG) | USB DMA, or CPU FIFO access | `DDS1_DMA_D2` (SRAM1) | Only if the USB internal DMA is enabled; TinyUSB usually uses FIFO mode |
| microSD, SDMMC1 | SDMMC1 IDMA | `DDS1_DMA_D1` (AXI top 32 KB) | SRAM1-3 and DTCM are **not** reachable by SDMMC1 |
| QSPI flash (memory-mapped) | none / MDMA | `DDS1_DMA_D1` if copied with MDMA | Read-only assets; needs its own MPU region at `0x90000000` |
| SPI1 on-board flash | DMA1/DMA2 | `DDS1_DMA_D2` | |
| ADC3, SAI4, SPI6, LPUART1 | BDMA | `DDS1_DMA_D3` (SRAM4) | Not planned for DDS-1 |
| Synthesis engine state | none | DTCM (default) or `DDS1_AXI_BSS` | Hot loops in `DDS1_ITCM_CODE` |

SRAM1 is 128 KB; if audio + display + MIDI + USB buffers outgrow it, the
next step is to move display buffers to cacheable `DDS1_D2_BSS` with the
cache maintenance rules above, or to enlarge the non-cacheable window.

## Clock configuration

Verified board facts (WeAct V1.2 schematic, crystals X1 and X2; WeAct's own
STM32H743 HAL examples use `HSE_VALUE = 25000000`):

- HSE: **25 MHz crystal** on PH0/PH1 (not an oscillator, so `RCC_HSE_ON`, not bypass).
- LSE: 32.768 kHz crystal on PC14/PC15 (not enabled yet).
- Supply: LDO (the LQFP100 package has no SMPS).

Clock tree (`Platform/Inc/platform_clock.h`):

```text
HSE 25 MHz --/M1=5--> 5 MHz --xN1=160--> VCO 800 MHz --/P1=2--> SYSCLK 400 MHz
                                                     --/Q1=4--> 200 MHz (pll1_q, unused)
                                                     --/R1=2--> 400 MHz (pll1_r, unused)
SYSCLK 400 MHz --/D1CPRE=1--> CPU 400 MHz (SysTick, DWT)
               --/HPRE=2----> AXI/AHB 200 MHz (flash: 2 wait states)
                              --/2--> APB1, APB2, APB3, APB4: 100 MHz
                                      (APB1/APB2 timer clocks: 200 MHz)
PLL2, PLL3: off. HSI 64 MHz: on (boot clock). HSI48, LSE, CSI: off.
```

| Setting | Value | Limit / rule |
| --- | --- | --- |
| Voltage scaling | VOS1 | 400 MHz max on revisions Y and V |
| PLL1 input | 5 MHz, range 4-8 MHz (`RCC_PLL1VCIRANGE_2`) | |
| PLL1 VCO | 800 MHz, wide range | 192-836 MHz |
| CPU | 400 MHz | VOS1 max 400 MHz |
| AXI/AHB | 200 MHz | VOS1 max 200 MHz |
| APB1-4 | 100 MHz | VOS1 max 100 MHz |
| Flash latency | 2 WS | RM0433 at VOS1: 0 WS to 70 MHz, 1 WS to 140 MHz, 2 WS to 210 MHz |
| HSE CSS | on | HSE failure raises an NMI, reported as fault 5 |

**Why 400 MHz, not 480 MHz:** 480 MHz needs VOS0 (overdrive), which only
exists on silicon revision **V**; revision **Y** is limited to 400 MHz. The
revision of the chip on the purchased board is not known yet. 400 MHz at
VOS1 is valid on both, so the firmware is safe on any STM32H743. The
revision is read at boot (`platform_boot_info.rev_id`: `0x1003` = Y,
`0x2003` = V). A 480 MHz profile can be added once the revision is
confirmed, enabled only if the check passes.

The frequencies are checked three times: `_Static_assert`s in
`platform_clock.c` at compile time, `tools/check_config.py` in the test
suite, and a read-back of RCC, FLASH and PWR registers in the boot
self-test.

Audio clock: 44.1 kHz needs a kernel clock for SAI1 that is an exact
multiple of 44.1 kHz. That is planned on PLL2 or PLL3 with the fractional
divider in the audio PR; PLL1 is not changed for it.

## Validation

`ctest --preset debug` runs:

| Test | What it checks |
| --- | --- |
| `check_elf` | Vector table at `0x08000000`, initial SP = top of DTCM, Thumb reset handler; every section inside its intended memory; DMA sections in their non-cacheable windows and 32-byte aligned; stack guard alignment and minimum stack; only flash content in the image |
| `check_pins` | GPIO ports/pins appear only in `bsp_pins.h`; only confirmed on-board pins (LED PE3, K1 PC13) are used; no provisional display/touch pin and no other DDS-1 pinout pin is touched; no pin assigned twice, in `bsp_pins.h` or in `docs/pinout.md` |
| `check_config` | Clock tree recomputed against VOS1 limits and the flash wait-state table; HAL calls match the plan; HSE = 25 MHz everywhere; startup order and that the startup file differs from ST's template only by the DDS-1 call; required defines and CPU flags |
| `host_unit_tests` | `tests/host/test_memmap.c`: memory classification, DMA reachability table, non-cacheable windows, cache-line range arithmetic. `tests/host/test_fault_record.c`: fault record sealing, checksum, capture at boot, report-once after acknowledge, corruption detection. Built with the host compiler and sanitizers |

`tools/check_scope.py --base origin/main` (run by the clean build test)
fails if a branch touches hardware documentation, the schematic, the DX7
host benchmark, `board/` or the third-party submodules.

## Implementation status

| Item | Status |
| --- | --- |
| CMake build, toolchain file, presets, ELF/HEX/BIN/map | done, builds without warnings |
| Startup, linker script, RAM section initialisation | done, statically checked |
| Clock tree 400 MHz from HSE, VOS1, flash latency, CSS | done, statically checked |
| MPU, I/D cache, DMA sections, cache helpers | done, statically checked and unit-tested |
| Fault handlers, fault record, panic, LED fault codes | done, statically checked |
| BSP: LED (PE3), K1 key (PC13), time base | done, statically checked |
| Boot self-test | done |
| **Run on hardware** | **not done**: no board was available. See [docs/bringup-checklist.md](docs/bringup-checklist.md) |

## Known limitations

- **Not tested on hardware.** Boot, clocks, LED polarity and key polarity
  follow the WeAct V1.2 schematic but have not been observed on a board.
- Silicon revision of the purchased board unknown; clock limited to 400 MHz.
- No debug console: no UART is assigned for it in the DDS-1 pinout and SWO
  (PB3) is used by the on-board SPI flash. Diagnostics are via LED codes and
  the debugger (`platform_boot_info`, fault record).
- Interrupts without a handler go to ST's `Default_Handler`, which spins
  silently (no LED code).
- After a fault the firmware halts with an LED code; it does not reset or use
  a watchdog yet.
- The fault record in `.noinit` survives a reset but not a power cycle. It
  is checksummed, and stays valid until the application acknowledges it
  (`platform_fault_clear()`); the protocol is unit-tested on the host, but
  survival across a real reset is only verifiable on hardware.
- RAM ECC errors (RAMECC) are not monitored.
- Flash programming delay (`FLASH_ACR.WRHIGHFREQ`) is left at its reset
  value; it only matters once the firmware writes to flash.
- The DMA reachability table follows RM0433; it should be re-checked against
  the current RM0433 revision when the first DMA driver is written.
- Not tried in STM32CubeIDE; no `.ioc` file.

## Next steps

Not part of this PR:

1. Hardware bring-up with the [checklist](docs/bringup-checklist.md):
   boot, LED, key, clock measurement (MCO), silicon revision.
2. Debug console (UART or RTT) once a pin is agreed.
3. Audio: SAI1 + DMA to PCM5102A from `DDS1_DMA_D2`, PLL2/3 for 44.1 kHz.
4. DX7 engine integration and on-target benchmark (ITCM/DTCM placement).
5. MIDI (USART2), controls (encoders, matrix, 74HC595), USB.
6. Display and touch, only after the electrical verification in
   [docs/hardware/display-touch-module.md](../docs/hardware/display-touch-module.md).

## Third-party code

- `Drivers/STM32H7xx_HAL_Driver`: STMicroelectronics, BSD-3-Clause.
- `Drivers/CMSIS/Device/ST/STM32H7xx`: STMicroelectronics, Apache-2.0.
- `Drivers/CMSIS/Core`: Arm CMSIS 5 (ST distribution), Apache-2.0.
- `startup/startup_stm32h743xx.s`: copied from cmsis-device-h7 v1.10.8
  (Apache-2.0) with one added call, marked `DDS-1`.
- `Core/Inc/stm32h7xx_hal_conf.h`: derived from the HAL v1.11.7 template
  (BSD-3-Clause).

All are permissive licences, compatible with both planned DDS-1 firmware
builds (see [docs/licensing.md](../docs/licensing.md)).
