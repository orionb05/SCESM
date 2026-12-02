/**
 * @file collector_main.c
 * @brief Collector application startup and task coordination.
 */

#include "scesm_bringup.h"
#include "collector_ble.h"
#include "sensors.h"
#include "sensor_fusion.h"
#include "telemetry.h"

void app_main(void)
{
    scesm_bringup_start("collector");

    // Long term code will need to initialize sensors,
    // wait for calibration, start polling, connect via BLE,
    // do sensor fusion, and more

    if (start_sensor_processing() != 0) {
        return;
    }

    QueueHandle_t ble_queue = xQueueCreate(100, sizeof(sensor_packet_t));
    if (ble_queue == NULL) {
        return;
    }

    start_sensor_fusion(sensor_queue_get(SENSOR_CO2), ble_queue);

    start_ble_service(ble_queue);
}
