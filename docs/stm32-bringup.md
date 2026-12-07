# STM32 setup and firmware modes

The target is the NUCLEO-F411RE configured in `project/project.ioc`. Current application behavior comes from `project/Core/Src/main.c` and the `room_guard_*` modules. Earlier isolated serial bring-up used fixed V1 messages; the current default sends V6 real-input telemetry.

## Build prerequisites

The command-line helper uses the existing CubeMX sources, startup assembly, STM32F411xE definitions, and flash linker script. It expects these ignored local installations:

- Arm GNU Toolchain 14.3.rel1 at `.tools/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi/`.
- Espressif OpenOCD at `.tools/arduino/data/packages/esp32/tools/openocd-esp32/v0.12.0-esp32-20250707/` for flashing.

These paths came from the original Linux x86-64 development machine. A fresh checkout does not include the tools. On another operating system, use a compatible STM32CubeIDE installation or adapt the helper to an installed native toolchain. Obtain tools from the [Arm toolchain page](https://developer.arm.com/Tools%20and%20Software/GNU%20Toolchain) or the relevant vendor distribution.

From the repository root:

```sh
sh tests/run.sh
python3 tools/stm32.py build
python3 tools/stm32.py flash
```

Build output goes into ignored `.build/stm32/`, including `room-guard.elf`, `.hex`, and `.map`. Flashing programs through ST-LINK, verifies flash, and resets the board. Build before flash so that the uploaded image reflects current source.

For CubeIDE, import the existing `project/` project and build its Debug configuration. Confirm every application module under `Core/Src/` is included. Connect the Nucleo through ST-LINK before uploading.

## Select the operating mode

Edit `ROOM_GUARD_DEVICE_TEST` in `Core/Src/main.c`, then rebuild and flash:

| Mode | Input and output |
| --- | --- |
| `2` (default) | A0/A1 ADC sampled every 100 ms; EMA alarm; V6 bridge telemetry every 1000 ms; threshold and buzzer commands |
| `1` | The same ADC diagnostics on USB serial; no bridge frames or command processing; alarm outputs remain at startup LOW |
| `0` | Simulated temperature and fault sequence; V2 frames every 1000 ms; local alarm at 30°C ON / 29°C OFF; no cloud control |

The simulated cycle advances every five telemetry attempts, so its eight stages nominally take **40 seconds** at the current one-second telemetry period. Older notes describing ten-second stages refer to the previous two-second period.

## Serial output

USART2 uses PA2/PA3 for ST-LINK debug output at **115200 baud, 8N1, no flow control**. USART1 on PA9/PA10 is the separate ESP32 link. See the [link guide](stm32-esp32-link.md) before connecting the boards.

The existing viewer discovers Linux `/dev/serial/by-id/*STLink*` devices:

```sh
python3 tools/uart_monitor.py
python3 tools/uart_monitor.py --bridge
```

Use the first command for 10 Hz diagnostics in modes 1/2, and the second for bridge frames in modes 0/2. Close other readers first; Ctrl+C releases the port. The viewer is Linux-specific. On macOS or Windows, select the ST-LINK virtual serial port in a terminal application with the same serial settings.

Raw counts and estimated millivolts are not calibrated temperature or lux. A displayed line does not prove cloud delivery. Check advancing source sequence and sample age separately on NETPIE.

## Application-owned peripherals

The application configures ADC1 on PA0/PA1, USART1 on PA9/PA10 with receive interrupts, and PA8/D7 as an active-high alarm control output. LD2 mirrors the alarm output. D7 starts LOW. Do not assign these resources to a different function in CubeMX.

Changes in generated `main.c` are kept inside `USER CODE` blocks. Enable CubeMX's Keep User Code option, preserve standalone `room_guard_*` files, and rebuild after regeneration. If moving a peripheral into generated configuration, remove its duplicate application initialization at the same time.

## What each check establishes

Native tests exercise portable alarm, filtering, telemetry, parser, and command behavior. An ARM build checks compilation and linking. Flash verification checks programmed bytes. Only fresh serial output and a physical run establish runtime behavior; hardware checks were not repeated as part of documentation maintenance. Earlier upload and runtime evidence is summarized in the [demo guide](alarm-demo.md#recorded-evidence).
