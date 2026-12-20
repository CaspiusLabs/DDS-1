/*
 * DDS-1 bring-up application.
 *
 * LED behaviour on the WeAct board (blue LED, PE3):
 *   - after reset: if the previous run ended in a fault or panic, 10 fast
 *     blinks. The record is acknowledged after the blinks, so it is shown
 *     once; it stays in platform_fault_record (and the copy returned by
 *     platform_fault_previous()) for the debugger until then;
 *   - platform self-test failure: panic, i.e. 6 short blinks + pause
 *     (PLATFORM_FAULT_PANIC), repeated forever;
 *   - normal operation: 1 Hz heartbeat (500 ms on, 500 ms off);
 *   - while the K1 key is held: LED on continuously.
 *
 * Fault indication: <fault type> short blinks + long pause, forever
 * (1 HardFault, 2 MemManage, 3 BusFault, 4 UsageFault, 5 NMI, 6 panic).
 */
#include "app.h"

#include <stddef.h>

#include "bsp_board.h"
#include "platform.h"
#include "platform_selftest.h"

#define HEARTBEAT_HALF_PERIOD_MS 500u

/* Result of the boot self-test, kept for the debugger. */
volatile uint32_t app_selftest_result;

static void report_previous_fault(void)
{
    if (platform_fault_previous() == NULL) {
        return;
    }
    for (int i = 0; i < 10; i++) {
        bsp_led_on();
        bsp_delay_ms(50u);
        bsp_led_off();
        bsp_delay_ms(50u);
    }
    platform_fault_clear();
    bsp_delay_ms(500u);
}

void app_main(void)
{
    report_previous_fault();

    app_selftest_result = platform_selftest();
    if (app_selftest_result != 0u) {
        platform_panic_at(PLATFORM_PANIC_ASSERT, app_selftest_result);
    }

    uint32_t last_toggle = bsp_millis();
    bool heartbeat_on = false;

    for (;;) {
        const uint32_t now = bsp_millis();

        if ((now - last_toggle) >= HEARTBEAT_HALF_PERIOD_MS) {
            last_toggle += HEARTBEAT_HALF_PERIOD_MS;
            heartbeat_on = !heartbeat_on;
        }

        bsp_led_set(heartbeat_on || bsp_key_pressed());
    }
}
