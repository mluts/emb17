#ifndef LOGGER_H
#define LOGGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "at24c32/at24c32.h"

/* A2..A0 of the Tiny RTC's AT24C32: the boot scan finds it at 0x50. */
#define AT24C32_A_PINS 0U
#define EEPROM_START_ADDR 0x0000U
#define EEPROM_PAGE_SIZE 32U
#define EEPROM_PAGE_COUNT 128U

/* One record per page; the last page holds the binary logger status. */
#define LOGGER_RECORD_LEN EEPROM_PAGE_SIZE
#define LOG_STATUS_PAGE_ADDR                                                   \
  (EEPROM_START_ADDR + (EEPROM_PAGE_COUNT - 1U) * EEPROM_PAGE_SIZE)
#define LOG_PAGE_COUNT (EEPROM_PAGE_COUNT - 1U)
#define LOG_PAGE_ADDR(page)                                                    \
  (EEPROM_START_ADDR + ((page) % LOG_PAGE_COUNT) * EEPROM_PAGE_SIZE)

#define TAIL_PAGE(head_page)                                                   \
  ((head_page) >= LOG_PAGE_COUNT ? ((head_page) - LOG_PAGE_COUNT) : 0U)

/* Sequence number of a record; page in the ring is LogPage % LOG_PAGE_COUNT. */
typedef uint32_t LogPage;

typedef struct {
  LogPage head_page; /* sequence number of the next record */

  AT24C32_HandleTypeDef *eeprom;
  HAL_StatusTypeDef eeprom_is_ready;
} LoggerHandleDef;

/* Reads the status page; a missing or foreign status starts an empty log. */
HAL_StatusTypeDef logger_init(LoggerHandleDef *logger,
                              AT24C32_HandleTypeDef *eeprom);

/* Writes one record at head_page, then advances head_page and saves it. */
HAL_StatusTypeDef logger_append(LoggerHandleDef *logger,
                                const char rec[LOGGER_RECORD_LEN]);

/* Reads the record with sequence number `page`; out[LOGGER_RECORD_LEN] = '\0'. */
HAL_StatusTypeDef logger_read(const LoggerHandleDef *logger, LogPage page,
                              char out[LOGGER_RECORD_LEN + 1U]);

/* Fills every record page with 0xFF and saves head_page = 0. */
HAL_StatusTypeDef logger_erase(LoggerHandleDef *logger);

HAL_StatusTypeDef logger_log_tail(const LoggerHandleDef *logger, LogPage *tail);

#ifdef __cplusplus
}
#endif

#endif /* LOGGER_H */
