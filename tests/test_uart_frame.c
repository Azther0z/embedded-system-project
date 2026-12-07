#include "uart_frame.h"
#include "telemetry.h"
#include "room_guard.h"
#include <assert.h>
#include <stdio.h>

static bool feed(BridgeLineReader *reader, const char *text, BridgeReading *out)
{
  bool accepted = false;
  while (*text) if (feedBridgeByte(reader, (unsigned char)*text++, out)) accepted = true;
  return accepted;
}

int main(void)
{
  const char *valid = "V=1,SEQ=4294967295,MS=12,TEMP_CENTI=-32768,LIGHT=4095,ALARM=1,SIM=1";
  BridgeReading r = {0};
  assert(parseBridgeFrame(valid, &r));
  assert(r.sequence == UINT32_MAX && r.temperature_centi_c == INT16_MIN);
  assert(r.light_raw == 4095 && r.alarm == 1 && r.simulated == 1);
  const char *invalid[] = {
    "V=2,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1",
    "V=1,SEQ=4294967296,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1",
    "V=1,SEQ=-1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=32768,LIGHT=4,ALARM=0,SIM=1",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=-32769,LIGHT=4,ALARM=0,SIM=1",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4096,ALARM=0,SIM=1",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=2,SIM=1",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=2",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1,EXTRA=1",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=",
    "", "V=1"
  };
  for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
    assert(!parseBridgeFrame(invalid[i], &r));
    assert(r.sequence == UINT32_MAX);
  }
  BridgeLineReader reader = {0};
  assert(!feed(&reader, "V=1,SEQ=1,MS=2,TEMP_CENTI=-1234,", &r));
  assert(feed(&reader, "LIGHT=0,ALARM=0,SIM=1\n", &r));
  assert(r.temperature_centi_c == -1234 && r.sequence == 1);
  for (int i = 0; i < 200; ++i) assert(!feedBridgeByte(&reader, 'X', &r));
  assert(!feed(&reader, valid, &r));
  assert(!feed(&reader, "\n", &r));
  assert(!feedBridgeByte(&reader, 0, &r));
  assert(!feed(&reader, valid, &r));
  assert(!feed(&reader, "\n", &r));
  assert(!feed(&reader, valid, &r));
  assert(feed(&reader, "\n", &r));
  char payload[640];
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 1800000000000ULL));
  assert(strstr(payload, "\"temperature_centi_c\":-32768"));
  assert(strstr(payload, "\"sequence\":4294967295"));
  assert(strstr(payload, "\"sample_unix_ms\":1800000000000"));
  assert(formatBridgeTelemetry(payload, 8, &r, 1, 1800000000000ULL) == 0);
  assert(payload[0] == '\0');
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 0) == 0);
  // Exercise the actual STM32 sender format through the ESP32 line reader.
  RoomGuardReading source = {23U, 45000U, -1250, 700U, 0U, 1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
  char frame[ROOM_GUARD_FRAME_CAPACITY];
  assert(RoomGuard_Format(frame, sizeof(frame), &source));
  assert(feed(&reader, frame, &r));
  assert(r.sequence == source.sequence && r.uptime_ms == source.uptime_ms);
  assert(r.temperature_centi_c == source.temperature_centi_c);
  assert(r.light_raw == source.light_raw && r.alarm == source.alarm);
  assert(r.simulated == source.simulated);
  // Version 1 remains compatible; version 2 requires both fault bits.
  assert(r.faults == 0U);
  const char *bad_faults[] = {
    "V=2,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1,FAULT=4",
    "V=2,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1,FAULT=-1",
    "V=1,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1,FAULT=0",
    "V=3,SEQ=1,MS=2,TEMP_CENTI=3,LIGHT=4,ALARM=0,SIM=1,FAULT=0"
  };
  for (size_t i = 0; i < sizeof(bad_faults) / sizeof(bad_faults[0]); ++i)
    assert(!parseBridgeFrame(bad_faults[i], &r));
  for (uint8_t faults = 0; faults <= 3; ++faults) {
    source.faults = faults;
    source.alarm = 1U;
    assert(RoomGuard_Format(frame, sizeof(frame), &source));
    assert(feed(&reader, frame, &r));
    assert(r.faults == faults && r.alarm == 1U);
    assert(formatBridgeTelemetry(payload, sizeof(payload), &r, UINT32_MAX, UINT64_MAX));
    assert(strstr(payload, faults & 1U ? "\"temperature_centi_c\":null" :
                                        "\"temperature_centi_c\":-1250"));
    assert(strstr(payload, faults & 2U ? "\"light_raw\":null" : "\"light_raw\":700"));
    assert(strstr(payload, faults & 1U ? "\"temperature_fault\":true" : "\"temperature_fault\":false"));
    assert(strstr(payload, faults & 2U ? "\"light_fault\":true" : "\"light_fault\":false"));
  }
  r.sequence = r.uptime_ms = UINT32_MAX;
  r.temperature_centi_c = INT16_MIN;
  r.light_raw = 4095;
  r.faults = 0;
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, UINT32_MAX, UINT64_MAX));
  r.faults = 4;
  assert(!formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 1));
  // Raw ADC data must never become a fabricated Celsius value or a simulated sample. Raw-mode alarms can use the light rule.
  source.sequence = 42;
  source.temperature_raw = 2345;
  source.raw_temperature = 1;
  source.simulated = 0;
  source.alarm = 0;
  source.faults = 0;
  assert(RoomGuard_Format(frame, sizeof(frame), &source));
  assert(strstr(frame, "V=3,SEQ=42"));
  assert(feed(&reader, frame, &r));
  assert(r.raw_temperature == 1 && r.temperature_raw == 2345 && !r.simulated);
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, UINT64_MAX));
  assert(strstr(payload, "\"temperature_centi_c\":null"));
  assert(strstr(payload, "\"temperature_raw\":2345"));
  assert(strstr(payload, "\"temperature_mode\":\"raw\""));
  assert(strstr(payload, "\"alarm\":false"));
  assert(strstr(payload, "\"simulated\":false"));
  source.faults = 1;
  assert(RoomGuard_Format(frame, sizeof(frame), &source));
  assert(feed(&reader, frame, &r));
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 1));
  assert(strstr(payload, "\"temperature_raw\":null"));
  source.faults = 0;
  source.alarm = 1;
  assert(RoomGuard_Format(frame, sizeof(frame), &source));
  assert(feed(&reader, frame, &r));
  assert(r.alarm == 1);
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 1));
  assert(strstr(payload, "\"alarm\":true"));
  source.light_threshold = 1200;
  source.temperature_threshold = 1800;
  source.command_id = UINT32_MAX;
  source.buzzer_command_id = UINT32_MAX;
  source.buzzer_test = 1;
  assert(RoomGuard_Format(frame, sizeof(frame), &source));
  assert(strstr(frame, "V=6,SEQ=42"));
  assert(feed(&reader, frame, &r));
  assert(r.light_threshold == 1200 && r.temperature_threshold == 1800 && r.split_thresholds_supported && r.command_id == UINT32_MAX);
  assert(r.buzzer_command_id == UINT32_MAX && r.buzzer_test && r.buzzer_supported);
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 1));
  assert(strstr(payload, "\"light_threshold_applied\":1200"));
  assert(strstr(payload, "\"threshold_command_applied\":4294967295"));
  assert(strstr(payload, "\"buzzer_command_applied\":4294967295"));
  assert(strstr(payload, "\"buzzer_test_active\":true"));
  source.sequence = source.uptime_ms = UINT32_MAX;
  source.light_raw = source.temperature_raw = source.light_threshold = source.temperature_threshold = 4095;
  source.temperature_centi_c = INT16_MIN;
  assert(RoomGuard_Format(frame, sizeof(frame), &source));
  assert(feed(&reader, frame, &r));
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, UINT32_MAX, UINT64_MAX));
  assert(!parseBridgeFrame("V=4,SEQ=1,MS=2,TEMP_CENTI=0,LIGHT=4,ALARM=0,SIM=0,FAULT=0,TEMP_RAW=5,THRESHOLD=0,CMD=1", &r));
  assert(!parseBridgeFrame("V=4,SEQ=1,MS=2,TEMP_CENTI=0,LIGHT=4,ALARM=0,SIM=0,FAULT=0,TEMP_RAW=5,THRESHOLD=4096,CMD=1", &r));
  assert(!parseBridgeFrame("V=4,SEQ=1,MS=2,TEMP_CENTI=0,LIGHT=4,ALARM=0,SIM=0,FAULT=0,TEMP_RAW=5,THRESHOLD=500,CMD=4294967296", &r));
  source.alarm = 0;
  source.temperature_raw = 4096;
  assert(!RoomGuard_Format(frame, sizeof(frame), &source));
  const char *bad_raw[] = {
    "V=3,SEQ=1,MS=2,TEMP_CENTI=0,LIGHT=4,ALARM=0,SIM=0,FAULT=0",
    "V=3,SEQ=1,MS=2,TEMP_CENTI=0,LIGHT=4,ALARM=0,SIM=0,FAULT=0,TEMP_RAW=4096",
    "V=3,SEQ=1,MS=2,TEMP_CENTI=0,LIGHT=4,ALARM=0,SIM=1,FAULT=0,TEMP_RAW=2",
    "V=2,SEQ=1,MS=2,TEMP_CENTI=0,LIGHT=4,ALARM=0,SIM=0,FAULT=0,TEMP_RAW=2"
  };
  for (size_t i = 0; i < sizeof(bad_raw) / sizeof(bad_raw[0]); ++i)
    assert(!parseBridgeFrame(bad_raw[i], &r));
  // Older frames must clear the previous raw-mode state.
  assert(parseBridgeFrame(valid, &r));
  assert(!r.raw_temperature && !r.temperature_raw);
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 1));
  assert(strstr(payload, "\"temperature_mode\":\"celsius\""));
  assert(strstr(payload, "\"temperature_raw\":null"));
  puts("UART parser and bridge payload tests passed");
}
