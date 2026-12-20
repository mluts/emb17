#include "logger/logger.h"

#include "logger/log_scan.h"

/* A record starts with its sequence counter modulo 1000 as 3 digits. */
#define RECORD_NUMBER_DIGITS 3U

#define HAL_GUARD(status)                                                      \
  if (status != HAL_OK) {                                                      \
    return status;                                                             \
  }

/// @brief Read the record number at the start of one ring page
/// @param number: the number, or LOG_SCAN_BLANK when the page doesn't start
/// with 3 digits (erased to 0xFF, or not a record)
static HAL_StatusTypeDef read_number(const LoggerHandleDef *logger,
                                     uint32_t page, uint16_t *number) {
  uint8_t digits[RECORD_NUMBER_DIGITS];

  HAL_StatusTypeDef status = AT24C32_Read(logger->eeprom, LOG_PAGE_ADDR(page),
                                          digits, sizeof(digits));
  HAL_GUARD(status);

  uint16_t value = 0;
  for (uint32_t i = 0; i < RECORD_NUMBER_DIGITS; i++) {
    if ((digits[i] < '0') || (digits[i] > '9')) {
      *number = LOG_SCAN_BLANK;
      return HAL_OK;
    }
    value = (uint16_t)(value * 10U + (digits[i] - '0'));
  }

  *number = value;
  return HAL_OK;
}

/// @brief Find the head from the record numbers of every ring page, so the
/// head never has to be written to the EEPROM
static HAL_StatusTypeDef restore_head(LoggerHandleDef *logger) {
  uint16_t numbers[LOG_PAGE_COUNT];

  for (uint32_t page = 0; page < LOG_PAGE_COUNT; page++) {
    HAL_StatusTypeDef status = read_number(logger, page, &numbers[page]);
    HAL_GUARD(status);
  }

  logger->head_page = log_scan_head(numbers, LOG_PAGE_COUNT);
  return HAL_OK;
}

HAL_StatusTypeDef logger_init(LoggerHandleDef *logger,
                              AT24C32_HandleTypeDef *eeprom) {
  logger->eeprom = eeprom;
  logger->head_page = 0;
  logger->eeprom_is_ready = AT24C32_IsReady(eeprom);

  HAL_GUARD(logger->eeprom_is_ready);

  return restore_head(logger);
}

/// @brief read one record
/// @param logger: logger handle
/// @param page: record sequence number
/// @param out: 32 record bytes plus a terminating NUL
/// @retval HAL Status of peripheral operation
HAL_StatusTypeDef logger_read(const LoggerHandleDef *logger, LogPage page,
                              char out[LOGGER_RECORD_LEN + 1U]) {
  HAL_GUARD(logger->eeprom_is_ready);

  HAL_StatusTypeDef status =
      AT24C32_Read(logger->eeprom, LOG_PAGE_ADDR(page), (uint8_t *)out,
                   LOGGER_RECORD_LEN);
  HAL_GUARD(status);

  // NOTE: records are stored without a NUL
  out[LOGGER_RECORD_LEN] = '\0';
  return HAL_OK;
}

/// @brief Append one record at the head of the ring
/// @param logger: logger handle
/// @param rec: exactly 32 record bytes, no NUL needed
/// @retval HAL Status of peripheral operation
HAL_StatusTypeDef logger_append(LoggerHandleDef *logger,
                                const char rec[LOGGER_RECORD_LEN]) {
  HAL_GUARD(logger->eeprom_is_ready);

  HAL_StatusTypeDef status =
      AT24C32_Write(logger->eeprom, LOG_PAGE_ADDR(logger->head_page),
                    (const uint8_t *)rec, LOGGER_RECORD_LEN);
  HAL_GUARD(status);

  logger->head_page++;

  return HAL_OK;
}

/// @brief Clear all records and restart numbering at 0
/// @param logger: logger handle
/// @retval HAL Status of peripheral operation
HAL_StatusTypeDef logger_erase(LoggerHandleDef *logger) {
  HAL_GUARD(logger->eeprom_is_ready);

  HAL_StatusTypeDef status =
      AT24C32_Fill(logger->eeprom, EEPROM_START_ADDR,
                   LOG_PAGE_COUNT * EEPROM_PAGE_SIZE, 0xFFU);
  HAL_GUARD(status);

  logger->head_page = 0;

  return HAL_OK;
}

/// @brief Return the oldest stored sequence number. Logger data is stored in
/// a ring buffer of LOG_PAGE_COUNT pages
/// @param logger: logger handle
/// @param tail: pointer to tail
/// @retval HAL Status of peripheral operation
HAL_StatusTypeDef logger_log_tail(const LoggerHandleDef *logger,
                                  LogPage *tail) {
  HAL_GUARD(logger->eeprom_is_ready);

  *tail = TAIL_PAGE(logger->head_page);

  return logger->eeprom_is_ready;
}
