#include "app/app.h"

#include <cstdio>

#include "main.h"
#include "uart/uart.h"

void app_init(void)
{
  if (UART_Init(&huart1, USART1, 115200) != HAL_OK)
  {
    Error_Handler();
  }

  printf("\r\nrtos-logger boot\r\n");
}
