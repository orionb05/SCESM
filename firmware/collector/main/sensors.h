#ifndef SENSORS_H
#define SENSORS_H

#include "freertos/idf_additions.h"
#include <inttypes.h>  // PRIx64

#include "telemetry.h"

#define SDA_PIN 8
#define SCL_PIN 9

int16_t sensors_init();
int16_t start_sensor_processing();

int16_t co2_sensor_init();
int16_t co2_sensor_read(QueueHandle_t sensor_queue);

QueueHandle_t sensor_queue_get(sensor_type_t sensor_type);

void process_i2c_sensors(void* arg);

#endif
