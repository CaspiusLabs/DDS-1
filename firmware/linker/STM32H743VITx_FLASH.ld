/*
 * DDS-1 linker script for the STM32H743VIT6 (2 MB flash, 1 MB RAM), executing
 * from internal flash.
 *
 * Memory map (RM0433, STM32H742/743/753/750 reference manual):
 *
 *   ITCM       0x00000000   64 KB   CPU only (MDMA via AHBS). Fast code.
 *   FLASH      0x08000000 2048 KB   Bank 1 + bank 2.
 *   DTCM       0x20000000  128 KB   CPU only (MDMA via AHBS). Stack, heap,
 *                                   default .data/.bss. NOT reachable by
 *                                   DMA1/DMA2/BDMA/SDMMC1/USB.
 *   AXI SRAM   0x24000000  512 KB   D1. Reachable by DMA1/2, MDMA, SDMMC1, USB.
 *     RAM_D1       0x24000000 480 KB  cacheable, large CPU data
 *     RAM_D1_DMA   0x24078000  32 KB  MPU non-cacheable, D1 DMA buffers
 *   SRAM1      0x30000000  128 KB   D2. MPU non-cacheable, D2 DMA buffers
 *   SRAM2+3    0x30020000  160 KB   D2. cacheable, general data
 *   SRAM4      0x38000000   64 KB   D3. MPU non-cacheable, BDMA buffers
 *
 * The MPU regions that make RAM_D1_DMA, RAM_D2_DMA and RAM_D3_DMA
 * non-cacheable are configured in Platform/Src/platform_mpu.c. The region
 * addresses and sizes here and there must stay in sync; the ASSERTs at the
 * end of this file and tools/check_elf.py check that.
 *
 * See firmware/README.md, "Memory map" and "DMA and cache policy".
 */

ENTRY(Reset_Handler)

/* Top of the main stack: end of DTCM. */
_estack = ORIGIN(DTCMRAM) + LENGTH(DTCMRAM);

/* Minimum heap and stack sizes, checked at link time. */
_Min_Heap_Size  = 0x4000;   /* 16 KB */
_Min_Stack_Size = 0x2000;   /*  8 KB */

MEMORY
{
  ITCMRAM    (xrw) : ORIGIN = 0x00000000, LENGTH = 64K
  FLASH      (rx)  : ORIGIN = 0x08000000, LENGTH = 2048K
  DTCMRAM    (xrw) : ORIGIN = 0x20000000, LENGTH = 128K
  RAM_D1     (xrw) : ORIGIN = 0x24000000, LENGTH = 480K
  RAM_D1_DMA (rw)  : ORIGIN = 0x24078000, LENGTH = 32K
  RAM_D2_DMA (rw)  : ORIGIN = 0x30000000, LENGTH = 128K
  RAM_D2     (xrw) : ORIGIN = 0x30020000, LENGTH = 160K
  RAM_D3_DMA (rw)  : ORIGIN = 0x38000000, LENGTH = 64K
}

SECTIONS
{
  /* Vector table: must be first in flash (boot address 0x08000000). */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)

    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  .preinit_array :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } >FLASH

  .init_array :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } >FLASH

  .fini_array :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } >FLASH

  /* ---------------------------------------------------------------------
   * Code copied from flash to ITCM by platform_init_ram_sections().
   * Use DDS1_ITCM_CODE (Platform/Inc/platform_memory.h).
   * ------------------------------------------------------------------- */
  .itcm_text :
  {
    . = ALIGN(8);
    _sitcm_text = .;
    *(.itcm_text)
    *(.itcm_text*)
    . = ALIGN(8);
    _eitcm_text = .;
  } >ITCMRAM AT> FLASH
  _siitcm_text = LOADADDR(.itcm_text);

  /* ---------------------------------------------------------------------
   * DTCM: default initialised data, bss, no-init data, heap and stack.
   * .data and .bss are initialised by the startup code.
   * ------------------------------------------------------------------- */
  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    *(.RamFunc)
    *(.RamFunc*)
    . = ALIGN(4);
    _edata = .;
  } >DTCMRAM AT> FLASH

  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >DTCMRAM

  /* Not initialised at startup: survives a system reset (fault records). */
  .noinit (NOLOAD) :
  {
    . = ALIGN(8);
    *(.noinit)
    *(.noinit*)
    . = ALIGN(8);
  } >DTCMRAM

  ._user_heap_stack (NOLOAD) :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    _sheap = .;
    . = . + _Min_Heap_Size;
    . = ALIGN(32);
    _eheap = .;
    /* Lowest 32 bytes of the stack area: MPU no-access guard (platform_mpu.c). */
    _stack_guard = .;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >DTCMRAM

  /* ---------------------------------------------------------------------
   * AXI SRAM, cacheable. Zeroed at startup. DDS1_AXI_BSS.
   * DMA into this region requires cache maintenance (platform_cache.h).
   * ------------------------------------------------------------------- */
  .axi_bss (NOLOAD) :
  {
    . = ALIGN(32);
    _saxi_bss = .;
    *(.axi_bss)
    *(.axi_bss*)
    . = ALIGN(32);
    _eaxi_bss = .;
  } >RAM_D1

  /* AXI SRAM, MPU non-cacheable. Zeroed at startup. DDS1_DMA_D1. */
  .dma_d1 (NOLOAD) :
  {
    . = ALIGN(32);
    _sdma_d1 = .;
    *(.dma_d1)
    *(.dma_d1*)
    . = ALIGN(32);
    _edma_d1 = .;
  } >RAM_D1_DMA

  /* SRAM1, MPU non-cacheable. Zeroed at startup. DDS1_DMA_D2. */
  .dma_d2 (NOLOAD) :
  {
    . = ALIGN(32);
    _sdma_d2 = .;
    *(.dma_d2)
    *(.dma_d2*)
    . = ALIGN(32);
    _edma_d2 = .;
  } >RAM_D2_DMA

  /* SRAM2 + SRAM3, cacheable. Zeroed at startup. DDS1_D2_BSS. */
  .d2_bss (NOLOAD) :
  {
    . = ALIGN(32);
    _sd2_bss = .;
    *(.d2_bss)
    *(.d2_bss*)
    . = ALIGN(32);
    _ed2_bss = .;
  } >RAM_D2

  /* SRAM4, MPU non-cacheable. Zeroed at startup. DDS1_DMA_D3 (BDMA). */
  .dma_d3 (NOLOAD) :
  {
    . = ALIGN(32);
    _sdma_d3 = .;
    *(.dma_d3)
    *(.dma_d3*)
    . = ALIGN(32);
    _edma_d3 = .;
  } >RAM_D3_DMA

  .ARM.attributes 0 : { *(.ARM.attributes) }
}

/* AAPCS: the initial stack pointer must be 8-byte aligned. */
ASSERT(_estack % 8 == 0, "_estack must be 8-byte aligned")

/* The MPU region base addresses must be aligned to the region size. */
ASSERT(ORIGIN(RAM_D1_DMA) % LENGTH(RAM_D1_DMA) == 0, "RAM_D1_DMA must be aligned to its size (MPU)")
ASSERT(ORIGIN(RAM_D2_DMA) % LENGTH(RAM_D2_DMA) == 0, "RAM_D2_DMA must be aligned to its size (MPU)")
ASSERT(ORIGIN(RAM_D3_DMA) % LENGTH(RAM_D3_DMA) == 0, "RAM_D3_DMA must be aligned to its size (MPU)")
ASSERT(ORIGIN(RAM_D1) + LENGTH(RAM_D1) == ORIGIN(RAM_D1_DMA), "RAM_D1 and RAM_D1_DMA must tile the 512 KB AXI SRAM")
ASSERT(ORIGIN(RAM_D1_DMA) + LENGTH(RAM_D1_DMA) == 0x24080000, "AXI SRAM ends at 0x24080000")
