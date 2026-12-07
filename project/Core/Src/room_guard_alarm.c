#include "room_guard_alarm.h"

void RoomGuard_AlarmUpdate(RoomGuardAlarm *state, bool temperature_valid,
                          int16_t temperature_centi_c)
{
  state->temperature_fault = !temperature_valid;
  if (!temperature_valid) return;
  if (temperature_centi_c >= ROOM_GUARD_ALARM_ON_CENTI)
    state->active = true;
  else if (temperature_centi_c <= ROOM_GUARD_ALARM_OFF_CENTI)
    state->active = false;
}

bool RoomGuard_InputAlarmActive(uint16_t light, uint16_t temperature)
{
  return RoomGuard_InputAlarmAt(light, temperature, ROOM_GUARD_LIGHT_THRESHOLD_DEFAULT,
                                ROOM_GUARD_TEMPERATURE_THRESHOLD_DEFAULT);
}

bool RoomGuard_InputAlarmAt(uint16_t light, uint16_t temperature, uint16_t light_threshold, uint16_t temperature_threshold)
{
  return light >= light_threshold || temperature >= temperature_threshold;
}

bool RoomGuard_BuzzerTestStart(RoomGuardBuzzerTest *state, uint32_t id, uint32_t now)
{
  if (!id || id == state->command_id) return false;
  state->command_id = id;
  state->started_ms = now;
  state->active = true;
  return true;
}

bool RoomGuard_BuzzerTestActive(RoomGuardBuzzerTest *state, uint32_t now)
{
  if (state->active && (uint32_t)(now - state->started_ms) >= 1000U)
    state->active = false;
  return state->active;
}

bool RoomGuard_BuzzerOutput(bool sensor_alarm, RoomGuardBuzzerTest *test, uint32_t now)
{
  bool active = RoomGuard_BuzzerTestActive(test, now);
  return sensor_alarm || active;
}
