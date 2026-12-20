/*
 * DDS-1 Board Support Package.
 *
 * Target: WeAct Studio STM32H7xx Core Board V1.2 with STM32H743VIT6
 * (2 MB flash, 1 MB RAM, 25 MHz HSE, 32.768 kHz LSE), used as the DDS-1
 * prototype controller. The DDS-1 peripherals (display, touch, audio, MIDI,
 * controls) are NOT initialised by this BSP yet.
 */
#ifndef BSP_BOARD_H
#define BSP_BOARD_H

#include <stdbool.h>
#include <stdint.h>

#include "bsp_time.h"

#define BSP_BOARD_NAME        "WeAct STM32H7xx Core Board"
#define BSP_BOARD_REVISION    "V1.2"
#define BSP_MCU_NAME          "STM32H743VIT6"
#define BSP_HSE_HZ            25000000u
#define BSP_LSE_HZ            32768u

/* Configure the confirmed on-board GPIOs (LED off, K1 input). */
void bsp_init(void);

void bsp_led_set(bool on);
void bsp_led_on(void);
void bsp_led_off(void);
void bsp_led_toggle(void);

/* Raw (not debounced) state of the on-board K1 key. */
bool bsp_key_pressed(void);

#endif /* BSP_BOARD_H */
