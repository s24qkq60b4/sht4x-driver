# Heater pulses and duty cycle

The SHT4x has an on-die heater (datasheet section 5). It is useful for two
things: burning off condensation after a cold start, and pulling the sensor
out of a creep state after long exposure to high humidity. It is not a
accuracy trick, because the heater warms the die and dilutes the air sample.

Two pulse families exist:

| Family | Commands | Duration | Current |
| --- | --- | --- | --- |
| Short | `0x39` / `0x32` / `0x89` | 0.1 s | 200 / 110 / 20 mW |
| Long | `0x3A` / `0x33` / `0x8A` | 1 s | 20 / 11 / 2 mW |

The long family spreads the same energy over a longer window, which warms the
package more evenly and is the better choice for dew recovery. It costs
1.1 s of blocked time.

## Duty cycle

Sensirion rates the heater for at most 10 percent duty cycle at 200 mW. That
is roughly one short 200 mW pulse per second, or one long 200 mW pulse every
ten seconds. Above that the humidity reading drifts low and recovers slowly.

The 20 mW variants are safe at much higher rates; one pulse every two seconds
stays well inside the envelope and is what the outdoor node in
`examples/` uses.

## Usage

```c
int32_t milli_c, milli_rh;

/* Dew recovery after a cold boot. */
sht4x_measure_heater_long(&dev, SHT4X_HEATER_LONG_200MW, &milli_c, &milli_rh);
```

If the part is on a lithium cell, budget the pulse into the sleep schedule
instead of running it from an interrupt. A 200 mW pulse at 3.6 V is about
55 mA; check the cell's pulse rating before enabling it.
