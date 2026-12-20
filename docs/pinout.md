# DDS-1 prototype pinout (WeAct STM32H743VIT6)

Draft. Check every pin in STM32CubeMX (alternate functions, ADC channels)
before soldering. Pins used by the WeAct board come from its
[V12 schematic and HAL examples](https://github.com/WeActStudio/MiniSTM32H7xx).
The camera connector (DCMI) is not used, so its pins are free. PA5 and PA7 are proposed as free GPIOs for the 74HC595 chain; verify their availability on the exact board revision before soldering.

**Used by the board, do not touch:** QSPI (PB2, PB6, PD11-PD13, PE2),
SPI1 flash (PB3, PB4, PD7, CS PD6), microSD (PC8-PC12, PD2, card detect PD4),
on-board 0.96" LCD (PE11-PE14), USB (PA11, PA12), SWD (PA13, PA14),
LED PE3, button PC13, crystals (PH0, PH1, PC14, PC15).

| Block | Signal | Pin | Notes |
| --- | --- | --- | --- |
| Display ST7796 (SPI2) | SCK | PB13 | AF5 |
| | MOSI | PC1 | AF5; PB15 is taken by USB host |
| | CS | PB12 | GPIO |
| | DC | PD8 | GPIO |
| | RESET | PD9 | shared with touch reset |
| | Backlight | PD10 | GPIO, via a transistor if the module needs it |
| Touch (I2C1) | SCL | PB8 | AF4, 4.7 kOhm pull-up |
| | SDA | PB9 | AF4, 4.7 kOhm pull-up |
| | INT | PA10 | EXTI |
| PCM5102A (SAI1 block A) | LRCK (FS) | PE4 | AF6 |
| | BCK (SCK) | PE5 | AF6 |
| | DIN (SD) | PE6 | AF6 |
| | module SCK | GND | PCM5102A derives its clock from BCK, no MCLK |
| | FMT, FLT, DEMP | GND | I2S, normal filter |
| | XSMT | 3.3 V | unmute |
| MIDI (USART2) | TX (OUT) | PA2 | AF7, 31250 baud |
| | RX (IN) | PA3 | AF7, behind the optocoupler |
| USB device (OTG FS) | D-, D+ | PA11, PA12 | board USB-C connector, panel extension |
| USB host (OTG HS, internal FS PHY) | D- | PB14 | AF12 |
| | D+ | PB15 | AF12 |
| | VBUS enable | PD15 | GPIO, switches 5 V to the USB-A socket |
| Encoders A/B | SELECT | PD0, PD1 | scanned in a 1 kHz timer interrupt |
| | PRESETS | PD3, PD5 | |
| | ALGORITHM | PE0, PE1 | |
| | KNOB1 | PE7, PE8 | |
| | KNOB2 | PE9, PE15 | |
| | KNOB3 | PC6, PC7 | |
| | KNOB4 | PB0, PB1 | |
| Matrix 4x5 (12 pads, 7 encoder pushes) | rows | PA0, PA1, PA8, PA15 | outputs, 1N4148 per switch |
| | columns | PB10, PB11, PC4, PC5, PD14 | inputs with pull-up |
| Pad LEDs (2 x 74HC595) | SCK | PA5 | GPIO bit-banged; separate from SPI1 flash |
| | SER (data) | PA7 | GPIO bit-banged; separate from SPI1 flash |
| | RCLK (latch) | PA4 | GPIO | |
| ADC | MASTER pot | PA6 | channel to confirm in CubeMX |

The 74HC595 chain is intentionally bit-banged on PA5/PA7/PA4. Do not route it through SPI1: PB3 and PD7 are used by the on-board SPI1 flash. Confirm GPIO availability and timing in STM32CubeMX before soldering.

Power: DC IN 9-12 V through the SS34 diode and the POWER switch to a 5 V
step-down converter, which feeds the WeAct board's 5 V pin, the display and
the USB host socket.
