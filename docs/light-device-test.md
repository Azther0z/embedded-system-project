# Sensor wiring and local ADC diagnostics

The current STM32 firmware reads light on **A0/PA0** and the temperature module on **A1/PA1**. Mode 2 forwards filtered values to the cloud and uses them for the alarm. Mode 1 provides isolated local diagnostics. Neither mode converts the readings to °C or lux.

## Connect the sensors

Disconnect both USB supplies before changing wires. The photographed modules resemble KY-018 and KY-013 layouts with `S`, a middle supply pin, and `−`; verify the actual module markings before applying power.

| Connection | Light module | Temperature module |
| --- | --- | --- |
| Signal | S → A0 / PA0 | S → A1 / PA1 |
| Supply | Supply → STM32 3V3 | Supply → STM32 3V3 |
| Ground | Minus → STM32 GND | Minus → STM32 GND |

Use continuous breadboard rail sections and separate electrical rows for each module pin. Some power rails are split in the middle. Keep analog inputs within 0–3.3 V; do not supply these modules from 5 V for this setup.

Reference layouts: [KY-018](https://sensorkit.joy-it.net/en/sensors/ky-018) and [KY-013](https://sensorkit.joy-it.net/en/sensors/ky-013). A reference layout does not identify every unmarked replacement module.

## Select and view diagnostics

For local isolation, select `ROOM_GUARD_DEVICE_TEST=1` in `project/Core/Src/main.c`, rebuild, and flash using the [STM32 guide](stm32-bringup.md). This mode sends no bridge frames; NETPIE will become stale. Restore `2`, rebuild, and flash afterward to resume the current full pipeline.

Mode 2 already prints the same local diagnostics, so changing modes is unnecessary just to inspect readings. On the original Linux setup:

```sh
python3 tools/uart_monitor.py
```

The viewer uses ST-LINK serial at 115200 baud. On other hosts, select the corresponding serial port in a terminal application. Close competing serial readers first. Example output, not a measurement:

```text
LIGHT_RAW=1234,TEMP_RAW=2100,LIGHT_EMA10=1200,TEMP_EMA10=2080,LIGHT_MV_EST=994,TEMP_MV_EST=1692,VREF_RAW=1500,MS=5000
```

| Field | Meaning |
| --- | --- |
| `LIGHT_RAW`, `TEMP_RAW` | Original 12-bit ADC readings, 0–4095 |
| `LIGHT_EMA10`, `TEMP_EMA10` | Rounded EMA counts; alpha = 2/11, seeded by the first sample |
| `LIGHT_MV_EST`, `TEMP_MV_EST` | Original counts scaled to millivolts using nominal 3.3 V |
| `VREF_RAW` | Internal reference ADC reading; not used to correct the displayed voltage |
| `MS` | STM32 uptime in milliseconds |

Samples target 100 ms intervals. Channel conversion timeouts are bounded at 10 ms. A failed light, temperature, or reference acquisition prints `SENSOR_ADC_ERROR` and does not update either filter. During a failure, mode 2 suppresses valid telemetry and retains the previous sensor alarm; a timed buzzer pulse can still expire. Successful ADC conversion alone cannot identify a disconnected sensor.

## Physical response checks

1. Inspect wiring and record the firmware mode before powering up.
2. Record an uncovered baseline, then cover and uncover the light disc repeatedly without moving wires. Compare the original and filtered values; filtering will delay changes.
3. Gently warm the thermistor bead and record whether the change repeats. Avoid flame or hot tools. Do not label a raw count as a temperature.
4. Record actual ranges, timestamps, and actions. A changing floating input is not evidence of sensor operation.
5. For temperature accuracy claims, add a reference thermometer, a justified conversion model, and measured calibration results.

Earlier reference tests reportedly drove both ADC inputs near 4095 from 3.3 V. Later operator observations reported that covering the light module and heating the temperature module raised their counts after wiring corrections. These are response observations; calibration and precise physical accuracy remain unverified. Earlier near-zero and full-scale problems are preserved in the [historical progress note](progress-2026-11-18.md).

## Alarm and buzzer

In mode 2 either filtered input reaching the respective applied threshold activates D7 and LD2. Both must fall below their own limits to clear. Both defaults are 500 counts; see [cloud controls](cloud-control.md) for changing them and requesting the one-second output test.

The photographed active buzzer resembles a KY-012. Its reference layout uses S as the supply and minus as ground, with the middle pin unused. The [module reference](https://www.sensorkit.joy-it.net/en/sensors/ky-012) lists up to 30 mA. Use a suitable driver for automatic GPIO switching. The earlier direct D7 sound observation does not establish a validated electrical design. Record a separate power-only sound test separately from firmware control evidence.
