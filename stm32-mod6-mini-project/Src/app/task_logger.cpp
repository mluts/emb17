#include <cstdio>

#include "app/app.h"
#include "app/app_rtos.h"
#include "app/app_types.h"
#include "app/log_record.h"

// HACK: 1 minute for testing; the specified default is 5
#define LOG_INTERVAL_MIN 1U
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
  case LOG_ERASE:
  case LOG_STATUS:
    /* TODO: read, erase and the logger part of status. */
    printf("\r\nlogger: not implemented\r\n");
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
