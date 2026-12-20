/*
 * DDS-1 MCU platform layer: STM32H743 startup state, clocks, memory
 * protection, caches, faults and the cycle counter. Board-independent:
 * nothing here knows which pins the WeAct board or DDS-1 uses.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

#include "platform_cache.h"
#include "platform_clock.h"
#include "platform_fault.h"
#include "platform_memory.h"

/* STM32H743 silicon revisions (DBGMCU_IDCODE.REV_ID). */
#define PLATFORM_REV_Y 0x1003u
#define PLATFORM_REV_V 0x2003u

/* Reset causes, decoded from RCC_RSR. */
#define PLATFORM_RESET_POWER     (1u << 0)
#define PLATFORM_RESET_PIN       (1u << 1)
#define PLATFORM_RESET_SOFTWARE  (1u << 2)
#define PLATFORM_RESET_IWDG      (1u << 3)
#define PLATFORM_RESET_WWDG      (1u << 4)
#define PLATFORM_RESET_LOW_POWER (1u << 5)
#define PLATFORM_RESET_BROWNOUT  (1u << 6)

typedef struct {
    uint32_t dev_id;        /* DBGMCU_IDCODE.DEV_ID, 0x450 for STM32H742/743/750/753 */
    uint32_t rev_id;        /* PLATFORM_REV_Y, PLATFORM_REV_V or other */
    uint32_t reset_flags;   /* PLATFORM_RESET_* */
    uint32_t rcc_rsr;       /* raw RCC_RSR at boot */
    uint32_t sysclk_hz;
    uint32_t cpu_hz;
    uint32_t hclk_hz;
    uint32_t pclk1_hz;
    uint32_t pclk2_hz;
    uint32_t flash_latency;
    uint32_t vos;           /* active voltage scale read back from PWR_D3CR */
    bool icache_on;
    bool dcache_on;
    bool mpu_on;
} platform_boot_info_t;

/*
 * Bring the MCU to a known state, in this order:
 *   fault exceptions, MPU, I/D caches, HAL (SysTick at 1 kHz from HSI),
 *   clocks (PLL1 from HSE, see platform_clock.h), DWT cycle counter.
 * Calls platform_panic() on failure.
 */
void platform_init(void);

/* Information collected by platform_init(). Kept in RAM so that it can also
 * be inspected with a debugger (symbol: platform_boot_info). */
const platform_boot_info_t *platform_get_boot_info(void);

/* Free-running CPU cycle counter (DWT_CYCCNT), wraps every ~10.7 s at
 * 400 MHz. Valid after platform_init(). */
static inline uint32_t platform_cycles(void)
{
    return *(volatile const uint32_t *)0xE0001004u; /* DWT->CYCCNT */
}

#endif /* PLATFORM_H */
