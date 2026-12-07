#include "room_guard_uart.h"

static UART_HandleTypeDef bridge_uart;
static uint8_t received_byte;
static volatile uint8_t rx_head, rx_tail;
static volatile bool rx_overflow;
static uint8_t rx_bytes[128];
static ControlLineReader command_reader;

HAL_StatusTypeDef RoomGuard_UART_Init(void)
{
  GPIO_InitTypeDef pin = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();
  pin.Pin = GPIO_PIN_9 | GPIO_PIN_10;
  pin.Mode = GPIO_MODE_AF_PP;
  pin.Pull = GPIO_PULLUP;
  pin.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  pin.Alternate = GPIO_AF7_USART1;
  HAL_GPIO_Init(GPIOA, &pin);
  bridge_uart.Instance = USART1;
  bridge_uart.Init.BaudRate = 115200;
  bridge_uart.Init.WordLength = UART_WORDLENGTH_8B;
  bridge_uart.Init.StopBits = UART_STOPBITS_1;
  bridge_uart.Init.Parity = UART_PARITY_NONE;
  bridge_uart.Init.Mode = UART_MODE_TX_RX;
  bridge_uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  bridge_uart.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&bridge_uart) != HAL_OK) return HAL_ERROR;
  HAL_NVIC_SetPriority(USART1_IRQn, 5U, 0U);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
  return HAL_UART_Receive_IT(&bridge_uart, &received_byte, 1U);
}

void USART1_IRQHandler(void)
{
  HAL_UART_IRQHandler(&bridge_uart);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *uart)
{
  if (uart != &bridge_uart) return;
  uint8_t next = (uint8_t)((rx_head + 1U) % sizeof(rx_bytes));
  if (next == rx_tail) rx_overflow = true;
  else { rx_bytes[rx_head] = received_byte; rx_head = next; }
  (void)HAL_UART_Receive_IT(uart, &received_byte, 1U);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
  if (uart != &bridge_uart) return;
  rx_overflow = true;
  (void)HAL_UART_Receive_IT(uart, &received_byte, 1U);
}

bool RoomGuard_UART_Command(ControlCommand *command)
{
  /* Never apply a line that may have lost bytes, even if its suffix looks valid. */
  __disable_irq();
  if (rx_overflow) {
    rx_tail = rx_head;
    rx_overflow = false;
    command_reader.used = 0;
    command_reader.discard = true;
  }
  __enable_irq();
  unsigned int budget = sizeof(rx_bytes);
  while (rx_tail != rx_head && budget--) {
    uint8_t byte = rx_bytes[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1U) % sizeof(rx_bytes));
    if (feedControlByte(&command_reader, byte, command)) return true;
  }
  return false;
}

HAL_StatusTypeDef RoomGuard_UART_Send(const char *frame, uint16_t length)
{
  return HAL_UART_Transmit(&bridge_uart, (const uint8_t *)frame, length, 20U);
}
