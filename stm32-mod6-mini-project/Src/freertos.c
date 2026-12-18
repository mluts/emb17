/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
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
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

extern void xPortSysTickHandler(void);

/**
  * @brief  RTOS tick interrupt. Replaces the cmsis_os2.c handler, which reads
  *         SysTick->CTRL and so clears COUNTFLAG; tickless idle reads that flag after
  *         each sleep to count the time spent asleep.
  */
void SysTick_Handler(void)
{
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
  {
    xPortSysTickHandler();
  }
}

/**
  * @brief  Called by the kernel when a task overflows its stack
  *         (configCHECK_FOR_STACK_OVERFLOW). Overrides the weak dummy in cmsis_os2.c.
  * @param  xTask: handle of the offending task
  * @param  pcTaskName: name of the offending task
  */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  taskDISABLE_INTERRUPTS();

  /* NOTE: direct transmit, not printf: printf may allocate memory and use the overflowed
     task's state, neither safe here. */

  /* NOTE: the overflowing task may have been switched out in the middle of a printf,
     leaving huart1 marked busy; mark it ready so the transmits below are not refused. */
  huart1.gState = HAL_UART_STATE_READY;
  __HAL_UNLOCK(&huart1);

  static const char prefix[] = "\r\nSTACK OVERFLOW: ";
  HAL_UART_Transmit(&huart1, (uint8_t *)prefix, sizeof(prefix) - 1, HAL_MAX_DELAY);
  HAL_UART_Transmit(&huart1, (uint8_t *)pcTaskName, (uint16_t)strlen(pcTaskName),
                    HAL_MAX_DELAY);
  HAL_UART_Transmit(&huart1, (uint8_t *)"\r\n", 2, HAL_MAX_DELAY);

  for (;;)
  {
  }
}

/* USER CODE END Application */

