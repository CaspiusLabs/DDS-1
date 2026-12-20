/*
 * DDS-1 platform self-test, run once at boot. Checks that the startup code,
 * linker sections, MPU, caches and clocks are in the state documented in
 * firmware/README.md. Returns a bit mask of failed checks (0 = all passed).
 */
#ifndef PLATFORM_SELFTEST_H
#define PLATFORM_SELFTEST_H

#include <stdint.h>

#define PLATFORM_SELFTEST_CLOCK      (1u << 0)  /* SYSCLK/HCLK/flash WS/VOS */
#define PLATFORM_SELFTEST_CACHE_MPU  (1u << 1)  /* I/D cache or MPU off */
#define PLATFORM_SELFTEST_ITCM       (1u << 2)  /* ITCM code not copied */
#define PLATFORM_SELFTEST_SECTIONS   (1u << 3)  /* section not zeroed or misplaced */
#define PLATFORM_SELFTEST_DEVICE     (1u << 4)  /* not an STM32H742/743/750/753 */

uint32_t platform_selftest(void);

#endif /* PLATFORM_SELFTEST_H */
