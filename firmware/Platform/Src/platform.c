/*
 * DDS-1 platform initialisation. See platform.h.
 */
#include "platform.h"

#include "stm32h7xx_hal.h"

/* Not static: easy to find with a debugger. */
platform_boot_info_t platform_boot_info;

static uint32_t decode_reset_flags(uint32_t rsr)
{
    uint32_t flags = 0u;

    if ((rsr & RCC_RSR_PORRSTF) != 0u) {
        flags |= PLATFORM_RESET_POWER;
    }
    if ((rsr & RCC_RSR_PINRSTF) != 0u) {
        flags |= PLATFORM_RESET_PIN;
    }
    if ((rsr & RCC_RSR_SFTRSTF) != 0u) {
        flags |= PLATFORM_RESET_SOFTWARE;
    }
    if ((rsr & RCC_RSR_IWDG1RSTF) != 0u) {
        flags |= PLATFORM_RESET_IWDG;
    }
    if ((rsr & RCC_RSR_WWDG1RSTF) != 0u) {
        flags |= PLATFORM_RESET_WWDG;
    }
    if ((rsr & RCC_RSR_LPWRRSTF) != 0u) {
        flags |= PLATFORM_RESET_LOW_POWER;
    }
    if ((rsr & RCC_RSR_BORRSTF) != 0u) {
        flags |= PLATFORM_RESET_BROWNOUT;
    }
    return flags;
}

static void dwt_cycle_counter_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    /* The Cortex-M7 DWT has a software lock; unlock it before writing. */
    DWT->LAR = 0xC5ACCE55u;
    DWT->CYCCNT = 0u;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void collect_boot_info(uint32_t rsr)
{
    platform_boot_info_t *bi = &platform_boot_info;

    bi->dev_id = DBGMCU->IDCODE & DBGMCU_IDCODE_DEV_ID;
    bi->rev_id = (DBGMCU->IDCODE & DBGMCU_IDCODE_REV_ID) >> DBGMCU_IDCODE_REV_ID_Pos;
    bi->rcc_rsr = rsr;
    bi->reset_flags = decode_reset_flags(rsr);
    bi->sysclk_hz = HAL_RCC_GetSysClockFreq();
    bi->cpu_hz = platform_clock_cpu_hz();
    bi->hclk_hz = HAL_RCC_GetHCLKFreq();
    bi->pclk1_hz = HAL_RCC_GetPCLK1Freq();
    bi->pclk2_hz = HAL_RCC_GetPCLK2Freq();
    bi->flash_latency = __HAL_FLASH_GET_LATENCY();
    bi->vos = (PWR->D3CR & PWR_D3CR_VOS) >> PWR_D3CR_VOS_Pos;
    bi->icache_on = (SCB->CCR & SCB_CCR_IC_Msk) != 0u;
    bi->dcache_on = (SCB->CCR & SCB_CCR_DC_Msk) != 0u;
    bi->mpu_on = (MPU->CTRL & MPU_CTRL_ENABLE_Msk) != 0u;
}

void platform_init(void)
{
    /* Reset cause first, then clear the flags for the next boot. */
    uint32_t rsr = RCC->RSR;
    RCC->RSR |= RCC_RSR_RMVF;

    platform_fault_init();
    platform_mpu_init();
    platform_cache_enable();

    /* Flash interface, SysTick (1 kHz from the 64 MHz HSI), HAL_MspInit(). */
    if (HAL_Init() != HAL_OK) {
        platform_panic(PLATFORM_PANIC_HAL);
    }

    platform_clock_init();
    dwt_cycle_counter_init();
    collect_boot_info(rsr);
}

const platform_boot_info_t *platform_get_boot_info(void)
{
    return &platform_boot_info;
}
