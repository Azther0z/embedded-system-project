#include "room_guard.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
  RoomGuardReading reading = {0U, 2000U, 2500, 500U, 0U, 1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
  char frame[ROOM_GUARD_FRAME_CAPACITY];
  const char expected[] =
      "V=2,SEQ=0,MS=2000,TEMP_CENTI=2500,LIGHT=500,ALARM=0,SIM=1,FAULT=0\n";
  size_t length = RoomGuard_Format(frame, sizeof(frame), &reading);
  assert(length == strlen(expected));
  assert(strcmp(frame, expected) == 0);

  /* Exact capacity must include the terminator; truncation is not a frame. */
  assert(RoomGuard_Format(frame, length + 1U, &reading) == length);
  assert(RoomGuard_Format(frame, length, &reading) == 0U);
  assert(frame[0] == '\0');
  assert(RoomGuard_Format(frame, 1U, &reading) == 0U);
  assert(frame[0] == '\0');

  /* Signed temperature and maximum counters remain correctly represented. */
  reading.sequence = UINT32_MAX;
  reading.uptime_ms = UINT32_MAX;
  reading.temperature_centi_c = INT16_MIN;
  reading.light_raw = 4095U;
  reading.alarm = 1U;
  assert(RoomGuard_Format(frame, sizeof(frame), &reading) > 0U);
  assert(strcmp(frame,
      "V=2,SEQ=4294967295,MS=4294967295,TEMP_CENTI=-32768,"
      "LIGHT=4095,ALARM=1,SIM=1,FAULT=0\n") == 0);

  reading.light_raw = 4096U;
  assert(RoomGuard_Format(frame, sizeof(frame), &reading) == 0U);
  assert(frame[0] == '\0');
  reading.light_raw = 0U;
  reading.alarm = 2U;
  assert(RoomGuard_Format(frame, sizeof(frame), &reading) == 0U);
  reading.alarm = 0U;
  reading.simulated = 2U;
  assert(RoomGuard_Format(frame, sizeof(frame), &reading) == 0U);
  assert(RoomGuard_Format(frame, sizeof(frame), NULL) == 0U);
  assert(RoomGuard_Format(NULL, sizeof(frame), &reading) == 0U);
  assert(RoomGuard_Format(frame, 0U, &reading) == 0U);

  reading.simulated = 1U;
  reading.faults = 4U;
  assert(RoomGuard_Format(frame, sizeof(frame), &reading) == 0U);
  puts("room_guard formatter tests passed");
  return 0;
}
