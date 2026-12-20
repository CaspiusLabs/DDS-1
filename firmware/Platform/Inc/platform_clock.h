/*
 * DDS-1 system clock configuration for the STM32H743VIT6 on the WeAct
 * STM32H7xx Core Board V1.2.
 *
 * Clock tree (conservative profile, valid for silicon revisions Y and V):
 *
 *   HSE 25 MHz crystal (X1, PH0/PH1)
 *     /DIVM1 = 5   -> 5 MHz PLL1 reference   (PLL1RGE range 4-8 MHz)
 *     xDIVN1 = 160 -> 800 MHz VCO             (wide VCO, 192-836 MHz)
 *     /DIVP1 = 2   -> 400 MHz pll1_p_ck = SYSCLK
 *     /DIVQ1 = 4   -> 200 MHz pll1_q_ck (default kernel clock of SPI1/2/3,
 *                     SAI1 and others; unused for now)
 *     /DIVR1 = 2   -> 400 MHz pll1_r_ck (unused)
 *
 *   SYSCLK 400 MHz
 *     D1CPRE /1 -> 400 MHz Cortex-M7 core (sys_d1cpre_ck), SysTick source
 *     HPRE   /2 -> 200 MHz AXI and AHB1-4 (rcc_hclk), flash
 *     D1PPRE /2 -> 100 MHz APB3
 *     D2PPRE1/2 -> 100 MHz APB1 (timers x2 = 200 MHz)
 *     D2PPRE2/2 -> 100 MHz APB2 (timers x2 = 200 MHz)
 *     D3PPRE /2 -> 100 MHz APB4
 *
 *   Supply: LDO (the LQFP100 STM32H743VIT6 has no SMPS).
 *   Voltage scaling: VOS1. Flash: 2 wait states for 200 MHz AXI at VOS1.
 *
 * Why not 480 MHz: 480 MHz requires VOS0 (overdrive), which only exists on
 * silicon revision V. Revision Y is limited to 400 MHz. VOS1 at 400 MHz is
 * valid for both, so the firmware boots on any STM32H743 revision. The
 * revision is read at boot (platform_boot_info_t). A 480 MHz profile can be
 * added later, enabled only after the revision check passes.
 *
 * PLL2/PLL3 are left off. Audio (SAI1 at 44.1 kHz) will need an exact
 * kernel clock from PLL2 or PLL3 with a fractional divider; that belongs to
 * the audio PR.
 */
#ifndef PLATFORM_CLOCK_H
#define PLATFORM_CLOCK_H

#include <stdint.h>

#define PLATFORM_HSE_HZ        25000000u

#define PLATFORM_PLL1_M        5u
#define PLATFORM_PLL1_N        160u
#define PLATFORM_PLL1_P        2u
#define PLATFORM_PLL1_Q        4u
#define PLATFORM_PLL1_R        2u

#define PLATFORM_PLL1_REF_HZ   (PLATFORM_HSE_HZ / PLATFORM_PLL1_M)
#define PLATFORM_PLL1_VCO_HZ   (PLATFORM_PLL1_REF_HZ * PLATFORM_PLL1_N)
#define PLATFORM_SYSCLK_HZ     (PLATFORM_PLL1_VCO_HZ / PLATFORM_PLL1_P)
#define PLATFORM_PLL1_Q_HZ     (PLATFORM_PLL1_VCO_HZ / PLATFORM_PLL1_Q)

#define PLATFORM_D1CPRE_DIV    1u
#define PLATFORM_HPRE_DIV      2u
#define PLATFORM_APB_DIV       2u   /* D1PPRE, D2PPRE1, D2PPRE2, D3PPRE */

#define PLATFORM_CPU_HZ        (PLATFORM_SYSCLK_HZ / PLATFORM_D1CPRE_DIV)
#define PLATFORM_HCLK_HZ       (PLATFORM_CPU_HZ / PLATFORM_HPRE_DIV)
#define PLATFORM_APB_HZ        (PLATFORM_HCLK_HZ / PLATFORM_APB_DIV)

/* Voltage scale and flash wait states (RM0433 flash wait-state table). */
#define PLATFORM_VOS           1u
#define PLATFORM_FLASH_WS      2u

/* Limits at VOS1 (STM32H743 datasheet, revision Y and V). */
#define PLATFORM_VOS1_CPU_MAX_HZ   400000000u
#define PLATFORM_VOS1_HCLK_MAX_HZ  200000000u
#define PLATFORM_VOS1_APB_MAX_HZ   100000000u
#define PLATFORM_PLL_REF_MIN_HZ    4000000u    /* PLL1RGE range 2: 4-8 MHz */
#define PLATFORM_PLL_REF_MAX_HZ    8000000u
#define PLATFORM_VCO_WIDE_MIN_HZ   192000000u
#define PLATFORM_VCO_WIDE_MAX_HZ   836000000u

/* Configure PWR, PLL1, bus prescalers and flash latency as documented above.
 * Must run once, after HAL_Init(). Calls platform_panic() on failure. */
void platform_clock_init(void);

/* Actual frequencies read back from RCC. */
uint32_t platform_clock_cpu_hz(void);
uint32_t platform_clock_hclk_hz(void);

#endif /* PLATFORM_CLOCK_H */
