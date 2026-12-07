#ifndef ROOM_GUARD_DEVICE_TEST_H
#define ROOM_GUARD_DEVICE_TEST_H
#include "stm32f4xx_hal.h"

/* ADC helpers: PA0/A0 light, PA1/A1 temperature. 3.3 V signals only.
 * Mode 1 prints diagnostics; mode 2 forwards EMA-smoothed ADC counts through the bridge. */
void RoomGuard_DeviceTest_Init(void);
HAL_StatusTypeDef RoomGuard_ReadRaw(uint16_t *light, uint16_t *temperature);
/* Latest 100 ms sample after ten-period EMA smoothing. Returns HAL_ERROR until a successful sample exists. */
HAL_StatusTypeDef RoomGuard_GetLatestFiltered(uint16_t *light, uint16_t *temperature);
void RoomGuard_DeviceTest_Tick(UART_HandleTypeDef *console);
#endif
