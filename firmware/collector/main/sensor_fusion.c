#include "sensor_fusion.h"

#include "esp_log.h"

#include "telemetry.h"

static const char *TAG = "sensor_fusion";

typedef struct {
    QueueHandle_t sensor_queue;
    QueueHandle_t ble_queue;
} sensor_fusion_context_t;

static sensor_fusion_context_t context;

static void sensor_fusion_task(void *arg)
{
    sensor_fusion_context_t *fusion = arg;
    sensor_packet_t packet;

    while (true) {
        if (xQueueReceive(fusion->sensor_queue, &packet, portMAX_DELAY) != pdTRUE) {
            ESP_LOGE(TAG, "Failed to receive sensor packet.");
            continue;
        }

        // TODO: Perform sensor fusion here.
        // for now, forward the raw packet toward the BLE service.
        if (xQueueSend(fusion->ble_queue, &packet, 0) != pdTRUE) {
            ESP_LOGW(TAG, "BLE queue full; dropping sensor packet.");
        }
    }
}

void start_sensor_fusion(QueueHandle_t sensor_queue, QueueHandle_t ble_queue)
{
    context.sensor_queue = sensor_queue;
    context.ble_queue = ble_queue;

    xTaskCreate(
        sensor_fusion_task,
        "sensor_fusion",
        4096,
        &context,
        5,
        NULL
    );
}
