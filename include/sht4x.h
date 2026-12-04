/*
 * sht4x.h - Sensirion SHT4x temperature and humidity sensor driver.
 *
 * References: SHT4x datasheet v4.0, section 4 (I2C interface, CRC) and
 * section 5 (command table). The driver owns no bus state: the caller
 * supplies write/read/delay callbacks, so it drops into bare metal,
 * RTOS and host test builds unchanged.
 */
#ifndef SHT4X_H
#define SHT4X_H

#include <stddef.h>
#include <stdint.h>

#define SHT4X_ADDR_DEFAULT 0x44u
#define SHT4X_ADDR_ALT     0x45u

enum sht4x_status {
    SHT4X_OK = 0,
    SHT4X_ERR_ARG = -1,
    SHT4X_ERR_IO = -2,
    SHT4X_ERR_CRC = -3,
};

/* Datasheet section 5, measurement commands. Durations are section 4.2. */
enum sht4x_precision {
    SHT4X_PRECISION_LOW = 0xE0,
    SHT4X_PRECISION_MEDIUM = 0xF6,
    SHT4X_PRECISION_HIGH = 0xFD,
};

/* Section 5, heater commands: 200 mW, 110 mW and 20 mW for 0.1 s. */
enum sht4x_heater {
    SHT4X_HEATER_200MW = 0x39,
    SHT4X_HEATER_110MW = 0x32,
    SHT4X_HEATER_20MW = 0x89,
};

/* Section 5, 1 s heater pulses at one tenth of the current. */
enum sht4x_heater_long {
    SHT4X_HEATER_LONG_200MW = 0x3A,
    SHT4X_HEATER_LONG_110MW = 0x33,
    SHT4X_HEATER_LONG_20MW = 0x8A,
};

/* Every callback returns 0 on success and a negative value on bus error. */
typedef int (*sht4x_write_fn)(void *ctx, uint8_t addr7, const uint8_t *buf, size_t len);
typedef int (*sht4x_read_fn)(void *ctx, uint8_t addr7, uint8_t *buf, size_t len);
typedef void (*sht4x_delay_fn)(void *ctx, uint32_t ms);

struct sht4x {
    uint8_t addr7;
    sht4x_write_fn write;
    sht4x_read_fn read;
    sht4x_delay_fn delay;
    void *ctx;
};

/*
 * Parse an incoming 6-byte frame: temperature and humidity, each a
 * big-endian word followed by its CRC-8 (poly 0x31, init 0xFF).
 * Outputs are milli-degrees Celsius and milli-percent RH.
 */
int sht4x_parse_measurement(const uint8_t frame[6], int32_t *milli_c, int32_t *milli_rh);

/* Single-shot measurement. Blocks for 3, 5 or 9 ms per precision. */
int sht4x_measure(struct sht4x *dev, enum sht4x_precision precision,
                  int32_t *milli_c, int32_t *milli_rh);

/* Heated measurement; useful against condensation and drift (section 5.1). */
int sht4x_measure_heater(struct sht4x *dev, enum sht4x_heater heater,
                         int32_t *milli_c, int32_t *milli_rh);

/*
 * Long heater pulse. Blocks 1.1 s; dilution of the air sample is larger,
 * so keep the duty cycle low (see docs/heater-pulses.md).
 */
int sht4x_measure_heater_long(struct sht4x *dev, enum sht4x_heater_long heater,
                              int32_t *milli_c, int32_t *milli_rh);

/* Section 5, soft reset takes 1 ms and returns the sensor to idle. */
int sht4x_soft_reset(struct sht4x *dev);

/* Section 4.5, 32-bit serial number, e.g. for calibration tracking. */
int sht4x_read_serial(struct sht4x *dev, uint32_t *serial);

uint8_t sht4x_crc8(const uint8_t *data, size_t len);

static inline uint8_t sht4x_crc8_be16(uint16_t word)
{
    uint8_t b[2] = { (uint8_t)(word >> 8), (uint8_t)word };

    return sht4x_crc8(b, sizeof b);
}

#endif /* SHT4X_H */
