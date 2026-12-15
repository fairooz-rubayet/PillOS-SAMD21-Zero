/*
 * PillOS bit-banged I2C (SAMD21) - PA08 = SCL, PA09 = SDA
 *
 * SAMD21 PORT pins are push-pull only (no open-drain mode), so
 * open-drain is emulated by direction switching: drive low = output
 * enabled with OUT=0; release = input direction with pull-up enabled
 * (the pull-up makes the line high). ACK is read back through IN.
 * Change pins here if your OLED is wired elsewhere.
 */
#include "i2c_bitbang.h"
#include "samd21_regs.h"

#define SCL_PIN 8u
#define SDA_PIN 9u

static void scl_low(void)
{
    PORT_OUTCLR = (1u << SCL_PIN);
    PORT_DIRSET = (1u << SCL_PIN);
}
static void scl_high(void) { PORT_DIRCLR = (1u << SCL_PIN); }
static void sda_low(void)
{
    PORT_OUTCLR = (1u << SDA_PIN);
    PORT_DIRSET = (1u << SDA_PIN);
}
static void sda_high(void) { PORT_DIRCLR = (1u << SDA_PIN); }

static void i2c_delay(void)
{
    volatile uint32_t n = 4u;
    while (n > 0u) {
        n--;
    }
}

void i2c_init(void)
{
    /* GPIO function (PMUXEN off), input buffer + pull-up on. */
    PORT_PINCFG(SCL_PIN) = PORT_PINCFG_INEN | PORT_PINCFG_PULLEN;
    PORT_PINCFG(SDA_PIN) = PORT_PINCFG_INEN | PORT_PINCFG_PULLEN;
    scl_high();
    sda_high();
    i2c_delay();
}

void i2c_start(void)
{
    sda_high();
    scl_high();
    i2c_delay();
    sda_low();
    i2c_delay();
    scl_low();
}

void i2c_stop(void)
{
    sda_low();
    scl_high();
    i2c_delay();
    sda_high();
    i2c_delay();
}

/* Clock out one byte MSB-first, then read the ACK bit. 1 = ACKed. */
int i2c_write_byte(uint8_t byte)
{
    for (int i = 7; i >= 0; i--) {
        if ((byte & (uint8_t)(1u << (uint32_t)i)) != 0u) {
            sda_high();
        } else {
            sda_low();
        }
        i2c_delay();
        scl_high();
        i2c_delay();
        scl_low();
    }
    sda_high();
    i2c_delay();
    scl_high();
    i2c_delay();
    int ack = ((PORT_IN & (1u << SDA_PIN)) == 0u) ? 1 : 0;
    scl_low();
    return ack;
}

int i2c_write(const uint8_t *data, uint32_t len)
{
    i2c_start();
    int ok = 1;
    for (uint32_t i = 0; i < len; i++) {
        if (!i2c_write_byte(data[i])) {
            ok = 0;
            break;
        }
    }
    i2c_stop();
    return ok;
}
