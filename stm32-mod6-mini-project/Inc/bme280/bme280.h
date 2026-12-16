#ifndef BME280_DRIVER_H
#define BME280_DRIVER_H

#include <stddef.h>
#include <stdint.h>

#include "stm32f4xx_hal.h"

#define BME280_CHIP_ID 0x60U
/* 7-bit address with SDO tied to GND. */
#define BME280_I2C_ADDR 0x76U

#ifdef __cplusplus
extern "C" {
#endif

/* Opaque BME280 handle. */
typedef struct bme280_s *bme280_handle_t;

/* Device settings; the I2C bus must already be initialized. */
typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint16_t addr; /* 7-bit address */
} bme280_settings_t;

/* Compensated measurement. */
typedef struct {
    float temperature_c;
    float pressure_hpa;
    float humidity_rh;
} bme280_measurement_t;

/*
 * Checks the chip ID and reads calibration into the single static instance.
 * Returns HAL_ERROR when the chip ID is not 0x60.
 */
HAL_StatusTypeDef bme280_init(const bme280_settings_t *settings, bme280_handle_t *bme);

/* Reads `len` registers starting at `reg` (auto-increment). */
HAL_StatusTypeDef bme280_read_registers(bme280_handle_t bme, uint8_t reg, uint8_t *data, size_t len);

/* Writes one register. */
HAL_StatusTypeDef bme280_write_register(bme280_handle_t bme, uint8_t reg, uint8_t value);

/* Runs one forced-mode measurement (x1 oversampling) and compensates it. */
HAL_StatusTypeDef bme280_measure(bme280_handle_t bme, bme280_measurement_t *out);

#ifdef __cplusplus
}
#endif

#endif /* BME280_DRIVER_H */
