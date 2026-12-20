# WeAct STM32H7xx board reference

DDS-1's prototype pin assignments were checked against the manufacturer's
**STM32H7xx Core Board V1.2 schematic**, dated 2023-07-18.

- [WeAct Studio MiniSTM32H7xx repository](https://github.com/WeActStudio/MiniSTM32H7xx)
- [Manufacturer's Hardware directory](https://github.com/WeActStudio/MiniSTM32H7xx/tree/master/Hardware)
- [STM32H7xx SchDoc V12.pdf — V1.2 board schematic](https://github.com/WeActStudio/MiniSTM32H7xx/blob/master/Hardware/STM32H7xx%20SchDoc%20V12.pdf)

The source PDF is intentionally **not copied into this repository**. The
upstream repository contains a GPL-3.0 license, but the PDF itself does not
carry a clearly stated, separate redistribution license or notice. Linking
to the manufacturer's original copy avoids implying permission to mirror
the document. Re-check the upstream terms before redistributing a copy.

## Relevant schematic findings

- On-board SPI Flash: PB3 (MOSI), PB4 (MISO), PD7 (CLK), PD6 (CS).
- QSPI Flash: PB2, PB6, PD11-PD13 and PE2.
- microSD: PC8-PC12 and PD2; card detect on PD4.
- USB device: PA11/PA12.
- SWD: PA13/PA14.
- On-board 0.96-inch TFT: PE10-PE14.
- Camera DCMI/DVP interface is optional. DDS-1 does not use it.
- PA4, PA6 and PA7 are assigned to DCMI camera signals in the board schematic;
  DDS-1 reuses them as GPIO/ADC only when no camera is connected.
- PA5 is not assigned to an on-board peripheral in the V1.2 schematic.

See [the DDS-1 pinout](../pinout.md) for the complete proposed mapping and
the required STM32CubeMX checks.
