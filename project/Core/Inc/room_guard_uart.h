#ifndef ROOM_GUARD_UART_H
#define ROOM_GUARD_UART_H
#include "stm32f4xx_hal.h"
#include "room_guard_control.h"

/* Application-owned USART1: TX PA9/D8, RX PA10/D2, outside CubeMX config. */
HAL_StatusTypeDef RoomGuard_UART_Init(void);
HAL_StatusTypeDef RoomGuard_UART_Send(const char *frame, uint16_t length);
bool RoomGuard_UART_Command(ControlCommand *command);
#endif
