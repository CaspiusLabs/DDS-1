/*
 * DDS-1 fault handlers. See platform_fault.h.
 */
#include "platform_fault.h"

#include "platform_memory.h"
#include "stm32h7xx.h"

static DDS1_NOINIT platform_fault_record_t s_record;
static platform_fault_record_t s_previous;
static bool s_previous_valid;

/* Linker symbols: stack area is [_eheap, _estack). */
extern uint32_t _eheap;
extern uint32_t _estack;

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
    /* Keep the record of the previous run before anything overwrites it. */
    if (s_record.magic == PLATFORM_FAULT_MAGIC) {
        s_previous = s_record;
        s_previous_valid = true;
    }
    s_record.magic = 0u;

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
    s_previous_valid = false;
}

__attribute__((weak, noreturn)) void platform_fault_signal(platform_fault_type_t type)
{
    (void)type;
    for (;;) {
    }
}

static bool frame_is_readable(const uint32_t *frame)
{
    uintptr_t lo = (uintptr_t)&_eheap;   /* bottom of the stack area */
    uintptr_t hi = (uintptr_t)&_estack;
    uintptr_t p = (uintptr_t)frame;
    return ((p & 3u) == 0u) && p >= lo && p + 8u * sizeof(uint32_t) <= hi;
}

/* Common fault path. Called from the naked handlers below with the stack
 * pointer already reset to _estack, so it works after a stack overflow. */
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

    s_record.type = type;
    s_record.panic_code = panic_code;
    s_record.info = info;
    s_record.exc_return = exc_return;
    if (frame != (const uint32_t *)0 && frame_is_readable(frame)) {
        s_record.r0 = frame[0];
        s_record.r1 = frame[1];
        s_record.r2 = frame[2];
        s_record.r3 = frame[3];
        s_record.r12 = frame[4];
        s_record.lr = frame[5];
        s_record.pc = frame[6];
        s_record.xpsr = frame[7];
    } else {
        s_record.r0 = s_record.r1 = s_record.r2 = s_record.r3 = 0u;
        s_record.r12 = s_record.lr = s_record.pc = s_record.xpsr = 0u;
    }
    s_record.cfsr = SCB->CFSR;
    s_record.hfsr = SCB->HFSR;
    s_record.mmfar = SCB->MMFAR;
    s_record.bfar = SCB->BFAR;
    s_record.afsr = SCB->AFSR;
    s_record.magic = PLATFORM_FAULT_MAGIC;

    /* Push the record out of the D-cache; DTCM is not cached, but keep this
     * correct if the record is ever moved. */
    __DSB();

    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0u) {
        __BKPT(0);
    }

    platform_fault_signal((platform_fault_type_t)type);
}

/*
 * Naked fault handlers: select MSP or PSP from EXC_RETURN bit 2, pass the
 * frame pointer, reset SP to the top of the stack and jump to the common
 * C handler. No C code runs on the possibly broken stack.
 */
#define FAULT_HANDLER(name, type_value)                                       \
    __attribute__((naked)) void name(void)                                    \
    {                                                                         \
        __asm volatile(                                                       \
            "tst   lr, #4            \n"                                      \
            "ite   eq                \n"                                      \
            "mrseq r0, msp           \n"                                      \
            "mrsne r0, psp           \n"                                      \
            "mov   r1, lr            \n"                                      \
            "movs  r2, %[type]       \n"                                      \
            "movs  r3, #0            \n"                                      \
            "ldr   r12, =_estack     \n"                                      \
            "mov   sp, r12           \n"                                      \
            "sub   sp, sp, #8        \n"                                      \
            "str   r3, [sp]          \n" /* 5th argument: info = 0 */         \
            "b     platform_fault_entry \n"                                   \
            :                                                                 \
            : [type] "i"(type_value));                                        \
    }

FAULT_HANDLER(HardFault_Handler, PLATFORM_FAULT_HARD)
FAULT_HANDLER(MemManage_Handler, PLATFORM_FAULT_MEMMANAGE)
FAULT_HANDLER(BusFault_Handler, PLATFORM_FAULT_BUS)
FAULT_HANDLER(UsageFault_Handler, PLATFORM_FAULT_USAGE)
FAULT_HANDLER(NMI_Handler, PLATFORM_FAULT_NMI)

void platform_panic_at(platform_panic_t code, uint32_t info)
{
    platform_fault_entry((const uint32_t *)0, 0u, PLATFORM_FAULT_PANIC,
                         (uint32_t)code, info);
}

void platform_panic(platform_panic_t code)
{
    platform_panic_at(code, (uint32_t)__builtin_return_address(0));
}
