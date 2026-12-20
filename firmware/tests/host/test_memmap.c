/*
 * Host unit test for Platform/Src/platform_memmap.c: memory classification,
 * DMA reachability and cache-line range arithmetic.
 *
 *   python3 tools/run_host_tests.py
 */
#include <stdio.h>
#include <stdlib.h>

#include "platform_memmap.h"

static int failures;

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                        \
        }                                                                      \
    } while (0)

static void test_classify(void)
{
    CHECK(platform_mem_classify(0x00000000u, 4) == PLATFORM_MEM_ITCM);
    CHECK(platform_mem_classify(0x08000000u, 4) == PLATFORM_MEM_FLASH);
    CHECK(platform_mem_classify(0x081FFFFCu, 4) == PLATFORM_MEM_FLASH);
    CHECK(platform_mem_classify(0x08200000u, 4) == PLATFORM_MEM_NONE);
    CHECK(platform_mem_classify(0x20000000u, 4) == PLATFORM_MEM_DTCM);
    CHECK(platform_mem_classify(0x2001FFFCu, 4) == PLATFORM_MEM_DTCM);
    CHECK(platform_mem_classify(0x2001FFFCu, 8) == PLATFORM_MEM_NONE); /* crosses end */
    CHECK(platform_mem_classify(0x24000000u, 512u * 1024u) == PLATFORM_MEM_AXI_SRAM);
    CHECK(platform_mem_classify(0x24080000u, 4) == PLATFORM_MEM_NONE);
    CHECK(platform_mem_classify(0x30000000u, 4) == PLATFORM_MEM_SRAM1);
    CHECK(platform_mem_classify(0x30020000u, 4) == PLATFORM_MEM_SRAM2);
    CHECK(platform_mem_classify(0x30040000u, 4) == PLATFORM_MEM_SRAM3);
    CHECK(platform_mem_classify(0x3001FFF0u, 32) == PLATFORM_MEM_NONE); /* SRAM1/SRAM2 boundary */
    CHECK(platform_mem_classify(0x30048000u, 4) == PLATFORM_MEM_NONE);
    CHECK(platform_mem_classify(0x38000000u, 4) == PLATFORM_MEM_SRAM4);
    CHECK(platform_mem_classify(0x38800000u, 4) == PLATFORM_MEM_BKPSRAM);
    CHECK(platform_mem_classify(0x24000000u, 0) == PLATFORM_MEM_NONE);
    CHECK(platform_mem_classify(UINTPTR_MAX - 1u, 4) == PLATFORM_MEM_NONE);
}

static void test_dma_access(void)
{
    /* DTCM and ITCM are never reachable by the peripheral DMA masters. */
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_DMA1_DMA2, 0x20000000u, 64));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_USB_OTG, 0x20000000u, 64));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_SDMMC1, 0x20000000u, 64));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_BDMA, 0x20000000u, 64));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_DMA1_DMA2, 0x00000000u, 64));
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_MDMA, 0x20000000u, 64));

    /* DMA1/DMA2: AXI SRAM and SRAM1-4. */
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_DMA1_DMA2, PLATFORM_DMA_D2_BASE, 1024));
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_DMA1_DMA2, PLATFORM_DMA_D1_BASE, 1024));
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_DMA1_DMA2, PLATFORM_SRAM4_BASE, 1024));

    /* SDMMC1 IDMA: AXI SRAM only, not SRAM1-4. */
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_SDMMC1, PLATFORM_DMA_D1_BASE, 512));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_SDMMC1, PLATFORM_DMA_D2_BASE, 512));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_SDMMC1, PLATFORM_SRAM4_BASE, 512));

    /* BDMA: SRAM4 (and backup SRAM) only. */
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_BDMA, PLATFORM_DMA_D3_BASE, 512));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_BDMA, PLATFORM_DMA_D2_BASE, 512));
    CHECK(!platform_dma_can_access(PLATFORM_DMA_MASTER_BDMA, PLATFORM_AXI_SRAM_BASE, 512));

    /* USB OTG: SRAM1 is fine. */
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_USB_OTG, PLATFORM_DMA_D2_BASE, 512));

    /* Planned DDS-1 buffers: each DMA section is reachable by its master. */
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_DMA1_DMA2, PLATFORM_DMA_D2_BASE, PLATFORM_DMA_D2_SIZE));
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_SDMMC1, PLATFORM_DMA_D1_BASE, PLATFORM_DMA_D1_SIZE));
    CHECK(platform_dma_can_access(PLATFORM_DMA_MASTER_BDMA, PLATFORM_DMA_D3_BASE, PLATFORM_DMA_D3_SIZE));
}

static void test_noncacheable(void)
{
    CHECK(platform_mem_is_dma_noncacheable(PLATFORM_DMA_D1_BASE, PLATFORM_DMA_D1_SIZE));
    CHECK(platform_mem_is_dma_noncacheable(PLATFORM_DMA_D2_BASE, 32));
    CHECK(platform_mem_is_dma_noncacheable(PLATFORM_DMA_D3_BASE + 64u, 32));
    CHECK(!platform_mem_is_dma_noncacheable(PLATFORM_DMA_D1_BASE - 32u, 32));
    CHECK(!platform_mem_is_dma_noncacheable(PLATFORM_DMA_D1_BASE - 32u, 64)); /* straddles */
    CHECK(!platform_mem_is_dma_noncacheable(PLATFORM_SRAM2_BASE, 32));
    CHECK(!platform_mem_is_dma_noncacheable(PLATFORM_DTCM_BASE, 32));
    CHECK(PLATFORM_DMA_D1_BASE + PLATFORM_DMA_D1_SIZE == PLATFORM_AXI_SRAM_BASE + PLATFORM_AXI_SRAM_SIZE);
    CHECK(PLATFORM_DMA_D1_BASE % PLATFORM_DMA_D1_SIZE == 0u);
    CHECK(PLATFORM_DMA_D2_BASE % PLATFORM_DMA_D2_SIZE == 0u);
    CHECK(PLATFORM_DMA_D3_BASE % PLATFORM_DMA_D3_SIZE == 0u);
}

static void test_cache_range(void)
{
    uintptr_t a;
    size_t n;

    CHECK(platform_cache_range_is_aligned(0x24000000u, 32));
    CHECK(platform_cache_range_is_aligned(0x24000020u, 64));
    CHECK(!platform_cache_range_is_aligned(0x24000004u, 32));
    CHECK(!platform_cache_range_is_aligned(0x24000000u, 31));

    CHECK(platform_cache_line_range(0x24000000u, 32, &a, &n) && a == 0x24000000u && n == 32);
    CHECK(platform_cache_line_range(0x24000000u, 1, &a, &n) && a == 0x24000000u && n == 32);
    CHECK(platform_cache_line_range(0x2400001Fu, 2, &a, &n) && a == 0x24000000u && n == 64);
    CHECK(platform_cache_line_range(0x24000010u, 32, &a, &n) && a == 0x24000000u && n == 64);
    CHECK(platform_cache_line_range(0x24000004u, 100, &a, &n) && a == 0x24000000u && n == 128);
    CHECK(!platform_cache_line_range(0x24000000u, 0, &a, &n));
    CHECK(!platform_cache_line_range(UINTPTR_MAX - 3u, 8, &a, &n));
    CHECK(!platform_cache_line_range(0x24000000u, 32, NULL, &n));
}

int main(void)
{
    test_classify();
    test_dma_access();
    test_noncacheable();
    test_cache_range();
    if (failures != 0) {
        fprintf(stderr, "test_memmap: %d failure(s)\n", failures);
        return EXIT_FAILURE;
    }
    printf("test_memmap: all checks passed\n");
    return EXIT_SUCCESS;
}
