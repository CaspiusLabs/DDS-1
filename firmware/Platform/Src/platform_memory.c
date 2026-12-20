/*
 * Initialisation of the RAM sections that the ST startup code does not
 * handle. Called from Reset_Handler (startup/startup_stm32h743xx.s) after
 * SystemInit() has enabled the D2 SRAM clocks (DATA_IN_D2_SRAM) and after
 * .data/.bss have been initialised, before any constructor or main().
 *
 * Runs with caches and MPU still disabled.
 */
#include <stdint.h>

#include "platform_memory.h"

/* Linker script symbols. */
extern uint32_t _sitcm_text, _eitcm_text, _siitcm_text;
extern uint32_t _saxi_bss, _eaxi_bss;
extern uint32_t _sdma_d1, _edma_d1;
extern uint32_t _sdma_d2, _edma_d2;
extern uint32_t _sd2_bss, _ed2_bss;
extern uint32_t _sdma_d3, _edma_d3;

/* Plain word loops, kept free of library calls so that this runs before
 * any libc initialisation. */
#define NO_LIBCALL __attribute__((optimize("no-tree-loop-distribute-patterns")))

NO_LIBCALL static void copy_words(uint32_t *dst, const uint32_t *dst_end, const uint32_t *src)
{
    while (dst < dst_end) {
        *dst++ = *src++;
    }
}

NO_LIBCALL static void zero_words(uint32_t *dst, const uint32_t *dst_end)
{
    while (dst < dst_end) {
        *dst++ = 0u;
    }
}

void platform_init_ram_sections(void)
{
    copy_words(&_sitcm_text, &_eitcm_text, &_siitcm_text);
    zero_words(&_saxi_bss, &_eaxi_bss);
    zero_words(&_sdma_d1, &_edma_d1);
    zero_words(&_sdma_d2, &_edma_d2);
    zero_words(&_sd2_bss, &_ed2_bss);
    zero_words(&_sdma_d3, &_edma_d3);

    /* Make sure the copied ITCM code is visible to instruction fetches. */
    __asm volatile ("dsb\n\tisb" ::: "memory");
}
