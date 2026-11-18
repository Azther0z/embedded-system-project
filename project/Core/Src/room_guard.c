#include "room_guard.h"

#include <inttypes.h>
#include <stdio.h>

size_t RoomGuard_Format(char *destination, size_t capacity,
                       const RoomGuardReading *reading)
{
  int length;

  if (destination == NULL || capacity == 0U)
  {
    return 0U;
  }
  destination[0] = '\0';

  if (reading == NULL || reading->light_raw > 4095U ||
      reading->alarm > 1U || reading->simulated > 1U)
  {
    return 0U;
  }

  length = snprintf(destination, capacity,
                    "V=1,SEQ=%" PRIu32 ",MS=%" PRIu32
                    ",TEMP_CENTI=%d,LIGHT=%u,ALARM=%u,SIM=%u\n",
                    reading->sequence, reading->uptime_ms,
                    (int)reading->temperature_centi_c,
                    (unsigned int)reading->light_raw,
                    (unsigned int)reading->alarm,
                    (unsigned int)reading->simulated);
  if (length < 0 || (size_t)length >= capacity)
  {
    destination[0] = '\0';
    return 0U;
  }

  return (size_t)length;
}
