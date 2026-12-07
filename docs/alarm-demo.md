# Current demo: real ADC data with cloud threshold control

Current mode 2 activates the buzzer control output and LD2 when either EMA input reaches its own applied threshold. Both defaults are 500 ADC counts. NETPIE has separate **Light threshold** and **Temperature input threshold** fields, each from 1–4095 counts. Press **Apply both thresholds** and wait for **Confirmed by STM32**. The **Sound buzzer for 1 second** button runs a separate timed test. Reset restores both limits to 500. See the [cloud control guide](cloud-control.md) for current upload and validation status. Sensor values remain uncalibrated. Earlier modes and results follow for reference.


This mode tests the software alarm, fault reporting, and UART messages. It uses simulated sensor inputs. The operator now reports that the external buzzer works through D7. Sensor checks remain deferred. The direct buzzer connection has no current measurement or electrical validation.

Both boards now run the fault-reporting firmware and repeat this cycle. Each stage lasts ten seconds; it sends a reading every two seconds.

| Test temperature | Alarm | Purpose |
| --- | --- | --- |
| 25°C | OFF | Normal state |
| 31°C | ON | Above the 30°C activation limit |
| Temperature fault | ON | Preserves the preceding active alarm |
| 29.5°C | ON | Remains on between the limits |
| 28°C | OFF | Below the 29°C clearing limit |
| 25°C, light fault | OFF | Light failure does not trigger the temperature alarm |
| Temperature fault | OFF | Reports the fault without inventing a temperature alarm |
| 25°C | OFF | Recovery before the cycle repeats |

The gap between activation and clearing prevents rapid switching near the limit. Light stays fixed at 500. Every message contains `SIM=1`, meaning simulated data. The onboard LD2 LED indicates the local alarm state independently of UART delivery; this is not a buzzer test or proof of cloud delivery.

## Show the UART output

The STM32 connects to the computer through its ST-LINK USB connector. Close any other viewer using that serial port, then run:

```sh
python3 tools/uart_monitor.py --bridge
```

`TEMP_CENTI=3100` means 31°C. `ALARM=1` means ON and `ALARM=0` means OFF. Ctrl+C closes the viewer.

## Show NETPIE

Keep STM32 D8/PA9 connected to ESP32 GPIO18, with GND connected to GND. Power each board through its own USB cable. Keep the ESP32's configured Wi-Fi available.

Open the [Room Guard dashboard](https://portal.netpie.io/p/P636805670405/dash/DH516639617241). The STM32 now sends version-2 messages with a `FAULT` field. The new ESP32 receiver also accepts older version-1 messages. Upload the ESP32 receiver before uploading this STM32 sender; the old receiver cannot decode version 2. With the ESP32 receiver connected, the dashboard should follow the test temperatures and alarm states. Keep the simulated-data label visible. A changing source sequence and recent sample age help establish fresh uploads. A stale dashboard does not prove that the local alarm stopped.

## Build and return to sensor checks

`ROOM_GUARD_DEVICE_TEST=0` in `project/Core/Src/main.c` selects this demonstration. Set it to `1` to return to raw sensor testing. Rebuild and upload after changing it:

```sh
python3 tools/stm32.py build
python3 tools/stm32.py flash
```

The alarm decision module also reports invalid temperature input and preserves its previous alarm state. The demonstration injects simulated faults; version-2 sensor-fault messages now carry that status to the dashboard. `FAULT=1` means temperature fault, `FAULT=2` means light fault, and `FAULT=3` means both. Cloud payloads use JSON `null` for invalid values and explicit fault flags. Faults in this demonstration are injected by software; they do not establish detection of real sensor failures.

## Validation on 7 December 2026

All four native test groups passed, including alarm boundaries and invalid-temperature behavior. The STM32 ARM build and ST-LINK flash verification passed. The build retains three unused-parameter warnings in ST's vendor flash driver. For the earlier four-stage demo, the operator confirmed the requested LED, UART, and NETPIE dashboard checks as passing. This is operator-reported confirmation; the assistant directly observed the UART cycle, but did not independently inspect the dashboard during that earlier run.

The STM32 USB UART output was observed at 25°C/OFF, 31°C/ON, 29.5°C/ON, and 28°C/OFF. All observed frames contained `SIM=1`.

## Fault-reporting update

The UART sender, receiver, and cloud payload tests cover both fault bits, rejection of invalid fault values, older receiver input compatibility, and unavailable cloud readings. Both ARM and ESP32 builds passed. The saved NETPIE widget now shows unavailable sensor readings and retains sample-age reporting. Both updated firmwares passed flash verification (four ESP32 flash-region hashes and STM32 ST-LINK verification). NETPIE directly displayed a current simulated temperature fault with the prior alarm preserved ON. Remaining runtime observations are recorded below.

NETPIE also directly displayed 25°C with light unavailable, alarm OFF, and a current sample age. This verifies independent light-fault presentation without triggering the temperature alarm.

The dashboard recovered to 25°C, light 500, alarm OFF, and a current sample age after the fault stages. The USB UART capture included every distinct simulated temperature/alarm/fault combination, including a temperature fault with alarm OFF. The private local evidence files are `.build/fault-uart-proof.txt`, `.build/temperature-fault-proof.png`, and `.build/light-fault-proof.png`. Screenshots include portal account context; review before sharing.

## Data interruption and recovery check

On 7 December 2026, ST-LINK paused the running STM32 for 25 seconds, then resumed it. The ESP32 stayed powered and connected. No application flash was changed during this check.

Before the pause, the dashboard showed a current sample. During the pause, it retained source sequence 67 and displayed `STALE — last sample 18 seconds`. After resuming the STM32, it advanced to sequence 68 and displayed `Current — sample age 1 seconds` without a page refresh. The stale state and recovery were observed directly in the dashboard.

This verifies the stopped-source case through the current UART bridge and dashboard. It does not verify internet loss, a physically disconnected UART wire, or local alarm operation during an outage: halting the STM32 also halts its alarm logic.

Local screenshots are `.build/uart-interruption-stale-proof.png` and `.build/uart-interruption-recovery-proof.png`. Review account context before sharing.

## Internet interruption and recovery check

The operator turned off the ESP32 phone hotspot while both boards stayed powered. NETPIE showed source sequence 99, alarm ON, and a stale sample age of 15 seconds. During the reported outage, the local STM32 UART advanced beyond that sequence: it showed 28°C/alarm OFF and later 31°C/alarm ON at sequence 129, followed by a simulated temperature fault with the alarm preserved ON. This establishes continuing local simulated alarm decisions while uploads were unavailable. It does not prove physical sensor or buzzer behavior.

After the operator restored the same hotspot, NETPIE advanced from the stale source sequence 99 to sequence 176 and showed `Current — sample age 4 seconds`. No board restart or page refresh was used. Automatic recovery was observed directly. This completes the simulated firmware internet-loss check. Local evidence: `.build/internet-loss-uart-proof.txt` and `.build/internet-loss-stale-proof.png`, and `.build/internet-recovery-proof.png`.

## Progress paragraph for submission

We implemented and tested a simulated alarm system using the STM32 NUCLEO-F411RE, ESP32-S3, and NETPIE. The STM32 sends readings through UART, and the ESP32 uploads them to the dashboard. The alarm activates at 30°C and clears at 29°C. We also tested simulated sensor faults, stale data, and automatic recovery after communication and internet interruptions. During internet loss, the local alarm simulation continued. The current demonstration uses simulated readings and does not control the physical buzzer. Real sensor validation, temperature calibration, and a buzzer driver remain unfinished.

## Four-minute progress demonstration

This is a progress demonstration, not evidence of a finished sensor alarm system. Keep the simulated-data label visible throughout. The repeating cycle has eight ten-second stages. Network delays can shift the display time.

Before starting, connect both boards through USB. Connect STM32 D8/PA9 to ESP32 GPIO18 and GND to GND. Keep the configured hotspot available. Open the NETPIE dashboard. Start the UART viewer with `--bridge` if you plan to show the local messages.

| Time | Action and explanation |
| --- | --- |
| 0:00–0:30 | Show the two boards and the data path. State that the inputs are simulated and the external buzzer is not controlled. |
| 0:30–1:50 | Show one complete cycle. Explain alarm activation, the clearing limit, temperature faults, light faults, and recovery. |
| 1:50–2:20 | Turn off the ESP32 hotspot. Keep both boards powered. Show that UART messages continue while the dashboard becomes stale. |
| 2:20–3:20 | Restore the same hotspot. Show a fresh sample age and an advancing source sequence. Allow time for reconnection. |
| 3:20–4:00 | Explain the remaining sensor work and buzzer driver. Show the source files and test results if time remains. |

Restore the hotspot after any rehearsal. Rehearse this schedule before presenting it. A timed four-minute recording was not produced or reviewed during this session. If recovery takes longer, report that delay rather than hiding stale data.

## Report material still needed

Use the course report requirements in the README. Record the actual team members, their work, and the confirmed deadline. Do not invent individual contributions.

Explain the problem, boards, communication path, alarm rule, message format, and test evidence. Separate simulated tests from real sensor measurements. Include the remaining limitations and the wiring used for each test.

Complete the real hardware work before describing the project as finished. Confirm the instructor interpretation of three sensor or actuator types. Publish the current code and prepare the requested archive when the team authorizes submission.

## Alarm control output on D7

The prepared firmware reserves STM32 PA8, labelled D7 on connector CN9 pin 8, as an active-high alarm control output. ST documents this mapping in [UM1724, Table 16](https://www.st.com/resource/en/user_manual/dm00105823-nucleo-f401re-user-manual-stmicroelectronics.pdf#page=45).

The firmware sets the output latch LOW before enabling the GPIO output. GPIO means a programmable input or output pin. After initialization, an active alarm drives the pin HIGH and a clear alarm drives it LOW. HIGH is a nominal 3.3 V control level. During reset, the pin is not guaranteed to drive LOW. A future driver circuit needs its own resistor to keep the buzzer off during reset.

The output follows the existing alarm decision before UART transmission. Invalid temperature data preserves an already active alarm. The onboard LED follows the same decision. In raw sensor-test mode, D7 stays LOW because that mode does not run the alarm logic.

Leave D7 disconnected until a suitable driver or compatible logic input is available. Do not connect the buzzer directly to D7. This output supplies a control signal, not buzzer power. No new connection to the ESP32 is needed.

PA8 is application-owned in a CubeMX USER CODE section, outside `project.ioc`. Reserve PA8 in future CubeMX changes. The build and native tests passed. After reconnecting ST-LINK, programming and flash verification passed. A debugger read GPIO output and input registers 23 times while the firmware ran. D7 changed LOW, HIGH, then LOW. Its input sense matched its output latch and the onboard LED at every sampled point. This confirms the unloaded chip pin state, not an analog voltage measurement or header continuity test. Buzzer operation and voltage under load are not tested.

## Latest operator result: direct buzzer test

On 7 December 2026, after the D7 firmware upload, the operator reported that the buzzer works. The instructed experimental wiring was S to D7/PA8, minus to STM32 GND, and the middle pin disconnected. S must not also connect to the 3V3 supply.

Record this as operator-observed buzzer operation with the simulated alarm. The assistant did not independently hear the buzzer. Current draw, output voltage under load, and long-term electrical suitability remain unmeasured. Sound alone does not establish that the STM32 pin operates within its ratings. The earlier disconnected-output instructions and unsounded-buzzer descriptions record the preceding state.

This result does not establish real temperature-controlled operation. The firmware still injects test temperatures and faults.

## Return to real sensor checks

The operator requested continued sensor integration. The STM32 was rebuilt and flashed in raw sensor-test mode (`ROOM_GUARD_DEVICE_TEST=1`). Flash verification passed. Initial readings were light 0–4 and temperature 0–8 out of 4095. Wiring confirmation is pending. The buzzer output stays LOW and NETPIE becomes stale in this mode. The prior demo ELF was copied to ignored `.build/stm32-simulated-fallback/room-guard.elf` before this rebuild. Set the mode to zero, rebuild, and flash to restore the simulated demo.

## Demo restored for 8 December presentation

The operator chose the simulated demonstration after the sensor checks. `ROOM_GUARD_DEVICE_TEST=0` was restored, rebuilt, and uploaded on 7 December. All four native test groups and ST-LINK flash verification passed. The ESP32 firmware was unchanged.

A0 passed direct GND and 3V3 tests. The three jumper wires passed individual reference tests. The internal voltage reference stayed stable around 1498–1500 ADC counts. The light module produced mostly low readings with brief covered spikes. The temperature module stayed near full scale, including during warming. These results do not establish working sensor measurements. Module contacts, pin assignment, and module condition remain unresolved.

Before the presentation, unplug both USB cables and remove the temporary A0-to-3V3 test jumper. Keep the real sensors separate from the simulated demonstration. Restore the verified STM32 D8/PA9 to ESP32 GPIO18 connection and shared GND. Power each board through its own USB cable and enable the configured hotspot.

The earlier direct buzzer connection was operator-observed to work: S to D7/PA8, minus to STM32 GND, middle disconnected. Its current and electrical suitability remain unmeasured. Do not describe this as an electrically validated driver design. Its connection is separate from the sensor reference-test wires.

Keep `SIMULATED DATA` visible on NETPIE. Explain that temperature and light inputs and fault conditions are generated by software. Buzzer operation demonstrates the alarm output, not successful real temperature sensing. No new recording or timed rehearsal was produced during restoration.

## Current mode: real ADC pipeline

The operator requested real input signals without temperature calibration. `ROOM_GUARD_DEVICE_TEST=2` reads A0 for light and A1 for the temperature module. It sends the actual ADC counts every two seconds with `SIM=0`. These counts describe electrical inputs, not validated physical measurements.

Version 3 adds `TEMP_RAW` to the version-2 fields. The new ESP32 receiver accepts versions 1, 2, and 3. Raw-mode cloud payloads contain `temperature_mode: "raw"`, `temperature_raw`, and `temperature_centi_c: null`. The dashboard shows counts and approximate voltage from `raw × 3.3 / 4095`. This calculation assumes a 3.3 V ADC supply. It does not establish temperature accuracy or light level in lux.

The raw-data mode disables the temperature alarm and holds D7 and LD2 LOW. There is no justified Celsius threshold for these unconverted readings. Use mode 0 for the separate simulated alarm and buzzer demonstration. Use mode 1 for local ADC diagnostics.

An ADC conversion timeout emits `SENSOR_ADC_ERROR` locally and skips the cloud frame. Without later successful samples, the dashboard becomes stale. A successful ADC conversion alone does not detect a disconnected or faulty sensor. Near-zero or near-full-scale readings remain visible as raw values.

Native tests cover raw-mode round trips, unavailable Celsius values, numeric limits, rejected raw-mode alarm activation, and legacy message compatibility. Both firmware builds passed. The operator confirmed reconnection of both sensors and boards. Both firmwares passed upload verification. The saved dashboard template was deployed and visually inspected. NETPIE directly showed a fresh version-3 sample: temperature input 4090 counts, approximately 3.296 V, and light input 3 counts, approximately 0.002 V. The alarm was labelled disabled. UART frames had `SIM=0` and actual ADC values, including temperature raw 4095 and light raw 10, 8, and 2. The temperature input remains near the ADC limit. These are electrical observations, not calibrated measurements.

For the presentation, say: “The STM32 reads the actual sensor input voltages. It sends the raw ADC values through UART to the ESP32. The ESP32 uploads them to NETPIE. The displayed voltages are approximate. Temperature conversion and reliable sensor response remain unfinished.”

The UART capture is `.build/raw-pipeline-uart-proof.txt`. It includes buffered earlier demo messages before the new version-3 frames. Only the version-3 `SIM=0` messages establish this raw-mode result. The dashboard screenshot is `.build/raw-pipeline-dashboard-proof.png`. Review account context before sharing screenshots.

Mode 2 is installed. To show the earlier alarm and buzzer demonstration, change `ROOM_GUARD_DEVICE_TEST` to 0, rebuild, and flash. The updated ESP32 receiver accepts both modes. Keep the simulated-data label visible for mode 0. Do not describe mode-0 buzzer activation as a reaction to the real sensor readings.

## Fast local UART display

The operator reported corrected sensor wiring and verified that darkness raises the light count and heating raises the temperature count. These are operator observations, not temperature calibration.

Mode 2 now prints local ADC diagnostics every 100 ms while retaining two-second bridge messages. The local output includes `LIGHT_RAW`, `TEMP_RAW`, `LIGHT_MV_EST`, `TEMP_MV_EST`, `VREF_RAW`, and uptime `MS`. Estimated millivolts use a nominal 3.3 V supply. Divide an mV value by 1000 to express volts. These values are not °C or lux.

Run this command for the fast local display:

```sh
python3 tools/uart_monitor.py
```

Use `--bridge` only to inspect the slower messages sent to the ESP32. Close other serial viewers before starting the monitor. Ctrl+C releases the serial port. The firmware runs independently of the viewer.

All four native test groups, the ARM build, and flash verification passed. A local capture contained 51 fresh diagnostic samples with minimum, median, and maximum intervals of 100 ms. Evidence is `.build/uart-fast-proof.txt`. Raw-data mode still keeps the alarm and buzzer off.

## Light alarm update

The operator requested buzzer activation when light raw exceeds 500. The local decision uses the latest successful 100 ms sensor sample. It does not wait for cloud delivery. At 500 the alarm is OFF, and at 501 it is ON. There is no added hysteresis or mute feature. An ADC conversion failure preserves the previous output and suppresses new cloud samples until acquisition recovers.

The V3 receiver and payload formatter now allow an active alarm with raw data. Temperature remains raw and its Celsius field remains null. The NETPIE widget displays the alarm state and the light rule. Both builds, all four native test groups, and both uploads passed. The boundary tests cover 499, 500, and 501. NETPIE displayed light 5 with alarm OFF and current data. Cover/uncover hardware testing is pending.
