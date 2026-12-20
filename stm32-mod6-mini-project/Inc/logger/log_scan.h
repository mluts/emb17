#ifndef LOG_SCAN_H
#define LOG_SCAN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Number of a page that holds no record (erased, or not starting with 3 digits). */
#define LOG_SCAN_BLANK 0xFFFFU

/* Records carry their sequence counter modulo 1000 as a 3-digit prefix. */
#define LOG_SCAN_NUMBER_MOD 1000U

/*
 * Returns the sequence counter of the next record, found from the record numbers of
 * the ring pages: numbers[i] is the number on page i, or LOG_SCAN_BLANK.
 * The ring size must share no factor with LOG_SCAN_NUMBER_MOD (127 does); the result is
 * then exact up to 127000 records.
 */
uint32_t log_scan_head(const uint16_t numbers[], uint32_t page_count);

#ifdef __cplusplus
}
#endif

#endif /* LOG_SCAN_H */
