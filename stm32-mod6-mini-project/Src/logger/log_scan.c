#include "logger/log_scan.h"

#include <stdbool.h>

/* Smallest counter that sits on `page` and carries `number`. */
static uint32_t sequence_from(uint32_t page, uint32_t number, bool ring_full,
                              uint32_t page_count) {
  uint32_t seq = number;
  // NOTE: at most page_count - 1 steps, because 1000 and the ring size share no factor
  while (seq % page_count != page) {
    seq += LOG_SCAN_NUMBER_MOD;
  }

  // NOTE: a full ring with a counter below page_count means the counter passed
  // page_count * 1000; adding it keeps the stored count at page_count
  if (ring_full && (seq < page_count)) {
    seq += page_count * LOG_SCAN_NUMBER_MOD;
  }
  return seq;
}

uint32_t log_scan_head(const uint16_t numbers[], uint32_t page_count) {
  uint16_t prev = numbers[page_count - 1U];

  for (uint32_t page = 0; page < page_count; page++) {
    const uint16_t num = numbers[page];

    /* The head is the first page that doesn't continue the previous record's number. */
    if (prev != LOG_SCAN_BLANK) {
      const uint32_t next = (prev + 1U) % LOG_SCAN_NUMBER_MOD;
      if (num != next) {
        return sequence_from(page, next, num != LOG_SCAN_BLANK, page_count);
      }
    }
    prev = num;
  }

  /* No record continues another one: the log is blank. */
  return 0U;
}
