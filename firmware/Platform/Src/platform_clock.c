/*
 * DDS-1 system clock configuration. See platform_clock.h for the clock tree.
 */
#include "platform_clock.h"

#include <stdbool.h>

#include "platform_fault.h"
#include "stm32h7xx_hal.h"

/* Compile-time checks of the clock plan against the STM32H743 limits. */
_Static_assert(PLATFORM_HSE_HZ == HSE_VALUE, "HSE_VALUE must match the 25 MHz WeAct crystal");
_Static_assert(PLATFORM_HSE_HZ % PLATFORM_PLL1_M == 0u, "PLL1 reference must be an integer");
_Static_assert(PLATFORM_PLL1_REF_HZ >= PLATFORM_PLL_REF_MIN_HZ &&
               PLATFORM_PLL1_REF_HZ <= PLATFORM_PLL_REF_MAX_HZ,
               "PLL1 reference outside the 4-8 MHz input range");
_Static_assert(PLATFORM_PLL1_VCO_HZ >= PLATFORM_VCO_WIDE_MIN_HZ &&
               PLATFORM_PLL1_VCO_HZ <= PLATFORM_VCO_WIDE_MAX_HZ,
               "PLL1 VCO outside the wide-range limits");
_Static_assert(PLATFORM_PLL1_N >= 4u && PLATFORM_PLL1_N <= 512u, "DIVN1 out of range");
_Static_assert(PLATFORM_PLL1_P >= 2u && (PLATFORM_PLL1_P % 2u) == 0u, "DIVP1 must be even");
_Static_assert(PLATFORM_CPU_HZ <= PLATFORM_VOS1_CPU_MAX_HZ, "CPU clock above the VOS1 limit");
_Static_assert(PLATFORM_HCLK_HZ <= PLATFORM_VOS1_HCLK_MAX_HZ, "HCLK above the VOS1 limit");
_Static_assert(PLATFORM_APB_HZ <= PLATFORM_VOS1_APB_MAX_HZ, "APB clock above the VOS1 limit");
/* VOS1: 0 WS up to 70 MHz, 1 WS up to 140 MHz, 2 WS up to 210 MHz. */
_Static_assert(PLATFORM_FLASH_WS == 2u && PLATFORM_HCLK_HZ > 140000000u &&
               PLATFORM_HCLK_HZ <= 210000000u, "flash wait states do not match HCLK");

static bool freq_matches(uint32_t actual, uint32_t expected)
{
    const uint32_t tolerance = 1000u; /* 1 kHz */
    return (actual + tolerance >= expected) && (actual <= expected + tolerance);
}

void platform_clock_init(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    /* LDO supply. The supply configuration can be written only once after
     * power-on; ExitRun0Mode() (system_stm32h7xx.c, USE_PWR_LDO_SUPPLY)
     * already selected the LDO, so this call only confirms it. */
    if (HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY) != HAL_OK) {
        platform_panic(PLATFORM_PANIC_CLOCK);
    }

    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {
    }

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;                 /* crystal, not bypass */
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = PLATFORM_PLL1_M;
    osc.PLL.PLLN = PLATFORM_PLL1_N;
    osc.PLL.PLLP = PLATFORM_PLL1_P;
    osc.PLL.PLLQ = PLATFORM_PLL1_Q;
    osc.PLL.PLLR = PLATFORM_PLL1_R;
    osc.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;       /* 4-8 MHz reference */
    osc.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
    osc.PLL.PLLFRACN = 0;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        /* Most likely cause: HSE crystal did not start. */
        platform_panic(PLATFORM_PANIC_CLOCK);
    }

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2 |
                    RCC_CLOCKTYPE_D3PCLK1 | RCC_CLOCKTYPE_D1PCLK1;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.SYSCLKDivider = RCC_SYSCLK_DIV1;       /* D1CPRE */
    clk.AHBCLKDivider = RCC_HCLK_DIV2;         /* HPRE */
    clk.APB3CLKDivider = RCC_APB3_DIV2;        /* D1PPRE */
    clk.APB1CLKDivider = RCC_APB1_DIV2;        /* D2PPRE1 */
    clk.APB2CLKDivider = RCC_APB2_DIV2;        /* D2PPRE2 */
    clk.APB4CLKDivider = RCC_APB4_DIV2;        /* D3PPRE */
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) {
        platform_panic(PLATFORM_PANIC_CLOCK);
    }

    /* HSE clock security system: an HSE failure raises an NMI, which is
     * reported as a fault (platform_fault.c). */
    HAL_RCC_EnableCSS();

    /* Read the configuration back from RCC. HAL computes the PLL frequency
     * with float arithmetic, so allow a small tolerance. */
    if (!freq_matches(HAL_RCC_GetSysClockFreq(), PLATFORM_SYSCLK_HZ) ||
        !freq_matches(HAL_RCC_GetHCLKFreq(), PLATFORM_HCLK_HZ)) {
        platform_panic(PLATFORM_PANIC_CLOCK);
    }
}

uint32_t platform_clock_cpu_hz(void)
{
    return HAL_RCCEx_GetD1SysClockFreq();
}

uint32_t platform_clock_hclk_hz(void)
{
    return HAL_RCC_GetHCLKFreq();
}
