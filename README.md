# Dirty Digital Synth (DDS-1)

![DDS-1 front and back panel](docs/images/dds1-render.png)

*Concept render, not a photo of finished hardware.*

DDS-1 is an open-source, low-cost diy synthesizer built from off-the-shelf modules.
It is inspired by the M-VAVE FM-1 and aims to run software written for it,
with more memory, more processing power and a bigger touch screen.

DDS-1 is a platform for many synthesis engines, not only FM. It starts with
the DX7-style FM engine from the official
[FM-1 open firmware](https://github.com/m-vave/fm1_open). More engines
(subtractive, drums, samples, chiptune and others) will be added on top of
the same API.

## How it works

The FM-1 firmware is written against a small C API (`fm1.h` and a few related
headers). On the FM-1 that API is implemented by a closed library for the
JieLi AC791N chip, licensed for FM-1 hardware only. DDS-1 implements the same
API on an STM32H743, so FM-1 applications and the open engines from
`fm1_open` can be built for DDS-1 from source.

- Same panel layout as the FM-1 (27 keys, 14 buttons, 7 encoders), so FM-1
  user interfaces work without redesign.
- FM-1 screens are 240x240. On the 4" 320x480 display they are shown 1:1 in a
  240x240 window, with the rest of the screen free for DDS-1 views.
- No Bluetooth: MIDI and audio are wired. The Bluetooth part of the API is
  stubbed so FM-1 applications still build.

## Hardware (v1 prototype)

| Part | DDS-1 | FM-1 for comparison |
| --- | --- | --- |
| MCU | STM32H743VIT6, Cortex-M7, 480 MHz, 1 MB RAM (WeAct board) | JieLi AC791N, 2 cores at 360 MHz, 578 KB RAM |
| Storage | 2 MB internal flash, 8 MB QSPI flash, 8 MB SPI flash, microSD | 1 MB flash |
| Display | 4" 320x480 TFT, ST7796 over SPI, capacitive touch over I2C | 240x240 TFT, ST7789 |
| Audio | PCM5102A DAC over I2S, line and headphone out | external codec |
| Keys and controls | 27 mechanical keys, 14 lit buttons, 7 encoders, master pot | 27 keys, 14 buttons, 7 encoders, master pot |
| MIDI | 5-pin DIN in and out, USB MIDI | TRS in, USB MIDI, BLE MIDI |
| USB | MIDI, audio, firmware update from the browser (planned) | MIDI, audio, update |
| Power | 18650 cell with charger, or USB-C | built-in battery |

The pinout is in [docs/pinout.md](docs/pinout.md).

## Bill of materials (prototype)

| Part | Qty |
| --- | --- |
| WeAct STM32H743VIT6 core board | 1 |
| 4" 320x480 ST7796 SPI display with capacitive touch | 1 |
| PCM5102A DAC module | 1 |
| EC11 rotary encoder with push switch | 7 |
| MIDI IN/OUT/THRU adapter board | 1 |
| 74HC595 shift register (LEDs) | 6 |
| 1N4148 diodes (key matrix) | 50 |
| 10 kOhm potentiometer (master) | 1 |
| 18650 cell | 1 |
| Mechanical key switches (Outemu) and keycaps | 27 |
| PB86 push buttons with LED | 14 |
| 3.5 mm jacks (PJ392) | 2 |
| 18650 charger and 5 V boost converter | 1 |
| ST-Link V2 programmer | 1 |

## Repository layout

| Path | Contents |
| --- | --- |
| `third_party/fm1_open` | official FM-1 open firmware and SDK headers (git submodule) |
| `board/dds1` | DDS-1 implementation of the FM-1 API for the STM32H743 |
| `firmware` | STM32CubeIDE project (added when the hardware arrives) |
| `host/bench` | PC benchmark of the DX7 engine |
| `docs` | pinout and design notes |

Clone with submodules:

```sh
git clone --recurse-submodules https://github.com/CaspiusLabs/DDS-1.git
```

## Status

Early planning, December 2026.

- [x] Research of the FM-1 hardware, SDK and community firmware
- [x] MCU choice (STM32H743), specification and BOM
- [x] Draft pinout
- [x] DX7 engine builds on a PC and for Cortex-M7, first benchmark (`host/bench`)
- [ ] Prototype on a breadboard: audio, DX7 voice count on the H743, display, touch, controls, MIDI, USB
- [ ] FM-1 API implementation in `board/dds1`
- [ ] Ports of open community firmware (Felucca, Lunar Modulator, XoX)
- [ ] More synthesis engines
- [ ] Closed-firmware FM engine without GPL code (see [docs/licensing.md](docs/licensing.md))
- [ ] PCB and enclosure

## License

DDS-1's own code and documentation are released under the [MIT License](LICENSE).

Third-party code keeps its own license. `third_party/fm1_open` is a separate
project: its application code is GPLv3 with the FM1 SDK linking exception,
and its components are listed in its `THIRD_PARTY.md`. A firmware build that
includes GPLv3 code from `fm1_open` must be distributed under GPLv3 as a
whole.

DDS-1 therefore plans two firmware builds:

- **Open firmware (GPLv3):** FM-1 compatible, may use `fm1_open`, Felucca and other GPL code.
- **Closed firmware (commercial):** no GPL code at all, including `fm1_open`,
  Felucca and Emerald-YM GPL code. Its FM engine is written from scratch or
  based on MIT/Apache code such as the original msfa.

Which files are GPL today, and what must be replaced before a commercial
release, is listed in [docs/licensing.md](docs/licensing.md).
