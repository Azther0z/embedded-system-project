#include "control.h"
#include "room_guard_alarm.h"
#include <assert.h>
#include <stdio.h>

static bool feed(ControlLineReader *reader, const char *p, ControlCommand *command)
{
  bool accepted = false;
  while (*p) if (feedControlByte(reader, (unsigned char)*p++, command)) accepted = true;
  return accepted;
}

int main(void)
{
  ControlCommand command = {0};
  const char *valid = "SET=4294967295,LIGHT=4095,TEMP=1800,BOOT=4294967295,EXPIRES=1800000030";
  assert(parseControlCommand(valid, &command));
  assert(command.id == UINT32_MAX && command.light_threshold == 4095 && command.temperature_threshold == 1800);
  assert(controlCommandCurrent(&command, UINT32_MAX, 1800000000));
  assert(!controlCommandCurrent(&command, UINT32_MAX, 1799999999));
  assert(!controlCommandCurrent(&command, UINT32_MAX, 1800000030));
  assert(!controlCommandCurrent(&command, UINT32_MAX, 1800000031));
  assert(!controlCommandCurrent(&command, 1, 1800000000));
  const char *invalid[] = {
    "SET=0,LIGHT=500,TEMP=1800,BOOT=1,EXPIRES=1800000030",
    "SET=4294967296,LIGHT=500,TEMP=1800,BOOT=1,EXPIRES=1800000030",
    "SET=1,LIGHT=0,TEMP=1800,BOOT=1,EXPIRES=1800000030",
    "SET=1,LIGHT=4096,TEMP=1800,BOOT=1,EXPIRES=1800000030",
    "SET=1,LIGHT=-1,TEMP=1800,BOOT=1,EXPIRES=1800000030",
    "SET=1,LIGHT=1.5,TEMP=1800,BOOT=1,EXPIRES=1800000030",
    "SET=1,LIGHT=500,TEMP=1800,BOOT=1,EXPIRES=1800000030,EXTRA=1",
    "SET=1,LIGHT=500,TEMP=1800,BOOT=1", "", " SET=1,LIGHT=500,TEMP=1800,BOOT=1,EXPIRES=2"
  };
  for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
    assert(!parseControlCommand(invalid[i], &command));
    assert(command.id == UINT32_MAX);
  }
  assert(!parseControlCommand("SET=1,THRESHOLD=500,BOOT=1,EXPIRES=1800000030", &command));
  assert(!parseControlCommand("SET=1,LIGHT=500,TEMP=0,BOOT=1,EXPIRES=1800000030", &command));
  assert(!parseControlCommand("SET=1,LIGHT=500,TEMP=4096,BOOT=1,EXPIRES=1800000030", &command));
  assert(!parseControlCommand("SET=1,LIGHT=500,BOOT=1,EXPIRES=1800000030", &command));
  assert(command.id == UINT32_MAX && command.light_threshold == 4095 && command.temperature_threshold == 1800);
  ControlLineReader reader = {0};
  assert(!feed(&reader, "SET=1,LIGHT=1,TEMP=1800,", &command));
  assert(feed(&reader, "BOOT=2,EXPIRES=1800000030\n", &command));
  assert(command.light_threshold == 1);
  for (int i = 0; i < 160; ++i) assert(!feedControlByte(&reader, 'X', &command));
  assert(!feed(&reader, valid, &command));
  assert(!feed(&reader, "\n", &command));
  assert(feed(&reader, "SET=2,LIGHT=1200,TEMP=1800,BOOT=2,EXPIRES=1800000030\n", &command));
  assert(!RoomGuard_InputAlarmAt(1199, 1799, (uint16_t)command.light_threshold, (uint16_t)command.temperature_threshold));
  assert(RoomGuard_InputAlarmAt(1200, 0, (uint16_t)command.light_threshold, (uint16_t)command.temperature_threshold));
  assert(RoomGuard_InputAlarmAt(0, 1800, (uint16_t)command.light_threshold, (uint16_t)command.temperature_threshold));
  assert(!RoomGuard_InputAlarmAt(500, 1700, 1200, 1800));
  assert(RoomGuard_InputAlarmAt(1200, 0, 1200, 1800));
  assert(RoomGuard_InputAlarmAt(0, 1800, 1200, 1800));
  assert(!RoomGuard_InputAlarmAt(1100, 0, 1200, 1800));
  assert(!feedControlByte(&reader, 0, &command));
  assert(!feed(&reader, valid, &command));
  assert(!feed(&reader, "\n", &command));
  assert(!feed(&reader, valid, &command));
  assert(feed(&reader, "\n", &command));
  assert(parseControlCommand("BUZZ=42,MS=1000,BOOT=2,EXPIRES=1800000030", &command));
  assert(command.buzz && command.id == 42 && command.light_threshold == 0);
  assert(!parseControlCommand("BUZZ=42,MS=999,BOOT=2,EXPIRES=1800000030", &command));
  assert(!parseControlCommand("BUZZ=42,MS=1001,BOOT=2,EXPIRES=1800000030", &command));
  assert(!parseControlCommand("BUZZ=0,MS=1000,BOOT=2,EXPIRES=1800000030", &command));
  assert(!parseControlCommand("BUZZ=42,MS=1000,BOOT=2,EXPIRES=1800000030,EXTRA=1", &command));
  RoomGuardBuzzerTest pulse = {0};
  assert(RoomGuard_BuzzerTestStart(&pulse, 42, 100));
  assert(RoomGuard_BuzzerOutput(false, &pulse, 100));
  assert(!RoomGuard_BuzzerTestStart(&pulse, 42, 600));
  assert(RoomGuard_BuzzerOutput(false, &pulse, 1099));
  assert(!RoomGuard_BuzzerOutput(false, &pulse, 1100));
  assert(!RoomGuard_BuzzerTestStart(&pulse, 42, 1200));
  assert(!RoomGuard_BuzzerOutput(false, &pulse, 1200));
  assert(RoomGuard_BuzzerOutput(true, &pulse, 1200));
  assert(!RoomGuard_BuzzerTestStart(&pulse, 0, 1200));
  assert(RoomGuard_BuzzerTestStart(&pulse, 43, UINT32_MAX - 499U));
  assert(RoomGuard_BuzzerTestActive(&pulse, 499U));
  assert(!RoomGuard_BuzzerTestActive(&pulse, 500U));
  assert(RoomGuard_BuzzerOutput(true, &pulse, 501U));
  puts("control command, one-second pulse, retry, wrap and alarm tests passed");
  return 0;
}
