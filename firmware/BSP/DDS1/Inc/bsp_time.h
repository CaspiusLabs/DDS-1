/*
 * DDS-1 BSP time base.
 *
 * Milliseconds come from the HAL tick (SysTick, 1 kHz). Microseconds and
 * short delays use the DWT cycle counter, so they work with interrupts
 * disabled. All functions are valid after platform_init().
 */
#ifndef BSP_TIME_H
#define BSP_TIME_H

#include <stdint.h>

uint32_t bsp_millis(void);
uint32_t bsp_micros(void);          /* wraps every ~10.7 s at 400 MHz (DWT) */
void bsp_delay_ms(uint32_t ms);     /* blocking, SysTick based */
void bsp_delay_us(uint32_t us);     /* blocking busy wait, us < 10,000,000 */

/* Busy wait that works without SysTick or DWT (fault context).
 * Approximate: assumes at least one cycle per loop iteration. */
void bsp_spin_delay_ms(uint32_t ms);

#endif /* BSP_TIME_H */
