/*
 * DDS-1 STM32H743 memory map and DMA reachability rules.
 * Pure C, also built on the host for tests/host/test_memmap.c.
 */
#include "platform_memmap.h"

typedef struct {
    platform_mem_t mem;
    uintptr_t base;
    size_t size;
} mem_region_t;

static const mem_region_t s_regions[] = {
    { PLATFORM_MEM_ITCM,     PLATFORM_ITCM_BASE,     PLATFORM_ITCM_SIZE },
    { PLATFORM_MEM_FLASH,    PLATFORM_FLASH_BASE,    PLATFORM_FLASH_SIZE },
    { PLATFORM_MEM_DTCM,     PLATFORM_DTCM_BASE,     PLATFORM_DTCM_SIZE },
    { PLATFORM_MEM_AXI_SRAM, PLATFORM_AXI_SRAM_BASE, PLATFORM_AXI_SRAM_SIZE },
    { PLATFORM_MEM_SRAM1,    PLATFORM_SRAM1_BASE,    PLATFORM_SRAM1_SIZE },
    { PLATFORM_MEM_SRAM2,    PLATFORM_SRAM2_BASE,    PLATFORM_SRAM2_SIZE },
    { PLATFORM_MEM_SRAM3,    PLATFORM_SRAM3_BASE,    PLATFORM_SRAM3_SIZE },
    { PLATFORM_MEM_SRAM4,    PLATFORM_SRAM4_BASE,    PLATFORM_SRAM4_SIZE },
    { PLATFORM_MEM_BKPSRAM,  PLATFORM_BKPSRAM_BASE,  PLATFORM_BKPSRAM_SIZE },
};

static bool range_inside(uintptr_t addr, size_t len, uintptr_t base, size_t size)
{
    if (len == 0u || addr < base) {
        return false;
    }
    uintptr_t offset = addr - base;
    return (offset < size) && (len <= size - offset);
}

platform_mem_t platform_mem_classify(uintptr_t addr, size_t len)
{
    for (size_t i = 0; i < sizeof(s_regions) / sizeof(s_regions[0]); i++) {
        if (range_inside(addr, len, s_regions[i].base, s_regions[i].size)) {
            return s_regions[i].mem;
        }
    }
    return PLATFORM_MEM_NONE;
}

/*
 * Reachability per RM0433 bus-master-to-bus-slave interconnect:
 *
 *                  ITCM DTCM FLASH AXI  SRAM1-3 SRAM4 BKPSRAM
 *   DMA1/DMA2       -    -    x     x     x       x     x
 *   MDMA            x    x    x     x     x       x     x
 *   BDMA            -    -    -     -     -       x     x
 *   SDMMC1 IDMA     -    -    x     x     -       -     -
 *   USB OTG DMA     -    -    x     x     x       x     x
 *
 * DMA writes to flash are not possible; flash is listed only as a source.
 */
bool platform_dma_can_access(platform_dma_master_t master, uintptr_t addr, size_t len)
{
    platform_mem_t mem = platform_mem_classify(addr, len);
    if (mem == PLATFORM_MEM_NONE) {
        return false;
    }

    switch (master) {
    case PLATFORM_DMA_MASTER_DMA1_DMA2:
    case PLATFORM_DMA_MASTER_USB_OTG:
        return mem != PLATFORM_MEM_ITCM && mem != PLATFORM_MEM_DTCM;
    case PLATFORM_DMA_MASTER_MDMA:
        return true;
    case PLATFORM_DMA_MASTER_BDMA:
        return mem == PLATFORM_MEM_SRAM4 || mem == PLATFORM_MEM_BKPSRAM;
    case PLATFORM_DMA_MASTER_SDMMC1:
        return mem == PLATFORM_MEM_AXI_SRAM || mem == PLATFORM_MEM_FLASH;
    case PLATFORM_DMA_MASTER_COUNT:
    default:
        return false;
    }
}

bool platform_mem_is_dma_noncacheable(uintptr_t addr, size_t len)
{
    return range_inside(addr, len, PLATFORM_DMA_D1_BASE, PLATFORM_DMA_D1_SIZE) ||
           range_inside(addr, len, PLATFORM_DMA_D2_BASE, PLATFORM_DMA_D2_SIZE) ||
           range_inside(addr, len, PLATFORM_DMA_D3_BASE, PLATFORM_DMA_D3_SIZE);
}

bool platform_cache_range_is_aligned(uintptr_t addr, size_t len)
{
    const uintptr_t mask = PLATFORM_CACHE_LINE_SIZE - 1u;
    return ((addr & mask) == 0u) && (((uintptr_t)len & mask) == 0u);
}

bool platform_cache_line_range(uintptr_t addr, size_t len,
                               uintptr_t *aligned_addr, size_t *aligned_len)
{
    const uintptr_t mask = PLATFORM_CACHE_LINE_SIZE - 1u;

    if (len == 0u || aligned_addr == NULL || aligned_len == NULL) {
        return false;
    }
    if (addr > UINTPTR_MAX - (len - 1u)) {
        return false; /* range wraps around the address space */
    }

    uintptr_t last = addr + (len - 1u);
    uintptr_t start = addr & ~mask;
    uintptr_t end_line = last & ~mask;

    *aligned_addr = start;
    *aligned_len = (size_t)(end_line - start) + PLATFORM_CACHE_LINE_SIZE;
    return true;
}
