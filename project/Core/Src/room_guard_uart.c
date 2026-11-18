#include "room_guard_uart.h"

static UART_HandleTypeDef bridge_uart;

HAL_StatusTypeDef RoomGuard_UART_Init(void)
{
  GPIO_InitTypeDef pin = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();
  pin.Pin = GPIO_PIN_9;
  pin.Mode = GPIO_MODE_AF_PP;
  pin.Pull = GPIO_NOPULL;
  pin.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  pin.Alternate = GPIO_AF7_USART1;
  HAL_GPIO_Init(GPIOA, &pin);
  bridge_uart.Instance = USART1;
  bridge_uart.Init.BaudRate = 115200;
  bridge_uart.Init.WordLength = UART_WORDLENGTH_8B;
  bridge_uart.Init.StopBits = UART_STOPBITS_1;
  bridge_uart.Init.Parity = UART_PARITY_NONE;
  bridge_uart.Init.Mode = UART_MODE_TX;
  bridge_uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  bridge_uart.Init.OverSampling = UART_OVERSAMPLING_16;
  return HAL_UART_Init(&bridge_uart);
}

HAL_StatusTypeDef RoomGuard_UART_Send(const char *frame, uint16_t length)
{
  return HAL_UART_Transmit(&bridge_uart, (const uint8_t *)frame, length, 20U);
}
