


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "telemetry.h"
#include "collector_ble.h"
#include "esp_log.h"

static const char *TAG = "collector_ble";

int16_t start_ble_service(QueueHandle_t ble_queue){
    (void)ble_queue;


    BaseType_t task_result = xTaskCreatePinnedToCore(
        collector_send_telemetry,
        "pinned_task0_core1",
        4096,
        NULL,
        0,
        NULL,
        1
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create collector ble send task.");
        return 1;
    }

    task_result = xTaskCreatePinnedToCore(
        collector_receive_telemetry,
        "pinned_task0_core1",
        4096,
        NULL,
        1,
        NULL,
        1
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create collector ble receive task.");
        return 1;
    }

    return 0;
}

void collector_send_telemetry(void* arg){

    // Send health checks, sensor data, and fusion results



}

void collector_receive_telemetry(void* arg){

    // Send receive status updates, commands
    return;

}
