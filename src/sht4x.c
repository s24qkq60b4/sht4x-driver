/*
 * sht4x.c - Sensirion SHT4x driver core.
 *
 * Command bytes and timings follow SHT4x datasheet v4.0 sections 4 and 5.
 * No allocation, no static mutable state, no bus driver dependency.
 */
#include "sht4x.h"

#define CRCPOLY 0x31u
#define FRAME_LEN 6u

uint8_t sht4x_crc8(const uint8_t *data, size_t len)
{
    uint8_t crc = 0xFFu;
    size_t i;
    unsigned bit;

    for (i = 0; i < len; i++) {
        crc ^= data[i];
        for (bit = 0; bit < 8; bit++)
            crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ CRCPOLY)
                                : (uint8_t)(crc << 1);
    }
    return crc;
}

/* Datasheet section 4.2: max conversion time per repeatability. */
static uint32_t precision_delay_ms(enum sht4x_precision p)
{
    switch (p) {
    case SHT4X_PRECISION_LOW:
        return 3u;
    case SHT4X_PRECISION_MEDIUM:
        return 5u;
    case SHT4X_PRECISION_HIGH:
    default:
        return 9u;
    }
}

static int dev_ok(const struct sht4x *dev)
{
    return dev && dev->write && dev->read && dev->delay;
}

int sht4x_parse_measurement(const uint8_t frame[6], int32_t *milli_c, int32_t *milli_rh)
{
    uint16_t raw_t;
    uint16_t raw_rh;

    if (!frame || !milli_c || !milli_rh)
        return SHT4X_ERR_ARG;

    raw_t = (uint16_t)((frame[0] << 8) | frame[1]);
    raw_rh = (uint16_t)((frame[3] << 8) | frame[4]);

    if (sht4x_crc8(frame, 2) != frame[2] || sht4x_crc8(&frame[3], 2) != frame[5])
        return SHT4X_ERR_CRC;

    /* Datasheet section 4.6 linearisation, kept in integer arithmetic. */
    *milli_c = (int32_t)(((175000LL * raw_t) + (65535LL / 2)) / 65535LL) - 45000;
    *milli_rh = (int32_t)(((125000LL * raw_rh) + (65535LL / 2)) / 65535LL) - 6000;
    return SHT4X_OK;
}

static int measure_cmd(struct sht4x *dev, uint8_t cmd, uint32_t delay_ms,
                       int32_t *milli_c, int32_t *milli_rh)
{
    uint8_t frame[FRAME_LEN];

    if (!dev_ok(dev) || !milli_c || !milli_rh)
        return SHT4X_ERR_ARG;

    if (dev->write(dev->ctx, dev->addr7, &cmd, 1) != 0)
        return SHT4X_ERR_IO;
    dev->delay(dev->ctx, delay_ms);
    if (dev->read(dev->ctx, dev->addr7, frame, sizeof frame) != 0)
        return SHT4X_ERR_IO;

    return sht4x_parse_measurement(frame, milli_c, milli_rh);
}

int sht4x_measure(struct sht4x *dev, enum sht4x_precision precision,
                  int32_t *milli_c, int32_t *milli_rh)
{
    return measure_cmd(dev, (uint8_t)precision, precision_delay_ms(precision),
                       milli_c, milli_rh);
}

int sht4x_measure_heater(struct sht4x *dev, enum sht4x_heater heater,
                         int32_t *milli_c, int32_t *milli_rh)
{
    /* Section 5: all 0.1 s heater pulses need 0.1 s plus conversion time. */
    return measure_cmd(dev, (uint8_t)heater, 110u, milli_c, milli_rh);
}

int sht4x_measure_heater_long(struct sht4x *dev, enum sht4x_heater_long heater,
                              int32_t *milli_c, int32_t *milli_rh)
{
    /* Section 5: 1 s pulse plus 0.1 s for the conversion that follows it. */
    return measure_cmd(dev, (uint8_t)heater, 1100u, milli_c, milli_rh);
}

int sht4x_soft_reset(struct sht4x *dev)
{
    const uint8_t cmd = 0x94u;

    if (!dev_ok(dev))
        return SHT4X_ERR_ARG;
    if (dev->write(dev->ctx, dev->addr7, &cmd, 1) != 0)
        return SHT4X_ERR_IO;
    dev->delay(dev->ctx, 1u);
    return SHT4X_OK;
}

int sht4x_read_serial(struct sht4x *dev, uint32_t *serial)
{
    const uint8_t cmd = 0x89u;
    uint8_t frame[FRAME_LEN];
    uint32_t value = 0;
    size_t i;

    if (!dev_ok(dev) || !serial)
        return SHT4X_ERR_ARG;

    if (dev->write(dev->ctx, dev->addr7, &cmd, 1) != 0)
        return SHT4X_ERR_IO;
    dev->delay(dev->ctx, 1u);
    if (dev->read(dev->ctx, dev->addr7, frame, sizeof frame) != 0)
        return SHT4X_ERR_IO;

    for (i = 0; i < sizeof frame; i++) {
        if (i == 2u || i == 5u) {
            if (sht4x_crc8(&frame[i - 2u], 2) != frame[i])
                return SHT4X_ERR_CRC;
        } else {
            value = (value << 8) | frame[i];
        }
    }
    *serial = value;
    return SHT4X_OK;
}
