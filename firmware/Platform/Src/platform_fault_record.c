/*
 * DDS-1 persistent fault record protocol. See platform_fault_record.h.
 * Pure C, also built on the host for tests/host/test_fault_record.c.
 */
#include "platform_fault_record.h"

#include <stddef.h>

/* Complete all earlier memory accesses before later ones; also a compiler
 * barrier. On the Cortex-M7 a DSB, so the stores have reached DTCM before
 * the next step (e.g. a reset request) can happen. */
static inline void record_barrier(void)
{
#if defined(__arm__)
    __asm volatile("dsb 0xF" ::: "memory");
#else
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

#define RECORD_WORDS (sizeof(platform_fault_record_t) / sizeof(uint32_t))
#define FIRST_SUMMED_WORD (offsetof(platform_fault_record_t, type) / sizeof(uint32_t))

_Static_assert(sizeof(platform_fault_record_t) % sizeof(uint32_t) == 0u,
               "fault record must consist of whole words");
_Static_assert(offsetof(platform_fault_record_t, magic) == 0u &&
               offsetof(platform_fault_record_t, checksum) == sizeof(uint32_t) &&
               offsetof(platform_fault_record_t, type) == 2u * sizeof(uint32_t),
               "magic and checksum must be the first two words");

uint32_t platform_fault_record_checksum(const volatile platform_fault_record_t *rec)
{
    const volatile uint32_t *w = (const volatile uint32_t *)rec;
    uint32_t sum = 0x5EED0DD5u;

    /* Rotate-and-add with a position-dependent term, so that swapped or
     * zeroed words change the result. */
    for (uint32_t i = FIRST_SUMMED_WORD; i < RECORD_WORDS; i++) {
        sum = ((sum << 5) | (sum >> 27)) + (w[i] ^ (i * 0x9E3779B9u));
    }
    return ~sum;
}

void platform_fault_record_seal(volatile platform_fault_record_t *rec)
{
    rec->magic = 0u;
    record_barrier();
    rec->checksum = platform_fault_record_checksum(rec);
    record_barrier();
    rec->magic = PLATFORM_FAULT_MAGIC;
    record_barrier();
}

bool platform_fault_record_is_valid(const volatile platform_fault_record_t *rec)
{
    return rec->magic == PLATFORM_FAULT_MAGIC &&
           rec->checksum == platform_fault_record_checksum(rec);
}

bool platform_fault_record_capture(const volatile platform_fault_record_t *rec,
                                   platform_fault_record_t *copy)
{
    if (!platform_fault_record_is_valid(rec)) {
        return false;
    }
    const volatile uint32_t *src = (const volatile uint32_t *)rec;
    uint32_t *dst = (uint32_t *)copy;
    for (uint32_t i = 0; i < RECORD_WORDS; i++) {
        dst[i] = src[i];
    }
    return true;
}

void platform_fault_record_acknowledge(volatile platform_fault_record_t *rec)
{
    /* Two independent invalidations: wrong magic and wrong checksum. */
    rec->magic = 0u;
    rec->checksum = ~rec->checksum;
    record_barrier();
}
