/*
 * Host unit test for the persistent fault record protocol
 * (Platform/Src/platform_fault_record.c).
 *
 * Simulates the record in .noinit across resets: a fault seals it, each boot
 * captures it, and the application acknowledges it. What a host test cannot
 * show is that the record really survives a reset in DTCM and that the DSB
 * orders the stores on the Cortex-M7; that is item "Fault path" in
 * docs/bringup-checklist.md.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform_fault_record.h"

static int failures;

#define CHECK(cond)                                                                 \
    do {                                                                            \
        if (!(cond)) {                                                              \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                             \
        }                                                                           \
    } while (0)

/* The persistent record, as in DTCM. */
static volatile platform_fault_record_t persistent;

static void write_fault(uint32_t type, uint32_t pc)
{
    persistent.magic = 0u;
    persistent.type = type;
    persistent.pc = pc;
    persistent.cfsr = 0x00000082u;
    platform_fault_record_seal(&persistent);
}

/* What platform_fault_init() does at every boot. */
static bool boot(platform_fault_record_t *copy)
{
    memset(copy, 0, sizeof(*copy));
    return platform_fault_record_capture(&persistent, copy);
}

static void test_power_on_garbage(void)
{
    platform_fault_record_t copy;

    memset((void *)&persistent, 0xA5, sizeof(persistent));
    CHECK(!boot(&copy));

    /* Correct magic alone is not enough: the checksum must match too. */
    persistent.magic = PLATFORM_FAULT_MAGIC;
    CHECK(!boot(&copy));
}

static void test_report_once(void)
{
    platform_fault_record_t copy;

    write_fault(2u, 0x08001234u);

    /* Boot 1: fault found. */
    CHECK(boot(&copy));
    CHECK(copy.type == 2u && copy.pc == 0x08001234u && copy.cfsr == 0x82u);

    /* Reset before the application reported it: still there. */
    CHECK(boot(&copy));
    CHECK(copy.pc == 0x08001234u);

    /* Application reports and acknowledges. */
    platform_fault_record_acknowledge(&persistent);
    CHECK(!platform_fault_record_is_valid(&persistent));

    /* Next reset: not reported again. */
    CHECK(!boot(&copy));
    CHECK(!boot(&copy));

    /* Acknowledging twice, or with no record, is harmless. */
    platform_fault_record_acknowledge(&persistent);
    CHECK(!boot(&copy));
}

static void test_new_fault_after_ack(void)
{
    platform_fault_record_t copy;

    write_fault(1u, 0x08000100u);
    CHECK(boot(&copy));
    platform_fault_record_acknowledge(&persistent);
    write_fault(3u, 0x08000200u);
    CHECK(boot(&copy));
    CHECK(copy.type == 3u && copy.pc == 0x08000200u);
}

static void test_corruption_detected(void)
{
    platform_fault_record_t copy;

    write_fault(4u, 0x08000300u);
    persistent.pc ^= 1u;               /* one bit flipped after sealing */
    CHECK(!boot(&copy));

    write_fault(4u, 0x08000300u);
    uint32_t r0 = persistent.r0;       /* two words swapped */
    persistent.r0 = persistent.r1 + 1u;
    persistent.r1 = r0;
    CHECK(!boot(&copy));

    /* A record interrupted while being written (magic cleared first). */
    write_fault(4u, 0x08000300u);
    persistent.magic = 0u;
    persistent.type = 5u;
    CHECK(!boot(&copy));
}

int main(void)
{
    test_power_on_garbage();
    test_report_once();
    test_new_fault_after_ack();
    test_corruption_detected();
    if (failures != 0) {
        fprintf(stderr, "test_fault_record: %d failure(s)\n", failures);
        return EXIT_FAILURE;
    }
    printf("test_fault_record: all checks passed\n");
    return EXIT_SUCCESS;
}
