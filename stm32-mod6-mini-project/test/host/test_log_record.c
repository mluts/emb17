/* Host test for log_record_format; build and run from the project root:
 *   cc -Wall -IInc test/host/test_log_record.c Src/app/log_record.c -o .pio/test_log_record
 *   .pio/test_log_record
 */
#include <stdio.h>
#include <string.h>

#include "app/log_record.h"

static int failures;

static Snapshot make_snapshot(uint8_t day, uint8_t month, uint8_t hour, uint8_t minute,
                              int16_t temp_x10, uint8_t hum_pct, uint16_t press_hpa)
{
  Snapshot s = {0};

  s.rtc_ok = true;
  s.dt.day = day;
  s.dt.month = month;
  s.dt.hour = hour;
  s.dt.minute = minute;
  s.env_ok = true;
  s.temp_x10 = temp_x10;
  s.hum_pct = hum_pct;
  s.press_hpa = press_hpa;
  return s;
}

static void check(const char *name, const Snapshot *s, uint32_t seq, const char *want)
{
  char out[LOG_RECORD_LEN + 1U];

  memset(out, 'X', sizeof(out));
  if (!log_record_format(s, seq, out))
  {
    printf("FAIL %s: returned false\n", name);
    failures++;
  }

  if (strcmp(out, want) != 0)
  {
    printf("FAIL %s: got \"%s\", want \"%s\"\n", name, out, want);
    failures++;
  }
  if ((strlen(out) != LOG_RECORD_LEN) || (out[LOG_RECORD_LEN - 1U] != '\n'))
  {
    printf("FAIL %s: length %zu, last char 0x%02X\n", name, strlen(out),
           (unsigned)(unsigned char)out[LOG_RECORD_LEN - 1U]);
    failures++;
  }
}

static void check_rejected(const char *name, const Snapshot *s)
{
  char out[LOG_RECORD_LEN + 1U];

  if (log_record_format(s, 42, out))
  {
    printf("FAIL %s: returned true for \"%s\"\n", name, out);
    failures++;
  }
}

int main(void)
{
  const Snapshot typical = make_snapshot(10, 12, 14, 3, 234, 45, 1013);
  const Snapshot negative = make_snapshot(1, 2, 6, 30, -55, 44, 998);

  check("typical record", &typical, 42, "042 10.12 14:03 +23.4C 45% 1013\n");
  check("negative temperature, low pressure", &negative, 7,
        "007 01.02 06:30 -05.5C 44%  998\n");

  const Snapshot sub_zero = make_snapshot(1, 2, 6, 30, -5, 44, 998);
  check("temperature -0.5 keeps its sign", &sub_zero, 7, "007 01.02 06:30 -00.5C 44%  998\n");

  check("seq 999", &typical, 999, "999 10.12 14:03 +23.4C 45% 1013\n");
  check("seq 1000 wraps to 000", &typical, 1000, "000 10.12 14:03 +23.4C 45% 1013\n");

  const Snapshot hum_full = make_snapshot(10, 12, 14, 3, 234, 100, 1013);
  check("humidity 100 stored as 99", &hum_full, 42, "042 10.12 14:03 +23.4C 99% 1013\n");

  const Snapshot press_low = make_snapshot(10, 12, 14, 3, 234, 45, 250);
  check("pressure 250 stored as is", &press_low, 42, "042 10.12 14:03 +23.4C 45%  250\n");

  const Snapshot press_huge = make_snapshot(10, 12, 14, 3, 234, 45, 10000);
  check_rejected("pressure 10000 hPa", &press_huge);

  const Snapshot too_hot = make_snapshot(10, 12, 14, 3, 1000, 45, 1013);
  check_rejected("temperature 100.0 C", &too_hot);

  if (failures == 0)
  {
    printf("all log_record tests passed\n");
  }
  return (failures == 0) ? 0 : 1;
}
