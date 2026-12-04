/*
 * read_environment.c - host-runnable example with a mock I2C backend.
 *
 * Replace mock_write/mock_read with the platform bus calls; the driver
 * itself is bus agnostic. Build: cc -Iinclude examples/read_environment.c
 * src/sht4x.c -o read_environment
 */
#include <stdio.h>
#include <string.h>

#include "sht4x.h"

/* Frame for 25.000 C / 44.000 %RH, CRCs included (datasheet section 4.4). */
static const uint8_t frame[6] = { 0x66, 0x66, 0x93, 0x66, 0x66, 0x93 };
static int pending_cmd = -1;

static int mock_write(void *ctx, uint8_t addr7, const uint8_t *buf, size_t len)
{
    (void)ctx;
    (void)addr7;
    if (len != 1)
        return -1;
    pending_cmd = buf[0];
    return 0;
}

static int mock_read(void *ctx, uint8_t addr7, uint8_t *buf, size_t len)
{
    (void)ctx;
    (void)addr7;
    if (pending_cmd < 0 || len != sizeof frame)
        return -1;
    memcpy(buf, frame, sizeof frame);
    pending_cmd = -1;
    return 0;
}

static void mock_delay(void *ctx, uint32_t ms)
{
    (void)ctx;
    printf("  wait %u ms\n", (unsigned)ms);
}

int main(void)
{
    struct sht4x dev = {
        .addr7 = SHT4X_ADDR_DEFAULT,
        .write = mock_write,
        .read = mock_read,
        .delay = mock_delay,
        .ctx = NULL,
    };
    int32_t t;
    int32_t rh;
    int rc = sht4x_measure(&dev, SHT4X_PRECISION_HIGH, &t, &rh);

    if (rc != SHT4X_OK) {
        fprintf(stderr, "measurement failed: %d\n", rc);
        return 1;
    }
    printf("temperature %ld.%03ld C, humidity %ld.%03ld %%RH\n",
           (long)(t / 1000), (long)(t % 1000), (long)(rh / 1000), (long)(rh % 1000));
    return 0;
}
