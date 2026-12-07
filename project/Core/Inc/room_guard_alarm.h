#ifndef ROOM_GUARD_ALARM_H
#define ROOM_GUARD_ALARM_H

#include <stdbool.h>
#include <stdint.h>

/* Rounded EMA ADC counts; either input at the threshold activates alarm. */
#define ROOM_GUARD_INPUT_THRESHOLD 500U
bool RoomGuard_InputAlarmActive(uint16_t light, uint16_t temperature);

/* Simulated-mode temperatures are hundredths of a degree Celsius. */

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
