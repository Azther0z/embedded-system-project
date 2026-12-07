#include "room_guard_filter.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
  RoomGuard_EMA light = {0}, temperature = {0};
  assert(RoomGuard_EMAUpdate(&light, 0) == 0);
  assert(RoomGuard_EMAUpdate(&temperature, 2048) == 2048);
  assert(RoomGuard_EMAUpdate(&light, 1100) == 200);
  assert(RoomGuard_EMAUpdate(&light, 1100) == 364);
  assert(RoomGuard_EMAUpdate(&temperature, 2048) == 2048);
  uint16_t previous = 364;
  for (unsigned int i = 0; i < 100; ++i) {
    uint16_t current = RoomGuard_EMAUpdate(&light, 4095);
    assert(current >= previous && current <= 4095);
    previous = current;
  }
  assert(previous == 4095);
  for (unsigned int i = 0; i < 100; ++i) {
    uint16_t current = RoomGuard_EMAUpdate(&light, 0);
    assert(current <= previous);
    previous = current;
  }
  assert(previous == 0);
  puts("ten-period EMA tests passed");
}
