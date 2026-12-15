/*
 * PillOS SERCOM0 USART driver (SAMD21) - PA10 = TX (PAD2), PA11 = RX (PAD3)
 * (Arduino Zero D1/D0 Serial1 pins; same pair on most SAMD21 boards.)
 *
 * TX: polling on INTFLAG.DRE. RX: interrupt + ring buffer.
 * Baud: arithmetic mode from the 8 MHz SERCOM core clock:
 *   BAUD = 65536 * (1 - 16*baud/fSERCOM)
 * All register writes are followed by SYNCBUSY polls (bounded).
 */
#include "uart.h"
#include "board.h"
#include "config.h"
#include "ringbuf.h"
#include "samd21_regs.h"

static ringbuf_t rx_ring;
static uint8_t rx_storage[CONFIG_UART_RX_BUF_SIZE];

static void sercom_wait_sync(void)
{
    uint32_t n = 100000u;
    while ((SERCOM_SYNCBUSY & 0xFu) != 0u && n > 0u) {
        n--;
    }
}

static void nvic_enable_irq(uint32_t irq)
{
    /* SAMD21 NVIC has 2 priority bits implemented (IRPR bits 7:6).
     * Priority 1 of 4: still above SysTick/PendSV (lowest). */
    NVIC_IPR(irq) = (uint8_t)(1u << 6);
    NVIC_ISER(irq) |= (1u << (irq % 32u));
}

void uart_init(uint32_t baud)
{
    ringbuf_init(&rx_ring, rx_storage, CONFIG_UART_RX_BUF_SIZE);

    /* PA10/PA11 -> SERCOM0 (function C = 2), PMUX5 nibbles, input on. */
    PORT_PMUX(10) = (uint8_t)((PORT_PMUX(10) & 0xF0u) |
                              (PORT_MUX_C & 0xFu));
    PORT_PMUX(11) = (uint8_t)((PORT_PMUX(11) & 0x0Fu) |
                              ((PORT_MUX_C & 0xFu) << 4));
    PORT_PINCFG(10) = PORT_PINCFG_PMUXEN | PORT_PINCFG_INEN;
    PORT_PINCFG(11) = PORT_PINCFG_PMUXEN | PORT_PINCFG_INEN |
                      PORT_PINCFG_PULLEN;

    /* SERCOM software reset, then configure. */
    SERCOM_CTRLA = SERCOM_CTRLA_SWRST;
    sercom_wait_sync();

    SERCOM_CTRLA = SERCOM_CTRLA_MODE_USART_INTCLK |
                   SERCOM_CTRLA_TXPO_PAD2 | SERCOM_CTRLA_RXPO_PAD3;
    sercom_wait_sync();

    /* Arithmetic baud from the 8 MHz SERCOM core clock (GCLK0). */
    uint32_t f = SystemCoreClock;
    uint32_t sub = (uint32_t)(((uint64_t)65536u * 16u * baud + f / 2u) / f);
    SERCOM_BAUD = (uint16_t)(65536u - sub);
    sercom_wait_sync();

    SERCOM_CTRLB = SERCOM_CTRLB_TXEN | SERCOM_CTRLB_RXEN; /* 8-bit, no parity */
    sercom_wait_sync();

    SERCOM_INTENSET |= SERCOM_INTENSET_RXC;
    nvic_enable_irq(IRQ_SERCOM0);
}

void SERCOM0_Handler(void)
{
    if ((SERCOM_INTFLAG & SERCOM_INTFLAG_RXC) != 0u) {
        uint8_t byte = (uint8_t)(SERCOM_DATA & 0xFFu); /* clears RXC */
        (void)ringbuf_push(&rx_ring, byte); /* drop on overrun, by design */
    }
}

void uart_putc(char c)
{
    while ((SERCOM_INTFLAG & SERCOM_INTFLAG_DRE) == 0u) {
        /* spin until the data register is empty */
    }
    SERCOM_DATA = (uint16_t)(uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s++);
    }
}

int uart_getc_nowait(void)
{
    return ringbuf_pop(&rx_ring);
}

int uart_getc_blocking(void)
{
    int c;
    while ((c = uart_getc_nowait()) < 0) {
        /* spin */
    }
    return c;
}

uint32_t uart_rx_pending(void)
{
    return ringbuf_count(&rx_ring);
}

/* newlib write(): UART console. Expands \n to \r\n for terminals. */
int _write(int fd, const char *buf, int len)
{
    (void)fd;
    for (int i = 0; i < len; i++) {
        if (buf[i] == '\n') {
            uart_putc('\r');
        }
        uart_putc(buf[i]);
    }
    return len;
}
