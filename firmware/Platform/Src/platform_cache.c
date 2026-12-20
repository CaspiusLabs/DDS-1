/*
 * DDS-1 MPU configuration, cache enable and cache maintenance helpers.
 */
#include "platform_cache.h"

#include <stdint.h>

#include "platform_fault.h"
#include "platform_memory.h"
#include "stm32h7xx_hal.h"

extern uint32_t _stack_guard;

/* Region numbers: a higher number has priority where regions overlap. */
enum {
    MPU_REGION_BACKGROUND = MPU_REGION_NUMBER0,
    MPU_REGION_DMA_D1 = MPU_REGION_NUMBER1,
    MPU_REGION_DMA_D2 = MPU_REGION_NUMBER2,
    MPU_REGION_DMA_D3 = MPU_REGION_NUMBER3,
    MPU_REGION_STACK_GUARD = MPU_REGION_NUMBER4,
};

_Static_assert(PLATFORM_DMA_D1_SIZE == 32u * 1024u, "MPU size for DMA_D1 below must match");
_Static_assert(PLATFORM_DMA_D2_SIZE == 128u * 1024u, "MPU size for DMA_D2 below must match");
_Static_assert(PLATFORM_DMA_D3_SIZE == 64u * 1024u, "MPU size for DMA_D3 below must match");
_Static_assert(PLATFORM_DMA_D1_BASE % PLATFORM_DMA_D1_SIZE == 0u, "DMA_D1 base must be size aligned");
_Static_assert(PLATFORM_DMA_D2_BASE % PLATFORM_DMA_D2_SIZE == 0u, "DMA_D2 base must be size aligned");
_Static_assert(PLATFORM_DMA_D3_BASE % PLATFORM_DMA_D3_SIZE == 0u, "DMA_D3 base must be size aligned");

/* Normal memory, non-cacheable (TEX=1, C=0, B=0), shareable, no execute. */
static void mpu_dma_region(uint8_t number, uint32_t base, uint8_t size)
{
    MPU_Region_InitTypeDef r = {0};
    r.Enable = MPU_REGION_ENABLE;
    r.Number = number;
    r.BaseAddress = base;
    r.Size = size;
    r.SubRegionDisable = 0x00;
    r.TypeExtField = MPU_TEX_LEVEL1;
    r.AccessPermission = MPU_REGION_FULL_ACCESS;
    r.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
    r.IsShareable = MPU_ACCESS_SHAREABLE;
    r.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
    r.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
    HAL_MPU_ConfigRegion(&r);
}

void platform_mpu_init(void)
{
    MPU_Region_InitTypeDef r = {0};

    HAL_MPU_Disable();

    /* Region 0: no access to 0x60000000-0xDFFFFFFF (FMC, QSPI and external
     * device space; the WeAct board has no external RAM). The Cortex-M7 may
     * otherwise issue speculative reads to the default "Normal" external RAM
     * region, which can stall the bus. Subregions 0-2 and 7 are disabled,
     * so the rest of the map keeps its default attributes.
     * Memory-mapped QSPI (0x90000000) will need its own higher region. */
    r.Enable = MPU_REGION_ENABLE;
    r.Number = MPU_REGION_BACKGROUND;
    r.BaseAddress = 0x00000000u;
    r.Size = MPU_REGION_SIZE_4GB;
    r.SubRegionDisable = 0x87;
    r.TypeExtField = MPU_TEX_LEVEL0;
    r.AccessPermission = MPU_REGION_NO_ACCESS;
    r.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
    r.IsShareable = MPU_ACCESS_SHAREABLE;
    r.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
    r.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
    HAL_MPU_ConfigRegion(&r);

    /* Regions 1-3: non-cacheable DMA buffer memory. */
    mpu_dma_region(MPU_REGION_DMA_D1, PLATFORM_DMA_D1_BASE, MPU_REGION_SIZE_32KB);
    mpu_dma_region(MPU_REGION_DMA_D2, PLATFORM_DMA_D2_BASE, MPU_REGION_SIZE_128KB);
    mpu_dma_region(MPU_REGION_DMA_D3, PLATFORM_DMA_D3_BASE, MPU_REGION_SIZE_64KB);

    /* Region 4: 32-byte no-access guard at the bottom of the main stack.
     * A stack overflow raises a MemManage fault instead of silently
     * overwriting the heap and .bss. */
    r.Enable = MPU_REGION_ENABLE;
    r.Number = MPU_REGION_STACK_GUARD;
    r.BaseAddress = (uint32_t)(uintptr_t)&_stack_guard;
    r.Size = MPU_REGION_SIZE_32B;
    r.SubRegionDisable = 0x00;
    r.TypeExtField = MPU_TEX_LEVEL1;
    r.AccessPermission = MPU_REGION_NO_ACCESS;
    r.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
    r.IsShareable = MPU_ACCESS_NOT_SHAREABLE;
    r.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
    r.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;
    HAL_MPU_ConfigRegion(&r);

    /* PRIVDEFENA: everything not covered above uses the default memory map
     * (flash write-through, SRAM write-back write-allocate, peripherals
     * device memory). */
    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
}

void platform_cache_enable(void)
{
    SCB_EnableICache();
    SCB_EnableDCache();
}

static bool dcache_enabled(void)
{
    return (SCB->CCR & SCB_CCR_DC_Msk) != 0u;
}

/*
 * Argument handling, the same for every function below:
 *   len == 0                      no-op;
 *   range wraps the address space panic (PLATFORM_PANIC_CACHE_ARGS);
 *   range longer than INT32_MAX   panic (CMSIS takes an int32_t size);
 *   invalidate, misaligned range  panic: invalidating a partial line would
 *                                 silently discard unrelated CPU data;
 * and the checks run whether or not the D-cache is enabled, so a wrong
 * buffer fails in the same way in every build and configuration.
 */
static void line_range_or_panic(const void *addr, size_t len, uintptr_t *start, int32_t *size)
{
    uintptr_t a;
    size_t n;

    if (!platform_cache_line_range((uintptr_t)addr, len, &a, &n) || n > (size_t)INT32_MAX) {
        platform_panic(PLATFORM_PANIC_CACHE_ARGS);
    }
    *start = a;
    *size = (int32_t)n;
}

/* Clean (write back) every line overlapping the range. Rounding out to whole
 * lines is safe: cleaning a neighbour's line only writes its data back. */
void platform_cache_clean(const void *addr, size_t len)
{
    uintptr_t start;
    int32_t size;

    if (len == 0u) {
        return;
    }
    line_range_or_panic(addr, len, &start, &size);
    if (dcache_enabled()) {
        SCB_CleanDCache_by_Addr((volatile void *)start, size);
    }
}

void platform_cache_invalidate(void *addr, size_t len)
{
    uintptr_t start;
    int32_t size;

    if (len == 0u) {
        return;
    }
    line_range_or_panic(addr, len, &start, &size);
    if (!platform_cache_range_is_aligned((uintptr_t)addr, len)) {
        platform_panic(PLATFORM_PANIC_CACHE_ARGS);
    }
    if (dcache_enabled()) {
        SCB_InvalidateDCache_by_Addr(addr, size);
    }
}

/* Clean, then invalidate, every line overlapping the range. Safe on a
 * misaligned range: neighbouring data is written back before the line is
 * dropped. */
void platform_cache_clean_invalidate(void *addr, size_t len)
{
    uintptr_t start;
    int32_t size;

    if (len == 0u) {
        return;
    }
    line_range_or_panic(addr, len, &start, &size);
    if (dcache_enabled()) {
        SCB_CleanInvalidateDCache_by_Addr((volatile void *)start, size);
    }
}

void platform_dma_prepare_tx(const void *buf, size_t len)
{
    if (len != 0u && platform_mem_is_dma_noncacheable((uintptr_t)buf, len)) {
        /* Non-cacheable: the CPU's writes only need to have completed. */
        __DSB();
        return;
    }
    platform_cache_clean(buf, len);
    __DSB();
}

void platform_dma_prepare_rx(void *buf, size_t len)
{
    if (len != 0u && platform_mem_is_dma_noncacheable((uintptr_t)buf, len)) {
        __DSB();
        return;
    }
    platform_cache_invalidate(buf, len);
}

void platform_dma_complete_rx(void *buf, size_t len)
{
    if (len != 0u && platform_mem_is_dma_noncacheable((uintptr_t)buf, len)) {
        /* Order the read of the DMA completion flag before reads of the data. */
        __DSB();
        return;
    }
    platform_cache_invalidate(buf, len);
}
