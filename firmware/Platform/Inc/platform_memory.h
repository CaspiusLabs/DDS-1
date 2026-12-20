/*
 * DDS-1 memory placement macros.
 *
 * Default placement: .data, .bss, heap and stack live in DTCM (fast,
 * CPU-only, zero wait state, not cached). DTCM is NOT reachable by
 * DMA1/DMA2, BDMA, SDMMC1 or the USB DMA, so a DMA buffer must never be an
 * ordinary global, static or stack variable. Put it in one of the sections
 * below instead.
 *
 *   Macro               Memory                      Cache        Use for
 *   ------------------  --------------------------  -----------  ---------------------------------
 *   DDS1_DMA_D2         SRAM1 (128 KB)              off (MPU)    DMA1/DMA2 and USB buffers:
 *                                                                SAI1 audio, SPI2 display,
 *                                                                USART2 MIDI, USB device/host
 *   DDS1_DMA_D1         AXI SRAM top 32 KB          off (MPU)    SDMMC1 IDMA (microSD), MDMA
 *   DDS1_DMA_D3         SRAM4 (64 KB)               off (MPU)    BDMA (D3 peripherals only)
 *   DDS1_AXI_BSS        AXI SRAM (480 KB)           write-back   large CPU data (engine state,
 *                                                                render buffers). DMA only with
 *                                                                cache maintenance.
 *   DDS1_D2_BSS         SRAM2 + SRAM3 (160 KB)      write-back   general CPU data
 *   DDS1_ITCM_CODE      ITCM (64 KB)                n/a          time-critical code (DSP loops)
 *   DDS1_NOINIT         DTCM                        n/a          data kept across a reset
 *
 * All sections except .noinit are zero-initialised at startup. Initialisers
 * on variables in the NOLOAD sections are not applied (the variables start
 * at zero), so declare them without initialisers.
 *
 * See firmware/README.md, "DMA and cache policy".
 */
#ifndef PLATFORM_MEMORY_H
#define PLATFORM_MEMORY_H

#include "platform_memmap.h"

#define DDS1_CACHE_ALIGNED  __attribute__((aligned(PLATFORM_CACHE_LINE_SIZE)))

#define DDS1_DMA_D1    __attribute__((section(".dma_d1"), aligned(PLATFORM_CACHE_LINE_SIZE)))
#define DDS1_DMA_D2    __attribute__((section(".dma_d2"), aligned(PLATFORM_CACHE_LINE_SIZE)))
#define DDS1_DMA_D3    __attribute__((section(".dma_d3"), aligned(PLATFORM_CACHE_LINE_SIZE)))
#define DDS1_AXI_BSS   __attribute__((section(".axi_bss"), aligned(PLATFORM_CACHE_LINE_SIZE)))
#define DDS1_D2_BSS    __attribute__((section(".d2_bss"), aligned(PLATFORM_CACHE_LINE_SIZE)))
#define DDS1_NOINIT    __attribute__((section(".noinit")))

/* Code in ITCM is called from flash through a linker-generated long-branch
 * veneer; noinline keeps it from being folded back into flash code. */
#define DDS1_ITCM_CODE __attribute__((section(".itcm_text"), noinline))

/* Round a buffer size up to a whole number of cache lines. */
#define DDS1_CACHE_ROUND_UP(n) \
    ((((n) + PLATFORM_CACHE_LINE_SIZE - 1u) / PLATFORM_CACHE_LINE_SIZE) * PLATFORM_CACHE_LINE_SIZE)

/* Compile-time check for a DMA buffer in cacheable memory: its size must be
 * a whole number of cache lines, e.g.
 *   static DDS1_AXI_BSS uint8_t rx[DDS1_CACHE_ROUND_UP(500)];
 *   DDS1_ASSERT_CACHE_LINE_MULTIPLE(rx);                                   */
#define DDS1_ASSERT_CACHE_LINE_MULTIPLE(obj) \
    _Static_assert(sizeof(obj) % PLATFORM_CACHE_LINE_SIZE == 0u, \
                   #obj " size is not a multiple of the cache line size")

/* Called once from Reset_Handler after .data/.bss initialisation. */
void platform_init_ram_sections(void);

#endif /* PLATFORM_MEMORY_H */
