/*
 * PillOS startup for SAMD21G18A (Arduino Zero / XIAO SAMD21)
 *
 * Bare-metal image linked at flash 0x0 (no bootloader). Boards that
 * keep their factory SAM-BA/UF2 bootloader (first 8 KiB) should either
 * be flashed over SWD after a chip erase, or relink with
 * FLASH ORIGIN = 0x2000 in samd21.ld - see README.
 */
#include <stdint.h>
#include "samd21_regs.h"

extern uint32_t _sidata[];
extern uint32_t _sdata[];
extern uint32_t _edata[];
extern uint32_t _sbss[];
extern uint32_t _ebss[];
extern uint32_t _estack[];

int main(void);

void Reset_Handler(void)
{
    SCB->VTOR = 0x00000000u; /* vector table at flash base (link at 0x0) */

    uint32_t *src = _sidata;
    uint32_t *dst = _sdata;
    while (dst < _edata) {
        *dst++ = *src++;
    }

    dst = _sbss;
    while (dst < _ebss) {
        *dst++ = 0u;
    }

    main();

    for (;;) {
        /* main() is not supposed to return (scheduler runs forever). */
    }
}

static void fault_puts(const char *s)
{
    /* Best effort: only works once SERCOM0 has been initialised. */
    while (*s != '\0') {
        uint32_t spin = 100000u;
        while ((SERCOM_INTFLAG & SERCOM_INTFLAG_DRE) == 0u && spin > 0u) {
            spin--;
        }
        SERCOM_DATA = (uint16_t)(uint8_t)*s;
        s++;
    }
}

void Default_Handler(void)
{
    fault_puts("\r\n!! PillOS fault (unhandled interrupt) - rebooting\r\n");
    for (volatile uint32_t i = 0; i < 200000u; i++) {
        __asm volatile("");
    }
    SCB->AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;
    for (;;) {
        __asm volatile("wfi");
    }
}

/* Handlers provided by other modules. */
extern void PendSV_Handler(void);
extern void SysTick_Handler(void);
extern void SERCOM0_Handler(void);

#define WEAK_HANDLER(name) \
    __attribute__((weak, alias("Default_Handler"))) void name(void)

WEAK_HANDLER(NMI_Handler);
WEAK_HANDLER(HardFault_Handler);
WEAK_HANDLER(SVC_Handler);
WEAK_HANDLER(DebugMon_Handler);

/* Vector table: core 16 + SAMD21G18A IRQ0..27 (SERCOM0 = IRQ9). */
__attribute__((section(".isr_vector"), used))
const void *vector_table[] = {
    &_estack,                          /* 0  initial MSP */
    (const void *)Reset_Handler,       /* 1  Reset */
    (const void *)NMI_Handler,         /* 2  NMI */
    (const void *)HardFault_Handler,   /* 3  HardFault */
    0, 0, 0, 0, 0, 0, 0,               /* 4-10 (M0+ minimal core map) */
    (const void *)SVC_Handler,         /* 11 SVCall */
    (const void *)DebugMon_Handler,    /* 12 DebugMon */
    0,                                 /* 13 reserved */
    (const void *)PendSV_Handler,      /* 14 PendSV */
    (const void *)SysTick_Handler,     /* 15 SysTick */
    /* IRQ0..8 unused */
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    /* IRQ9 SERCOM0 -> uart.c */
    (const void *)SERCOM0_Handler,
    /* IRQ10..27 unused */
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler, (const void *)Default_Handler,
    (const void *)Default_Handler,
};
