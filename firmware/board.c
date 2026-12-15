/*
 * PillOS board support + newlib glue (SAMD21G18A)
 *
 * Clocking policy: stay on the internal OSC8M at 8 MHz (GCLK0 -> CPU,
 * APBx (reset dividers are DIV1), SERCOM0 core). This needs no crystal
 * on any SAMD21 board variant, so the OS boots identically everywhere.
 * 48 MHz via DFLL48M + XOSC32K is the well-known upgrade path: see the
 * README "Clocks" note. All waits here are bounded.
 */
#include "board.h"
#include "samd21_regs.h"

#include <stddef.h>
#include <sys/stat.h>
#include <errno.h>

uint32_t SystemCoreClock = 8000000u;

#define LED_PIN 17u /* PA17 = Arduino Zero LED_BUILTIN */

static void gclk_wait_sync(void)
{
    uint32_t n = 100000u;
    while ((GCLK_STATUS & GCLK_STATUS_SYNCBUSY) != 0u && n > 0u) {
        n--;
    }
}

void board_led_write(int on)
{
    if (on) {
        PORT_OUTSET = (1u << LED_PIN);
    } else {
        PORT_OUTCLR = (1u << LED_PIN);
    }
}

void board_led_on(void)  { board_led_write(1); }
void board_led_off(void) { board_led_write(0); }
void board_led_toggle(void)
{
    PORT_OUT ^= (1u << LED_PIN);
}

void board_reset(void)
{
    SCB->AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    for (;;) { /* never reached in practice */ }
}

void board_init(void)
{
    /* PM clock gates for everything we touch. */
    PM_APBAMASK |= PM_APBAMASK_SYSCTRL | PM_APBAMASK_GCLK;
    PM_APBBMASK |= PM_APBBMASK_PORT;
    PM_APBCMASK |= PM_APBCMASK_SERCOM0;

    /* OSC8M: enable, 8 MHz prescaler, always-on (ONDEMAND=0).
     * Preserve factory CALIB/FRANGE bits via read-modify-write. */
    SYSCTRL_OSC8M = (SYSCTRL_OSC8M &
                     ~(SYSCTRL_OSC8M_ENABLE | SYSCTRL_OSC8M_PRESC_8MHZ |
                       (3u << 8) | SYSCTRL_OSC8M_ONDEMAND)) |
                    SYSCTRL_OSC8M_ENABLE | SYSCTRL_OSC8M_PRESC_8MHZ;
    uint32_t n = 100000u;
    while ((SYSCTRL_PCLKSR & SYSCTRL_PCLKSR_OSC8MRDY) == 0u && n > 0u) {
        n--;
    }

    /* GCLK0 <- OSC8M, enabled. */
    GCLK_GENCTRL(0) = GCLK_GENCTRL_SRC_OSC8M | GCLK_GENCTRL_GENEN;
    gclk_wait_sync();

    /* SERCOM0 core clock <- GCLK0, enabled (ID 20 = SERCOM0_CORE). */
    GCLK_CLKCTRL = (uint16_t)(GCLK_CLKCTRL_ID_SERCOM0_CORE |
                              GCLK_CLKCTRL_CLKEN);
    gclk_wait_sync();

    SystemCoreClock = 8000000u;

    /* LED PA17: GPIO output (PMUXEN off), initially off. */
    PORT_PINCFG(LED_PIN) = 0;
    PORT_OUTCLR = (1u << LED_PIN);
    PORT_DIRSET = (1u << LED_PIN);
}

/* ------------------------------------------------------------------ */
/* Minimal newlib syscall stubs (printf over UART; _write in uart.c)  */
/* ------------------------------------------------------------------ */

extern char _ebss[];
extern char _estack[];

static char *heap_ptr;

void *_sbrk(int incr)
{
    if (heap_ptr == NULL) {
        heap_ptr = _ebss;
    }
    char *prev = heap_ptr;
    /* Keep at least 1 KiB of RAM free below the initial stack top. */
    uintptr_t limit = (uintptr_t)_estack - 1024u;
    if ((uintptr_t)(heap_ptr + incr) > limit) {
        return (void *)-1;
    }
    heap_ptr += incr;
    return prev;
}

int _close(int fd)               { (void)fd; return -1; }
int _fstat(int fd, struct stat *st)
{
    (void)fd;
    if (st == NULL) { errno = EINVAL; return -1; }
    st->st_mode = S_IFCHR;
    return 0;
}
int _isatty(int fd)              { (void)fd; return 1; }
int _lseek(int fd, int off, int whence)
{
    (void)fd; (void)off; (void)whence; return 0;
}
int _read(int fd, char *buf, int len)
{
    (void)fd; (void)buf; (void)len; errno = EIO; return -1;
}
int _kill(int pid, int sig)      { (void)pid; (void)sig; errno = EINVAL; return -1; }
int _getpid(void)                { return 1; }
void _exit(int status)           { (void)status; for (;;) { __asm volatile("wfi"); } }
