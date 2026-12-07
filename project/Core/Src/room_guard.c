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
      reading->alarm > 1U || reading->simulated > 1U || reading->faults > 3U ||
      reading->raw_temperature > 1U || reading->temperature_raw > 4095U ||
      (reading->raw_temperature && reading->simulated) || reading->threshold > 4095U ||
      (reading->threshold && !reading->raw_temperature) || reading->buzzer_test > 1U)
  {
    return 0U;
  }

  char raw_suffix[96] = "";
  if (reading->raw_temperature)
    snprintf(raw_suffix, sizeof(raw_suffix), ",TEMP_RAW=%u", (unsigned int)reading->temperature_raw);
  if (reading->threshold)
    snprintf(raw_suffix, sizeof(raw_suffix), ",TEMP_RAW=%u,THRESHOLD=%u,CMD=%" PRIu32
             ",BUZZ=%" PRIu32 ",TEST=%u",
             (unsigned int)reading->temperature_raw, (unsigned int)reading->threshold,
             reading->command_id, reading->buzzer_command_id, (unsigned int)reading->buzzer_test);
  length = snprintf(destination, capacity,
                    "V=%u,SEQ=%" PRIu32 ",MS=%" PRIu32
                    ",TEMP_CENTI=%d,LIGHT=%u,ALARM=%u,SIM=%u,FAULT=%u%s\n",
                    reading->threshold ? 5U : (reading->raw_temperature ? 3U : 2U),
                    reading->sequence, reading->uptime_ms,
                    (int)reading->temperature_centi_c,
                    (unsigned int)reading->light_raw,
                    (unsigned int)reading->alarm,
                    (unsigned int)reading->simulated,
                    (unsigned int)reading->faults, raw_suffix);
  if (length < 0 || (size_t)length >= capacity)
  {
    destination[0] = '\0';
    return 0U;
  }

  return (size_t)length;
}
