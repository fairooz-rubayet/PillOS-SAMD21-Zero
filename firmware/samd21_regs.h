/*
 * PillOS - minimal SAMD21G18A register map (bare metal, no ASF/CMSIS)
 *
 * Offsets verified against the Microchip SAMD21 device headers
 * (component/pm.h, gclk.h, sysctrl.h, port.h, sercom.h):
 *   PM 0x40000400 · SYSCTRL 0x40000800 · GCLK 0x40000C00
 *   PORT 0x41004400 · SERCOM0 0x42000800 (IRQ9)
 * Cortex-M0+ SCB: priority word SHP0 at 0x18 (like other M0+ ports).
 */
#ifndef PILLOS_SAMD21_REGS_H
#define PILLOS_SAMD21_REGS_H

#include <stdint.h>

/* --- Cortex-M0+ core ------------------------------------------------------- */
#define SCB_BASE     0xE000ED00u
#define NVIC_BASE    0xE000E100u
#define SYSTICK_BASE 0xE000E010u

typedef struct {
    volatile uint32_t CPUID;
    volatile uint32_t ICSR;
    volatile uint32_t VTOR;
    volatile uint32_t AIRCR;
    volatile uint32_t SCR;
    volatile uint32_t CCR;
    volatile uint32_t SHP0;    /* 0x18: byte2=PendSV, byte3=SysTick prio */
    volatile uint32_t SHP1;    /* 0x1C */
} SCB_Type;
#define SCB ((SCB_Type *)SCB_BASE)
#define SCB_SHP_WORD (*(volatile uint32_t *)(SCB_BASE + 0x18u))

#define SCB_ICSR_PENDSVSET      (1u << 28)
#define SCB_AIRCR_VECTKEY       (0x05FAu << 16)
#define SCB_AIRCR_SYSRESETREQ   (1u << 2)

typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} SysTick_Type;
#define SYSTICK ((SysTick_Type *)SYSTICK_BASE)

#define SYSTICK_CTRL_ENABLE     (1u << 0)
#define SYSTICK_CTRL_TICKINT    (1u << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1u << 2)

#define NVIC_ISER(irq)      (*(volatile uint32_t *)(NVIC_BASE + 0x00u + ((uint32_t)(irq) / 32u) * 4u))
#define NVIC_IPR(irq)       (*(volatile uint8_t  *)(NVIC_BASE + 0x300u + (uint32_t)(irq)))

#define IRQ_SERCOM0 9

/* --- PM (power manager: APB clock masks) ------------------------------------- */
#define PM_BASE 0x40000400u
#define PM_APBAMASK (*(volatile uint32_t *)(PM_BASE + 0x18u))
#define PM_APBBMASK (*(volatile uint32_t *)(PM_BASE + 0x1Cu))
#define PM_APBCMASK (*(volatile uint32_t *)(PM_BASE + 0x20u))
#define PM_APBAMASK_SYSCTRL (1u << 2)
#define PM_APBAMASK_GCLK    (1u << 3)
#define PM_APBBMASK_PORT    (1u << 3)
#define PM_APBCMASK_SERCOM0 (1u << 2)

/* --- SYSCTRL (OSC8M) ------------------------------------------------------------ */
#define SYSCTRL_BASE 0x40000800u
#define SYSCTRL_PCLKSR (*(volatile uint8_t *)(SYSCTRL_BASE + 0x0Cu))
#define SYSCTRL_OSC8M  (*(volatile uint32_t *)(SYSCTRL_BASE + 0x20u))
#define SYSCTRL_PCLKSR_OSC8MRDY (1u << 3)
#define SYSCTRL_OSC8M_ENABLE    (1u << 1)
#define SYSCTRL_OSC8M_ONDEMAND  (1u << 7)
#define SYSCTRL_OSC8M_PRESC_8MHZ (0u << 8)

/* --- GCLK ------------------------------------------------------------------------- */
#define GCLK_BASE 0x40000C00u
#define GCLK_STATUS  (*(volatile uint8_t *)(GCLK_BASE + 0x01u))
#define GCLK_CLKCTRL (*(volatile uint16_t *)(GCLK_BASE + 0x02u))
#define GCLK_GENCTRL(id) (*(volatile uint32_t *)(GCLK_BASE + 0x04u + (uint32_t)(id) * 4u))
#define GCLK_STATUS_SYNCBUSY (1u << 7)
#define GCLK_CLKCTRL_ID_SERCOM0_CORE 20u
#define GCLK_CLKCTRL_CLKEN (1u << 14)
#define GCLK_GENCTRL_SRC_OSC8M (6u << 8)
#define GCLK_GENCTRL_GENEN (1u << 16)

/* --- PORT group A ------------------------------------------------------------------- */
#define PORT_BASE 0x41004400u
#define PORT_DIR    (*(volatile uint32_t *)(PORT_BASE + 0x00u))
#define PORT_DIRSET (*(volatile uint32_t *)(PORT_BASE + 0x08u))
#define PORT_DIRCLR (*(volatile uint32_t *)(PORT_BASE + 0x0Cu))
#define PORT_OUT    (*(volatile uint32_t *)(PORT_BASE + 0x10u))
#define PORT_OUTCLR (*(volatile uint32_t *)(PORT_BASE + 0x14u))
#define PORT_OUTSET (*(volatile uint32_t *)(PORT_BASE + 0x18u))
#define PORT_IN     (*(volatile uint32_t *)(PORT_BASE + 0x20u))
#define PORT_PMUX(pin)   (*(volatile uint8_t *)(PORT_BASE + 0x30u + (uint32_t)(pin) / 2u))
#define PORT_PINCFG(pin) (*(volatile uint8_t *)(PORT_BASE + 0x40u + (uint32_t)(pin)))
#define PORT_PINCFG_PMUXEN (1u << 0)
#define PORT_PINCFG_INEN   (1u << 1)
#define PORT_PINCFG_PULLEN (1u << 2)
#define PORT_MUX_C 2u   /* peripheral function C (SERCOM) */

/* --- SERCOM0 (USART) ------------------------------------------------------------------- */
#define SERCOM0_BASE 0x42000800u
#define SERCOM_CTRLA   (*(volatile uint32_t *)(SERCOM0_BASE + 0x00u))
#define SERCOM_CTRLB   (*(volatile uint32_t *)(SERCOM0_BASE + 0x04u))
#define SERCOM_BAUD    (*(volatile uint16_t *)(SERCOM0_BASE + 0x0Cu))
#define SERCOM_INTFLAG (*(volatile uint8_t *)(SERCOM0_BASE + 0x18u))
#define SERCOM_SYNCBUSY (*(volatile uint32_t *)(SERCOM0_BASE + 0x1Cu))
#define SERCOM_DATA    (*(volatile uint16_t *)(SERCOM0_BASE + 0x28u))
#define SERCOM_INTENSET (*(volatile uint8_t *)(SERCOM0_BASE + 0x16u))

#define SERCOM_CTRLA_SWRST       (1u << 0)
#define SERCOM_CTRLA_MODE_USART_INTCLK (1u << 2)
#define SERCOM_CTRLA_TXPO_PAD2   (0u << 16)   /* TX on PAD2 (PA10) */
#define SERCOM_CTRLA_RXPO_PAD3   (3u << 20)   /* RX on PAD3 (PA11) */
#define SERCOM_CTRLB_TXEN (1u << 16)
#define SERCOM_CTRLB_RXEN (1u << 17)
#define SERCOM_INTFLAG_DRE (1u << 0)
#define SERCOM_INTFLAG_RXC (1u << 2)
#define SERCOM_INTENSET_RXC (1u << 2)

#endif /* PILLOS_SAMD21_REGS_H */
