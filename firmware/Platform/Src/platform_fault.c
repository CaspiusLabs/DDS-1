/*
 * DDS-1 fault handlers. See platform_fault.h.
 */
#include "platform_fault.h"

#include "platform_memory.h"
#include "stm32h7xx.h"

/* Persistent record. Not static, so it is easy to find with a debugger.
 * volatile: it is written right before a reset and read after one, which
 * the compiler cannot see. */
DDS1_NOINIT volatile platform_fault_record_t platform_fault_record;

/* Separate stack for the fault path. The fault handlers switch to it before
 * running any C code, so the C code can neither overwrite the exception
 * frame it is about to record (which sits on the main stack) nor run on an
 * overflowed main stack. 8-byte aligned as AAPCS requires. */
#define FAULT_STACK_BYTES 1024u
__attribute__((aligned(8), used)) uint8_t platform_fault_stack[FAULT_STACK_BYTES];

static platform_fault_record_t s_previous;
static bool s_previous_valid;

/* Exception vectors (referenced from the startup vector table). */
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void NMI_Handler(void);

__attribute__((noreturn)) void platform_fault_entry(const uint32_t *frame, uint32_t exc_return,
                                                    uint32_t type, uint32_t panic_code,
                                                    uint32_t info);

void platform_fault_init(void)
{
    /* Copy a record left by the previous run. The persistent record stays
     * valid until the application calls platform_fault_clear(), so it is not
     * lost if the board resets again before it is reported. */
    s_previous_valid = platform_fault_record_capture(&platform_fault_record, &s_previous);

    /* Separate MemManage, BusFault and UsageFault handlers instead of
     * escalating everything to HardFault; trap integer divide by zero. */
    SCB->SHCSR |= SCB_SHCSR_MEMFAULTENA_Msk | SCB_SHCSR_BUSFAULTENA_Msk |
                  SCB_SHCSR_USGFAULTENA_Msk;
    SCB->CCR |= SCB_CCR_DIV_0_TRP_Msk;
    __DSB();
    __ISB();
}

const platform_fault_record_t *platform_fault_previous(void)
{
    return s_previous_valid ? &s_previous : (const platform_fault_record_t *)0;
}

void platform_fault_clear(void)
{
    platform_fault_record_acknowledge(&platform_fault_record);
    s_previous_valid = false;
}

__attribute__((weak, noreturn)) void platform_fault_signal(platform_fault_type_t type)
{
    (void)type;
    for (;;) {
    }
}

/*
 * Whether the stacked exception frame can be used. With the MPU off any RAM
 * address is safe to read, but the content is meaningless if the hardware
 * failed to stack it (stack overflow into the guard, bus error on the
 * stack): CFSR.MSTKERR / CFSR.STKERR say so.
 */
static bool frame_is_valid(const uint32_t *frame, uint32_t cfsr)
{
    const uint32_t stacking_errors = SCB_CFSR_MSTKERR_Msk | SCB_CFSR_STKERR_Msk;
    const uintptr_t p = (uintptr_t)frame;

    if (frame == (const uint32_t *)0 || (p & 3u) != 0u || (cfsr & stacking_errors) != 0u) {
        return false;
    }
    switch (platform_mem_classify(p, 8u * sizeof(uint32_t))) {
    case PLATFORM_MEM_DTCM:
    case PLATFORM_MEM_AXI_SRAM:
    case PLATFORM_MEM_SRAM1:
    case PLATFORM_MEM_SRAM2:
    case PLATFORM_MEM_SRAM3:
    case PLATFORM_MEM_SRAM4:
        return true;
    default:
        return false;
    }
}

/* Common fault path. Called from the naked handlers below on the dedicated
 * fault stack, so it works after a stack overflow and does not overwrite the
 * exception frame. platform_panic() calls it on the current stack. */
__attribute__((noreturn, used)) void platform_fault_entry(const uint32_t *frame,
                                                          uint32_t exc_return,
                                                          uint32_t type,
                                                          uint32_t panic_code,
                                                          uint32_t info)
{
    __disable_irq();

    /* Turn the MPU off so that recording cannot fault again (stack guard,
     * no-access background region). */
    MPU->CTRL = 0u;
    __DSB();
    __ISB();

    volatile platform_fault_record_t *rec = &platform_fault_record;
    const uint32_t cfsr = SCB->CFSR;

    rec->magic = 0u; /* invalid while being written */
    rec->type = type;
    rec->panic_code = panic_code;
    rec->info = info;
    rec->exc_return = exc_return;
    if (frame_is_valid(frame, cfsr)) {
        rec->r0 = frame[0];
        rec->r1 = frame[1];
        rec->r2 = frame[2];
        rec->r3 = frame[3];
        rec->r12 = frame[4];
        rec->lr = frame[5];
        rec->pc = frame[6];
        rec->xpsr = frame[7];
    } else {
        rec->r0 = 0u;
        rec->r1 = 0u;
        rec->r2 = 0u;
        rec->r3 = 0u;
        rec->r12 = 0u;
        rec->lr = 0u;
        rec->pc = 0u;
        rec->xpsr = 0u;
    }
    rec->cfsr = cfsr;
    rec->hfsr = SCB->HFSR;
    rec->mmfar = SCB->MMFAR;
    rec->bfar = SCB->BFAR;
    rec->afsr = SCB->AFSR;
    platform_fault_record_seal(rec); /* checksum, then magic last, with DSBs */

    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0u) {
        __BKPT(0);
    }

    platform_fault_signal((platform_fault_type_t)type);
}

/*
 * Naked fault handlers: select MSP or PSP from EXC_RETURN bit 2, pass the
 * frame pointer, switch SP to the top of platform_fault_stack and jump to
 * the common C handler. No C code runs on the possibly broken main stack.
 *
 * AAPCS: r0-r3 carry the first four arguments, the fifth (info = 0) is the
 * word at [sp] on entry. The fault stack top is 8-byte aligned, so
 * sp = top - 8 keeps the required 8-byte stack alignment.
 *
 * Only basic asm is used, as GCC requires for naked functions; the fault
 * type is a literal, checked against the enum below.
 */
#define FAULT_HANDLER(name, type_literal)                                     \
    __attribute__((naked)) void name(void)                                    \
    {                                                                         \
        __asm volatile(                                                       \
            "tst   lr, #4            \n"                                      \
            "ite   eq                \n"                                      \
            "mrseq r0, msp           \n"                                      \
            "mrsne r0, psp           \n"                                      \
            "mov   r1, lr            \n"                                      \
            "movs  r2, #" #type_literal " \n"                                 \
            "movs  r3, #0            \n"                                      \
            "ldr   r12, =platform_fault_stack + 1024 \n"                         \
            "mov   sp, r12           \n"                                      \
            "sub   sp, sp, #8        \n"                                      \
            "str   r3, [sp]          \n"                                      \
            "b     platform_fault_entry \n");                                 \
    }

_Static_assert(FAULT_STACK_BYTES == 1024u, "update the fault stack size in FAULT_HANDLER");
_Static_assert(PLATFORM_FAULT_HARD == 1 && PLATFORM_FAULT_MEMMANAGE == 2 &&
               PLATFORM_FAULT_BUS == 3 && PLATFORM_FAULT_USAGE == 4 &&
               PLATFORM_FAULT_NMI == 5, "fault handler literals must match the enum");

FAULT_HANDLER(HardFault_Handler, 1)
FAULT_HANDLER(MemManage_Handler, 2)
FAULT_HANDLER(BusFault_Handler, 3)
FAULT_HANDLER(UsageFault_Handler, 4)
FAULT_HANDLER(NMI_Handler, 5)

void platform_panic_at(platform_panic_t code, uint32_t info)
{
    platform_fault_entry((const uint32_t *)0, 0u, PLATFORM_FAULT_PANIC,
                         (uint32_t)code, info);
}

void platform_panic(platform_panic_t code)
{
    platform_panic_at(code, (uint32_t)__builtin_return_address(0));
}
