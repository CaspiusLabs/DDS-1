/*
 * Minimal newlib support.
 *
 * The firmware links with -nostartfiles: Reset_Handler in
 * startup/startup_stm32h743xx.s is the only startup code, newlib's crt0
 * (which pulls in exit() and the stdio file layer) is not linked. newlib's
 * __libc_init_array() still calls _init(), so empty _init/_fini are
 * provided here.
 *
 * _sbrk: the heap is the fixed DTCM area
 * [_sheap, _eheap) reserved by the linker script. It never grows into the
 * stack. malloc() is not used by the firmware foundation; this exists so
 * that a library call that needs it fails cleanly instead of corrupting
 * memory.
 */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

extern uint8_t _sheap;
extern uint8_t _eheap;

void *_sbrk(ptrdiff_t incr);

void *_sbrk(ptrdiff_t incr)
{
    static uint8_t *heap_end;
    uint8_t *prev;

    if (heap_end == NULL) {
        heap_end = &_sheap;
    }
    if (incr < 0 || (size_t)incr > (size_t)(&_eheap - heap_end)) {
        errno = ENOMEM;
        return (void *)-1;
    }
    prev = heap_end;
    heap_end += incr;
    return prev;
}

void _init(void);
void _fini(void);

void _init(void)
{
}

void _fini(void)
{
}
