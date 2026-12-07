## Cloud control update

Remote threshold adjustment and a **Sound buzzer for 1 second** button are now implemented and tested. Use the NETPIE dashboard slider and wait for **Confirmed by STM32**. The applied threshold controls both EMA inputs, accepts 1–4095 ADC counts, and resets to 500 when the STM32 restarts. The user approved adding this feature after the earlier monitoring-only scope below. See the [cloud control guide](docs/cloud-control.md) for wiring, commands, checks, and current limits.

## Current alarm rule

The buzzer and LD2 turn on when EMA-smoothed light **or** temperature input reaches the applied threshold (500 ADC counts by default). They turn off when both inputs are below it. This is a count threshold, not a temperature in degrees. It replaces the earlier light-only >500 rule in the historical notes below. Sensor sampling remains 10 Hz and cloud forwarding targets 1 Hz; HTTPS command polling affects the actual upload rate.

## Cloud cadence trial

STM32 forwarding and ESP32 upload attempts now target 1000 ms (1 Hz). Sensor sampling and EMA remain 100 ms (10 Hz). Successful upload scheduling runs from request start; slow HTTPS requests limit the actual rate and only the latest sample is sent. Failures retain the 15-second retry delay. Device receipt timestamps now include milliseconds. This is a target rate, not a guarantee of dashboard refresh speed. NETPIE publishes a free monthly quota of 500,000 shadow operations and 800,000 API calls: https://docs.netpie.io/quota-netpie.html . Continuous 1 Hz shadow writes would exceed that monthly free quota.

## Smoothing update

Both ADC inputs use a ten-period exponential moving average (EMA), sampled every 100 ms with alpha = 2/11. The first successful sample initializes each filter. Failed ADC sample groups do not update either filter. UART prints original `LIGHT_RAW` / `TEMP_RAW` alongside `LIGHT_EMA10` / `TEMP_EMA10`; estimated millivolts still use the original counts. The local light alarm and cloud values use the rounded EMA counts, with the same >500 ON / <=500 OFF rule. Existing V3 wire field names remain unchanged: `LIGHT` and `TEMP_RAW` carry smoothed, uncalibrated ADC counts. The dashboard labels these as EMA10. No temperature calibration or hardware-fault detection is added. Filters restart on board reset.

# Room Guard

Current status: 7 December 2026. Both boards now run the real ADC pipeline. The STM32 uses `ROOM_GUARD_DEVICE_TEST=2` and sends actual light and temperature input counts every two seconds. NETPIE shows `LIVE ADC — UNCALIBRATED`, counts, approximate volts, and sample age. Temperature is not converted to °C. This mode now activates D7 and the onboard LED when `LIGHT_RAW > 500`, and clears them at 500 or below. Temperature does not control this rule. The simulated alarm demo remains available in mode 0.

Builds, native tests, and both firmware uploads passed. NETPIE directly displayed a current sample with temperature input 4090 counts (about 3.296 V) and light input 3 counts (about 0.002 V). Voltage uses an assumed 3.3 V ADC supply. The operator later corrected the sensor wiring and reported repeatable light and heat responses. Those observations do not establish calibrated temperature accuracy.

The STM32 sends data to the ESP32, which uploads it to NETPIE. In the separate simulated mode, the alarm activates at 30°C and clears at 29°C. The demo also reports simulated temperature and light faults. All four native test groups, both firmware builds, and both flash verification steps passed.

NETPIE displayed the alarm, fault states, and recovery. It marked stopped data as stale and recovered after the STM32 resumed. During a hotspot outage, the local simulated alarm continued. Fresh cloud updates resumed after the hotspot returned.

Real sensor checks stopped after the reference tests passed but usable module responses remained unconfirmed. The D7/PA8 alarm control output is implemented and uploaded. Debugger register reads confirmed its unloaded LOW/HIGH/LOW states matched the onboard alarm LED. The operator reports that the buzzer works when connected directly to D7. Current draw and voltage under load remain unmeasured. This is an experimental operating result, not confirmation of electrical suitability. The direct connection remains electrically unverified. Raw-data mode uses the requested light threshold, not a Celsius threshold. The current changes are local and uncommitted. The previous implementation was pushed as `ebb6e9c` on 18 November 2026.

Use the [current demo and progress guide](docs/alarm-demo.md) for the demonstration sequence, evidence, and submission text.

## Goal and current status

Build a simple Embedded System Lab final project that meets the course requirements with as few failure points as practical. Advanced features solely for extra marks are outside the agreed scope.

The current mode sends actual ADC counts with version-3 messages every two seconds. Mode 0 sends simulated readings and fault flags. It mirrors those messages to the STM32 USB serial port. A stale reading is a saved reading that no longer receives fresh updates. The dashboard marks data stale after ten seconds.

The [18 November progress note](docs/progress-2026-11-18.md) records earlier results. The [cloud notes](docs/esp32-cloud.md) explain the initial setup. The [serial link guide](docs/stm32-esp32-link.md) describes the wiring and current message format.

Build and check:

```sh
sh tests/run.sh
python3 tools/stm32.py build
sh tools/esp32.sh compile-check
```

CubeIDE could not be opened, so an official project-local Arm compiler builds the original CubeMX sources. `python3 tools/stm32.py flash` uploads through ST-LINK. The ESP32 receiver was uploaded directly with the installed Espressif esptool after Arduino CLI uploads repeatedly lost serial-port access. Keep configured build diagnostics and all credentials private.

The team plans to use AI for implementation support. AI should resolve routine technical choices from evidence and give the team short, clear setup and test instructions. Physical wiring, uploads, measurements, and demonstrations still require the team. Do not repeat broad technical questionnaires or ask for information already supplied in the source plan.

## Evidence and precedence

The initial baseline was the user-supplied document titled “Embedded System Lab Final Project (Fall 2026): Context and Plan.” Both pages of the original course brief have now been read and visually inspected. Its requirements and deliverables agree with that summary.

Supplementary sources supplied on 18 November 2026:

- Course brief: `final_project_embedded_2026-1525374-17923911489728.pdf`, supplied from `/home/azther0z/Downloads/`. Page 1 specifies STM32, ESP32-S3, three to four members, and at least three sensor/actuator types. Page 2 lists the required features and submissions. It does not explicitly require cloud-to-device control or remote settings. It does not define detailed grading criteria for processing or sensor/actuator type counting.
- Pinout image: “NUCLEO F411RE/F446RE Serial1Rx/Tx Connections,” supplied as `codex-clipboard-cd085329-ec6b-4ad0-aef7-05ee2aaf4d6a.png`. It labels PA9 as TX on Arduino D8 and PA10 as RX on D2. It also contains board-specific F411RE and F446RE notes. Treat it as a supplied reference, not a manufacturer-verified wiring assignment; check the exact board manual and configuration before choosing UART pins. It provides no ESP32-S3 board identification.

The source files remain unchanged at their supplied locations and have not been copied into this repository. The pinout image's original author and revision are unknown.

The user subsequently approved a simpler scope. That decision replaces earlier grilling answers that required remote threshold control, command confirmation, settings recovery, and special buzzer fault patterns. Those earlier features must not be restored as requirements.

## Course requirements checked against the original brief

| Requirement | Planned implementation | Status |
| --- | --- | --- |
| STM32 and NodeMCU communicate with some processing | STM32 processes sensor readings and controls the alarm. ESP32-S3 decodes messages and prepares cloud data. | Planned; instructor interpretation not confirmed |
| At least three different sensor and/or actuator types | Temperature sensor, light sensor, buzzer | Planned; instructor counting not confirmed |
| Internet and cloud connection | ESP32-S3 uploads readings to a cloud dashboard | Verified with simulated readings, stale indication, reset recovery, and hotspot recovery |

Other course deliverables confirmed in the brief:

- A short weekly progress paragraph on MCV.
- A four-minute demonstration.
- A report of at least four pages, including at least one page per member describing their role and responsibility.
- Source code in an internet-accessible repository, plus a code archive and repository link.
- A team of three to four people. Actual membership and responsibilities are not recorded yet.
- Submission timing after final exam week is tentative; the deadline remains unconfirmed.

## Agreed minimum scope

The STM32 measures temperature and light, processes readings, and controls a local temperature alarm. The ESP32-S3 receives the readings and alarm state, then sends them to the cloud. A dashboard displays current values.

- Temperature alone controls the alarm. Darkness does not indicate occupancy and does not control the alarm.
- The temperature limit is fixed in firmware. There is no remote settings interface.
- Keep a small gap between alarm activation and clearing to prevent rapid switching near the limit.
- Keep local sensing and alarm control running during UART, Wi-Fi, or cloud connection loss.
- Detect invalid readings where practical; do not present an invalid temperature as a valid measurement.
- Show when dashboard data is old. Cached values must not appear live.
- Show light as a relative reading, without claiming a lux measurement.

The earlier 30°C activation and 29°C clearing values are starting candidates. Final demo values must allow a repeatable physical test. No remote threshold range is required. The earlier two-second upload and ten-second stale-data timings are provisional starting values, not independently verified performance claims.

Excluded from the minimum scope:

- Remote threshold adjustment or any other cloud-to-device command.
- Mute controls, command acknowledgements, command queues, or settings storage.
- History charts, event logs, extra status hardware, or separate buzzer fault patterns.
- A custom web frontend unless the selected cloud dashboard cannot meet the basic display needs.

This is an educational prototype, not a validated fire alarm or safety system. Sensor accuracy must be measured rather than assumed.

## Hardware and cloud decisions

| Item | Current state |
| --- | --- |
| STM32 | NUCLEO-F411RE, confirmed as the target in the supplied `project/project.ioc` and generated STM32F411 code. Physical markings have not been checked independently. |
| Wi-Fi board | ESP32-S3-N16R8, reported by the user. Prepare for 16 MB quad flash and 8 MB OPI PSRAM; memory size and USB-UART routing were verified; the carrier photo shows YD-ESP32-23 and GPIO18. |
| Temperature | KY-013 is the baseline part in the supplied plan. The simplified scope reopened the choice between KY-013 and KY-001; choose using actual available hardware, usable driver code, and validation effort before wiring. |
| Light | KY-018 photoresistor module in the supplied plan. A loose photoresistor module was photographed; electrical details and operation remain unchecked. |
| Alarm | KY-012 active buzzer in the supplied plan. A loose buzzer module was photographed; exact type, drive requirements, polarity, and operation remain unchecked. |
| Cloud | NETPIE project, device, and basic dashboard created. Simulated uploads and live display verified. |

Also needed: breadboard, jumper wires, suitable power, and a reference thermometer for checking temperature readings. Do not use a phone weather reading as a reference for the sensor's local temperature.

The supplied CubeMX setup configures USART2 at 115200 baud on PA2/PA3 for debug output. Application code adds USART1 TX on PA9; the ESP32 uses UART1 RX on GPIO18. The user confirmed this connection and shared ground. The local sensor test assigns light to A0/PA0 and temperature to A1/PA1. Both modules use 3V3 and GND. Their reliable response still needs work. Check the actual board/module documentation before wiring. Do not assume that a module can be driven directly from a GPIO pin or that an input tolerates its output voltage.

## Build order and checks

Complete and check each small step before adding the next one. A local STM32 simulated-data sender has been added ahead of this sequence to exercise the supplied CubeMX project; its ARM build, upload, and serial output are now verified.

1. **ESP32-S3 to cloud with made-up readings.** Identify the exact ESP32-S3 variant for upload settings. Prepare firmware and instructions for local credential entry. Show sample temperature, light, and alarm values on the dashboard; interrupt the internet connection and verify that uploads resume after recovery. Verify the dashboard's old-data indication. Do not wire sensors for this step.
2. **STM32 to ESP32-S3 with fixed readings.** Configure the NUCLEO-F411RE and a simple bounded text-message format. Verify that the ESP32 receives complete values and rejects incomplete or invalid messages. Send those values to the same dashboard.
3. **Real sensors, one at a time.** Add light first, then temperature. Check repeatability, compare temperature with a reference thermometer, and document which disconnected or invalid readings can actually be detected. Set numerical acceptance criteria before calling sensor validation complete. Revisit the temperature sensor choice explicitly if it fails its checks.
4. **Local alarm.** Verify activation and clearing around the fixed limit, stable behavior near that limit, and operation without internet. Choose a repeatable physical demonstration rather than assuming finger warming will work. Any test-only settings must be documented.
5. **Full demonstration and submission.** Rehearse a four-minute run showing live readings, light changes, alarm activation/clearing, and connection loss/recovery. Record and review a backup video. Finish the report, weekly updates, repository delivery, and archive.

NETPIE should first be evaluated for uploads, basic display, old-data indication, and reconnect behavior. Remote commands are not part of this test. If the platform cannot support the minimum scope with reasonable effort, report the evidence and revisit the choice before switching.

## Remaining questions and prerequisites

- Instructor or TA: do temperature, light, and buzzer count as three different types, and does the proposed processing satisfy the brief? The original brief does not explicitly require remote control. Seek clarification if the instructor provides a stricter interpretation; do not treat remote control as a written requirement.
- Hardware checks: confirm available modules, electrical compatibility, selected pins, and any required buzzer driver.
- Sensor checks: choose the temperature part from evidence and set realistic accuracy/repeatability criteria.
- Team logistics: confirm members, responsibilities, and the actual deadline.

These are explicit unknowns. They do not prevent documentation or software preparation, but hardware-specific code, wiring, and claims of successful operation need the relevant evidence.

## Computer setup state

The repository uses a local Arm GNU compiler and Arduino CLI under ignored `.tools/`. Arduino ESP32 core 3.3.4 builds the ESP32 receiver. Build output stays under ignored `.build/`.

The current configured ESP32 build uses 1,065,803 bytes of program storage and 45,296 bytes of global RAM. These are build measurements. The STM32 build retains three unused-parameter warnings in the ST flash driver.

Both boards were detected and programmed on 7 December. USB port names and access permissions can change after reconnection. Identify the board before uploading. The ESP32 currently exposes an Espressif USB JTAG serial interface.

Local credentials stay in ignored `secrets.h`. Do not display or commit that file. The NETPIE project and dashboard already exist.

## Next hardware milestone

The user resumed sensor response work. The first raw readings remained near zero. Physical wiring confirmation is pending. The earlier light response was inconsistent across sessions. The temperature response remains unresolved.

The user has the three modules, a breadboard, and jumper wires. No transistor, driver module, or driver resistors are available. Obtain and identify a suitable buzzer driver before adding automatic buzzer control. The earlier manual sound test does not establish software control.

The current installed mode is `ROOM_GUARD_DEVICE_TEST=2`. To view raw bridge messages, run:

```sh
python3 tools/uart_monitor.py --bridge
```

`ROOM_GUARD_DEVICE_TEST=0` selects the simulated alarm demo. `ROOM_GUARD_DEVICE_TEST=1` selects local ADC diagnostics. Omit `--bridge` from the viewer in mode 1. Rebuild and upload after changing the mode. That mode sends no messages to the ESP32. Follow the [sensor guide](docs/light-device-test.md) when the physical tests resume.

## Fast UART readings

Mode 2 prints local sensor readings every 100 ms. NETPIE bridge messages retain their two-second interval. Run `python3 tools/uart_monitor.py` for raw counts and estimated millivolts. Use `--bridge` for the slower bridge frames. A runtime capture confirmed 100 ms intervals. The current mode runs the local light alarm from the 100 ms samples.
