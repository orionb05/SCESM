
#ifndef SCESM_COLLECTOR_BLE_H
#define SCESM_COLLECTOR_BLE_H

#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

int16_t start_ble_service(QueueHandle_t ble_queue);

#endif
