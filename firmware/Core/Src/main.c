/*
 * DDS-1 firmware entry point.
 *
 * Boot sequence:
 *   Reset_Handler (startup/startup_stm32h743xx.s)
 *     ExitRun0Mode()             LDO supply      (system_stm32h7xx.c)
 *     SystemInit()               FPU, RCC reset, D2 SRAM clocks
 *     .data/.bss init, platform_init_ram_sections()
 *     main()
 *       platform_init()          faults, MPU, caches, HAL, clocks, DWT
 *       bsp_init()               DDS-1 board: on-board LED and K1 key
 *       app_main()               application, never returns
 */
#include "main.h"

#include "app.h"
#include "bsp_board.h"
#include "platform.h"

int main(void)
{
    platform_init();
    bsp_init();
    app_main();
}

void Error_Handler(void)
{
    platform_panic(PLATFORM_PANIC_HAL);
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    (void)file;
    platform_panic_at(PLATFORM_PANIC_ASSERT, line);
}
#endif
