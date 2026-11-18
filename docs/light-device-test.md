# Minimal STM32 device test

The STM32 runs a local USB UART test. UART is the serial connection that carries text to the computer. The ESP32 and cloud are outside this test.

The firmware build and flash verification passed. The terminal viewer receives a line every half-second. The operator later reported a sustained covered light reading and audible buzzer sound from a separate power test. Temperature response remains unconfirmed.

## Breadboard connections

Disconnect both USB cables before changing wires. Connect STM32 3V3 to one breadboard power rail. Connect STM32 GND to another rail. Use the same continuous rail sections for the module connections. Some breadboards split their power rails in the middle.

Each module pin must occupy a separate numbered row. Adjacent holes within a numbered row can be connected internally. Do not put all three module pins into the same connected row.

The supplied sensor photos match the common KY-018 and KY-013 style. Their front faces show `S` and `−`. The middle pin is the supply pin in this layout. This identification uses the photos and reference layouts, rather than a printed model number.

| Connection | Light module | Temperature module |
| --- | --- | --- |
| Signal | S to STM32 A0 / PA0 | S to STM32 A1 / PA1 |
| Supply | Middle pin to 3V3 rail | Middle pin to 3V3 rail |
| Ground | Minus pin to GND rail | Minus pin to GND rail |

Use 3.3 V for both modules. Do not use 5 V on these analog inputs. These are raw response tests. They do not establish temperature accuracy or light level in lux.

References: [KY-018 light module](https://sensorkit.joy-it.net/en/sensors/ky-018) and [KY-013 thermistor module](https://sensorkit.joy-it.net/en/sensors/ky-013).

## Show readings on screen

Reconnect the Nucleo through its ST-LINK USB connector. Close other programs that read its serial port. Run this command in a terminal on this computer:

```sh
python3 /home/azther0z/Desktop/embedded-system-project/tools/uart_monitor.py
```

The viewer finds the connected Nucleo and uses 115200 baud. Ctrl+C stops the viewer and releases the port. The firmware prints this format:

```text
LIGHT_RAW=1234,TEMP_RAW=2100,MS=5000
```

Those numbers are an example, not measurements. `MS` is the number of milliseconds since the STM32 started. It helps identify old buffered lines. A changing number on an unconnected input does not prove sensor operation.

Cover and uncover the light disc. A clear, repeated change must follow those actions. Warm the thermistor bead gently between fingers. The temperature raw value must change consistently. Do not apply flame or a hot tool. Record actual readings and the actions that caused them.

## Buzzer test

The photographed buzzer resembles a KY-012 active buzzer. The [Joy-IT reference](https://www.sensorkit.joy-it.net/en/sensors/ky-012) specifies 3.3–5 V and up to 30 mA. Its `S` pin supplies the buzzer. Its middle pin is unused in that reference layout. Confirm a matching layout before connecting an unmarked replacement.

For a separate brief power test, connect buzzer S to the 3V3 rail and buzzer minus to the GND rail. Leave its middle pin disconnected. Make these connections with USB power disconnected. Apply power briefly and listen, then disconnect power. Record the result as a manual buzzer power test.

Do not connect this buzzer directly to a STM32 GPIO output for automatic switching. A suitable driver is needed for that test. This firmware does not switch the buzzer and does not report a false buzzer pass on UART.

## Firmware and current evidence

`room_guard_device_test.c` reads ADC1 channels 0 and 1 through PA0 and PA1. ADC means analog-to-digital converter. It converts voltage into a number from 0 to 4095. Each conversion has a ten-millisecond timeout. A timeout prints `SENSOR_ADC_ERROR` instead of a reading.

`ROOM_GUARD_DEVICE_TEST=1` in `main.c` selects this local test. The test sends no frames to the ESP32. The dashboard will become stale. Set the switch to zero, rebuild, and flash to restore the simulated board-to-cloud link.

```sh
python3 tools/stm32.py build
python3 tools/stm32.py flash
```

The current build uses 8,744 bytes of code, 92 bytes of initialized data, and 2,052 bytes of BSS. Flash verification passed. The viewer received current timestamps at 500-millisecond intervals. Light values remained near zero. Temperature input values appeared, but temperature sensor wiring was not confirmed. Neither physical sensor test passes on that evidence alone.

## End-of-session observations

The operator confirmed the intended sensor connections to A0 and A1, shared 3V3, and shared GND. Both inputs read near 4095 during a temporary 3.3 V input test, according to the operator. The operator later clarified that the covered light reading stayed around 30–40. The buzzer produced sound during the separate supply power test.

The temperature reading remained mostly zero. Touching the warmed bead produced values around 30–50 for about three half-second readings. That brief response does not establish working temperature sensing. No multimeter was available, and investigation stopped at the user's request.

The last diagnostic instruction temporarily moved the temperature module onto A0 using the light module's wiring. Inspect the actual connections before restarting tests. The [progress submission](progress-2026-11-18.md) distinguishes the verified UART bridge, operator observations, and unfinished work.
