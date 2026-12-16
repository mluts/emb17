#include "app/app.h"

#include <cstdio>

#include "main.h"
#include "app/app_types.h"
#include "bme280/bme280.h"
#include "ds1307/ds1307.h"
#include "i2c/i2c.h"
#include "oled/oled.h"
#include "uart/uart.h"

/* NOTE: 100 kHz because the DS1307 on the shared bus supports no faster. */
#define I2C_SPEED_HZ 100000U
#define I2C_SCAN_TIMEOUT_MS 10U

/* Written to the DS1307 only when its oscillator is stopped. */
static const DS1307_DateTimeTypeDef RTC_DEFAULT_TIME = {
    2026, 12, 16, 4 /* Wednesday */, 12, 0, 0};

static I2C_HandleTypeDef hi2c1;
static OLED_HandleTypeDef *oled;
static DS1307_HandleTypeDef *rtc;
static bme280_handle_t bme;
static DeviceStatus device_status;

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

static bool oled_init(void)
{
  /* NOTE: scl_speed_hz = 0 keeps the bus at 100 kHz for the DS1307. */
  const OLED_SettingsTypeDef settings = OLED_SETTINGS_128X64_DEFAULT();

  return (OLED_Init(&hi2c1, &settings, &oled) == HAL_OK) &&
         (OLED_Clear(oled) == HAL_OK);
}

static bool rtc_init(void)
{
  bool running = false;

  if ((DS1307_Init(&hi2c1, &rtc) != HAL_OK) ||
      (DS1307_IsRunning(rtc, &running) != HAL_OK))
  {
    return false;
  }

  /* NOTE: a running oscillator keeps the time from the battery; leave it. */
  if (!running)
  {
    if (DS1307_SetDateTime(rtc, &RTC_DEFAULT_TIME) != HAL_OK)
    {
      return false;
    }
    printf("[RTC] was stopped, set to default time\r\n");
  }

  return true;
}

static bool env_init(void)
{
  const bme280_settings_t settings = {&hi2c1, BME280_I2C_ADDR};

  return bme280_init(&settings, &bme) == HAL_OK;
}

static const char *ok_str(bool ok)
{
  return ok ? "OK" : "FAIL";
}

void app_init(void)
{
  if (UART_Init(&huart1, USART1, 115200) != HAL_OK)
  {
    Error_Handler();
  }

  printf("\r\nrtos-logger boot\r\n");

  /* NOTE: on I2C init failure every device stays FAIL and boot goes on. */
  if (I2C_Init(&hi2c1, I2C1, I2C_SPEED_HZ) != HAL_OK)
  {
    printf("[I2C] init failed\r\n");
  }
  else
  {
    i2c_scan();
    device_status.oled_ok = oled_init();
    device_status.rtc_ok = rtc_init();
    device_status.env_ok = env_init();
  }

  printf("[DEV] OLED %s, RTC %s, BME280 %s\r\n", ok_str(device_status.oled_ok),
         ok_str(device_status.rtc_ok), ok_str(device_status.env_ok));
}
