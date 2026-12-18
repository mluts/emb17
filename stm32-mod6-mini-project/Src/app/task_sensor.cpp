#include <cmath>

#include "app/app.h"
#include "app/app_rtos.h"
#include "app/app_types.h"

void task_sensor(void *arg)
{
  for (;;)
  {
    /* The Manager's notification value is the cycle number to tag the reply with. */
    uint32_t seq = 0;
    xTaskNotifyWait(0, 0, &seq, portMAX_DELAY);

    AppEvent ev = {};
    ev.type = EV_SENSOR;
    ev.sensor.seq = seq;

    /* NOTE: the mutex stays taken across the ~10 ms forced-mode conversion inside
       bme280_measure, so no other device op splits the measurement. */
    bme280_measurement_t m = {};
    if (xSemaphoreTake(i2c_mutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) == pdTRUE)
    {
      ev.sensor.ok = bme280_measure(app_bme, &m) == HAL_OK;
      xSemaphoreGive(i2c_mutex);
    }

    /* Integers from here on, so formatting never needs float printf. */
    if (ev.sensor.ok)
    {
      ev.sensor.temp_x10 = (int16_t)lroundf(m.temperature_c * 10.0f);
      ev.sensor.hum_pct = (uint8_t)lroundf(m.humidity_rh);
      ev.sensor.press_hpa = (uint16_t)lroundf(m.pressure_hpa);
    }

    xQueueSend(manager_q, &ev, portMAX_DELAY);
  }
}
