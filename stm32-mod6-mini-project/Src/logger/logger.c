#include "logger/logger.h"

#define LOG_STATUS_MAGIC 0xABAD1DEA

typedef struct {
  LogPage head_page;
  uint32_t magic; // should be equal to LOG_STATUS_MAGIC
} LogStatusDef;

#define HAL_GUARD(status)                                                      \
  if (status != HAL_OK) {                                                      \
    return status;                                                             \
  }

/// @brief Save logging state to EEPROM reserved page
static HAL_StatusTypeDef save_logger_state(LoggerHandleDef *logger) {
  LogStatusDef log_status = {0};

  HAL_GUARD(logger->eeprom_is_ready);

  log_status.head_page = logger->head_page;
  log_status.magic = LOG_STATUS_MAGIC;

  return AT24C32_Write(logger->eeprom, LOG_STATUS_PAGE_ADDR,
                       (uint8_t *)&log_status, sizeof(log_status));
}

/// @brief Read logging state from EEPROM reserved page
static HAL_StatusTypeDef restore_logger_state(LoggerHandleDef *logger) {
  LogStatusDef log_status = {0};
  HAL_StatusTypeDef status = HAL_OK;

  HAL_GUARD(logger->eeprom_is_ready);

  status = AT24C32_Read(logger->eeprom, LOG_STATUS_PAGE_ADDR,
                        (uint8_t *)&log_status, sizeof(log_status));

  HAL_GUARD(status);

  // NOTE: a blank EEPROM reads 0xFF, so the magic doesn't match and the log
  // starts empty
  if (log_status.magic == LOG_STATUS_MAGIC) {
    logger->head_page = log_status.head_page;
  } else {
    logger->head_page = 0;
  }

  return status;
}

HAL_StatusTypeDef logger_init(LoggerHandleDef *logger,
                              AT24C32_HandleTypeDef *eeprom) {
  logger->eeprom = eeprom;
  logger->head_page = 0;
  logger->eeprom_is_ready = AT24C32_IsReady(eeprom);

  HAL_GUARD(logger->eeprom_is_ready);

  return restore_logger_state(logger);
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

  return save_logger_state(logger);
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

  return save_logger_state(logger);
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
