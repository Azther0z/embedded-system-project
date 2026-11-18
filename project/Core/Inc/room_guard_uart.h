#ifndef ROOM_GUARD_UART_H
#define ROOM_GUARD_UART_H
#include "stm32f4xx_hal.h"

/* Application-owned USART1 TX on PA9 (D8). Reserved outside CubeMX config. */
HAL_StatusTypeDef RoomGuard_UART_Init(void);
HAL_StatusTypeDef RoomGuard_UART_Send(const char *frame, uint16_t length);
#endif
