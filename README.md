# Room Guard

Current project state, recorded on 18 November 2026.

## Goal and current status

Build a simple Embedded System Lab final project that meets the course requirements with as few failure points as practical. Advanced features solely for extra marks are outside the agreed scope.

The STM32 and ESP32 previously ran the verified serial-link firmware. The STM32 is now restored to the simulated connection-demo mode (`ROOM_GUARD_DEVICE_TEST=0`). In the serial-link test, the STM32 sends simulated readings. The STM32 sends clearly labelled simulated readings through USART1 on PA9/D8 every two seconds and mirrors them to its USB debug port. The ESP32 receives on GPIO18 and uploads new readings to NETPIE. Both uploads passed flash verification; the running STM32 produced valid frames and the ESP32 returned three HTTP 200 responses. The dashboard showed 25°C, relative light 500, and a current source sequence during that test. Later local tests produced an operator-observed light response and buzzer sound. Temperature operation remains unconfirmed. See [today's progress submission](docs/progress-2026-11-18.md).

The earlier ESP32-only cloud milestone also passed live display, stale indication, reset recovery, and recovery after the user toggled the hotspot. See [cloud checks](docs/esp32-cloud.md) and [serial link setup](docs/stm32-esp32-link.md).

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

The supplied CubeMX setup configures USART2 at 115200 baud on PA2/PA3 for debug output. Application code adds USART1 TX on PA9; the ESP32 uses UART1 RX on GPIO18. The user confirmed this connection and shared ground. Sensor pins and power connections remain to be selected. Check the actual board/module documentation before wiring. Do not assume that a module can be driven directly from a GPIO pin or that an input tolerates its output voltage.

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

- Official Arduino CLI 1.6.0 is installed locally under ignored `.tools/`; its published download checksum was verified.
- Arduino ESP32 core 3.3.4 is installed in that local configuration. PubSubClient 2.8 was installed for the earlier MQTT version but is no longer used by the HTTPS sketch.
- `sh tools/esp32.sh compile-check` compiles and links the ESP32 sketch using blank example configuration. The latest successful build used 1,061,239 bytes of program storage and 45,264 bytes of global RAM with blank configuration. The configured receiver uses 1,065,503 bytes and 45,296 bytes. These are build results, not runtime measurements.
- The connected board exposes a QinHeng USB-UART bridge (USB 1a86:55d3) at `/dev/ttyACM0`. Use UART0 console settings; native USB CDC on boot is disabled. The user granted temporary access. A device query confirmed ESP32-S3 revision v0.2, 16 MB quad flash, and 8 MB PSRAM. It used a RAM-only query stub and reset the board; that identification query did not write application flash. The configured application has since been uploaded successfully.
- The user approved the in-app browser. The NETPIE project, device, and basic dashboard exist. Simulated readings reach Device Shadow and the dashboard.
- The clean ESP32 firmware was built and uploaded successfully; three consecutive HTTP 200 responses were observed. Temporary diagnostics were removed. See `docs/esp32-cloud.md` for the TLS fix and remaining acceptance checks.
- Credentials appeared in an earlier browser tool result. The user explicitly chose to keep using them. Local credential configuration remains ignored by Git; do not display or commit it.

## Immediate next milestone

The user's priority is a minimal STM32 USB UART demonstration for today's progress submission. The ESP32 and cloud are outside this device test. Follow the [breadboard and terminal guide](docs/light-device-test.md).

The local test firmware reads light on A0/PA0 and temperature on A1/PA1 and prints raw values every half-second. `ROOM_GUARD_DEVICE_TEST=1` selects it. The latest requested build and upload restored `ROOM_GUARD_DEVICE_TEST=0` for the simulated STM32–ESP32–NETPIE demonstration. ST-LINK flash verification passed. The build, flash verification, and terminal viewer passed. The operator later reported a sustained covered light reading around 30–40 and audible buzzer sound in a separate power test. Temperature produced only brief spikes around 30–50 and remains unresolved. Automatic buzzer switching remains unimplemented.

The user has a breadboard and jumper wires. Both sensor modules can share its 3V3 and GND rails. A separate buzzer power test produced sound, as reported by the operator. Automatic buzzer switching needs a suitable driver. Do not claim that raw ADC output proves sensor operation.

Run `python3 tools/uart_monitor.py` to show current test readings. The local sensor mode sends no cloud frames. The current installed connection-demo mode instead sends the simulated UART frames.

The initial documentation was committed locally as `80f0849` (`chore: init`). Current implementation changes are uncommitted. No push has been performed.

Progress submission: [18 November 2026](docs/progress-2026-11-18.md). It includes the verified STM32–ESP32 UART connection and NETPIE test, separate sensor observations, and unresolved temperature work. Hardware investigation stopped for the day at the user's request.
