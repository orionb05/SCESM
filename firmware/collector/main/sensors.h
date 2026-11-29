/**
 * @file sensors.h
 * @brief Collector sensor task and reading interfaces.
 */

#ifndef SENSORS_H
#define SENSORS_H

#include "freertos/idf_additions.h"
#include "esp_err.h"
#include <inttypes.h>  // PRIx64

#include "telemetry.h"

#define SDA_PIN 8
#define SCL_PIN 9

esp_err_t sensors_init();
esp_err_t start_sensor_processing();

esp_err_t co2_sensor_init();
esp_err_t co2_sensor_read(QueueHandle_t sensor_queue);

esp_err_t co_sensor_init();
esp_err_t co_sensor_read(QueueHandle_t sensor_queue);

QueueHandle_t sensor_queue_get(sensor_type_t sensor_type);

void process_i2c_sensors(void* arg);
void process_uart_sensors(void* arg);

#endif
