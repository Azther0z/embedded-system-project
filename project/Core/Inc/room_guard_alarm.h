#ifndef ROOM_GUARD_ALARM_H
#define ROOM_GUARD_ALARM_H

#include <stdbool.h>
#include <stdint.h>

/* Temperatures are hundredths of a degree Celsius. */
#define ROOM_GUARD_LIGHT_THRESHOLD_RAW 500U
bool RoomGuard_LightAlarmActive(uint16_t light_raw);

#define ROOM_GUARD_ALARM_ON_CENTI 3000
#define ROOM_GUARD_ALARM_OFF_CENTI 2900

typedef struct {
  bool active;
  bool temperature_fault;
} RoomGuardAlarm;

/* Start with {0}. Invalid readings report a fault and preserve alarm state.
 * This module makes a decision only; it does not drive the buzzer hardware.
 */
void RoomGuard_AlarmUpdate(RoomGuardAlarm *state, bool temperature_valid,
                          int16_t temperature_centi_c);

#endif
