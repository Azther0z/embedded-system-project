#ifndef ROOM_GUARD_FILTER_H
#define ROOM_GUARD_FILTER_H

#include <stdbool.h>
#include <stdint.h>

/* Ten-period EMA: alpha = 2 / (10 + 1), sampled every 100 ms.
 * Seed from the first sample to avoid a false ramp from zero. */
typedef struct {
  float value;
  bool initialized;
} RoomGuard_EMA;

static inline uint16_t RoomGuard_EMAUpdate(RoomGuard_EMA *filter, uint16_t raw)
{
  if (!filter->initialized) {
    filter->value = (float)raw;
    filter->initialized = true;
  } else {
    filter->value += (2.0f / 11.0f) * ((float)raw - filter->value);
  }
  return (uint16_t)(filter->value + 0.5f);
}

#endif
