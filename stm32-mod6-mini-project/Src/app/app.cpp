#include "app/app.h"

#include <cstdio>

#include "main.h"
#include "app/app_rtos.h"
#include "app/app_types.h"
#include "bme280/bme280.h"
#include "ds1307/ds1307.h"
#include "i2c/i2c.h"
#include "logger/logger.h"
#include "oled/oled.h"
#include "uart/uart.h"

/* NOTE: 100 kHz because the DS1307 on the shared bus supports no faster. */
#define I2C_SPEED_HZ 100000U
#define I2C_SCAN_TIMEOUT_MS 10U

/* Written to the DS1307 only when its oscillator is stopped. */
static const DS1307_DateTimeTypeDef RTC_DEFAULT_TIME = {
    2026, 12, 16, 4 /* Wednesday */, 12, 0, 0};

static I2C_HandleTypeDef hi2c1;
OLED_HandleTypeDef *app_oled;
DS1307_HandleTypeDef *app_rtc;
bme280_handle_t app_bme;
static AT24C32_HandleTypeDef eeprom;
LoggerHandleDef app_logger;
DeviceStatus app_device_status;

/* Queue lengths, stream buffer size and timer period from the design's RTOS object table. */
#define MANAGER_Q_LEN 8U
#define LOGGER_Q_LEN 4U
#define RX_SB_SIZE 64U
#define TICK_PERIOD_MS 1000U

/* Priorities above idle and stacks in words: Manager routes everything, so it is
   highest; Logger is lowest so slow EEPROM work never delays the display. */
#define MANAGER_PRIO (tskIDLE_PRIORITY + 4U)
#define CLOCK_PRIO (tskIDLE_PRIORITY + 3U)
#define SENSOR_PRIO (tskIDLE_PRIORITY + 3U)
#define UART_PRIO (tskIDLE_PRIORITY + 3U)
#define DISPLAY_PRIO (tskIDLE_PRIORITY + 2U)
#define LOGGER_PRIO (tskIDLE_PRIORITY + 1U)

#define MANAGER_STACK 384U
#define CLOCK_STACK 256U
#define SENSOR_STACK 384U
#define UART_STACK 384U
#define DISPLAY_STACK 384U
#define LOGGER_STACK 512U

QueueHandle_t manager_q;
QueueHandle_t display_q;
QueueHandle_t latest_q;
QueueHandle_t logger_q;
StreamBufferHandle_t rx_sb;
SemaphoreHandle_t i2c_mutex;
TimerHandle_t tick_timer;

TaskHandle_t manager_task;
TaskHandle_t clock_task;
TaskHandle_t sensor_task;
TaskHandle_t uart_task;
TaskHandle_t display_task;
TaskHandle_t logger_task;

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

  return (OLED_Init(&hi2c1, &settings, &app_oled) == HAL_OK) &&
         (OLED_Clear(app_oled) == HAL_OK);
}

static bool rtc_init(void)
{
  bool running = false;

  if ((DS1307_Init(&hi2c1, &app_rtc) != HAL_OK) ||
      (DS1307_IsRunning(app_rtc, &running) != HAL_OK))
  {
    return false;
  }

  /* NOTE: a running oscillator keeps the time from the battery; leave it. */
  if (!running)
  {
    if (DS1307_SetDateTime(app_rtc, &RTC_DEFAULT_TIME) != HAL_OK)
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

  return bme280_init(&settings, &app_bme) == HAL_OK;
}

static bool eeprom_init(void)
{
  /* NOTE: AT24C32_Init's result is only its readiness probe; logger_init must run even
     when the EEPROM is absent, so the logger stores "not ready" and every log command
     reports an error instead of acting on an empty log. */
  AT24C32_Init(&eeprom, &hi2c1, AT24C32_A_PINS);
  if (logger_init(&app_logger, &eeprom) != HAL_OK)
  {
    return false;
  }

  printf("[LOG] head %lu\r\n", (unsigned long)app_logger.head_page);
  return true;
}

static void tick_timer_cb(TimerHandle_t timer)
{
  AppEvent ev = {};
  ev.type = EV_TICK;

  /* NOTE: runs in the timer service task, which must not block; a full inbox drops the tick. */
  xQueueSend(manager_q, &ev, 0);
}

/* Every handle is asserted: a NULL here means the FreeRTOS heap is too small. */
static void rtos_create(void)
{
  manager_q = xQueueCreate(MANAGER_Q_LEN, sizeof(AppEvent));
  configASSERT(manager_q);
  display_q = xQueueCreate(1, sizeof(Snapshot));
  configASSERT(display_q);
  latest_q = xQueueCreate(1, sizeof(Snapshot));
  configASSERT(latest_q);
  logger_q = xQueueCreate(LOGGER_Q_LEN, sizeof(LogCmd));
  configASSERT(logger_q);
  rx_sb = xStreamBufferCreate(RX_SB_SIZE, 1);
  configASSERT(rx_sb);
  i2c_mutex = xSemaphoreCreateMutex();
  configASSERT(i2c_mutex);
  tick_timer = xTimerCreate("tick", pdMS_TO_TICKS(TICK_PERIOD_MS), pdTRUE, nullptr,
                            tick_timer_cb);
  configASSERT(tick_timer);

  configASSERT(xTaskCreate(task_manager, "manager", MANAGER_STACK, nullptr, MANAGER_PRIO,
                           &manager_task) == pdPASS);
  configASSERT(xTaskCreate(task_clock, "clock", CLOCK_STACK, nullptr, CLOCK_PRIO,
                           &clock_task) == pdPASS);
  configASSERT(xTaskCreate(task_sensor, "sensor", SENSOR_STACK, nullptr, SENSOR_PRIO,
                           &sensor_task) == pdPASS);
  configASSERT(xTaskCreate(task_uart, "uart", UART_STACK, nullptr, UART_PRIO,
                           &uart_task) == pdPASS);
  configASSERT(xTaskCreate(task_display, "display", DISPLAY_STACK, nullptr, DISPLAY_PRIO,
                           &display_task) == pdPASS);
  configASSERT(xTaskCreate(task_logger, "logger", LOGGER_STACK, nullptr, LOGGER_PRIO,
                           &logger_task) == pdPASS);

  /* NOTE: before the scheduler runs, the start command is only queued, so block time is 0. */
  configASSERT(xTimerStart(tick_timer, 0) == pdPASS);

  printf("[RTOS] free heap %u bytes\r\n", (unsigned)xPortGetFreeHeapSize());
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

  /* NOTE: without this the ST-Link can't attach after a power-on while the core sleeps
     in tickless idle; OpenOCD sets the bit itself only once it has attached. */
  HAL_DBGMCU_EnableDBGSleepMode();

  /* NOTE: on I2C init failure every device stays FAIL and boot goes on. */
  if (I2C_Init(&hi2c1, I2C1, I2C_SPEED_HZ) != HAL_OK)
  {
    printf("[I2C] init failed\r\n");
  }
  else
  {
    i2c_scan();
    app_device_status.oled_ok = oled_init();
    app_device_status.rtc_ok = rtc_init();
    app_device_status.env_ok = env_init();
    app_device_status.eeprom_ok = eeprom_init();
  }

  printf("[DEV] OLED %s, RTC %s, BME280 %s, EEPROM %s\r\n", ok_str(app_device_status.oled_ok),
         ok_str(app_device_status.rtc_ok), ok_str(app_device_status.env_ok),
         ok_str(app_device_status.eeprom_ok));

  rtos_create();
}
