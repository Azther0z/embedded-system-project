/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "room_guard.h"
#include "room_guard_alarm.h"
#include "room_guard_uart.h"
#include "room_guard_device_test.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ROOM_GUARD_DEVICE_TEST 2 /* 0: simulation; 1: local ADC; 2: raw ADC to cloud. */
/* Application-owned active-high control output. Never power a buzzer from it. */
#define ALARM_OUTPUT_PORT GPIOA
#define ALARM_OUTPUT_PIN GPIO_PIN_8 /* Arduino D7, CN9 pin 8. */
#define TELEMETRY_PERIOD_MS 1000U
#define TELEMETRY_TIMEOUT_MS 20U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
/* Mode 2 alarms when either EMA input reaches the runtime ADC threshold. */
static RoomGuardAlarm alarm_state;
static RoomGuardBuzzerTest buzzer_test;
#if ROOM_GUARD_DEVICE_TEST != 2
static const int16_t demo_temperatures[] = {2500, 3100, 3100, 2950, 2800, 2500, 2500, 2500};
static const uint8_t demo_faults[] = {0U, 0U, 1U, 0U, 0U, 2U, 1U, 0U};
#endif
static RoomGuardReading reading = {0U, 0U, 2500, 500U, 0U, 1U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
static uint32_t last_telemetry_ms;
static char telemetry_frame[ROOM_GUARD_FRAME_CAPACITY];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  if (RoomGuard_UART_Init() != HAL_OK) Error_Handler();
#if ROOM_GUARD_DEVICE_TEST
  RoomGuard_DeviceTest_Init();
#endif

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
#if ROOM_GUARD_DEVICE_TEST == 1
    RoomGuard_DeviceTest_Tick(&huart2);
    continue;
#endif
#if ROOM_GUARD_DEVICE_TEST == 2
    /* Fast USB diagnostics are independent of cloud delivery. */
    RoomGuard_DeviceTest_Tick(&huart2);
    ControlCommand command;
    if (!reading.light_threshold) reading.light_threshold = ROOM_GUARD_LIGHT_THRESHOLD_DEFAULT;
    if (!reading.temperature_threshold) reading.temperature_threshold = ROOM_GUARD_TEMPERATURE_THRESHOLD_DEFAULT;
    if (RoomGuard_UART_Command(&command)) {
      if (command.buzz) {
        (void)RoomGuard_BuzzerTestStart(&buzzer_test, command.id, HAL_GetTick());
      } else {
        reading.light_threshold = (uint16_t)command.light_threshold;
        reading.temperature_threshold = (uint16_t)command.temperature_threshold;
        reading.command_id = command.id;
      }
    }
    uint16_t latest_light, latest_temperature;
    if (RoomGuard_GetLatestFiltered(&latest_light, &latest_temperature) == HAL_OK)
      alarm_state.active = RoomGuard_InputAlarmAt(latest_light, latest_temperature, reading.light_threshold, reading.temperature_threshold);
    /* An ADC failure preserves the sensor alarm, but never extends a test pulse. */
    reading.alarm = RoomGuard_BuzzerOutput(alarm_state.active, &buzzer_test, HAL_GetTick()) ? 1U : 0U;
    reading.buzzer_test = buzzer_test.active ? 1U : 0U;
    reading.buzzer_command_id = buzzer_test.command_id;
    HAL_GPIO_WritePin(ALARM_OUTPUT_PORT, ALARM_OUTPUT_PIN,
                      reading.alarm ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin,
                      reading.alarm ? GPIO_PIN_SET : GPIO_PIN_RESET);
#endif
    uint32_t now = HAL_GetTick();
    /* Unsigned subtraction also works when the millisecond counter wraps. */
    if ((uint32_t)(now - last_telemetry_ms) >= TELEMETRY_PERIOD_MS)
    {
      last_telemetry_ms = now;
      reading.uptime_ms = now;
#if ROOM_GUARD_DEVICE_TEST == 2
      if (RoomGuard_GetLatestFiltered(&reading.light_raw, &reading.temperature_raw) != HAL_OK) {
        static const uint8_t error[] = "SENSOR_ADC_ERROR\r\n";
        (void)HAL_UART_Transmit(&huart2, error, sizeof(error) - 1U, 20U);
        continue; /* No valid ADC sample: let the dashboard become stale. */
      }
      reading.raw_temperature = 1U;
      reading.simulated = 0U;
      reading.temperature_centi_c = 0; /* Not a temperature; receiver publishes null. */
      reading.faults = 0U;
#else
      /* Five samples per stage: ten seconds each, eighty seconds per cycle. */
      reading.temperature_centi_c = demo_temperatures[(reading.sequence / 5U) % 8U];
      reading.faults = demo_faults[(reading.sequence / 5U) % 8U];
      RoomGuard_AlarmUpdate(&alarm_state, !(reading.faults & 1U),
                           reading.temperature_centi_c);
      reading.alarm = alarm_state.active ? 1U : 0U;
#endif
      /* Local outputs do not depend on successful UART or cloud delivery. */
      HAL_GPIO_WritePin(ALARM_OUTPUT_PORT, ALARM_OUTPUT_PIN,
                        reading.alarm ? GPIO_PIN_SET : GPIO_PIN_RESET);
      HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin,
                        reading.alarm ? GPIO_PIN_SET : GPIO_PIN_RESET);
      size_t length = RoomGuard_Format(telemetry_frame,
                                      sizeof(telemetry_frame), &reading);
      if (length > 0U)
      {
        /* Dedicated bridge output; USART2 remains the USB debug output. */
        (void)RoomGuard_UART_Send(telemetry_frame,
                                  (uint16_t)length);
        /* Bounded blocking send; a UART error does not halt the application. */
        (void)HAL_UART_Transmit(&huart2,
            (const uint8_t *)telemetry_frame, (uint16_t)length,
            TELEMETRY_TIMEOUT_MS);
      }
      /* Sequence counts attempts, so a failed transmission leaves a gap. */
      reading.sequence++;
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* Set the output latch LOW before enabling the output driver. */
  HAL_GPIO_WritePin(ALARM_OUTPUT_PORT, ALARM_OUTPUT_PIN, GPIO_PIN_RESET);
  GPIO_InitStruct.Pin = ALARM_OUTPUT_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(ALARM_OUTPUT_PORT, &GPIO_InitStruct);

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
