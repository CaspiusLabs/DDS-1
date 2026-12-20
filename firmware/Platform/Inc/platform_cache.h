/*
 * DDS-1 MPU, cache and DMA buffer maintenance.
 *
 * Rules (see firmware/README.md, "DMA and cache policy"):
 *
 *  1. Preferred: put DMA buffers in a non-cacheable DMA section
 *     (DDS1_DMA_D1 / DDS1_DMA_D2 / DDS1_DMA_D3). The CPU and DMA then see the
 *     same memory; the helpers below only issue the memory barrier (DSB) that
 *     orders CPU accesses against starting the DMA and reading its result.
 *     Call them anyway, so that a buffer can move between sections without
 *     code changes.
 *
 *  2. A DMA buffer in cacheable memory (DDS1_AXI_BSS, DDS1_D2_BSS):
 *       - must start on a 32-byte cache-line boundary and its size must be a
 *         multiple of 32 bytes (DDS1_CACHE_ALIGNED, DDS1_CACHE_ROUND_UP,
 *         DDS1_ASSERT_CACHE_LINE_MULTIPLE). An RX buffer must never share a
 *         cache line with other data: invalidating that line would discard
 *         the other data's unwritten CPU changes, and an eviction of the
 *         other data's dirty line would overwrite DMA data;
 *       - memory -> peripheral (TX): platform_dma_prepare_tx() before
 *         starting the transfer (cleans the D-cache);
 *       - peripheral -> memory (RX): platform_dma_prepare_rx() before
 *         starting (invalidates, so no dirty line is later evicted over the
 *         DMA data), and platform_dma_complete_rx() after completion, before
 *         the CPU reads the buffer (invalidates again, dropping lines that
 *         were speculatively fetched during the transfer).
 *
 *  3. Ownership: between prepare_rx() and complete_rx() the buffer belongs
 *     to the DMA; the CPU must not read or write it. Any CPU writes made
 *     before prepare_rx() on a cacheable buffer are discarded. Between
 *     prepare_tx() and the end of the transfer the CPU must not write it.
 *
 *  4. Never use DTCM (default .data/.bss/stack) for DMA buffers of DMA1/2,
 *     BDMA, SDMMC1 or USB: they cannot reach it.
 *
 * Invalid arguments are handled the same way by every function: len == 0
 * is a no-op; a range that wraps the address space or is longer than
 * INT32_MAX, and a misaligned range passed to an invalidating function,
 * call platform_panic(PLATFORM_PANIC_CACHE_ARGS). Clean and
 * clean+invalidate round out to whole lines, which never loses data.
 */
#ifndef PLATFORM_CACHE_H
#define PLATFORM_CACHE_H

#include <stddef.h>

/* Configure the MPU regions and enable I-cache and D-cache. */
void platform_mpu_init(void);
void platform_cache_enable(void);

/* Raw cache maintenance on the cache lines covering [addr, addr + len).
 * platform_cache_invalidate() requires a cache-line-aligned address and
 * length (see above). */
void platform_cache_clean(const void *addr, size_t len);
void platform_cache_invalidate(void *addr, size_t len);
void platform_cache_clean_invalidate(void *addr, size_t len);

/* DMA helpers. For buffers in non-cacheable DMA sections only a DSB. */
void platform_dma_prepare_tx(const void *buf, size_t len);
void platform_dma_prepare_rx(void *buf, size_t len);
void platform_dma_complete_rx(void *buf, size_t len);

#endif /* PLATFORM_CACHE_H */
