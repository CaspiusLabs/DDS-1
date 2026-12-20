/*
 * DDS-1 BSP time base. See bsp_time.h.
 */
#include "bsp_time.h"

#include "platform.h"
#include "stm32h7xx_hal.h"

uint32_t bsp_millis(void)
{
    return HAL_GetTick();
}

uint32_t bsp_micros(void)
{
    return platform_cycles() / (SystemCoreClock / 1000000u);
}

void bsp_delay_ms(uint32_t ms)
{
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < ms) {
    }
}

void bsp_delay_us(uint32_t us)
{
    const uint32_t cycles = us * (SystemCoreClock / 1000000u);
    const uint32_t start = platform_cycles();
    while ((platform_cycles() - start) < cycles) {
    }
}

void bsp_spin_delay_ms(uint32_t ms)
{
    /* The loop takes at least one cycle per iteration on the M7 (dual
     * issue), so this waits at least ms at SystemCoreClock; with caches off
     * it is longer. Only used for fault indication. */
    const uint32_t per_ms = SystemCoreClock / 1000u;
    for (uint32_t i = 0; i < ms; i++) {
        for (volatile uint32_t n = 0; n < per_ms / 4u; n++) {
        }
    }
}
