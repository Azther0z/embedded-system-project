# STM32 to ESP32 serial link

Current cloud-control update: the user added ESP32 IO17 → STM32 D2/PA10. USART1 now receives threshold and one-second buzzer commands. V6 raw telemetry reports both command IDs, separate light and temperature input limits, and the buzzer test state. Sensor sampling remains 10 Hz; telemetry targets 1 Hz. See the [cloud control guide](cloud-control.md) for the current wiring and verified behavior. The earlier one-way setup below is historical.

Current update: mode 2 sends version-3 raw ADC messages with `SIM=0` and a trailing `TEMP_RAW=0..4095`. The ESP32 accepts versions 1–3. Raw-only messages cannot activate the alarm. Their cloud Celsius value is null, and the dashboard displays counts and approximate volts. Both firmwares were uploaded and live raw data was observed on NETPIE. See [current mode and limits](alarm-demo.md#current-mode-real-adc-pipeline).

Update on 7 December 2026: the current STM32 fault demo sends version-2 frames. The ESP32 receiver accepts versions 1 and 2. Version 2 adds a required trailing `,FAULT=n` before the newline: bit 0 means invalid temperature and bit 1 means invalid light. Values 0–3 are accepted. Old version-1 messages imply no reported sensor faults. Invalid values become JSON `null` with explicit `temperature_fault` and `light_fault` flags. The current demonstration injects faults in software, not through physical sensor disconnects. See [alarm and fault demo](alarm-demo.md). Earlier version-1 evidence follows.

Status: the STM32 firmware now builds with the project-local Arm GNU compiler, uploads through ST-LINK, and passes flash verification. Three running debug frames were observed with sequences 5, 6, and 7 at 12, 14, and 16 seconds. The configured ESP32 receiver was uploaded directly with Espressif esptool; all four image hashes verified. Three HTTP 200 bridge uploads and current dashboard values (25°C, light 500) confirm the wired link forwards simulated STM32 readings to NETPIE.

## What to do first

Plug the Nucleo into the computer through its ST-LINK USB connector. Keep the ESP32 connected through its existing USB cable. Do not connect jumper wires while either board has power.

The Nucleo ST-LINK connector uses a Mini-USB cable on this board family. A charging-only cable will not expose the board to the computer. Confirm the connector shape rather than forcing a plug.

The computer detects ST-LINK/V2.1 and the ESP32 USB serial bridge. CubeIDE could not be opened, so the user requested a command-line workaround. Official Arm GNU Toolchain 14.3.rel1 was downloaded into ignored `.tools/`; its SHA-256 matches Arm's published checksum. No system-wide installation was used.

Build and upload without CubeIDE:

```sh
python3 tools/stm32.py build
python3 tools/stm32.py flash
```

The helper uses the existing CubeMX startup file, linker script, HAL sources, and STM32F411xE settings. Output goes to ignored `.build/stm32/`. Flashing uses the existing project-local OpenOCD from the Espressif tools package with its ST-LINK and STM32F4 targets. The full ARM build passes; three unused-parameter warnings originate in ST's HAL flash driver.

Compiler source: [Arm GNU Toolchain](https://developer.arm.com/Tools%20and%20Software/GNU%20Toolchain), release 14.3.rel1, archive `arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi.tar.xz`.

## Two wires

Disconnect both USB cables before wiring. Use these two connections only:

| Nucleo F411RE | ESP32-S3 |
| --- | --- |
| D8 / PA9, CN5 pin 1 | GPIO18, often labelled 18 or IO18 |
| GND | GND |

GPIO18 means the pin carrying that printed GPIO label, not the eighteenth header position. The carrier photo shows GPIO18 and GND labels. The user has confirmed the two-wire connection. Do not connect 5V, 3V3, or any other power pins between the boards. Each board gets power from its own USB cable. This link uses 3.3 V logic and a common ground.

PA9/D8 is listed in [ST's Nucleo-64 manual](https://www.st.com/resource/en/user_manual/DM00105823.pdf). ESP32-S3 UART signals can be routed through the GPIO matrix, as described in [Espressif's hardware guide](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html). These documents do not confirm a clone carrier's header labels.

## Firmware

The STM32 application owns USART1 TX on PA9 in `Core/Src/room_guard_uart.c`. The module explicitly configures its clock and alternate function. `main.c` calls it from USER CODE sections and sends the existing version-1 message every two seconds. USART2 remains available for the ST-LINK debug output. All readings still have `SIM=1`; no sensor or buzzer is configured.

PA9 and USART1 are reserved by application code, outside `project.ioc`. Do not assign either to another peripheral in CubeMX. If USART1 is later moved into CubeMX, remove the application-owned initialization at the same time. Keep the standalone source files included after regeneration.

The ESP32 uses UART1 RX on GPIO18 and TX on GPIO17 at 115200 baud, 8 data bits, no parity, one stop bit. The return wire carries the threshold command described in the cloud control guide. A separate task reads UART while the network task waits on HTTPS. A one-element queue keeps only the latest valid sample.

The parser requires the existing field order, numeric limits, and newline terminator. It rejects invalid characters, extra fields, unsupported versions, and overlong lines. It discards a damaged line through the next newline before accepting another line. Repeated source sequence/uptime pairs do not refresh the reading. This is framing and range checking; it is not a checksum or delivery acknowledgement.

Only new samples received less than ten seconds ago are eligible for upload. The cloud timestamp records receipt of the STM32 sample, not the later upload time. If UART stops, the ESP32 stops refreshing the Shadow; the dashboard age continues and becomes STALE. Samples received before network time is valid are not uploaded. After network recovery, the bridge uses the latest recent sample rather than replaying an offline queue.

`boot_id` identifies the ESP32 boot. `sequence` and `source_uptime_ms` come from the STM32 and can restart when the STM32 resets. A changed sequence alone is not proof of a new ESP32 boot.

## Build and hardware checks

1. Run `sh tests/run.sh` and `sh tools/esp32.sh compile-check`. The latter uses blank configuration and must not be uploaded for a network test.
2. Build the existing `project` in STM32CubeIDE. Confirm `room_guard.c` and `room_guard_uart.c` are included. Upload to the Nucleo through ST-LINK.
3. Build the configured ESP32 sketch with `sh tools/esp32.sh build`, then upload the configured image through its detected serial port. Keep compiler diagnostics private when using actual configuration.
4. Verify consecutive STM32 messages on its debug port and successful `STM32 sample upload HTTP status: 200` messages on the ESP32 debug port. Verify changing sample sequences on the dashboard, with SIMULATED DATA visible.
5. Disconnect power from the Nucleo only. Keep the ESP32 powered. The last sample must become STALE after ten seconds; the ESP32 must not generate substitute readings. Restore Nucleo power and verify fresh samples resume.
6. Toggle the hotspot and verify recovery with the UART reader still running. The cloud-only recovery check does not establish the new bridge's hardware behavior.

The host syntax check does not replace the STM32 ARM build or these physical checks. No end-to-end link pass is claimed until both boards run this firmware with the checked wiring.

## Runtime evidence from this session

- STM32 ARM build: text 8,624 bytes, initialized data 108 bytes, BSS 2,212 bytes. The generated link script also reserves heap and stack.
- ST-LINK programming and flash verification passed.
- STM32 USB output contained consecutive source sequences 5, 6, 7 with uptime 12,000, 14,000, 16,000 ms, temperature 2500, light 500, alarm 0, SIM 1.
- ESP32 configured build passed: 1,065,503 bytes flash and 45,296 bytes global RAM. Direct esptool programming verified all four image hashes. Arduino CLI upload attempts had failed with serial permission errors.
- Three receiver HTTP 200 responses were observed. A refreshed dashboard showed the same STM32 values, source sequence 95, and sample age two seconds.
- A controlled STM32 halt/reset completed. After restart the dashboard showed a fresh source sequence 2, later advancing to 14 without another dashboard refresh. The stale interval during this new bridge test was not captured. A second halt attempt failed to open ST-LINK and made no verified change; do not count that attempt as a pass.
- Full sensor, buzzer, UART interruption/stale, and hotspot recovery checks on the new bridge remain open. Earlier cloud-only stale and hotspot checks do not replace them.
