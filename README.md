# Room Guard

Current project state, recorded on 18 November 2026.

## Goal and current status

Build a simple Embedded System Lab final project that meets the course requirements with as few failure points as practical. Advanced features solely for extra marks are outside the agreed scope.

Planning is complete enough to start the first milestone. No firmware, wiring, cloud setup, or hardware tests have been completed in this repository. This document records decisions, not a working implementation.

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
| Internet and cloud connection | ESP32-S3 uploads readings to a cloud dashboard | Not implemented |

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
| STM32 | NUCLEO-F411RE, based on the user's recurring STM32CubeIDE board selection. Physical markings have not been checked independently. |
| Wi-Fi board | ESP32-S3 NodeMCU family, per the supplied plan. Exact variant is unknown. |
| Temperature | KY-013 is the baseline part in the supplied plan. The simplified scope reopened the choice between KY-013 and KY-001; choose using actual available hardware, usable driver code, and validation effort before wiring. |
| Light | KY-018 photoresistor module in the supplied plan. Physical availability and electrical details remain unchecked. |
| Alarm | KY-012 active buzzer in the supplied plan. Physical availability, drive requirements, and control polarity remain unchecked. |
| Cloud | Evaluate NETPIE first. Current capabilities and setup have not been verified. No account or cloud changes have been made. |

Also needed: breadboard, jumper wires, suitable power, and a reference thermometer for checking temperature readings. Do not use a phone weather reading as a reference for the sensor's local temperature.

Exact pins, power connections, UART settings, and firmware dependencies are not selected yet. Check the actual board/module documentation before wiring. Do not assume that a module can be driven directly from a GPIO pin or that an input tolerates its output voltage.

## Build order and checks

Complete and check each small step before adding the next one.

1. **ESP32-S3 to cloud with made-up readings.** Identify the exact ESP32-S3 variant for upload settings. Prepare firmware and instructions for local credential entry. Show sample temperature, light, and alarm values on the dashboard; interrupt the internet connection and verify that uploads resume after recovery. Verify the dashboard's old-data indication. Do not wire sensors for this step.
2. **STM32 to ESP32-S3 with fixed readings.** Configure the NUCLEO-F411RE and a simple bounded text-message format. Verify that the ESP32 receives complete values and rejects incomplete or invalid messages. Send those values to the same dashboard.
3. **Real sensors, one at a time.** Add light first, then temperature. Check repeatability, compare temperature with a reference thermometer, and document which disconnected or invalid readings can actually be detected. Set numerical acceptance criteria before calling sensor validation complete. Revisit the temperature sensor choice explicitly if it fails its checks.
4. **Local alarm.** Verify activation and clearing around the fixed limit, stable behavior near that limit, and operation without internet. Choose a repeatable physical demonstration rather than assuming finger warming will work. Any test-only settings must be documented.
5. **Full demonstration and submission.** Rehearse a four-minute run showing live readings, light changes, alarm activation/clearing, and connection loss/recovery. Record and review a backup video. Finish the report, weekly updates, repository delivery, and archive.

NETPIE should first be evaluated for uploads, basic display, old-data indication, and reconnect behavior. Remote commands are not part of this test. If the platform cannot support the minimum scope with reasonable effort, report the evidence and revisit the choice before switching.

## Remaining questions and prerequisites

- Instructor or TA: do temperature, light, and buzzer count as three different types, and does the proposed processing satisfy the brief? The original brief does not explicitly require remote control. Seek clarification if the instructor provides a stricter interpretation; do not treat remote control as a written requirement.
- Team: provide the exact ESP32-S3 board marking or a clear board photo when selecting upload settings. The STM32 target is already identified; do not ask the team to identify all parts again.
- Hardware checks: confirm available modules, electrical compatibility, selected pins, and any required buzzer driver.
- Sensor checks: choose the temperature part from evidence and set realistic accuracy/repeatability criteria.
- Cloud checks: verify current official NETPIE instructions and dashboard capabilities before committing to the platform.
- Team logistics: confirm members, responsibilities, and the actual deadline.

These are explicit unknowns. They do not prevent documentation or software preparation, but hardware-specific code, wiring, and claims of successful operation need the relevant evidence.

## Immediate next milestone

**ESP32-S3 → cloud dashboard using made-up readings.**

Next missing hardware detail: the exact ESP32-S3 board variant. Then prepare the upload setup, sample-data firmware, and dashboard instructions. Keep credentials out of source code, reports, recordings, and Git; the team enters them locally without sharing them in chat.

No commit, push, deployment, or external account change has been performed as part of recording this state.
