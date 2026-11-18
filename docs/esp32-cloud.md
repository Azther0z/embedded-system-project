# ESP32-S3 to NETPIE: simulated readings

This document records the completed earlier ESP32-only simulation milestone. The sketch has since moved to the [STM32 serial-link milestone](stm32-esp32-link.md): its current firmware receives simulated STM32 readings instead of generating them in the ESP32. Sensor and buzzer operation remain unverified.

## Verified state

- The connected ESP32-S3 reports revision v0.2, 16 MB quad flash, 8 MB PSRAM, and a 40 MHz crystal.
- Project-local Arduino CLI 1.6.0 and ESP32 core 3.3.4 are installed under ignored `.tools/`.
- The configured clean firmware builds: 1,064,135 bytes of program storage and 45,288 bytes of global RAM. Both portable test suites pass.
- The clean firmware was uploaded successfully. Three consecutive HTTP 200 responses were observed after upload.
- The NETPIE `room-guard` dashboard displays changing simulated temperature, light, alarm, sequence, and sample time. The source picker confirms the uploaded Shadow fields exist.
- Dashboard text and simulated readings are visually verified. With the board held in reset, the sample sequence stayed fixed and the age changed to STALE after ten seconds. After releasing reset, new samples resumed without refreshing the page: stale sequence 146 became current sequence 1. This confirms restart recovery. The user then reported switching the hotspot off for the requested interval and back on. Afterward, three HTTP 200 responses and a dashboard sample age of three seconds confirmed recovery. The assistant did not directly observe the hotspot controls or measure the outage duration.
- Device credentials appeared in an earlier browser tool result. The user explicitly chose to continue with the existing credentials. Do not display, copy into documentation, or commit them.

## Upload approach

The current sketch uses NETPIE's HTTPS Device API to merge each new sample into its own Device Shadow. It does not use MQTT, subscribe to commands, or queue offline readings.

NETPIE documents `PUT https://api.netpie.io/v2/device/shadow/data`, an `Authorization: Device ClientID:Token` header, and a JSON `data` envelope in its [Device API reference](https://docs.netpie.io/en/device-api.html). The host computer successfully verified this HTTPS endpoint's certificate on 18 November 2026. The ESP32 uses the public certificate bundle shipped with the pinned Espressif core and requires network time before making requests. Certificate verification is enabled, and redirects are disabled so credentials are not forwarded to another destination.

This replaces the first MQTT draft: its broker used a custom issuer that the host could not verify. The HTTPS path avoids needing a custom broker CA without changing the cloud service, dashboard data, or minimum feature scope. PubSubClient 2.8 remains installed locally from the earlier draft but is no longer a dependency of the sketch.

## Local configuration

An ignored `esp32/room_guard_cloud/secrets.h` was created from the blank example. The user has filled these four values locally; the assistant has not read or printed them:

- `WIFI_SSID`: the Wi-Fi network name.
- `WIFI_PASSWORD`: its password; empty is permitted for an open network.
- `NETPIE_CLIENT_ID`: the created device's Client ID from the NETPIE device page.
- `NETPIE_TOKEN`: that device's Token.

No MQTT Secret or custom CA field is needed. Do not send the values through chat, include them in screenshots or logs, or commit them. The assistant must not read or print the local configuration. Keep Arduino core debug logging disabled. An empty template makes the program stop before attempting a connection.

## Build tools and board settings

Tools and download caches live in `.tools/`, and builds in `.build/`; both are ignored by Git. The local CLI configuration points to project-local directories. No administrator access or system-wide tool installation was used.

From the repository root:

```sh
sh tools/esp32.sh ports
sh tools/esp32.sh compile-check
```

`compile-check` stages the sketch with blank example configuration, never real credentials. It does not upload firmware or prove network operation. After local configuration is filled, `sh tools/esp32.sh build` creates the configured build. Do not upload the blank compile-check image expecting a connection.

Target: `esp32:esp32:esp32s3` with `FlashSize=16M,PSRAM=opi,FlashMode=qio,USBMode=hwcdc,CDCOnBoot=default`. The carrier exposes a QinHeng USB-UART bridge (USB 1a86:55d3), so `Serial` uses UART0 with native USB CDC on boot disabled. The serial monitor runs at 115200 baud. The port may change after reconnecting. Memory options agree with [Espressif's module table](https://docs.espressif.com/projects/arduino-esp32/en/latest/troubleshooting.html).

The core can be reinstalled with the already-downloaded CLI:

```sh
.tools/arduino/arduino-cli --config-file .tools/arduino-cli.yaml core update-index
.tools/arduino/arduino-cli --config-file .tools/arduino-cli.yaml core install esp32:esp32@3.3.4
```

## Serial port permission

Temporary access was granted by the user after Linux initially denied access. If unplugging removes it, confirm the current port and have the user grant access to that device again:

```sh
sudo setfacl -m u:"$(id -un)":rw /dev/ttyACM0
```

This requires the user's administrator authentication. It does not add permanent group membership or grant access to all users. The assistant must not run privileged commands or request the administrator password.

## Dashboard values and acceptance

Use NETPIE's built-in dashboard and add the created device as a data source, following the [dashboard instructions](https://docs.netpie.io/dashboard.html). A basic HTML display is saved in the live dashboard.

| Shadow field | Display |
| --- | --- |
| `temperature_centi_c` | Divide by 100 to show °C |
| `light_raw` | Relative value, not lux |
| `alarm` | Simulated alarm on/off |
| `simulated` | Visible “SIMULATED DATA” label while true |
| `sample_unix_ms` | Sample time and age |

`sequence` advances per attempted sample, and `boot_id` changes on reboot. Temperature cycles through 25°C, 31°C, and 28°C in groups of five samples; light alternates between 400 and 800. All readings and alarm values are simulated.

The dashboard must recompute sample age from `sample_unix_ms` and the current clock even when no new data arrives. Start with a ten-second stale limit; show “clock mismatch / freshness unknown” if the browser clock is before the sample time. A dashboard refresh is not proof of a fresh sample. The freshness widget passed a data-interruption check with the board held in reset.

After the configured build is uploaded, check:

- Network time is obtained, and serial output reports successful HTTP status codes.
- Device Shadow actually changes; verify sample times and sequences, not only serial messages.
- The dashboard shows readings, alarm state, and a simulation label.
- Wi-Fi loss leaves the last readings visibly stale.
- Restoring Wi-Fi resumes new samples without an offline backlog.
- A board reset changes `boot_id` and restarts `sequence`.

Requests are attempted two seconds after each successful request finishes. Failures use a fifteen-second retry interval. TLS and HTTP calls can block up to their library timeouts; this is not fully asynchronous networking. No request headers or response bodies are logged. The STM32's future local alarm will operate independently of this network code.

## Connection fix

The hotspot became visible after the user enabled its compatible 2.4 GHz configuration. TLS then failed because ESP32 core 3.3.4 clears the certificate-bundle callback when a connection is stopped. The sketch now attaches the public certificate bundle immediately before every request. Certificate verification remains enabled. Temporary Wi-Fi scan and TLS diagnostics have been removed from the uploaded clean build.

The live dashboard uses `netpie-status-widget.html`. Explicit dark text fixes the inherited white-on-white text. Direct field expressions provide readings; a local image error event starts the sample-age timer without making a network request. The earlier script block and SVG load event did not start the timer in this widget. The timer continues when samples stop. The widget needs the `room` alias and Read Shadow access.

The earlier blank screenshot was caused by inherited white text on a white panel. Explicit `color:#17212b` fixes it. Screenshots now confirm readable values and STALE status.

## Milestone outcome

The ESP32-only simulated cloud milestone is complete. Uploads, readable live display, stale indication during a paused sample stream, reset recovery, and recovery after the user toggled the hotspot are verified. No sensors or STM32 input are read yet. The next milestone is the STM32-to-ESP32 serial link.
