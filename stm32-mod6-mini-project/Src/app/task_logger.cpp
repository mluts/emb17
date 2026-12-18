#include <cstdio>

#include "app/app.h"
#include "app/app_rtos.h"
#include "app/app_types.h"
#include "app/log_record.h"

/* Minutes between periodic records. */
#define LOG_INTERVAL_MIN 5U
#define LOG_INTERVAL_TICKS pdMS_TO_TICKS(LOG_INTERVAL_MIN * 60U * 1000U)

/* Periodic logging on/off; true after every reset and never stored in the EEPROM. */
static bool enabled = true;

/* Stores the newest published sample as one record and prints the result. */
static void write_latest(void)
{
  Snapshot s;
  if ((xQueuePeek(latest_q, &s, 0) != pdTRUE) || !s.rtc_ok || !s.env_ok)
  {
    printf("\r\nlog: warning: no valid sample, nothing stored\r\n");
    return;
  }

  char rec[LOG_RECORD_LEN + 1U];
  if (!log_record_format(&s, app_logger.head_page, rec))
  {
    printf("\r\nlog: warning: sample out of record range, nothing stored\r\n");
    return;
  }

  /* NOTE: a mutex timeout is reported as HAL_TIMEOUT, like a bus timeout. */
  HAL_StatusTypeDef status = HAL_TIMEOUT;
  if (xSemaphoreTake(i2c_mutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE)
  {
    status = logger_append(&app_logger, rec);
    xSemaphoreGive(i2c_mutex);
  }

  if (status == HAL_OK)
  {
    /* The record's own '\n' is dropped: only its 31 visible characters are printed. */
    printf("\r\nlog: %.*s\r\n", (int)(LOG_RECORD_LEN - 1U), rec);
  }
  else
  {
    printf("\r\nlog: error: EEPROM write failed (HAL status %d)\r\n", (int)status);
  }
}

/* Reads one record under the mutex, which is released again before the next record. */
static HAL_StatusTypeDef read_record(LogPage page, char out[LOGGER_RECORD_LEN + 1U])
{
  HAL_StatusTypeDef status = HAL_TIMEOUT;
  if (xSemaphoreTake(i2c_mutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE)
  {
    status = logger_read(&app_logger, page, out);
    xSemaphoreGive(i2c_mutex);
  }
  return status;
}

/* Prints every stored record, oldest first, then the count. */
static void read_all(void)
{
  LogPage tail = 0;
  if (logger_log_tail(&app_logger, &tail) != HAL_OK)
  {
    printf("\r\nlog: error: EEPROM not available\r\n");
    return;
  }

  const LogPage head = app_logger.head_page;
  if (tail == head)
  {
    printf("\r\nlog empty\r\n");
    return;
  }

  printf("\r\n");
  for (LogPage page = tail; page < head; page++)
  {
    char rec[LOGGER_RECORD_LEN + 1U];
    const HAL_StatusTypeDef status = read_record(page, rec);
    if (status != HAL_OK)
    {
      printf("log: error: EEPROM read failed (HAL status %d)\r\n", (int)status);
      return;
    }
    printf("%.*s\r\n", (int)(LOGGER_RECORD_LEN - 1U), rec);
  }
  printf("%lu records\r\n", (unsigned long)(head - tail));
}

/* NOTE: one mutex take for the whole erase (~1.5 s): the display pauses meanwhile,
   accepted because erase is rare and deliberate. */
static void erase_all(void)
{
  HAL_StatusTypeDef status = HAL_TIMEOUT;
  if (xSemaphoreTake(i2c_mutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE)
  {
    status = logger_erase(&app_logger);
    xSemaphoreGive(i2c_mutex);
  }

  if (status == HAL_OK)
  {
    printf("\r\nlog erased\r\n");
  }
  else
  {
    printf("\r\nlog: error: erase failed (HAL status %d)\r\n", (int)status);
  }
}

/* Logger part of `status`, printed right after the Manager's part. */
static void print_status(void)
{
  printf("logging %s\r\n", enabled ? "on" : "off");

  if (app_logger.eeprom_is_ready != HAL_OK)
  {
    printf("log: EEPROM not available\r\n");
    return;
  }

  const LogPage head = app_logger.head_page;
  const LogPage stored = (head < LOG_PAGE_COUNT) ? head : LOG_PAGE_COUNT;
  printf("sequence %lu, stored %lu\r\n", (unsigned long)head, (unsigned long)stored);

  if (stored == 0U)
  {
    printf("last record: none\r\n");
    return;
  }

  char rec[LOGGER_RECORD_LEN + 1U];
  const HAL_StatusTypeDef status = read_record(head - 1U, rec);
  if (status == HAL_OK)
  {
    printf("last record: %.*s\r\n", (int)(LOGGER_RECORD_LEN - 1U), rec);
  }
  else
  {
    printf("last record: read error (HAL status %d)\r\n", (int)status);
  }
}

static void handle(LogCmd cmd)
{
  switch (cmd)
  {
  case LOG_ON:
    enabled = true;
    printf("\r\nlogging on\r\n");
    break;
  case LOG_OFF:
    enabled = false;
    printf("\r\nlogging off\r\n");
    break;
  case LOG_FLUSH:
    /* Does not touch the periodic deadline, so the schedule doesn't shift. */
    write_latest();
    break;
  case LOG_READ:
    read_all();
    break;
  case LOG_ERASE:
    erase_all();
    break;
  case LOG_STATUS:
    print_status();
    break;
  }
}

void task_logger(void *arg)
{
  TickType_t next_deadline = xTaskGetTickCount() + LOG_INTERVAL_TICKS;

  for (;;)
  {
    /* Signed difference so a deadline already passed (or a tick-count wrap) gives 0. */
    const TickType_t now = xTaskGetTickCount();
    const int32_t left = (int32_t)(next_deadline - now);
    const TickType_t wait = (left > 0) ? (TickType_t)left : 0U;

    LogCmd cmd;
    if (xQueueReceive(logger_q, &cmd, wait) != pdTRUE)
    {
      /* Advance from the old deadline, not from now, so the period doesn't drift. */
      next_deadline += LOG_INTERVAL_TICKS;
      if (enabled)
      {
        write_latest();
      }
      continue;
    }

    handle(cmd);

    /* Every logger command ends here, so the console can print its prompt. */
    xTaskNotifyGive(uart_task);
  }
}
