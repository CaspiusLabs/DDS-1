/*
 * DDS-1 HAL MSP initialisation (called from HAL_Init()).
 */
#include "stm32h7xx_hal.h"

void HAL_MspInit(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
}
