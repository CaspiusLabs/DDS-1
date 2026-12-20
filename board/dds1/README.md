# board/dds1: FM-1 SDK API on the STM32H743

This folder will hold the DDS-1 implementation of the FM-1 SDK API
(`third_party/fm1_open/sdk/include/fm1*.h`). FM-1 applications and the
open engines from `fm1_open/web` link against it instead of the closed
`libfm1_engine.a`, which is licensed for FM-1 hardware only.

| API | DDS-1 implementation | Status |
| --- | --- | --- |
| `fm1_engine_render()` and audio blocks | SAI1 (I2S) + DMA to PCM5102A, 128 frames at 44.1 kHz | planned |
| `fm1_screen_*` | ST7796 4" 320x480 over SPI2 + DMA, FM-1 UI in a 240x240 window | planned |
| Touch (DDS-1 extension) | capacitive controller on I2C1 | planned |
| `fm1_controls_read()`, `fm1_led_set()` | 7 encoders on GPIO, 12 pads in a 4x5 matrix, pad LEDs on 74HC595; FM-1 keys and buttons mapped to MIDI input, touch and pads | planned |
| `fm1_midi_*` | USART2 DIN in/out, USB MIDI device and host (TinyUSB) | planned |
| `fm1_flash_*`, `fm1_flash_map()` | 8 MB QSPI flash, memory-mapped | planned |
| `fm1_usb_audio_*` | USB audio (TinyUSB) | planned |
| `fm1_bluetooth_*`, `fm1_ble_*` | stubs, DDS-1 has no Bluetooth | done: `fm1_bluetooth_stub.c` |

The pinout is in [docs/pinout.md](../../docs/pinout.md).
