/*
 * DDS-1 fault and fatal-error handling.
 *
 * Every CPU fault (HardFault, MemManage, BusFault, UsageFault, NMI) and every
 * fatal software error (platform_panic) ends in platform_fault_entry():
 *
 *   1. interrupts are disabled and the MPU is switched off;
 *   2. the stacked registers and fault status registers are stored in a
 *      record in .noinit (DTCM), which survives a system reset;
 *   3. with a debugger attached, the CPU stops at a breakpoint;
 *   4. platform_fault_signal() is called and never returns. The BSP
 *      implements it by blinking the on-board LED (bsp_board.c).
 *
 * The firmware does not reset itself after a fault: a stuck, blinking board
 * is easier to diagnose during bring-up than a reset loop. A watchdog-based
 * recovery policy is future work.
 */
#ifndef PLATFORM_FAULT_H
#define PLATFORM_FAULT_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PLATFORM_FAULT_NONE = 0,
    PLATFORM_FAULT_HARD = 1,
    PLATFORM_FAULT_MEMMANAGE = 2,
    PLATFORM_FAULT_BUS = 3,
    PLATFORM_FAULT_USAGE = 4,
    PLATFORM_FAULT_NMI = 5,
    PLATFORM_FAULT_PANIC = 6,
} platform_fault_type_t;

typedef enum {
    PLATFORM_PANIC_NONE = 0,
    PLATFORM_PANIC_HAL = 1,          /* Error_Handler() */
    PLATFORM_PANIC_CLOCK = 2,        /* clock or supply configuration failed */
    PLATFORM_PANIC_ASSERT = 3,       /* DDS1_ASSERT or HAL assert_param */
    PLATFORM_PANIC_CACHE_ALIGN = 4,  /* invalidate of a non-aligned range */
    PLATFORM_PANIC_UNEXPECTED_IRQ = 5,
} platform_panic_t;

#define PLATFORM_FAULT_MAGIC 0xFA017DD5u

typedef struct {
    uint32_t magic;       /* PLATFORM_FAULT_MAGIC when the record is valid */
    uint32_t type;        /* platform_fault_type_t */
    uint32_t panic_code;  /* platform_panic_t, for PLATFORM_FAULT_PANIC */
    uint32_t info;        /* panic: caller address or source line */
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr; /* stacked frame, 0 if unavailable */
    uint32_t exc_return;
    uint32_t cfsr, hfsr, mmfar, bfar, afsr;
} platform_fault_record_t;

/* Fault record from before the last reset, or NULL if there was none.
 * Must be called before platform_fault_clear(). */
const platform_fault_record_t *platform_fault_previous(void);

/* Invalidate the stored record (call once it has been reported). */
void platform_fault_clear(void);

/* Enable the configurable fault exceptions and divide-by-zero trapping. */
void platform_fault_init(void);

/* Fatal software error. Never returns. */
__attribute__((noreturn)) void platform_panic(platform_panic_t code);
__attribute__((noreturn)) void platform_panic_at(platform_panic_t code, uint32_t info);

/* Implemented by the BSP: indicate the fault forever. Runs with interrupts
 * disabled and must not use HAL services that rely on SysTick. The weak
 * default spins forever. */
__attribute__((noreturn)) void platform_fault_signal(platform_fault_type_t type);

#define DDS1_ASSERT(cond)                                                     \
    do {                                                                      \
        if (!(cond)) {                                                        \
            platform_panic_at(PLATFORM_PANIC_ASSERT, (uint32_t)__LINE__);     \
        }                                                                     \
    } while (0)

#endif /* PLATFORM_FAULT_H */
