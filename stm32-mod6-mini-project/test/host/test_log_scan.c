/* Host test for log_scan_head; build and run from the project root:
 *   cc -Wall -IInc test/host/test_log_scan.c Src/logger/log_scan.c -o .pio/test_log_scan
 *   .pio/test_log_scan
 */
#include <stdio.h>

#include "logger/log_scan.h"

/* LOG_PAGE_COUNT in logger/logger.h, which can't be included here (HAL). */
#define RING 127U

static int failures;

/* Ring contents after storing counters first .. first + count - 1 on an erased log. */
static void fill(uint16_t numbers[RING], uint32_t first, uint32_t count) {
  for (uint32_t page = 0; page < RING; page++) {
    numbers[page] = LOG_SCAN_BLANK;
  }
  for (uint32_t seq = first; seq < first + count; seq++) {
    numbers[seq % RING] = (uint16_t)(seq % LOG_SCAN_NUMBER_MOD);
  }
}

static void check(const char *name, const uint16_t numbers[RING], uint32_t want) {
  const uint32_t got = log_scan_head(numbers, RING);
  if (got != want) {
    printf("FAIL %s: got %lu, want %lu\n", name, (unsigned long)got, (unsigned long)want);
    failures++;
  }
}

int main(void) {
  uint16_t numbers[RING];

  fill(numbers, 0, 0);
  check("blank log", numbers, 0);

  fill(numbers, 0, 3);
  check("3 records", numbers, 3);

  fill(numbers, 0, 127);
  check("exactly 127 records", numbers, 127);

  fill(numbers, 0, 130);
  check("130 records", numbers, 130);

  fill(numbers, 127000 - RING, RING);
  check("full ring at counter 127000", numbers, 127000);

  fill(numbers, 0, 10);
  numbers[5] = LOG_SCAN_BLANK;
  check("blank page among old records", numbers, 5);

  if (failures == 0) {
    printf("all log_scan tests passed\n");
  }
  return (failures == 0) ? 0 : 1;
}
