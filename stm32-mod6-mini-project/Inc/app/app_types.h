#ifndef APP_APP_TYPES_H
#define APP_APP_TYPES_H

/* NOTE: no HAL or driver headers here, so log_record.c builds and tests on the PC. */
#include <stdbool.h>
#include <stdint.h>

typedef struct
{
  uint16_t year;
  uint8_t month;   /* 1-12 */
  uint8_t day;     /* 1-31 */
  uint8_t weekday; /* 1 = Sunday ... 7 = Saturday, as on the DS1307 */
  uint8_t hour;    /* 0-23 */
  uint8_t minute;
  uint8_t second;
} AppDateTime;

/* One measurement cycle; invalid halves keep their *_ok flag false. */
typedef struct
{
  uint32_t seq;
  bool rtc_ok;
  AppDateTime dt;
  bool env_ok;
  int16_t temp_x10; /* 0.1 C */
  uint8_t hum_pct;
  uint16_t press_hpa;
} Snapshot;

/* Init results from app_init(); tasks only read it. */
typedef struct
{
  bool oled_ok;
  bool rtc_ok;
  bool env_ok;
  bool eeprom_ok;
} DeviceStatus;

typedef enum
{
  EV_TICK,
  EV_CLOCK,
  EV_SENSOR,
  EV_CMD,
} AppEventType;

typedef struct
{
  uint32_t seq;
  bool ok;
  AppDateTime dt;
} ClockData;

typedef struct
{
  uint32_t seq;
  bool ok;
  int16_t temp_x10;
  uint8_t hum_pct;
  uint16_t press_hpa;
} SensorData;

typedef enum
{
  CMD_STATUS,
  CMD_LOG_ON,
  CMD_LOG_OFF,
  CMD_FLUSH,
  CMD_READ,
  CMD_ERASE,
} ConsoleCmd;

/* Manager inbox item; `type` selects the union member (none for EV_TICK). */
typedef struct
{
  AppEventType type;
  union
  {
    ClockData clock;
    SensorData sensor;
    ConsoleCmd cmd;
  };
} AppEvent;

/* Commands the Manager forwards to the Logger task. */
typedef enum
{
  LOG_ON,
  LOG_OFF,
  LOG_FLUSH,
  LOG_READ,
  LOG_ERASE,
  LOG_STATUS,
} LogCmd;

#endif /* APP_APP_TYPES_H */
