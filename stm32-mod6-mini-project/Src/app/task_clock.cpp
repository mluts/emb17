#include "app/app.h"
#include "app/app_rtos.h"
#include "app/app_types.h"

void task_clock(void *arg)
{
  for (;;)
  {
    /* The Manager's notification value is the cycle number to tag the reply with. */
    uint32_t seq = 0;
    xTaskNotifyWait(0, 0, &seq, portMAX_DELAY);

    AppEvent ev = {};
    ev.type = EV_CLOCK;
    ev.clock.seq = seq;

    DS1307_DateTimeTypeDef dt = {};
    if (xSemaphoreTake(i2c_mutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE)
    {
      ev.clock.ok = DS1307_GetDateTime(app_rtc, &dt) == HAL_OK;
      xSemaphoreGive(i2c_mutex);
    }

    if (ev.clock.ok)
    {
      ev.clock.dt.year = dt.year;
      ev.clock.dt.month = dt.month;
      ev.clock.dt.day = dt.day;
      ev.clock.dt.weekday = dt.weekday;
      ev.clock.dt.hour = dt.hour;
      ev.clock.dt.minute = dt.minute;
      ev.clock.dt.second = dt.second;
    }

    xQueueSend(manager_q, &ev, portMAX_DELAY);
  }
}
