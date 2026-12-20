/*
 * DDS-1 persistent fault record: layout, sealing, validation and the
 * boot-time capture / acknowledge protocol.
 *
 * Pure C without HAL or CMSIS, so the protocol is also tested on the host
 * (tests/host/test_fault_record.c).
 *
 * Protocol:
 *   fault:   platform_fault_record_seal() fills checksum, then sets magic
 *            last, with a barrier in between. A reset in the middle of
 *            writing leaves an invalid record, never a half-valid one.
 *   boot:    platform_fault_record_capture() copies a valid persistent
 *            record. The persistent copy is NOT invalidated, so the fault is
 *            still there if the board resets again before the application
 *            has looked at it.
 *   app:     reads the copy, then calls platform_fault_record_acknowledge(),
 *            which invalidates the persistent record (volatile stores
 *            followed by a barrier). The fault is not reported again after
 *            the next reset.
 */
#ifndef PLATFORM_FAULT_RECORD_H
#define PLATFORM_FAULT_RECORD_H

#include <stdbool.h>
#include <stdint.h>

#define PLATFORM_FAULT_MAGIC 0xFA017DD5u

typedef struct {
    uint32_t magic;       /* PLATFORM_FAULT_MAGIC when the record is valid */
    uint32_t checksum;    /* over all following words, see platform_fault_record_checksum() */
    uint32_t type;        /* platform_fault_type_t */
    uint32_t panic_code;  /* platform_panic_t, for PLATFORM_FAULT_PANIC */
    uint32_t info;        /* panic: caller address or source line */
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr; /* stacked frame, 0 if unavailable */
    uint32_t exc_return;
    uint32_t cfsr, hfsr, mmfar, bfar, afsr;
} platform_fault_record_t;

/* Checksum over every word after .checksum. */
uint32_t platform_fault_record_checksum(const volatile platform_fault_record_t *rec);

/* Compute the checksum, then publish the record by writing magic last. */
void platform_fault_record_seal(volatile platform_fault_record_t *rec);

/* Magic and checksum both correct. */
bool platform_fault_record_is_valid(const volatile platform_fault_record_t *rec);

/* At boot: if the persistent record is valid, copy it to *copy and return
 * true. The persistent record is left valid. */
bool platform_fault_record_capture(const volatile platform_fault_record_t *rec,
                                   platform_fault_record_t *copy);

/* After the application has reported the fault: invalidate the persistent
 * record. Safe to call when there is no valid record. */
void platform_fault_record_acknowledge(volatile platform_fault_record_t *rec);

#endif /* PLATFORM_FAULT_RECORD_H */
