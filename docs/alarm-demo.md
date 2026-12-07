# Room Guard demonstration and evidence

Use the current default **mode 2** to show actual ADC input counts, a local alarm, and cloud controls. Counts are uncalibrated: do not present the temperature input as °C or light as lux. Mode 0 remains a separate simulated temperature/fault demonstration.

## Prepare the current demonstration

1. Inspect the [sensor wiring](light-device-test.md) and the [bidirectional UART link](stm32-esp32-link.md) with both boards unpowered. Use a suitable buzzer driver; the earlier direct connection has not been electrically validated.
2. Confirm `ROOM_GUARD_DEVICE_TEST=2`, build and upload the intended STM32 image, and upload a configured ESP32 image if needed. A repository setting does not identify the installed firmware.
3. Power each board by USB and enable the configured Wi-Fi network.
4. Open the [Room Guard dashboard](https://portal.netpie.io/p/P636805670405/dash/DH516639617241). Confirm live uncalibrated input labels, an advancing source sequence, and recent sample age.
5. Open local serial diagnostics if useful. The provided monitor is Linux-specific; other hosts can use a serial terminal at 115200 baud, 8N1.

## Current behavior to explain

The STM32 samples A0/A1 every 100 ms and applies EMA smoothing with alpha = 2/11. Either rounded EMA count at or above its own applied threshold turns on D7 and LD2; both must fall below their own limits to clear. Each default threshold is 500 counts, without hysteresis. Each limit supports 1–4095 counts and resets to 500 after STM32 restart. Both values travel in one paired request.

Enter both dashboard thresholds, press **Apply both thresholds**, and wait for **Confirmed by STM32**. Draft field values alone do not prove application; check both applied values and the matching command ID. The [Next.js dashboard](../dashboard/README.md) offers equivalent live controls and a separate browser-only demo. Press **Sound buzzer for 1 second** to request a locally timed 1000 ms pulse. It leaves both thresholds unchanged. An active sensor alarm can keep the output on after the test expires. See the [control guide](cloud-control.md) for protocol and confirmation details.

STM32 telemetry and cloud uploads target 1 Hz. HTTPS and command polling affect actual dashboard cadence. A quiet dashboard does not prove that the local alarm stopped.

## Four-minute presentation plan

| Time | Action |
| --- | --- |
| 0:00–0:35 | Show the boards, sensor inputs, UART data path, and NETPIE. State that readings are ADC counts. |
| 0:35–1:20 | Cover/uncover the light module and gently warm the thermistor if repeatable. Compare original and EMA counts. |
| 1:20–2:00 | Request thresholds chosen from current readings; wait for applied confirmation and explain the local output. |
| 2:00–2:30 | Request the one-second test and show acceptance. Explain that cloud delivery may miss its ON interval. |
| 2:30–3:30 | If rehearsed, interrupt and restore Wi-Fi while both boards stay powered. Show continued local readings and stale/fresh dashboard behavior. |
| 3:30–4:00 | State calibration and electrical limits, show test results, and identify each member's actual work. |

Choose thresholds from the measured input ranges rather than assuming 500 will always produce a visible transition. Restore the agreed thresholds and Wi-Fi afterward. Reconnection can exceed this time allowance; rehearse and report real delays. No completed four-minute recording is claimed here.

## Optional simulated fault demonstration

Select mode 0, rebuild, and flash to show injected temperature and light faults independently of physical sensor behavior. Keep **SIMULATED DATA** visible. Remote controls are not processed in this mode.

| Stage | Simulated input | Alarm result |
| --- | --- | --- |
| 1 | 25°C | OFF |
| 2 | 31°C | ON |
| 3 | Temperature fault | Preserves ON |
| 4 | 29.5°C | Remains ON between limits |
| 5 | 28°C | OFF |
| 6 | 25°C, light fault | OFF |
| 7 | Temperature fault | Preserves OFF |
| 8 | 25°C | Recovery |

Light is fixed at 500. Simulation uses 30°C ON / 29°C OFF hysteresis and V2 frames with `SIM=1`. Fault bit 0 means invalid temperature and bit 1 invalid light; unavailable cloud readings become null. These software-injected faults do not establish physical sensor-disconnection detection.

Each stage spans five telemetry attempts. At the current one-second period that is about five seconds per stage and 40 seconds per cycle. Earlier evidence used two-second frames and ten-second stages. Restore mode 2, rebuild, and flash after using the fallback.

## Recorded evidence

The following summarizes previous project records from 18 November and 7 December 2026. It preserves the distinction between measured, observed, and operator-reported results. Documentation maintenance does not repeat these physical checks.

| Check | Recorded outcome and scope |
| --- | --- |
| Native checks and firmware builds | Earlier records report six native groups and both firmware builds passing after cloud controls were added. STM32 builds retained three vendor flash-driver unused-parameter warnings. |
| Programming | STM32 ST-LINK verification and ESP32 image hash checks passed in earlier sessions. |
| Simulated serial/cloud cycle | UART and NETPIE showed alarm ON/OFF, independent temperature/light faults, and recovery with the simulation label. |
| Stopped STM32 source | With STM32 halted for 25 seconds, NETPIE retained sequence 67 and showed age 18 seconds/stale. Resume produced sequence 68 and age one second. Halting the CPU also halts local alarm logic. |
| Internet interruption | During an operator-controlled hotspot outage, local simulated UART/alarm transitions continued beyond stale cloud sequence 99. After restoration, NETPIE advanced to sequence 176 with age four seconds. This established the simulated outage case. |
| Real ADC bridge | Earlier V3 frames with `SIM=0` reached NETPIE; one sample showed temperature input 4090 counts and light 3 counts. These were electrical readings, not calibration evidence. |
| Sensor response | Operator later reported corrected wiring, rising light counts in darkness, and rising temperature counts under heating. No calibrated °C or lux accuracy was established. |
| Fast diagnostics | A recorded capture contained 51 fresh local samples at 100 ms intervals. |
| Threshold return path | Actual dashboard requests were confirmed by STM32. At threshold 1, debugger GPIO reads showed D7/LD2 HIGH; the operator reported audible sound. Reset restored 500 and command ID 0. |
| Separate limits | Later V6 firmware uploads passed verification. The dashboard applied light 1200 / temperature 1800, then light 1300 with temperature unchanged. An invalid temperature limit of 4096 changed neither applied value nor command ID. |
| One-second test | Matching command ID reached NETPIE; debugger sampling captured a single pulse measured as 1007 ms at roughly 22 ms sampling intervals. A later separate request produced one short beep according to the operator. |
| Invalid commands | Expired, wrong-boot, and out-of-range requests left the applied threshold unchanged while fresh samples continued. |

Detailed threshold/buzzer results remain in [cloud-control validation](cloud-control.md#validation). The [18 November note](progress-2026-11-18.md) retains the earlier incomplete sensor investigation.

Earlier private evidence paths include `.build/fault-uart-proof.txt`, `.build/temperature-fault-proof.png`, `.build/light-fault-proof.png`, `.build/uart-interruption-stale-proof.png`, `.build/uart-interruption-recovery-proof.png`, `.build/internet-loss-uart-proof.txt`, `.build/internet-loss-stale-proof.png`, `.build/internet-recovery-proof.png`, `.build/raw-pipeline-uart-proof.txt`, `.build/raw-pipeline-dashboard-proof.png`, and `.build/uart-fast-proof.txt`. These ignored artifacts may exist only on the original development machine. Review account context before sharing screenshots; their filenames do not prove they are present in a fresh checkout.

## Submission paragraph

We implemented a two-board monitoring and alarm prototype using an STM32 NUCLEO-F411RE, ESP32-S3, and NETPIE. The STM32 samples and smooths light and temperature-module ADC inputs, controls a local threshold alarm, and sends telemetry over UART. The ESP32 forwards fresh samples to NETPIE and returns threshold and one-second buzzer requests. Earlier tests recorded command confirmation, simulated sensor faults, and stale-data recovery. Current sensor values are uncalibrated counts; temperature calibration, buzzer electrical validation, and the final timed rehearsal remain outstanding.

## Report checklist

Use the course deliverables in the [README](../README.md#course-deliverables). Describe the actual wiring, processing, message contract, command confirmation, and failure behavior. Keep simulated tests separate from physical sensor evidence. Include actual team members and individual responsibilities, confirm the deadline and instructor interpretation of sensor/actuator types, and prepare the requested source archive. Do not infer individual contributions solely from commits or invent measurement results.
