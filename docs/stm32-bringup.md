# STM32 serial bring-up

Status: the initial isolated check was skipped. The STM32 has since been built, flashed with verification, and observed sending three valid USB debug frames during the [serial link milestone](stm32-esp32-link.md). The ESP32 also forwards those simulated readings to NETPIE.

This first implementation checks the generated NUCLEO-F411RE project and its existing serial output. It does not measure sensors, drive a buzzer, connect an ESP32, or contact the cloud.

## Build and run

1. Open the existing `project` project in STM32CubeIDE. If it is not listed, import the existing project from the repository's `project/` directory.
2. Build the Debug configuration. Confirm that `Core/Src/room_guard.c` appears in the build. The existing project includes the `Core` source directory, so no extra source path should be necessary; refresh the project if the new file is not visible.
3. Connect the Nucleo board through its ST-LINK USB connection and upload/run the firmware using the existing IDE setup.
4. Open the board's ST-LINK virtual serial port, if exposed by the board/host setup, at **115200 baud, 8 data bits, no parity, 1 stop bit, no flow control**. Select the port that appears when connecting this board. Close any other program holding the same port.
5. Observe one line about every two seconds. Successful UART transmission also toggles the onboard green LD2 LED.

The generated USART2 setup uses PA2 TX and PA3 RX. This step relies on the board's USB serial routing; if no data appears, verify that routing against the exact board manual. Do not connect the ESP32 to these pins for this check. The separate ESP32 UART remains to be configured later.

Example output:

```text
V=1,SEQ=0,MS=2000,TEMP_CENTI=2500,LIGHT=500,ALARM=0,SIM=1
V=1,SEQ=1,MS=4000,TEMP_CENTI=2500,LIGHT=500,ALARM=0,SIM=1
```

Exact `MS` values can differ. Temperature, light, and alarm remain fixed in this step. **`SIM=1` means simulated data, including the alarm value.** The blinking LED now requires successful sends on both UART outputs; it is not an alarm or proof that a receiver got the message.

## Message format, version 1

Each message is ASCII text ending with a newline (`\n`). No NUL byte is transmitted. Field order is fixed for this version.

| Field | Meaning |
| --- | --- |
| `V` | Format version, currently 1 |
| `SEQ` | Unsigned 32-bit send-attempt counter, starting at zero |
| `MS` | Unsigned 32-bit milliseconds since startup |
| `TEMP_CENTI` | Signed integer hundredths of a degree Celsius; 2500 represents 25°C |
| `LIGHT` | Relative raw 12-bit reading, 0–4095; not lux |
| `ALARM` | 0 or 1; currently a fixed simulated value |
| `SIM` | 1 for simulated readings; 0 is reserved for real readings later |

Integer temperature formatting avoids requiring floating-point `printf` support. The format's numeric range is not a claim about sensor accuracy or operating range. Sequence and millisecond counters wrap and reset on a device restart; neither is a wall-clock timestamp. The future bridge must track receipt of new messages rather than repeatedly upload an old frame as fresh data.

The main loop schedules sends using elapsed milliseconds rather than a two-second blocking delay. Each send has a 20 ms timeout. A failed send does not stop the loop, and the sequence counter advances so a later receiver can notice a gap. Formatting errors and short buffers return no frame. There is no acknowledgement or delivery guarantee in this step.

## Verification

Run the portable formatter tests from the repository root:

```sh
sh tests/run.sh
```

These tests need a host C compiler (`cc`, or set `CC`). They check the message contract, signed values, counter limits, invalid fields, and truncation handling. They do not prove that the firmware links, runs, or reaches the serial port.

Hardware acceptance checks still to run:

- Debug firmware builds and uploads successfully in CubeIDE.
- Consecutive complete lines arrive approximately every two seconds, with `SIM=1`.
- Resetting the board restarts the sequence counter.
- No sensor, buzzer, or external UART wiring is needed.

## CubeMX regeneration

All edits to `main.c` are inside `USER CODE` sections. `project.ioc`, peripheral initialization, and HAL files have not been edited for this step. Keep CubeMX's “Keep User Code” setting enabled. The standalone `room_guard.c` and `room_guard.h` files live under `Core`; verify they remain present and included after regeneration, then rebuild.

## Next work

The ESP32 cloud-only milestone is complete. The dedicated USART1 sender and ESP32 receiver are now prepared. Follow [STM32-to-ESP32 link setup](stm32-esp32-link.md) for wiring, builds, and hardware checks. The original isolated USB serial check remains skipped; no physical link pass is implied.
