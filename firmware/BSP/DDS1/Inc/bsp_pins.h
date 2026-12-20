/*
 * DDS-1 BSP pin definitions.
 *
 * Board: WeAct Studio STM32H7xx Core Board V1.2 (schematic dated 2023-07-18)
 * with an STM32H743VIT6. See docs/hardware/weact-stm32h7xx.md.
 *
 * ONLY pins whose function and electrical connection are confirmed by the
 * WeAct V1.2 schematic are defined here. Every GPIO the firmware configures
 * must come from this file; tools/check_pins.py enforces that and rejects
 * provisional pins from docs/pinout.md.
 *
 * Confirmed and used:
 *   PE3   on-board blue LED E3. PE3 drives the base of VT2 (PDTC114ET,
 *         NPN with built-in resistors); the LED and R6 1.5 kOhm go from
 *         VDD-MCU to the collector. PE3 high = LED on (active high).
 *   PC13  on-board key K1 (SW2) from VDD-MCU through R8 330 Ohm. Pressed =
 *         high. No external pull-down, so the internal pull-down is used.
 *
 * Used by the board and configured by the MCU or the debugger, not by GPIO
 * code: PH0/PH1 (HSE 25 MHz crystal X1), PC14/PC15 (LSE 32.768 kHz, X2),
 * PA13/PA14 (SWD).
 *
 * Reserved, left in reset state (analog/high-Z) by this firmware:
 *   On-board peripherals: QSPI flash (PB2, PB6, PD11-PD13, PE2), SPI flash
 *   (PB3, PB4, PD6, PD7), microSD (PC8-PC12, PD2, card detect PD4),
 *   on-board 0.96" LCD (PE10-PE14), USB device (PA11, PA12).
 *   DDS-1 provisional display/touch pins (NOT verified, must not be driven):
 *   PB13, PC1, PB12, PD8, PD9, PD10, PB8, PB9, PA10.
 *   All other DDS-1 pinout assignments (audio, MIDI, USB host, encoders,
 *   matrix, 74HC595, ADC) are left for their own PRs.
 */
#ifndef BSP_PINS_H
#define BSP_PINS_H

#include "stm32h7xx_hal.h"

#define BSP_LED_PORT          GPIOE
#define BSP_LED_PIN           GPIO_PIN_3
#define BSP_LED_ACTIVE_HIGH   1

#define BSP_KEY_PORT          GPIOC
#define BSP_KEY_PIN           GPIO_PIN_13
#define BSP_KEY_ACTIVE_HIGH   1

#endif /* BSP_PINS_H */
