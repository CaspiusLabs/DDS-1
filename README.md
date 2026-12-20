# Dirty Digital Synth (DDS-1)

![DDS-1 front and back panel](docs/images/dds1-render.png)

*Concept render, not a photo of finished hardware.*

DDS-1 is an open-source DIY digital synthesizer concept built from
off-the-shelf modules. It is inspired by the M-VAVE FM-1 and is designed
around an STM32H743 platform, with expanded storage, a larger touchscreen
and room for multiple synthesis engines.

The project is in the prototype-planning stage. Renders, pin assignments,
schematics and hardware notes are design references; they are not yet
production-ready or validated on assembled hardware.

DDS-1 is intended to support several synthesis engines, not only FM. The
initial software direction is a DX7-style FM engine, followed by possible
subtractive, drum, sample-based and chiptune engines using a shared platform
architecture.

## Project goals and FM-1 compatibility

The FM-1 open firmware exposes a C API (including `fm1.h` and related
headers). DDS-1 aims to provide a compatible implementation of the required
FM-1 platform API on the STM32H743 so that suitable FM-1 applications and
open engines can eventually be ported.

**This compatibility layer is a project goal, not a completed feature.**
The DDS-1 board implementation and firmware integration have not yet been
completed or validated on hardware. The FM-1's closed JieLi AC791N library is
not part of DDS-1.

- DDS-1 is a desktop module without an integrated piano keyboard. Notes are
  intended to arrive from an external MIDI keyboard over DIN or USB host.
- FM-1 note-key and mode-button functions are intended to be mapped to MIDI
  input, the touchscreen and the 12 pads.
- The FM-1 user interface is designed for a 240x240 display. The proposed
  4-inch 320x480 DDS-1 display can reserve a 240x240 area for compatible
  screens while leaving the remaining area for DDS-1 controls.
- Bluetooth is not planned for the initial hardware. MIDI and audio are wired.

## Hardware architecture (prototype design)

| Part | DDS-1 design | FM-1 for comparison |
| --- | --- | --- |
| MCU | STM32H743VIT6, Cortex-M7, up to 480 MHz (WeAct board) | JieLi AC791N, dual-core |
| Storage | Internal flash, QSPI flash, SPI flash, microSD and USB storage | 1 MB flash |
| Display | 4-inch 320x480 TFT, ST7796 over SPI, capacitive touch with FT6336U over I2C | 240x240 TFT, ST7789 |
| Playing | External MIDI keyboard | 27 keys |
| Left panel | MASTER (pot), SELECT, PRESETS, ALGORITHM (encoders) | Encoders and master pot |
| Top panel | KNOB1 to KNOB4 (encoders), 12 lit pads in a 2x6 grid | 14 buttons |
| MIDI | 5-pin DIN IN/OUT, USB device and USB host | TRS MIDI, USB MIDI, BLE MIDI |
| USB | Device (USB-C: MIDI, data, firmware update) and host (USB-A: MIDI keyboards, storage) | MIDI, audio, update |
| Audio | PCM5102A DAC: AUDIO OUT L/MONO and R, PHONES | Stereo out |
| Back panel | POWER, DC IN 9-12 V, USB device, USB host, MIDI IN/OUT, AUDIO OUT L/MONO and R, PHONES, microSD | |
| Bluetooth | Not planned for the initial design | BLE MIDI and audio |

The selected display module is specified as a 4-inch 320x480 TFT with an
ST7796 LCD controller and an FT6336U capacitive-touch controller. The module
specification indicates 5 V supply. Its exact connector pinout, logic voltage
levels and reset/backlight electrical requirements must be verified against
the purchased module before wiring. The proposed MCU pin assignments remain
drafts pending STM32CubeMX and electrical validation. The module, its open
questions and the planned display/touch firmware architecture are described
in [docs/hardware/display-touch-module.md](docs/hardware/display-touch-module.md).

The proposed pinout is in [docs/pinout.md](docs/pinout.md), the wiring
schematic is documented in [docs/schematic](docs/schematic/README.md)
([SVG](docs/schematic/dds1-schematic.svg)), and the WeAct board reference is
in [docs/hardware](docs/hardware/weact-stm32h7xx.md).

## Bill of materials (prototype draft)

The BOM is preliminary and must be reconciled with the final front-panel
switch/keycap design before parts are ordered. Pin assignments are also
drafts: verify alternate functions, board-revision pin usage, power
integrity, display logic levels and USB host current limits on the actual
WeAct board before wiring or soldering.

| Part | Qty |
| --- | --- |
| WeAct STM32H743VIT6 core board | 1 |
| 4-inch 320x480 ST7796 SPI display with FT6336U capacitive touch | 1 |
| PCM5102A DAC module | 1 |
| Headphone amplifier module | 1 |
| 6.35 mm jacks (L/MONO, R, PHONES) | 3 |
| EC11 rotary encoder with push switch | 7 |
| 10 kOhm potentiometer (MASTER) | 1 |
| Knobs | 8 |
| PB86 push buttons with LED (pads) | 12 |
| 74HC595 shift register (pad LEDs) | 2 |
| 1N4148 diodes (switch matrix) | 20 |
| MIDI IN/OUT/THRU adapter board | 1 |
| USB-A socket (host) with 500 mA polyfuse | 1 |
| Panel-mount USB-C extension (device) | 1 |
| Panel-mount microSD extension | 1 |
| DC jack 5.5/2.1 mm | 1 |
| Step-down converter 9-12 V to 5 V, 2 A min | 1 |
| SS34 protection diode | 1 |
| Power switch | 1 |
| ST-Link V2 programmer | 1 |

## Repository layout

| Path | Contents |
| --- | --- |
| `third_party/fm1_open` | Official FM-1 open firmware and SDK headers (Git submodule) |
| `board/dds1` | Planned DDS-1 implementation of the FM-1 platform API for STM32H743 |
| `firmware` | STM32H743 firmware foundation (CMake): startup, clocks, MPU/cache policy, BSP; see [firmware/README.md](firmware/README.md) |
| `host/bench` | PC benchmark of the DX7 engine |
| `docs` | Pinout, wiring schematic and hardware references |

Clone with submodules:

```sh
git clone --recurse-submodules https://github.com/CaspiusLabs/DDS-1.git
```

## Status

Early prototype planning, December 2026. No assembled DDS-1 hardware
prototype has been validated yet.

- [x] Research of the FM-1 hardware, SDK and community firmware
- [x] MCU choice (STM32H743), preliminary hardware specification and BOM
- [x] Draft pinout and block-level wiring schematic
- [x] DX7 engine builds on a PC and for Cortex-M7; first benchmark in `host/bench`
- [x] STM32H743 firmware foundation builds and passes static checks (not yet run on hardware)
- [ ] Verify the selected display module pinout, logic levels and power requirements
- [ ] Breadboard prototype: audio, DX7 voice count on the H743, display, touch, controls, MIDI and USB
- [ ] Implement the FM-1 platform API in `board/dds1`
- [ ] Integrate and validate firmware on the STM32H743
- [ ] Port open community firmware (Felucca, Lunar Modulator, XoX), subject to compatibility and license review
- [ ] Add more synthesis engines
- [ ] Develop a closed-firmware FM engine without GPL code (see [docs/licensing.md](docs/licensing.md))
- [ ] PCB and enclosure

## License

DDS-1's own code and documentation are released under the [MIT License](LICENSE).

Third-party code keeps its own license. `third_party/fm1_open` is a separate
project: its application code is GPLv3 with the FM1 SDK linking exception,
and its components are listed in its `THIRD_PARTY.md`. A firmware build that
includes GPLv3 code from `fm1_open` must comply with GPLv3 distribution
requirements.

DDS-1 therefore plans two firmware builds:

- **Open firmware (GPLv3):** may use `fm1_open`, Felucca and other GPL code,
  subject to each component's license.
- **Closed firmware (commercial):** must not include GPL code, including
  `fm1_open`, Felucca or GPL-licensed Emerald-YM code. Its FM engine must be
  written independently or use code under a compatible permissive license,
  such as MIT or Apache-2.0.

Which files are GPL today, and what must be replaced before a commercial
release, is listed in [docs/licensing.md](docs/licensing.md).
