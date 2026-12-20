/*
 * DDS-1 STM32H743 memory map and DMA reachability rules.
 *
 * This header and platform_memmap.c are pure C without HAL or CMSIS
 * dependencies, so they are also compiled and tested on the host
 * (tests/host/test_memmap.c).
 *
 * Source: RM0433 (STM32H742/743/753/750 reference manual), memory map and
 * the bus-master-to-bus-slave interconnect table. Re-check against the
 * current RM0433 revision before relying on a new DMA master.
 */
#ifndef PLATFORM_MEMMAP_H
#define PLATFORM_MEMMAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Cortex-M7 L1 data cache line size. */
#define PLATFORM_CACHE_LINE_SIZE 32u

/* Physical memories of the STM32H743VI. */
#define PLATFORM_ITCM_BASE      0x00000000u
#define PLATFORM_ITCM_SIZE      (64u * 1024u)
#define PLATFORM_FLASH_BASE     0x08000000u
#define PLATFORM_FLASH_SIZE     (2048u * 1024u)
#define PLATFORM_DTCM_BASE      0x20000000u
#define PLATFORM_DTCM_SIZE      (128u * 1024u)
#define PLATFORM_AXI_SRAM_BASE  0x24000000u
#define PLATFORM_AXI_SRAM_SIZE  (512u * 1024u)
#define PLATFORM_SRAM1_BASE     0x30000000u
#define PLATFORM_SRAM1_SIZE     (128u * 1024u)
#define PLATFORM_SRAM2_BASE     0x30020000u
#define PLATFORM_SRAM2_SIZE     (128u * 1024u)
#define PLATFORM_SRAM3_BASE     0x30040000u
#define PLATFORM_SRAM3_SIZE     (32u * 1024u)
#define PLATFORM_SRAM4_BASE     0x38000000u
#define PLATFORM_SRAM4_SIZE     (64u * 1024u)
#define PLATFORM_BKPSRAM_BASE   0x38800000u
#define PLATFORM_BKPSRAM_SIZE   (4u * 1024u)

/*
 * DDS-1 DMA buffer regions. Each is covered by an MPU region that makes it
 * Normal, non-cacheable, shareable and execute-never (platform_mpu.c).
 * Must match linker/STM32H743VITx_FLASH.ld.
 */
#define PLATFORM_DMA_D1_BASE    0x24078000u   /* top 32 KB of AXI SRAM */
#define PLATFORM_DMA_D1_SIZE    (32u * 1024u)
#define PLATFORM_DMA_D2_BASE    PLATFORM_SRAM1_BASE
#define PLATFORM_DMA_D2_SIZE    PLATFORM_SRAM1_SIZE
#define PLATFORM_DMA_D3_BASE    PLATFORM_SRAM4_BASE
#define PLATFORM_DMA_D3_SIZE    PLATFORM_SRAM4_SIZE

typedef enum {
    PLATFORM_MEM_NONE = 0,
    PLATFORM_MEM_ITCM,
    PLATFORM_MEM_FLASH,
    PLATFORM_MEM_DTCM,
    PLATFORM_MEM_AXI_SRAM,
    PLATFORM_MEM_SRAM1,
    PLATFORM_MEM_SRAM2,
    PLATFORM_MEM_SRAM3,
    PLATFORM_MEM_SRAM4,
    PLATFORM_MEM_BKPSRAM,
} platform_mem_t;

/* DMA-capable bus masters relevant to DDS-1. */
typedef enum {
    PLATFORM_DMA_MASTER_DMA1_DMA2 = 0, /* D2: SAI1 audio, SPI2 display, USART2 MIDI */
    PLATFORM_DMA_MASTER_MDMA,          /* D1: memory-to-memory, QSPI */
    PLATFORM_DMA_MASTER_BDMA,          /* D3: SPI6, SAI4, LPUART1, ADC3 */
    PLATFORM_DMA_MASTER_SDMMC1,        /* D1: SDMMC1 internal DMA (microSD) */
    PLATFORM_DMA_MASTER_USB_OTG,       /* D2: OTG_HS / OTG_FS internal DMA */
    PLATFORM_DMA_MASTER_COUNT
} platform_dma_master_t;

/* Which physical memory contains [addr, addr + len). PLATFORM_MEM_NONE if the
 * range is empty, outside all memories or crosses a memory boundary. */
platform_mem_t platform_mem_classify(uintptr_t addr, size_t len);

/* True if the DMA master can read and write the whole range. */
bool platform_dma_can_access(platform_dma_master_t master, uintptr_t addr, size_t len);

/* True if the whole range lies inside one of the MPU non-cacheable DMA regions. */
bool platform_mem_is_dma_noncacheable(uintptr_t addr, size_t len);

/* True if addr and len are both multiples of the cache line size, so that
 * invalidating the range cannot discard neighbouring data. */
bool platform_cache_range_is_aligned(uintptr_t addr, size_t len);

/* Smallest cache-line-aligned range covering [addr, addr + len).
 * Returns false for len == 0 or on address overflow. */
bool platform_cache_line_range(uintptr_t addr, size_t len,
                               uintptr_t *aligned_addr, size_t *aligned_len);

#ifdef __cplusplus
}
#endif

#endif /* PLATFORM_MEMMAP_H */
