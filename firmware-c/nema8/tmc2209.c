#include "ch32fun.h"
#include "tmc2209.h"

#define UART_PIN PA3
#define BIT_US 52  // Approximately 19200 baud, 8N1.
#define REG_GCONF 0x00
#define REG_GSTAT 0x01
#define REG_IFCNT 0x02
#define REG_IOIN 0x06
#define REG_IHOLD_IRUN 0x10
#define REG_MSCNT 0x6a
#define REG_CHOPCONF 0x6c
#define REG_DRV_STATUS 0x6f

#define GCONF_ANALOG_VREF (1u << 0)
#define GCONF_SPREADCYCLE (1u << 2)
#define GCONF_PDN_DISABLE (1u << 6)

static uint8_t crc8(const uint8_t *data, unsigned length)
{
    uint8_t crc = 0;
    while (length--) {
        uint8_t byte = *data++;
        for (unsigned bit = 0; bit < 8; ++bit) {
            unsigned feedback = (crc >> 7) ^ (byte & 1);
            crc <<= 1;
            if (feedback)
                crc ^= 0x07;
            byte >>= 1;
        }
    }
    return crc;
}

static void transmit(uint8_t *frame, unsigned length)
{
    frame[length - 1] = crc8(frame, length - 1);
    funDigitalWrite(UART_PIN, 1);
    funPinMode(UART_PIN, GPIO_CFGLR_OUT_10Mhz_PP);
    Delay_Us(12 * BIT_US);
    for (unsigned i = 0; i < length; ++i) {
        funDigitalWrite(UART_PIN, 0);
        Delay_Us(BIT_US);
        for (unsigned bit = 0; bit < 8; ++bit) {
            funDigitalWrite(UART_PIN, (frame[i] >> bit) & 1);
            Delay_Us(BIT_US);
        }
        funDigitalWrite(UART_PIN, 1);
        Delay_Us(BIT_US);
    }
    funPinMode(UART_PIN, GPIO_CFGLR_IN_PUPD); // latch high selects pull-up
}

static int read_register(uint8_t reg, uint32_t *value)
{
    uint8_t request[] = {0x05, 0, reg, 0};
    uint8_t response[8] = {0};
    transmit(request, sizeof(request));
    for (unsigned i = 0; i < sizeof(response); ++i) {
        uint32_t start = SysTick->CNT;
        while (funDigitalRead(UART_PIN)) {
            if ((uint32_t)(SysTick->CNT - start) > Ticks_from_Us(1500))
                return 0;
        }
        Delay_Us(BIT_US + BIT_US / 2);
        for (unsigned bit = 0; bit < 8; ++bit) {
            if (funDigitalRead(UART_PIN))
                response[i] |= 1u << bit;
            Delay_Us(BIT_US);
        }
        if (!funDigitalRead(UART_PIN))
            return 0;
    }
    if (response[0] != 0x05 || response[1] != 0xff ||
        response[2] != reg || response[7] != crc8(response, 7))
        return 0;

    *value = ((uint32_t)response[3] << 24) | ((uint32_t)response[4] << 16) |
             ((uint32_t)response[5] << 8) | response[6];
    return 1;
}

static void write_register(uint8_t reg, uint32_t value)
{
    uint8_t frame[] = {0x05, 0, 0x80 | reg, value >> 24, value >> 16, value >> 8, value, 0};
    transmit(frame, sizeof(frame));
}

int tmc2209_online(void)
{
    uint32_t counter;
    return read_register(REG_IFCNT, &counter);
}

int tmc2209_read_inputs(uint32_t *inputs)
{
    return read_register(REG_IOIN, inputs);
}

int tmc2209_read_drive(uint32_t *drive)
{
    return read_register(REG_DRV_STATUS, drive);
}

int tmc2209_status(struct tmc2209_status *s)
{
    return read_register(REG_GCONF, &s->gconf) && read_register(REG_GSTAT, &s->gstat) &&
           read_register(REG_IFCNT, &s->ifcnt) && tmc2209_read_inputs(&s->ioin) &&
           read_register(REG_MSCNT, &s->mscnt) && read_register(REG_CHOPCONF, &s->chopconf) &&
           tmc2209_read_drive(&s->drv_status);
}

int tmc2209_prepare_jog(void)
{
    // SPREAD, MS1 and MS2 are grounded. Select current-mode operation for
    // short jogs without StealthChop's standstill tuning interval. Keep the
    // external sense resistors, analog ceiling and 1/8-step pin selection.
    const uint32_t config = GCONF_ANALOG_VREF | GCONF_SPREADCYCLE | GCONF_PDN_DISABLE;
    uint32_t before, after, actual;
    if (!read_register(REG_IFCNT, &before)) return 0;
    write_register(REG_GCONF, config);
    write_register(REG_IHOLD_IRUN, (1u << 16) | (9u << 8) | 2u);
    return read_register(REG_IFCNT, &after) && after == (uint8_t)(before + 2) &&
           read_register(REG_GCONF, &actual) && (actual & 0x3ff) == config;
}
