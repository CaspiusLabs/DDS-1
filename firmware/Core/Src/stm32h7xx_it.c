/*
 * DDS-1 core exception handlers.
 *
 * Peripheral interrupt handlers are added here (or in the driver that owns
 * the peripheral) as drivers are implemented. Interrupts without a handler
 * fall through to Default_Handler in the startup file, which spins forever.
 */
#include "stm32h7xx_it.h"

#include "stm32h7xx_hal.h"

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}
