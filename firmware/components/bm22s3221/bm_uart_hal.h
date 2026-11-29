/**
 * @file bm_uart_hal.h
 * @brief Public UART interface for the BM22S3221 CO sensor.
 */

#ifndef BM_UART_HAL_H
#define BM_UART_HAL_H

#include "esp_err.h"
#include <inttypes.h>  // PRIx64

#include "bm_types.h"

#define BM_STATUS_FRAME_SIZE 32

esp_err_t bm_uart_init();

esp_err_t bm_reset_sensor();
esp_err_t bm_print_factory_info();

esp_err_t bm_get_serial_status(uint8_t *status);
esp_err_t bm_read_status_frame(
    bm_readings_t *readings,
    bm_status_t *status
);
esp_err_t bm_get_device_status(bm_status_t *status);

#endif
