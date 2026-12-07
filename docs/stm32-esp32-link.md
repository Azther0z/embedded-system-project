# STM32–ESP32 UART link

The current link is bidirectional: STM32 telemetry travels from PA9 to ESP32 IO18, while commands return from IO17 to PA10. The default STM32 mode emits V6 real-input telemetry. Earlier one-way V1 examples describe previous milestones.

## Wiring

Disconnect both USB supplies before changing wiring. Power each board through its own USB cable.

| STM32 NUCLEO-F411RE | ESP32-S3 | Function |
| --- | --- | --- |
| D8 / PA9, CN5 pin 1 | IO18 / GPIO18 | STM32 TX → ESP32 RX |
| D2 / PA10, CN9 pin 3 | IO17 / GPIO17 | STM32 RX ← ESP32 TX |
| GND | GND | Common reference |

Use GPIO labels rather than header position numbers. Do not connect board power pins together. Both sides use 3.3 V logic and **115200 baud, 8N1, no flow control**. USART2 on PA2/PA3 remains the independent USB debug connection.

Board references: [ST UM1724](https://www.st.com/resource/en/user_manual/dm00105823-nucleo-f401re-user-manual-stmicroelectronics.pdf) and [ESP32-S3 UART routing](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/uart.html). Confirm clone carrier labels physically.

## Current telemetry contract

Frames are fixed-order ASCII terminated by a newline (`\n`), without a transmitted NUL. Example values below are illustrative:

```text
V=6,SEQ=12,MS=13000,TEMP_CENTI=0,LIGHT=400,ALARM=0,SIM=0,FAULT=0,TEMP_RAW=450,LIGHT_LIMIT=500,TEMP_LIMIT=500,CMD=0,BUZZ=0,TEST=0
```

| Field | Meaning in current mode 2 |
| --- | --- |
| `V` | Protocol version, currently 6 |
| `SEQ` | Unsigned 32-bit telemetry-attempt counter |
| `MS` | STM32 uptime in milliseconds |
| `TEMP_CENTI` | Zero placeholder in raw mode; cloud Celsius is null |
| `LIGHT` | Rounded EMA light counts, 0–4095 |
| `ALARM` | Actual local output: sensor alarm OR active test pulse |
| `SIM` | 0 for actual ADC input; 1 for simulation |
| `FAULT` | Bit 0 temperature fault, bit 1 light fault; current raw mode sends 0 |
| `TEMP_RAW` | Rounded EMA temperature-input counts, 0–4095 |
| `LIGHT_LIMIT`, `TEMP_LIMIT` | Independently applied light and temperature-input limits, 1–4095 counts each |
| `CMD` | Last applied threshold request ID; 0 after STM32 reset |
| `BUZZ` | Last accepted buzzer request ID; retained after pulse ends |
| `TEST` | Whether the timed pulse was active when sampled |

`LIGHT` and `TEMP_RAW` retain their legacy names but carry **filtered** values. Original counts appear only in the local diagnostics. Counters wrap and restart on board reset; they are not wall-clock time.

## Compatibility and parsing

| Version accepted by ESP32 | Fields added to the base frame |
| --- | --- |
| V1 | Base fields through `SIM`; implicitly no fault flags |
| V2 | `FAULT` |
| V3 | `TEMP_RAW`; Celsius becomes unavailable |
| V4 | `THRESHOLD`, `CMD` |
| V5 | `BUZZ`, `TEST` |
| V6 | Replaces `THRESHOLD` with `LIGHT_LIMIT`, `TEMP_LIMIT`; retains command IDs and test state |

The current STM32 formatter emits V2 in simulation mode and V6 in mode 2. The receiver accepts V1–V6, validates field order and ranges, and rejects extra fields, invalid characters, unsupported versions, and overlong lines. Telemetry buffers allow 191 characters plus NUL. Damaged lines are discarded through the next newline. This is framing and validation, not a checksum or guaranteed delivery.

## Delivery and freshness

STM32 telemetry targets one frame per second. The local alarm is updated from 100 ms sensor samples independently of successful UART sends. Failed sends still advance the sequence counter.

A dedicated ESP32 task parses UART while HTTPS operations wait. A one-element queue retains only the latest sample. Repeated source sequence/uptime pairs do not refresh it. Only new samples less than ten seconds old, with valid network-time receipt timestamps, are uploaded. There is no offline replay queue.

If ADC acquisition or UART delivery stops, the dashboard must become stale rather than displaying repeated old data as new. `sample_unix_ms` identifies ESP32 receipt time; `source_uptime_ms` identifies STM32 uptime. The ESP32's `boot_id` changes on its own reset, not on an STM32 reset.

## Return commands

The ESP32 forwards bounded newline-terminated `SET` and `BUZZ` strings from its NETPIE Shadow. It validates expiry, its boot ID, source freshness, and feature support before forwarding. The STM32 parses UART bytes from an interrupt-fed bounded queue and applies commands in its main loop. Expiry and ESP32 boot checks belong to the ESP32 because the STM32 has no real-time clock.

See [cloud controls](cloud-control.md) for exact strings, dashboard expressions, confirmation semantics, and replay limits.

## Build and verify

Run native tests, build the STM32, and compile-check the ESP32 using the [README commands](../README.md#build-and-inspect). Upload configured images only after identifying the correct boards and ports. The helpers do not bundle their local toolchains.

1. Inspect fresh `--bridge` output on STM32 USB serial, or use a platform-appropriate serial terminal.
2. Check ESP32 upload HTTP status and advancing source sequence on NETPIE.
3. Confirm recent sample age and the correct live/raw or simulated label.
4. For a stopped-source check, keep ESP32 powered while stopping STM32 telemetry. Confirm stale indication, then fresh recovery after restoring it.
5. Check the return path by requesting a pair of thresholds and waiting for both matching applied values and the command ID.

Existing bridge, fault, outage, and control evidence is summarized in the [demo guide](alarm-demo.md#recorded-evidence). A native parser pass or successful compile alone is not an end-to-end hardware result.
