# ESP32-S3 and NETPIE setup

The ESP32 receives STM32 telemetry over UART, merges the latest fresh sample into NETPIE Device Shadow over verified HTTPS, and polls that Shadow for threshold and buzzer requests. It does not currently generate its own sensor readings. The original cloud-only simulation was an earlier milestone.

## Local configuration

Create `esp32/room_guard_cloud/secrets.h` from `secrets.example.h` and fill these values privately:

| Setting | Purpose |
| --- | --- |
| `WIFI_SSID` | Available 2.4 GHz network |
| `WIFI_PASSWORD` | Network password; may be empty for an open network |
| `NETPIE_CLIENT_ID` | Device Client ID |
| `NETPIE_TOKEN` | Device Token |

`secrets.h`, `.tools/`, and `.build/` are ignored. Do not commit credentials, configured binaries, or logs containing private configuration. Empty example credentials cause the sketch to stop before connecting. No MQTT Secret or custom CA field is used.

## Build prerequisites and commands

The helper expects `.tools/arduino/arduino-cli` and `.tools/arduino-cli.yaml`, configured for project-local data and download directories. The original setup used Arduino CLI 1.6.0 and ESP32 core 3.3.4. A new checkout does not contain these tools; install a CLI build compatible with the host and preserve the paths or adapt the helper.

With the CLI/config present, install the pinned core if needed:

```sh
.tools/arduino/arduino-cli --config-file .tools/arduino-cli.yaml core update-index
.tools/arduino/arduino-cli --config-file .tools/arduino-cli.yaml core install esp32:esp32@3.3.4
sh tools/esp32.sh ports
sh tools/esp32.sh compile-check
```

`compile-check` stages blank example credentials into `.build/compile-check/` and writes build output to `.build/esp32-check/`. It proves compilation only. For the actual configured image:

```sh
sh tools/esp32.sh build
```

Configured output goes into `.build/esp32-configured/`. The helper supports `ports`, `compile-check`, and `build`; it has no upload subcommand. Upload the configured image using Arduino tooling or the appropriate Espressif tool for the detected port. Earlier direct esptool uploads succeeded after Arduino CLI serial access failures. Identify the current port after every reconnection and close competing serial readers.

The target is `esp32:esp32:esp32s3` with `FlashSize=16M,PSRAM=opi,FlashMode=qio,USBMode=hwcdc,CDCOnBoot=default`. These settings reflect the reported N16R8 board and earlier memory/serial checks. Do not assume another carrier has identical memory or USB routing. Serial logging uses 115200 baud. See [UART wiring](stm32-esp32-link.md) for IO18 RX and IO17 TX.

## HTTPS and scheduling

The sketch uses the [NETPIE Device API](https://docs.netpie.io/en/device-api.html) at `https://api.netpie.io/v2/device/shadow/data`: merge PUT for telemetry and GET for commands. Certificate verification is enabled using the pinned core's public certificate bundle, reattached before each request. Redirects are disabled. Valid network time is required before uploads.

| Operation | Scheduling |
| --- | --- |
| Successful telemetry | Target 1000 ms between request starts |
| Successful command poll | About 2000 ms after the previous poll finishes |
| Failed requests | 15000 ms retry interval |
| Source eligibility | Latest sample less than 10000 ms old with a valid receipt timestamp |

HTTPS operations block the network loop within library timeouts and reduce achieved upload cadence. A separate UART task continues reading. Only the latest sample is retained; recovery sends recent data rather than an offline backlog. Local STM32 alarm decisions continue independently.

At sustained demo rates, usage can exceed [NETPIE's free monthly quotas](https://docs.netpie.io/quota-netpie.html). Choose deployment rates against the actual account allowance before continuous operation.

## Shadow and dashboard

The NETPIE display template is [netpie-status-widget.html](netpie-status-widget.html), with separate draft inputs in [netpie-threshold-inputs.html](netpie-threshold-inputs.html). The optional [Next.js dashboard](../dashboard/README.md) provides a local alternative with server-side credentials and a separate browser simulator. The configured dashboard uses datasource alias `room`, Read Shadow access, and Write Shadow for controls. Its widget is a template for the NETPIE environment, not a standalone HTML viewer. See [cloud controls](cloud-control.md) for the paired-input/button configuration.

| Shadow field | Interpretation |
| --- | --- |
| `temperature_mode` | `raw` for uncalibrated ADC input; `celsius` for legacy/simulated Celsius frames |
| `temperature_raw`, `light_raw` | Mode-2 rounded EMA counts, despite legacy field names |
| `temperature_centi_c` | Null in raw mode or on a temperature fault |
| `alarm` | Reported local output state, including a buzzer test pulse |
| `simulated` | Keep the simulation label visible when true |
| `temperature_fault`, `light_fault` | Explicit protocol fault flags |
| `sequence`, `source_uptime_ms` | STM32 counters |
| `boot_id` | ESP32 boot identifier, hexadecimal string |
| `sample_unix_ms` | ESP32 sample receipt time in Unix milliseconds |
| `light_threshold_applied`, `temperature_threshold_applied` | Independently applied V6 limits |
| `split_thresholds_supported`, `threshold_command_applied` | Paired-control capability and matching request ID; the old `threshold_applied` field is null |
| `buzzer_supported`, `buzzer_command_applied`, `buzzer_test_active` | Buzzer capability, acceptance, and sampled pulse state |

The widget recalculates age even when Shadow stops changing. At ten seconds without a fresh sample it must show stale data. A browser clock earlier than the sample time means freshness is unknown. Reloading the page does not establish a new measurement. Cloud confirmation of a one-second test can arrive after the physical pulse has ended.

The live widget uses explicit dark text to avoid inherited white-on-white rendering and a local image-error event to start its age timer in NETPIE. Earlier script/SVG event approaches did not start that timer there.

## Verification and troubleshooting

Check advancing source sequence and receipt timestamp in Shadow as well as successful upload status. A successful HTTP response alone does not prove correct sensor wiring or calibration.

- No connection: verify local configuration and a compatible 2.4 GHz network.
- No source data: inspect STM32 mode, common ground, PA9 → IO18, and recent UART frames.
- No command confirmation: inspect IO17 → PA10 and follow the freshness/expiry checks in the control guide.
- Stale display: check the source and network; do not treat cached values as current.
- Compile helper reports missing tools: install host-compatible local tooling before retrying.

Earlier cloud tests recorded stale indication during reset and recovery after the operator toggled the hotspot. Later bridge outage and control checks are summarized in the [demo evidence](alarm-demo.md#recorded-evidence). Those recorded results were not rerun during documentation maintenance.
