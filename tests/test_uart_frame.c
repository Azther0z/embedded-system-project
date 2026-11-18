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
  char payload[320];
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 1800000000000ULL));
  assert(strstr(payload, "\"temperature_centi_c\":-32768"));
  assert(strstr(payload, "\"sequence\":4294967295"));
  assert(strstr(payload, "\"sample_unix_ms\":1800000000000"));
  assert(formatBridgeTelemetry(payload, 8, &r, 1, 1800000000000ULL) == 0);
  assert(payload[0] == '\0');
  assert(formatBridgeTelemetry(payload, sizeof(payload), &r, 1, 0) == 0);
  // Exercise the actual STM32 sender format through the ESP32 line reader.
  RoomGuardReading source = {23U, 45000U, -1250, 700U, 0U, 1U};
  char frame[ROOM_GUARD_FRAME_CAPACITY];
  assert(RoomGuard_Format(frame, sizeof(frame), &source));
  assert(feed(&reader, frame, &r));
  assert(r.sequence == source.sequence && r.uptime_ms == source.uptime_ms);
  assert(r.temperature_centi_c == source.temperature_centi_c);
  assert(r.light_raw == source.light_raw && r.alarm == source.alarm);
  assert(r.simulated == source.simulated);
  puts("UART parser and bridge payload tests passed");
}
