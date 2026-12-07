#include "room_guard_alarm.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
  assert(!RoomGuard_LightAlarmActive(0));
  assert(!RoomGuard_LightAlarmActive(499));
  assert(!RoomGuard_LightAlarmActive(500));
  assert(RoomGuard_LightAlarmActive(501));
  assert(RoomGuard_LightAlarmActive(4095));
  RoomGuardAlarm state = {0};
  RoomGuard_AlarmUpdate(&state, false, 0);
  assert(!state.active && state.temperature_fault);
  RoomGuard_AlarmUpdate(&state, true, 2999);
  assert(!state.active && !state.temperature_fault);
  RoomGuard_AlarmUpdate(&state, true, 3000);
  assert(state.active);
  RoomGuard_AlarmUpdate(&state, true, 2999);
  assert(state.active);
  RoomGuard_AlarmUpdate(&state, false, -1000);
  assert(state.active && state.temperature_fault);
  RoomGuard_AlarmUpdate(&state, true, 2901);
  assert(state.active && !state.temperature_fault);
  RoomGuard_AlarmUpdate(&state, true, 2900);
  assert(!state.active);
  RoomGuard_AlarmUpdate(&state, true, 2950);
  assert(!state.active);
  RoomGuard_AlarmUpdate(&state, true, 4000);
  assert(state.active);
  RoomGuard_AlarmUpdate(&state, true, 2000);
  assert(!state.active);
  puts("alarm boundary and sensor fault tests passed");
  return 0;
}
