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

bool RoomGuard_LightAlarmActive(uint16_t light_raw)
{
  return light_raw > ROOM_GUARD_LIGHT_THRESHOLD_RAW;
}
