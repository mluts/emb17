#ifndef APP_APP_H
#define APP_APP_H

#include "app/app_types.h"
#include "bme280/bme280.h"
#include "ds1307/ds1307.h"
#include "logger/logger.h"
#include "oled/oled.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Opened by app_init(); NULL when the device failed to init, which makes every
   driver call on it return HAL_ERROR. */
extern DS1307_HandleTypeDef *app_rtc;
extern bme280_handle_t app_bme;
extern OLED_HandleTypeDef *app_oled;
/* Owned by the Logger task once the scheduler runs. */
extern LoggerHandleDef app_logger;

/* Init results from app_init(); written before the scheduler starts, only read after. */
extern DeviceStatus app_device_status;

/* Call after osKernelInitialize() and before osKernelStart(). */
void app_init(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_APP_H */
