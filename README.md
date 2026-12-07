# Room Guard

Room Guard is an Embedded System Lab project using a NUCLEO-F411RE and an ESP32-S3 to monitor two analog sensor inputs, control a local alarm, and display data on NETPIE.

This guide describes the firmware checked into this repository on **7 December 2026**. Earlier milestones are recorded separately; they do not describe the current operating mode.

## How it works

```text
Light module (A0) ───────┐
                        ├─ STM32 ── UART ── ESP32-S3 ── HTTPS ── NETPIE
Temperature module (A1) ─┘    │       ← commands ←                 │
                             └─ D7 alarm output + LD2     Dashboard controls
```

The STM32 samples both ADC inputs every 100 ms and smooths them with a ten-period exponential moving average (EMA), using alpha = 2/11. The first successful sample seeds each filter. Rounded EMA counts drive the alarm and cloud telemetry. Local USB diagnostics also show the original counts and estimated millivolts.

In the default mode, **either EMA input at or above the respective applied threshold turns the alarm on**. Both inputs must be below their own limits to clear the alarm. Each threshold defaults to 500 and accepts 1–4095 ADC counts. Apply both values together in one request. There is no hysteresis in this mode. Both settings return to 500 after an STM32 reset.

The dashboard also offers a one-second buzzer test. Its pulse is timed locally by the STM32 and does not change either threshold. Local sensing and alarm decisions continue without Wi-Fi or cloud access.

Values are uncalibrated ADC counts, **not °C or lux**. Approximate voltage assumes a 3.3 V ADC supply. This educational prototype is not a validated safety alarm.

## Documentation

| Guide | Purpose |
| --- | --- |
| [STM32 setup](docs/stm32-bringup.md) | Build, firmware modes, serial output, and CubeMX regeneration |
| [Sensor diagnostics](docs/light-device-test.md) | A0/A1 wiring, EMA readings, and physical checks |
| [Board-to-board link](docs/stm32-esp32-link.md) | Bidirectional UART wiring and V1–V6 telemetry |
| [ESP32 and NETPIE](docs/esp32-cloud.md) | Local configuration, build settings, uploads, and freshness |
| [Cloud controls](docs/cloud-control.md) | Threshold slider, buzzer button, commands, and recorded validation |
| [Demonstration guide](docs/alarm-demo.md) | Four-minute presentation, evidence, and limitations |
| [Next.js dashboard](dashboard/README.md) | Local web dashboard, live/demo modes, and command checks |
| [18 November progress](docs/progress-2026-11-18.md) | Historical milestone and observations |

## Hardware connections

Disconnect USB power before changing wiring. Each board uses its own USB supply; connect their grounds, not their power pins.

| Signal | STM32 | Other connection |
| --- | --- | --- |
| Light analog input | A0 / PA0 | Light module S |
| Temperature analog input | A1 / PA1 | Temperature module S |
| Sensor supply | 3V3 and GND | Matching module supply and ground pins |
| UART telemetry | D8 / PA9 (TX) | ESP32 IO18 (RX) |
| UART commands | D2 / PA10 (RX) | ESP32 IO17 (TX) |
| UART reference | GND | ESP32 GND |
| Alarm control | D7 / PA8 | Suitable buzzer driver input |
| Local alarm indicator | PA5 / LD2 | Onboard LED |

The reported modules resemble KY-018 light, KY-013 thermistor, and KY-012 active buzzer modules. Confirm the actual pin labels before connecting them. Analog signals must remain within 0–3.3 V. A direct D7 buzzer connection was reported to work, but its load current and electrical suitability remain unverified; use a suitable driver for a validated design.

## Build and inspect

Run from the repository root:

```sh
sh tests/run.sh
python3 tools/stm32.py build
sh tools/esp32.sh compile-check
```

The native tests need a host C compiler (`cc`, or set `CC`). The firmware helpers require project-local tools under ignored `.tools/`. They are not bundled with the repository. The STM32 helper currently expects the Linux x86-64 Arm GNU Toolchain 14.3.rel1 layout; see the [setup guide](docs/stm32-bringup.md) for other hosts. ESP32 builds use Arduino core 3.3.4.

`compile-check` uses blank example credentials and must not be uploaded for a network demonstration. For a configured ESP32 build, create local `esp32/room_guard_cloud/secrets.h` from `secrets.example.h`, fill it privately, then run `sh tools/esp32.sh build`. Never commit credentials or configured firmware binaries.

The STM32 mode is selected by `ROOM_GUARD_DEVICE_TEST` in `project/Core/Src/main.c`:

| Value | Behavior |
| --- | --- |
| `2` (current) | Actual ADC inputs, EMA alarm, V6 telemetry, and remote controls |
| `1` | Local ADC diagnostics; no bridge telemetry or cloud control |
| `0` | Simulated temperature/fault cycle with 30°C ON / 29°C OFF; V2 telemetry |

Mode changes require rebuilding and flashing. The repository configuration does not prove which image a connected board is running.

## Local web dashboard

The optional Next.js dashboard reads NETPIE through server-side credentials and provides live/demo views, recent sample charts, separate threshold controls, and the buzzer button. It requires Node.js 22 or newer. From the repository root, run `cd dashboard`, `npm ci`, and `npm run dev`. Open [localhost:3000](http://localhost:3000); use the [dashboard guide](dashboard/README.md) for private configuration and offline command checks. Its local simulator does not operate the physical boards.

## Timing and failure behavior

Sensor sampling targets 10 Hz; STM32 telemetry and ESP32 upload attempts target 1 Hz. HTTPS upload and command-poll delays reduce the achieved cloud rate. Control polling waits about two seconds after a successful poll; failed requests retry after 15 seconds. The ESP32 keeps only the latest sample, with no offline history queue.

A source sample must be less than ten seconds old to upload. Dashboard age is based on ESP32 receipt time, not HTTP upload time. When data stops, the dashboard must become stale. ADC timeouts suppress new valid telemetry and preserve the previous sensor alarm; they do not extend the timed buzzer pulse. Successful conversion does not detect every disconnected or faulty sensor.

Continuous use at demo rates can exceed NETPIE's free monthly quotas. Review the [cloud guide](docs/esp32-cloud.md) before unattended operation.

## Evidence and remaining work

Earlier project notes record successful firmware builds/uploads, real ADC forwarding, simulated fault and outage recovery, threshold confirmation, and a timed buzzer pulse. Sensor response and audible buzzer behavior include operator-reported observations. See the [demonstration evidence](docs/alarm-demo.md#recorded-evidence) and [control validation](docs/cloud-control.md#validation) for the boundaries of those results. Documentation maintenance does not constitute a new hardware test.

Temperature calibration, electrical validation of buzzer drive, and a timed final rehearsal remain open. Record actual team members and responsibilities rather than inferring them from commit counts.

## Course deliverables

The previously reviewed course brief calls for STM32/NodeMCU communication with processing, internet/cloud connectivity, and at least three sensor/actuator types. The proposed types are temperature, light, and buzzer; instructor acceptance of the type count and processing remains unconfirmed. Remote control is an implemented extension rather than an explicit brief requirement.

Submission items are a weekly MCV progress paragraph, a four-minute demonstration, a report of at least four pages with at least one page per member describing responsibilities, an internet-accessible source repository, and a code archive with the repository link. The team should confirm the deadline and list its three to four members. The original course PDF and reference photographs are not stored in this repository.
