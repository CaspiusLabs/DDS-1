# DDS-1 prototype pinout (WeAct STM32H743VIT6)

Draft. Check every pin in STM32CubeMX (alternate functions, ADC channels)
before soldering. Pins used by the WeAct board come from its
[V12 schematic and HAL examples](https://github.com/WeActStudio/MiniSTM32H7xx).
The camera connector (DCMI) is not used, so its pins are free.

**Used by the board, do not touch:** QSPI (PB2, PB6, PD11-PD13, PE2),
SPI1 flash (PB3, PB4, PD7, CS PD6), microSD (PC8-PC12, PD2),
on-board 0.96" LCD (PE11-PE14), USB (PA11, PA12), SWD (PA13, PA14),
LED PE3, button PC13, crystals (PH0, PH1, PC14, PC15).

| Block | Signal | Pin | Notes |
| --- | --- | --- | --- |
| Display ST7796 (SPI2) | SCK | PB13 | AF5 |
| | MOSI | PB15 | AF5 |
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
| Encoders A/B | E1 | PD0, PD1 | scanned in a 1 kHz timer interrupt |
| | E2 | PD3, PD5 | |
| | E3 | PE0, PE1 | |
| | E4 | PE7, PE8 | |
| | E5 | PE9, PE15 | |
| | E6 | PC6, PC7 | |
| | E7 | PB0, PB1 | |
| Matrix 8x6 (27 keys, 14 buttons, 7 encoder pushes) | rows | PA0, PA1, PA8, PA15, PB10, PB11, PC4, PC5 | outputs, 1N4148 per switch |
| | columns | PD14, PD15, PC0, PC1, PB14, PA7 | inputs with pull-up |
| LEDs (6 x 74HC595) | SCK, MOSI | PB3, PD7 | shared with SPI1 flash |
| | LATCH | PA4 | |
| ADC | MASTER pot | PA6 | channel to confirm in CubeMX |
| | battery | PA5 | 1:2 divider |
