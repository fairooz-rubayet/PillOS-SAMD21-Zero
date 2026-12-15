/*
 * PillOS board support - SAMD21G18A (Arduino Zero / XIAO SAMD21)
 *   - OSC8M internal 8 MHz -> GCLK0 (crystal-free by design)
 *   - PA17 LED (Arduino Zero LED_BUILTIN, active-high)
 *   - newlib syscall stubs (_sbrk etc.)
 */
#ifndef PILLOS_BOARD_H
#define PILLOS_BOARD_H

#include <stdint.h>

/* Core clock in Hz after board_init(): 8000000 (OSC8M direct). */
extern uint32_t SystemCoreClock;

/* Enable PM clock gates, OSC8M (8 MHz, always-on), GCLK0, and the
 * SERCOM0 core clock; configure the PA17 LED. */
void board_init(void);

/* PA17 LED helpers (Zero LED_BUILTIN, active-high). */
void board_led_on(void);
void board_led_off(void);
void board_led_toggle(void);
void board_led_write(int on);

/* Reboot via SCB AIRCR SYSRESETREQ (DSU reset on SAMD21). */
void board_reset(void);

#endif /* PILLOS_BOARD_H */
