/* Host tests for CRC and frame parsing. cc -Iinclude tests/test_sht4x.c src/sht4x.c */
#include <stdio.h>

#include "sht4x.h"

static int failures;

#define CHECK(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
        failures++; \
    } \
} while (0)

static uint8_t last_cmd;
static uint32_t last_delay;

static int fake_write(void *ctx, uint8_t addr7, const uint8_t *buf, size_t len)
{
    (void)ctx; (void)addr7;
    if (len == 1)
        last_cmd = buf[0];
    return 0;
}

static int fake_read(void *ctx, uint8_t addr7, uint8_t *buf, size_t len)
{
    static const uint8_t f[6] = { 0x66, 0x66, 0x93, 0x66, 0x66, 0x93 };
    (void)ctx; (void)addr7;
    if (len != sizeof f)
        return -1;
    for (size_t i = 0; i < len; i++)
        buf[i] = f[i];
    return 0;
}

static void fake_delay(void *ctx, uint32_t ms)
{
    (void)ctx;
    last_delay = ms;
}

int main(void)
{
    uint8_t beef[2] = { 0xBE, 0xEF };
    uint8_t frame[6] = { 0x66, 0x66, 0x93, 0x66, 0x66, 0x93 };
    struct sht4x dev = {
        .addr7 = SHT4X_ADDR_DEFAULT,
        .write = fake_write,
        .read = fake_read,
        .delay = fake_delay,
    };
    int32_t t = 0;
    int32_t rh = 0;

    CHECK(sht4x_crc8(beef, 2) == 0x92);
    CHECK(sht4x_crc8_be16(0xBEEF) == 0x92);
    CHECK(sht4x_parse_measurement(frame, &t, &rh) == SHT4X_OK);
    CHECK(t == 25000);
    CHECK(rh == 44000);

    frame[2] ^= 0x01;
    CHECK(sht4x_parse_measurement(frame, &t, &rh) == SHT4X_ERR_CRC);

    t = 0;
    rh = 0;
    CHECK(sht4x_measure(&dev, SHT4X_PRECISION_HIGH, &t, &rh) == SHT4X_OK);
    CHECK(t == 25000 && rh == 44000);

    last_cmd = 0;
    last_delay = 0;
    CHECK(sht4x_measure_heater_long(&dev, SHT4X_HEATER_LONG_20MW, &t, &rh) == SHT4X_OK);
    CHECK(last_cmd == 0x8A);
    CHECK(last_delay == 1100u);

    if (failures)
        return 1;
    puts("all checks passed");
    return 0;
}
