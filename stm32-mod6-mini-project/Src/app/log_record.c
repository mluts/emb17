#include "app/log_record.h"

#include <stdio.h>

/* Humidity 100 would need a third digit. */
#define HUM_MAX_PCT 99U

bool log_record_format(const Snapshot *snap, uint32_t seq, char out[LOG_RECORD_LEN + 1U])
{
  const char sign = (snap->temp_x10 < 0) ? '-' : '+';
  const unsigned abs_t = (unsigned)((snap->temp_x10 < 0) ? -snap->temp_x10 : snap->temp_x10);
  const unsigned hum = (snap->hum_pct > HUM_MAX_PCT) ? HUM_MAX_PCT : snap->hum_pct;

  const int len =
      snprintf(out, LOG_RECORD_LEN + 1U, "%03lu %02u.%02u %02u:%02u %c%02u.%uC %02u%% %4u\n",
               (unsigned long)(seq % 1000U), snap->dt.day, snap->dt.month, snap->dt.hour,
               snap->dt.minute, sign, abs_t / 10U, abs_t % 10U, hum, (unsigned)snap->press_hpa);

  return len == (int)LOG_RECORD_LEN;
}
