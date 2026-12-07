# Cloud controls

Remote threshold control and a one-second buzzer button were implemented and tested on 7 December 2026. The user approved this extension to the earlier monitoring-only scope. It is optional for the recorded course requirements.

Open the [Room Guard dashboard](https://portal.netpie.io/p/P636805670405/dash/DH516639617241). Move **Request alarm threshold · ADC counts**, then release it. Wait for **Confirmed by STM32** and check **Applied threshold**. The slider shows a requested value; it is not confirmation. A stale dashboard cannot confirm the board's current state.

The threshold applies to both rounded EMA sensor inputs. Either input at or above the threshold turns on D7 and LD2. Both inputs below it clear the alarm. The range is 1–4095 ADC counts, not °C or lux. The default is 500. An STM32 reset restores 500; the setting is not saved to flash. The simulation mode keeps its existing fixed Celsius rule and does not accept these controls.

## One-second buzzer button

Press **Sound buzzer for 1 second** at the top of the dashboard. Cloud delivery can take several seconds. After the STM32 receives the command, it drives D7 and LD2 HIGH for 1000 ms. It then clears them if the sensor alarm is inactive. The threshold stays unchanged. An active sensor alarm continues after the test ends.

The board uses its own millisecond timer. It does not pause sensing or wait for NETPIE to end the sound. A retry with the same command ID cannot extend or repeat the pulse. A separate click creates a new command ID. Overlapping, distinct commands start a new one-second interval from the latest accepted command.

The button writes `buzzer_request` through the existing `room` datasource. Its OnClick value expression is:

```js
#["room"]["shadow"]["buzzer_supported"] && Date.now() >= #["room"]["shadow"]["sample_unix_ms"] && Date.now() - #["room"]["shadow"]["sample_unix_ms"] < 10000 ? "BUZZ=" + (Date.now() % 4294967295 || 1) + ",MS=1000,BOOT=" + Number("0x" + #["room"]["shadow"]["boot_id"]) + ",EXPIRES=" + (Math.floor(Date.now() / 1000) + 30) : ""
```

The OnInitial action is empty. Opening the dashboard does not sound the buzzer. The request has the same boot, expiry, and source freshness checks as a threshold command. Its UART form is:

```text
BUZZ=123,MS=1000,BOOT=456,EXPIRES=1800000030
```

The parser rejects any duration other than 1000 ms. The dashboard shows **Buzzer test confirmed by STM32 · 1-second pulse** when the board reports the matching command ID. This confirms command acceptance. Cloud sampling and delivery delays can miss the entire one-second ON state. The retained command ID still confirms that the STM32 accepted the test.

## Wiring

Unplug both boards before changing wires. Each board keeps its own USB power.

| STM32 NUCLEO-F411RE | ESP32-S3 | Direction |
| --- | --- | --- |
| D8 / PA9 | IO18 | Sensor data and confirmation to ESP32 |
| D2 / PA10, CN9 pin 3 | IO17 | Threshold command to STM32 |
| GND | GND | Common ground |

Do not connect power pins between the boards. The user confirmed adding IO17 to D2 before the firmware uploads. ST documents D2/PA10 in [UM1724, Table 16](https://www.st.com/resource/en/user_manual/dm00105823-nucleo-f401re-user-manual-stmicroelectronics.pdf#page=45). ESP32 pin routing follows [Espressif's UART documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/uart.html).

## Command and confirmation

The ESP32 keeps the existing verified HTTPS connection. It reads its Shadow about two seconds after the previous successful poll finishes. Failed polls retry after 15 seconds. Uploads still target 1 Hz; HTTPS calls and polling reduce the actual rate. The separate UART reader keeps the latest sample during network waits. STM32 sensing and alarm decisions do not depend on either cloud operation.

The dashboard's existing `room` datasource has Read Shadow and Write Shadow access. No new credential or broader permission was added. The slider has these settings:

| Setting | Value |
| --- | --- |
| Caption | Request alarm threshold · ADC counts |
| Minimum / maximum / step | 1 / 4095 / 1 |
| Initial value | 500 |
| OnStop action | Write Shadow on `room`, field `threshold_request` |
| OnStart / OnSlide / OnInitial | Empty; no command is sent on page load |

The OnStop value expression is:

```js
"SET=" + (Date.now() % 4294967295 || 1) + ",THRESHOLD=" + Math.round(value) + ",BOOT=" + Number("0x" + #["room"]["shadow"]["boot_id"]) + ",EXPIRES=" + (Math.floor(Date.now() / 1000) + 30)
```

The Disable Slider expression is:

```js
!#["room"]["shadow"]["threshold_applied"] || Date.now() < #["room"]["shadow"]["sample_unix_ms"] || Date.now() - #["room"]["shadow"]["sample_unix_ms"] > 10000
```

NETPIE reevaluates expressions through its datasource updates. The ESP32 independently checks source freshness before forwarding a command, even if a slider remains enabled while its data ages. The status widget has its own timer for stale data.

The Shadow request is one string, for example:

```text
SET=123,THRESHOLD=1200,BOOT=456,EXPIRES=1800000030
```

`SET` is a nonzero 32-bit request ID. `BOOT` is the current ESP32 boot ID in decimal; the existing telemetry shows the same ID in hexadecimal. `EXPIRES` is a Unix timestamp in seconds. The ESP32 accepts an expiry strictly after its current time and at most 30 seconds ahead. Keep the dashboard computer clock correct. A matching ESP32 boot and a fresh STM32 sample with control support are also required.

The ESP32 forwards the exact string with a newline over UART. Both boards use the portable parser in `esp32/room_guard_cloud/control.h`. The STM32 receives bytes through an interrupt and a bounded queue; its main loop applies valid commands. The STM32 has no real-time clock, so expiry and ESP32 boot checks belong to the ESP32. Invalid, incomplete, corrupt, and overlong command lines do not change the setting.

V4 telemetry adds `,THRESHOLD=n,CMD=id` to the raw V3 frame. Current V5 telemetry also adds `,BUZZ=id,TEST=0|1`. Both line buffers allow 191 bytes plus the terminator. The ESP32 still accepts V1–V4. V1–V3 have no threshold confirmation. V1–V4 do not support the buzzer button. Current V5 samples publish:

| Shadow field | Meaning |
| --- | --- |
| `threshold_request` | Latest dashboard request; preserved by telemetry merges |
| `threshold_applied` | Threshold reported by the STM32 |
| `threshold_command_applied` | Threshold request ID reported by the STM32. It is 0 after STM32 reset. |
| `buzzer_request` | Latest one-second test request |
| `buzzer_command_applied` | Buzzer request ID reported by the STM32. It remains after the pulse ends. |
| `buzzer_test_active` | Whether the test pulse was active at the sample time |
| `buzzer_supported` | Whether the STM32 sends V5 control data |

Retries stop after confirmation or expiry. The ESP32 remembers a completed request during its own boot and does not replay it after an STM32 reset. An ESP32 reset changes its boot ID, which invalidates saved requests. There is no command queue or persistent threshold storage.

NETPIE's [Device API](https://docs.netpie.io/en/device-api.html) documents Shadow GET and merge PUT. Its [dashboard guide](https://docs.netpie.io/dashboard.html) documents Write Shadow and slider OnStop actions. Shadow responses are bounded to 3071 decoded bytes; a larger response is rejected. Keep unrelated large data out of this device Shadow. Continuous operation at these demo rates exceeds NETPIE's [free monthly quotas](https://docs.netpie.io/quota-netpie.html).

## Validation

Local checks:

```sh
sh tests/run.sh
python3 tools/stm32.py build
sh tools/esp32.sh compile-check
```

All six native test groups and both firmware builds passed. The configured ESP32 build also passed. Both boards were uploaded and flash verification passed. The STM32 retains three existing unused-parameter warnings in ST's flash driver.

Live checks:

| Check | Observed result |
| --- | --- |
| HTTPS command, 1200 counts | Matching applied threshold and request ID reached NETPIE |
| Actual dashboard slider, 1227 counts | STM32 confirmed 1227 with the matching request ID |
| Actual dashboard slider, 1 count | Alarm ON; debugger read threshold 1 and GPIOA output `0x120`, confirming PA8/D7 and PA5/LD2 HIGH |
| Physical buzzer | User confirmed that the buzzer sounded during the 1-count test |
| Expired request | Threshold and confirmation stayed unchanged; fresh samples continued |
| Wrong ESP32 boot ID | Threshold and confirmation stayed unchanged; fresh samples continued |
| Out-of-range request, 4096 | Threshold and confirmation stayed unchanged; fresh samples continued |
| Return to 500 | Confirmed through NETPIE; alarm OFF |
| STM32 reset | Debugger read threshold 500, command ID 0, and GPIOA output 0 |
| Reset before request expiry | After a confirmed 1200-count request, reset restored 500; fresh samples stayed at 500 with command ID 0 while the completed request was still valid |
| Actual buzzer button | Matching command ID reached NETPIE. The threshold stayed at 500 and the alarm returned OFF. |
| Buzzer pulse timing | 800 debugger samples captured exactly one D7 pulse. The first HIGH to first LOW interval was 1007 ms at about 22 ms sampling intervals. No repeated pulse appeared. |
| Physical one-second test | User requested another press and then confirmed hearing one short beep. The second request had a new command ID. |
| Pulse unit tests | 999/1000 ms boundary, repeated IDs, timer wrap, and an active sensor alarm passed. |
| Saved dashboard | Applied threshold and confirmation remained after a full reload |

NETPIE briefly returned HTTP 422 to the host's unchanged read request, while device uploads also stopped refreshing the dashboard. Requests recovered without any credential or firmware change. A subsequent 500-count cloud command was confirmed. The cause remains unknown; this is an observed recovery, not a diagnosed service fix. During the interruption, an STM32 reset restored local alarm operation at 500 and cleared the outputs while the dashboard remained stale.

The buzzer observation confirms this demonstration's behavior. Electrical load measurements and temperature calibration remain outside this change. An existing process owned the STM32 USB serial port during verification; it was left running. Debugger memory and GPIO reads supplied independent board evidence instead.
