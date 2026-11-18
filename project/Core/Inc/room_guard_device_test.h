#ifndef ROOM_GUARD_DEVICE_TEST_H
#define ROOM_GUARD_DEVICE_TEST_H
#include "stm32f4xx_hal.h"

/* Temporary local test: PA0/A0 light, PA1/A1 temperature. 3.3 V signals only. No cloud output. */
void RoomGuard_DeviceTest_Init(void);
void RoomGuard_DeviceTest_Tick(UART_HandleTypeDef *console);
#endif
