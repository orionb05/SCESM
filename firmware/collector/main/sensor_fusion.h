#ifndef SCESM_SENSOR_FUSION_H
#define SCESM_SENSOR_FUSION_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

void start_sensor_fusion(QueueHandle_t sensor_queue, QueueHandle_t ble_queue);

#endif
