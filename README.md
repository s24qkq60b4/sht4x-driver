# sht4x-driver

Small, allocation-free C driver for the Sensirion SHT4x temperature and
humidity sensor family (SHT40/SHT41/SHT45) on I2C.

The large vendor integrations pull in an RTOS or a HAL. This one is a plain
struct plus callbacks: 6-byte frames, CRC-8 on both words, integer
linearisation in milli-units, and no static state. It fits a Cortex-M0 with
room to spare and stays testable on a workstation.

## Install

Copy `include/sht4x.h` and `src/sht4x.c` into your tree, or add the repo as a
submodule and compile `src/sht4x.c`:

```
cc -Iinclude -O2 -Wall -Wextra -c src/sht4x.c -o sht4x.o
```

There is no build system to adopt and no dependency beyond libc headers.

## Usage

Wire the three callbacks to your bus layer. They must return 0 on success and
a negative value on error.

```c
static struct sht4x dev = {
    .addr7 = SHT4X_ADDR_DEFAULT,
    .write = i2c_write,
    .read  = i2c_read,
    .delay = board_delay_ms,
    .ctx   = &bus,
};

int32_t milli_c, milli_rh;
int rc = sht4x_measure(&dev, SHT4X_PRECISION_HIGH, &milli_c, &milli_rh);
if (rc == SHT4X_ERR_CRC)
        /* frame corrupted, retry once */;
```

`SHT4X_ERR_CRC` is worth handling explicitly: a missed CRC means the bus
timing is wrong, not that the sensor is broken. `sht4x_soft_reset()` recovers
a sensor stuck after an aborted transfer.

Build and run the example, which uses a mock bus:

```
cc -Iinclude examples/read_environment.c src/sht4x.c -o read_environment
./read_environment
cc -Iinclude tests/test_sht4x.c src/sht4x.c -o test_sht4x && ./test_sht4x
```

## Layout

```
include/sht4x.h          public API, enums, callbacks
src/sht4x.c              CRC, parsing, measurement, reset, serial
examples/read_environment.c  mock backend, prints one reading
tests/test_sht4x.c       CRC vectors from datasheet 4.4, parse and error paths
```

## Hardware notes

SHT4x comes in a 4-pin DFN: 1 VDD, 2 SCL, 3 VSS, 4 SDA. VDD is 1.08-3.6 V;
pull SDA and SCL to VDD through 4.7k. Address is 0x44 unless the part is
ordered as 0x45; the driver exposes both constants.

Power, from datasheet 4.2 and section 5: a high-precision conversion averages
about 1.2 mA for 8.3 ms, roughly 10 uC per sample, so 1 Hz sampling costs
about 10 uA average. A 200 mW heater pulse draws around 60 mA at 3.3 V and
must not run above a 10 percent duty cycle or the humidity reading drifts.

## Errata

- Only the 0.1 s heater variants (0x39/0x32/0x89) are exposed. The 1 s
  reduced-power commands are identical to write and can be added without an
  API break, but they need the caller to own a longer delay.
- `sht4x_read_serial()` returns the 32-bit serial without a vendor prefix;
  the SHT4x datasheet 4.5 format has no checksum over the full word.
- Measurement is single-shot only. Periodic mode (0x21/0x22) needs a
  dedicated read pattern and is deliberately out of scope.

## License

MIT, see `LICENSE`.
