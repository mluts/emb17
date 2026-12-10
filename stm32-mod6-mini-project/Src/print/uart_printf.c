#include "main.h"

/* Retarget the low-level write syscall to USART1 so printf() goes to the USB-UART
   adapter. */
int _write(int file, char *ptr, int len)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);

  return len;
}
