#include <cstdio>
#include <cstdlib>

#include "app/app.h"
#include "app/app_rtos.h"
#include "app/app_types.h"
#include "app/power.h"

/* Current cycle; Clock/Sensor replies tagged with another seq are stale and dropped. */
static uint32_t seq;
static Snapshot pending;
static bool got_clock;
static bool got_sensor;

/* Mailboxes keep only the newest snapshot, so publishing never blocks the Manager. */
static void publish(void)
{
  xQueueOverwrite(display_q, &pending);
  xQueueOverwrite(latest_q, &pending);
}

static void on_tick(void)
{
  /* A reply that missed its cycle leaves that half invalid (the *_ok flag stays false). */
  if ((seq != 0U) && !(got_clock && got_sensor))
  {
    publish();
  }

  seq++;
  pending = {};
  pending.seq = seq;
  got_clock = false;
  got_sensor = false;

  xTaskNotify(clock_task, seq, eSetValueWithOverwrite);
  xTaskNotify(sensor_task, seq, eSetValueWithOverwrite);
}

static void on_clock(const ClockData *c)
{
  if (c->seq != seq)
  {
    return;
  }

  pending.rtc_ok = c->ok;
  pending.dt = c->dt;
  got_clock = true;
  if (got_sensor)
  {
    publish();
  }
}

static void on_sensor(const SensorData *s)
{
  if (s->seq != seq)
  {
    return;
  }

  pending.env_ok = s->ok;
  pending.temp_x10 = s->temp_x10;
  pending.hum_pct = s->hum_pct;
  pending.press_hpa = s->press_hpa;
  got_sensor = true;
  if (got_clock)
  {
    publish();
  }
}

static const char *ok_str(bool ok)
{
  return ok ? "OK" : "FAIL";
}

/* System part of `status`: the newest published sample, the init results and the
   sleep count. */
static void print_status(void)
{
  Snapshot s;
  const bool have = xQueuePeek(latest_q, &s, 0) == pdTRUE;

  printf("\r\nsample ");
  if (have && s.rtc_ok)
  {
    printf("%02u.%02u.%04u %02u:%02u:%02u", s.dt.day, s.dt.month, s.dt.year, s.dt.hour,
           s.dt.minute, s.dt.second);
  }
  else
  {
    printf("--.--.---- --:--:--");
  }

  if (have && s.env_ok)
  {
    printf("  T %c%u.%uC  H %u%%  P %u hPa\r\n", (s.temp_x10 < 0) ? '-' : '+',
           (unsigned)abs(s.temp_x10) / 10U, (unsigned)abs(s.temp_x10) % 10U, s.hum_pct,
           s.press_hpa);
  }
  else
  {
    printf("  T --C  H --%%  P -- hPa\r\n");
  }

  printf("devices RTC %s, BME280 %s, OLED %s, EEPROM %s\r\n", ok_str(app_device_status.rtc_ok),
         ok_str(app_device_status.env_ok), ok_str(app_device_status.oled_ok),
         ok_str(app_device_status.eeprom_ok));
  printf("sleeps %lu\r\n", (unsigned long)app_sleep_count());
}

/* The Logger finishes forwarded commands and notifies the UART task itself. */
static void forward(LogCmd cmd)
{
  /* NOTE: timeout 0 so a full logger queue never stalls the measurement cycle. */
  if (xQueueSend(logger_q, &cmd, 0) != pdTRUE)
  {
    printf("\r\nerror: logger busy\r\n");
    xTaskNotifyGive(uart_task);
  }
}

static void on_cmd(ConsoleCmd cmd)
{
  switch (cmd)
  {
  case CMD_STATUS:
    print_status();
    forward(LOG_STATUS);
    break;
  case CMD_LOG_ON:
    forward(LOG_ON);
    break;
  case CMD_LOG_OFF:
    forward(LOG_OFF);
    break;
  case CMD_FLUSH:
    forward(LOG_FLUSH);
    break;
  case CMD_READ:
    forward(LOG_READ);
    break;
  case CMD_ERASE:
    forward(LOG_ERASE);
    break;
  }
}

void task_manager(void *arg)
{
  /* NOTE: Manager has the highest app priority, so this is the first line after start. */
  printf("[RTOS] scheduler started\r\n");

  for (;;)
  {
    AppEvent ev;
    xQueueReceive(manager_q, &ev, portMAX_DELAY);

    switch (ev.type)
    {
    case EV_TICK:
      on_tick();
      break;
    case EV_CLOCK:
      on_clock(&ev.clock);
      break;
    case EV_SENSOR:
      on_sensor(&ev.sensor);
      break;
    case EV_CMD:
      on_cmd(ev.cmd);
      break;
    }
  }
}
