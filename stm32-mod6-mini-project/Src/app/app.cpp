#include "app/app.h"

#include <cstdio>

#include "main.h"
#include "i2c/i2c.h"
#include "uart/uart.h"

/* NOTE: 100 kHz because the DS1307 on the shared bus supports no faster. */
#define I2C_SPEED_HZ 100000U
#define I2C_SCAN_TIMEOUT_MS 10U

static I2C_HandleTypeDef hi2c1;

static void i2c_scan(void)
{
  uint8_t found[16];
  uint8_t found_count = 0;

  if (I2C_Scan(&hi2c1, found, sizeof(found), &found_count, I2C_SCAN_TIMEOUT_MS) != HAL_OK)
  {
    printf("[I2C] scan failed\r\n");
    return;
  }

  printf("[I2C] scan: %u device(s)", (unsigned)found_count);
  for (uint8_t i = 0; (i < found_count) && (i < sizeof(found)); i++)
  {
    printf(" 0x%02X", found[i]);
  }
  printf("\r\n");
}

void app_init(void)
{
  if (UART_Init(&huart1, USART1, 115200) != HAL_OK)
  {
    Error_Handler();
  }

  printf("\r\nrtos-logger boot\r\n");

  if (I2C_Init(&hi2c1, I2C1, I2C_SPEED_HZ) != HAL_OK)
  {
    printf("[I2C] init failed\r\n");
    return;
  }

  i2c_scan();
}
