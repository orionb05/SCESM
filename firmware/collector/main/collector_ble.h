
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

int16_t start_ble_service(QueueHandle_t ble_queue);

void collector_receive_telemetry(void* arg);

void collector_send_telemetry(void* arg);
