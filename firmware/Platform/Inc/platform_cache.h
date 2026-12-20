/*
 * DDS-1 MPU, cache and DMA buffer maintenance.
 *
 * Rules (see firmware/README.md, "DMA and cache policy"):
 *
 *  1. Preferred: put DMA buffers in a non-cacheable DMA section
 *     (DDS1_DMA_D1 / DDS1_DMA_D2 / DDS1_DMA_D3). No cache maintenance needed.
 *
 *  2. A DMA buffer in cacheable memory (DDS1_AXI_BSS, DDS1_D2_BSS) must be
 *     declared DDS1_CACHE_ALIGNED with a size that is a multiple of 32 bytes
 *     (DDS1_CACHE_ROUND_UP), and:
 *       - before memory -> peripheral DMA: platform_dma_prepare_tx()
 *         (cleans the D-cache so the DMA reads what the CPU wrote);
 *       - before peripheral -> memory DMA: platform_dma_prepare_rx()
 *         (invalidates, so no dirty line is evicted over the DMA data);
 *       - after peripheral -> memory DMA completes: platform_dma_complete_rx()
 *         (invalidates again, discarding lines speculatively fetched during
 *         the transfer) before the CPU reads the buffer.
 *
 *  3. Never use DTCM (default .data/.bss/stack) for DMA buffers of DMA1/2,
 *     BDMA, SDMMC1 or USB.
 */
#ifndef PLATFORM_CACHE_H
#define PLATFORM_CACHE_H

#include <stddef.h>

/* Configure the MPU regions and enable I-cache and D-cache. */
void platform_mpu_init(void);
void platform_cache_enable(void);

/* Raw cache maintenance on the cache lines covering [addr, addr + len).
 * platform_cache_invalidate() requires a cache-line-aligned address and
 * length and panics otherwise, because invalidating a partial line would
 * discard unrelated data that shares the line. */
void platform_cache_clean(const void *addr, size_t len);
void platform_cache_invalidate(void *addr, size_t len);
void platform_cache_clean_invalidate(void *addr, size_t len);

/* DMA helpers. No-ops for buffers in non-cacheable DMA sections. */
void platform_dma_prepare_tx(const void *buf, size_t len);
void platform_dma_prepare_rx(void *buf, size_t len);
void platform_dma_complete_rx(void *buf, size_t len);

#endif /* PLATFORM_CACHE_H */
