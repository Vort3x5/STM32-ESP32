/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// UART communication variables
uint8_t rxBuffer[100];
uint8_t rxIndex = 0;
uint8_t commandReady = 0;
uint8_t ledState = 0;

// External UART handles (declared in usart.c)
extern UART_HandleTypeDef huart1;  // ESP32 communication
extern UART_HandleTypeDef huart2;  // Debug/ST-Link
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void processCommand(void);
void sendResponse(char* message);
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  
  // Send startup message to ESP32
  sendResponse("STM32_READY");
  
  // Send debug message to PC via ST-Link
  HAL_UART_Transmit(&huart2, (uint8_t*)"STM32 Started - Waiting for ESP32 commands\r\n", 45, 1000);
  
  // Enable UART receive interrupt for ESP32 communication
  HAL_UART_Receive_IT(&huart1, &rxBuffer[rxIndex], 1);
  
  // Initialize LED to OFF state
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
  ledState = 0;
  
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    
    // Process incoming commands from ESP32
    if (commandReady) {
      processCommand();
      commandReady = 0;
    }
    
    // Small delay to prevent busy waiting
    HAL_Delay(10);
    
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
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void processCommand(void) {
  // Null terminate the received string
  rxBuffer[rxIndex] = '\0';
  
  // Debug output to PC via ST-Link
  char debugMsg[150];
  sprintf(debugMsg, "Debug: Received command: %s\r\n", rxBuffer);
  HAL_UART_Transmit(&huart2, (uint8_t*)debugMsg, strlen(debugMsg), 1000);
  
  // Process commands from ESP32
  if (strstr((char*)rxBuffer, "LED_ON")) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    ledState = 1;
    sendResponse("LED_ON_OK");
  }
  else if (strstr((char*)rxBuffer, "LED_OFF")) {
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    ledState = 0;
    sendResponse("LED_OFF_OK");
  }
  else if (strstr((char*)rxBuffer, "LED_TOGGLE")) {
    if (ledState) {
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
      ledState = 0;
      sendResponse("LED_OFF_OK");
    } else {
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
      ledState = 1;
      sendResponse("LED_ON_OK");
    }
  }
  else if (strstr((char*)rxBuffer, "STATUS")) {
    if (ledState) {
      sendResponse("LED_ON");
    } else {
      sendResponse("LED_OFF");
    }
  }
  else {
    sendResponse("UNKNOWN_COMMAND");
  }
  
  // Reset buffer for next command
  rxIndex = 0;
  memset(rxBuffer, 0, sizeof(rxBuffer));
  
  // Re-enable interrupt for next character
  HAL_UART_Receive_IT(&huart1, &rxBuffer[rxIndex], 1);
}

void sendResponse(char* message) {
  char response[100];
  sprintf(response, "%s\n", message);
  HAL_UART_Transmit(&huart1, (uint8_t*)response, strlen(response), 1000);
}

// UART Receive Complete Callback - this is called by the HAL when a character is received
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance == USART1) {
    if (rxBuffer[rxIndex] == '\n' || rxBuffer[rxIndex] == '\r') {
      // Command complete
      commandReady = 1;
    } else {
      rxIndex++;
      if (rxIndex >= sizeof(rxBuffer) - 1) {
        rxIndex = 0; // Buffer overflow protection
      }
      // Continue receiving next character
      HAL_UART_Receive_IT(&huart1, &rxBuffer[rxIndex], 1);
    }
  }
}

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

#ifdef  USE_FULL_ASSERT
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
