#include <cstdio>
#include <cstdlib>

#include "app/app.h"
#include "app/app_rtos.h"
#include "app/app_types.h"

/* Characters per row at scale 1 on the 128-pixel-wide panel (8-pixel font). */
#define ROW_CHARS 16U
/* Room for any field values, even out of range; print_row cuts to the row width. */
#define LINE_LEN 32U

/* DS1307 weekday numbering: 1 = Sunday ... 7 = Saturday. */
static const char *weekday_name(uint8_t weekday)
{
  static const char *const names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

  if ((weekday < 1U) || (weekday > 7U))
  {
    return "---";
  }
  return names[weekday - 1U];
}

/* Pads to the full row width so a shorter text clears what the last frame left there,
   and cuts a longer one, which OLED_Print would reject. */
static void print_row(uint8_t row, uint8_t scale, const char *text)
{
  const int width = (int)(ROW_CHARS / scale);

  OLED_Printf(app_oled, row, scale, "%-*.*s", width, width, text);
}

static void render(const Snapshot *s)
{
  char date[LINE_LEN];
  char time[LINE_LEN];
  char temp_hum[LINE_LEN];
  char press[LINE_LEN];

  if (s->rtc_ok)
  {
    snprintf(date, sizeof(date), "%s %02u.%02u.%04u", weekday_name(s->dt.weekday), s->dt.day,
             s->dt.month, s->dt.year);
    snprintf(time, sizeof(time), "%02u:%02u:%02u", s->dt.hour, s->dt.minute, s->dt.second);
  }
  else
  {
    snprintf(date, sizeof(date), "--- --.--.----");
    snprintf(time, sizeof(time), "--:--:--");
  }

  if (s->env_ok)
  {
    snprintf(temp_hum, sizeof(temp_hum), "T %c%u.%uC  H %u%%", (s->temp_x10 < 0) ? '-' : '+',
             (unsigned)abs(s->temp_x10) / 10U, (unsigned)abs(s->temp_x10) % 10U, s->hum_pct);
    snprintf(press, sizeof(press), "P %u hPa", s->press_hpa);
  }
  else
  {
    snprintf(temp_hum, sizeof(temp_hum), "T --C  H --%%");
    snprintf(press, sizeof(press), "P -- hPa");
  }

  /* NOTE: one frame per mutex take, so a frame is never split by another device op. */
  if (xSemaphoreTake(i2c_mutex, pdMS_TO_TICKS(I2C_MUTEX_TIMEOUT_MS)) != pdTRUE)
  {
    return;
  }
  print_row(0, 1, date);
  print_row(2, 2, time);
  print_row(5, 1, temp_hum);
  print_row(6, 1, press);
  xSemaphoreGive(i2c_mutex);
}

void task_display(void *arg)
{
  for (;;)
  {
    Snapshot s;
    xQueueReceive(display_q, &s, portMAX_DELAY);
    render(&s);
  }
}
