#include "room_guard_device_test.h"
#include <stdio.h>
#include "room_guard_filter.h"

static uint32_t last_sample;
static uint16_t latest_light, latest_temperature;
static uint8_t latest_valid;
static RoomGuard_EMA light_filter, temperature_filter;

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
  ADC->CCR = (ADC->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_ADCPRE_0 | ADC_CCR_TSVREFE;
  ADC1->CR1 = 0;
  ADC1->SQR1 = 0;
  ADC1->SQR2 = 0;
  ADC1->SQR3 = 0;
  ADC1->SMPR1 = ADC_SMPR1_SMP17;
  ADC1->SMPR2 = ADC_SMPR2_SMP0 | ADC_SMPR2_SMP1;
  ADC1->CR2 = ADC_CR2_ADON;
  HAL_Delay(1);
  latest_valid = 0U;
  light_filter = (RoomGuard_EMA){0};
  temperature_filter = (RoomGuard_EMA){0};
  last_sample = HAL_GetTick() - 100U;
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

HAL_StatusTypeDef RoomGuard_ReadRaw(uint16_t *light, uint16_t *temperature)
{
  unsigned int l, t;
  if (read_channel(0U, &l) != HAL_OK || read_channel(1U, &t) != HAL_OK)
    return HAL_TIMEOUT;
  *light = (uint16_t)l;
  *temperature = (uint16_t)t;
  return HAL_OK;
}

HAL_StatusTypeDef RoomGuard_GetLatestFiltered(uint16_t *light, uint16_t *temperature)
{
  if (!latest_valid) return HAL_ERROR;
  *light = latest_light;
  *temperature = latest_temperature;
  return HAL_OK;
}

void RoomGuard_DeviceTest_Tick(UART_HandleTypeDef *console)
{
  uint32_t now = HAL_GetTick();
  if ((uint32_t)(now - last_sample) < 100U) return;
  last_sample = now;
  unsigned int light, temperature, reference;
  if (read_channel(0U, &light) != HAL_OK || read_channel(1U, &temperature) != HAL_OK ||
      read_channel(17U, &reference) != HAL_OK) {
    latest_valid = 0U;
    static const uint8_t error[] = "SENSOR_ADC_ERROR\r\n";
    HAL_UART_Transmit(console, error, sizeof(error) - 1U, 20U);
    return;
  }
  latest_light = RoomGuard_EMAUpdate(&light_filter, (uint16_t)light);
  latest_temperature = RoomGuard_EMAUpdate(&temperature_filter, (uint16_t)temperature);
  latest_valid = 1U;
  char line[192];
  int length = snprintf(line, sizeof(line), "LIGHT_RAW=%u,TEMP_RAW=%u,LIGHT_EMA10=%u,TEMP_EMA10=%u,LIGHT_MV_EST=%lu,TEMP_MV_EST=%lu,VREF_RAW=%u,MS=%lu\r\n",
                        light, temperature, (unsigned int)latest_light,
                        (unsigned int)latest_temperature,
                        (unsigned long)((light * 3300UL + 2047UL) / 4095UL),
                        (unsigned long)((temperature * 3300UL + 2047UL) / 4095UL),
                        reference, (unsigned long)now);
  if (length > 0 && (size_t)length < sizeof(line))
    HAL_UART_Transmit(console, (const uint8_t *)line, (uint16_t)length, 20U);
}
