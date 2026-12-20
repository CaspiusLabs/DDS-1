/*
 * DDS-1 application layer.
 *
 * Currently a bring-up application: it reports the boot state on the
 * on-board LED. The synthesis engine, audio, display, controls and MIDI
 * are integrated here in later PRs, on top of the BSP and platform layers.
 */
#ifndef APP_H
#define APP_H

/* Application entry point, called from main() after platform_init() and
 * bsp_init(). Never returns. */
__attribute__((noreturn)) void app_main(void);

#endif /* APP_H */
