/*
 * DDS-1 platform self-test. See platform_selftest.h.
 */
#include "platform_selftest.h"

#include "platform.h"

/* One word in each special section, so the self-test (and
 * tools/check_elf.py) can see where the linker put them. */
static DDS1_DMA_D1 uint32_t s_probe_dma_d1[PLATFORM_CACHE_LINE_SIZE / 4u];
static DDS1_DMA_D2 uint32_t s_probe_dma_d2[PLATFORM_CACHE_LINE_SIZE / 4u];
static DDS1_DMA_D3 uint32_t s_probe_dma_d3[PLATFORM_CACHE_LINE_SIZE / 4u];
static DDS1_AXI_BSS uint32_t s_probe_axi[PLATFORM_CACHE_LINE_SIZE / 4u];
static DDS1_D2_BSS uint32_t s_probe_d2[PLATFORM_CACHE_LINE_SIZE / 4u];

DDS1_ITCM_CODE static uint32_t itcm_probe(uint32_t x)
{
    return (x * 2654435761u) ^ 0xDD51u;
}

static uint32_t check_probe(const uint32_t *probe, size_t words, platform_mem_t mem,
                            bool noncacheable)
{
    const uintptr_t addr = (uintptr_t)probe;
    const size_t len = words * sizeof(uint32_t);
    uint32_t fail = 0u;

    if (platform_mem_classify(addr, len) != mem ||
        platform_mem_is_dma_noncacheable(addr, len) != noncacheable ||
        !platform_cache_range_is_aligned(addr, len)) {
        fail |= PLATFORM_SELFTEST_SECTIONS;
    }
    for (size_t i = 0; i < words; i++) {
        if (probe[i] != 0u) {
            fail |= PLATFORM_SELFTEST_SECTIONS;
        }
    }
    return fail;
}

#define PROBE_WORDS (PLATFORM_CACHE_LINE_SIZE / 4u)

uint32_t platform_selftest(void)
{
    const platform_boot_info_t *bi = platform_get_boot_info();
    uint32_t fail = 0u;

    if (bi->dev_id != 0x450u) {
        fail |= PLATFORM_SELFTEST_DEVICE;
    }
    if (bi->sysclk_hz < PLATFORM_SYSCLK_HZ - 1000u || bi->sysclk_hz > PLATFORM_SYSCLK_HZ + 1000u ||
        bi->hclk_hz < PLATFORM_HCLK_HZ - 1000u || bi->hclk_hz > PLATFORM_HCLK_HZ + 1000u ||
        bi->flash_latency != PLATFORM_FLASH_WS || bi->vos != 3u /* VOS1 encoding: 0b11 */) {
        fail |= PLATFORM_SELFTEST_CLOCK;
    }
    if (!bi->icache_on || !bi->dcache_on || !bi->mpu_on) {
        fail |= PLATFORM_SELFTEST_CACHE_MPU;
    }

    const uintptr_t fn = (uintptr_t)&itcm_probe;
    if (platform_mem_classify(fn & ~(uintptr_t)1u, 2u) != PLATFORM_MEM_ITCM ||
        itcm_probe(1u) != ((1u * 2654435761u) ^ 0xDD51u)) {
        fail |= PLATFORM_SELFTEST_ITCM;
    }

    fail |= check_probe(s_probe_dma_d1, PROBE_WORDS, PLATFORM_MEM_AXI_SRAM, true);
    fail |= check_probe(s_probe_dma_d2, PROBE_WORDS, PLATFORM_MEM_SRAM1, true);
    fail |= check_probe(s_probe_dma_d3, PROBE_WORDS, PLATFORM_MEM_SRAM4, true);
    fail |= check_probe(s_probe_axi, PROBE_WORDS, PLATFORM_MEM_AXI_SRAM, false);
    fail |= check_probe(s_probe_d2, PROBE_WORDS, PLATFORM_MEM_SRAM2, false);

    return fail;
}
