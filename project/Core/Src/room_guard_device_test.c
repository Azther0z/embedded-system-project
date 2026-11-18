#include "room_guard_device_test.h"
#include <stdio.h>

static uint32_t last_sample;

void RoomGuard_DeviceTest_Init(void)
{
  GPIO_InitTypeDef pin = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_ADC1_CLK_ENABLE();
  pin.Pin = GPIO_PIN_0 | GPIO_PIN_1;
  pin.Mode = GPIO_MODE_ANALOG;
  pin.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &pin);

  /* Application-owned ADC1. APB2 is 84 MHz; divide by four for 21 MHz.
   * 12-bit conversions on channels 0 and 1, long divider sample times.
   * Use the existing CMSIS register definitions; no new driver download.
   */
  ADC1->CR2 = 0;
  ADC->CCR = (ADC->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_ADCPRE_0;
  ADC1->CR1 = 0;
  ADC1->SQR1 = 0;
  ADC1->SQR2 = 0;
  ADC1->SQR3 = 0;
  ADC1->SMPR2 = ADC_SMPR2_SMP0 | ADC_SMPR2_SMP1;
  ADC1->CR2 = ADC_CR2_ADON;
  HAL_Delay(1);
  last_sample = HAL_GetTick() - 500U;
}

static HAL_StatusTypeDef read_channel(uint32_t channel, unsigned int *raw)
{
  ADC1->SQR3 = channel;
  ADC1->SR = 0;
  uint32_t start = HAL_GetTick();
  ADC1->CR2 |= ADC_CR2_SWSTART;
  while (!(ADC1->SR & ADC_SR_EOC)) {
    if ((uint32_t)(HAL_GetTick() - start) >= 10U) return HAL_TIMEOUT;
  }
  *raw = (unsigned int)ADC1->DR;
  return HAL_OK;
}

void RoomGuard_DeviceTest_Tick(UART_HandleTypeDef *console)
{
  uint32_t now = HAL_GetTick();
  if ((uint32_t)(now - last_sample) < 500U) return;
  last_sample = now;
  unsigned int light, temperature;
  if (read_channel(0U, &light) != HAL_OK || read_channel(1U, &temperature) != HAL_OK) {
    static const uint8_t error[] = "SENSOR_ADC_ERROR\r\n";
    HAL_UART_Transmit(console, error, sizeof(error) - 1U, 20U);
    return;
  }
  char line[80];
  int length = snprintf(line, sizeof(line), "LIGHT_RAW=%u,TEMP_RAW=%u,MS=%lu\r\n",
                        light, temperature, (unsigned long)now);
  if (length > 0 && (size_t)length < sizeof(line))
    HAL_UART_Transmit(console, (const uint8_t *)line, (uint16_t)length, 20U);
}
