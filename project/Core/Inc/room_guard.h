#ifndef ROOM_GUARD_H
#define ROOM_GUARD_H

#include <stddef.h>
#include <stdint.h>

/* Includes space for the trailing NUL; send only the returned byte count. */
#define ROOM_GUARD_FRAME_CAPACITY 160U

typedef struct
{
  uint32_t sequence;
  uint32_t uptime_ms;
  int16_t temperature_centi_c;
  uint16_t light_raw;
  uint8_t alarm;
  uint8_t simulated;
  uint16_t temperature_raw;
  uint8_t raw_temperature; /* 1: raw-only input, no valid Celsius value */
  uint8_t faults; /* bit 0: invalid temperature; bit 1: invalid light */
} RoomGuardReading;

/* Returns bytes excluding NUL, or zero for invalid input/insufficient space.
 * A nonempty destination is cleared on failure: never send a partial frame.
 */
size_t RoomGuard_Format(char *destination, size_t capacity,
                       const RoomGuardReading *reading);

#endif
