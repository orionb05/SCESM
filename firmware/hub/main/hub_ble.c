/**
 * @file hub_ble.c
 * @brief BLE central scanning, connection, and telemetry handling.
 */

#include <inttypes.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "ble_protocol.h"
#include "ble_services.h"
#include "esp_log.h"
#include "host/ble_gatt.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "os/os_mbuf.h"

#include "hub_ble.h"

static const char *TAG = "hub_ble";
static uint8_t own_address_type;
static uint16_t connection_handle = BLE_HS_CONN_HANDLE_NONE;
static uint16_t service_end_handle;
static uint16_t co2_value_handle;
static uint16_t co2_cccd_handle;
static QueueHandle_t co2_queue;

static const ble_uuid16_t environment_service_uuid =
    BLE_UUID16_INIT(SCESM_ENV_SERVICE_UUID16);
static const ble_uuid128_t environment_co2_uuid =
    BLE_UUID128_INIT(SCESM_ENV_CO2_CHAR_UUID);

static int hub_ble_gap_event(struct ble_gap_event *event, void *arg);
static void hub_ble_scan(void);
static int hub_ble_service_discovered(uint16_t conn_handle,
                                      const struct ble_gatt_error *error,
                                      const struct ble_gatt_svc *service,
                                      void *arg);
static int hub_ble_characteristic_discovered(
    uint16_t conn_handle, const struct ble_gatt_error *error,
    const struct ble_gatt_chr *characteristic, void *arg);
static int hub_ble_descriptor_discovered(
    uint16_t conn_handle, const struct ble_gatt_error *error,
    uint16_t chr_val_handle, const struct ble_gatt_dsc *descriptor,
    void *arg);
static int hub_ble_subscription_written(uint16_t conn_handle,
                                        const struct ble_gatt_error *error,
                                        struct ble_gatt_attr *attr,
                                        void *arg);
static void hub_receive_telemetry(void *arg);

static void hub_ble_reset(int reason)
{
    ESP_LOGE(TAG, "NimBLE reset: %d", reason);
}

// Available as a callback for general connections
static void hub_ble_sync(void)
{
    int error = ble_hs_id_infer_auto(0, &own_address_type);
    if (error != 0) {
        ESP_LOGE(TAG, "Failed to infer BLE address type: %d", error);
        return;
    }

    hub_ble_scan();
}

// Searches for the collector BLE entity
static void hub_ble_scan(void)
{
    struct ble_gap_disc_params params = {0};
    params.filter_duplicates = 1;
    params.passive = 1;

    int error = ble_gap_disc(own_address_type, BLE_HS_FOREVER, &params,
                             hub_ble_gap_event, NULL);
    if (error != 0) {
        ESP_LOGE(TAG, "Failed to start scan: %d", error);
    }
}

// Finds the environmental sensing service on the collector
static int hub_ble_service_discovered(uint16_t conn_handle,
                                      const struct ble_gatt_error *error,
                                      const struct ble_gatt_svc *service,
                                      void *arg)
{
    (void)arg;

    if (error->status == 0 && service != NULL) {
        service_end_handle = service->end_handle;
        return ble_gattc_disc_chrs_by_uuid(
            conn_handle, service->start_handle, service->end_handle,
            &environment_co2_uuid.u, hub_ble_characteristic_discovered, NULL);
    }

    if (error->status != BLE_HS_EDONE) {
        ESP_LOGE(TAG, "Service discovery failed: %d", error->status);
        ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
    }
    return 0;
}

// Finds the CO2 characteristic inside the environmental sensing service
static int hub_ble_characteristic_discovered(
    uint16_t conn_handle, const struct ble_gatt_error *error,
    const struct ble_gatt_chr *characteristic, void *arg)
{
    (void)arg;

    if (error->status == 0 && characteristic != NULL) {
        co2_value_handle = characteristic->val_handle;
        return ble_gattc_disc_all_dscs(
            conn_handle, characteristic->val_handle, service_end_handle,
            hub_ble_descriptor_discovered, NULL);
    }

    if (error->status != BLE_HS_EDONE) {
        ESP_LOGE(TAG, "Characteristic discovery failed: %d", error->status);
        ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
    }
    return 0;
}

// Finds the descriptor used to enable CO2 notifications
static int hub_ble_descriptor_discovered(
    uint16_t conn_handle, const struct ble_gatt_error *error,
    uint16_t chr_val_handle, const struct ble_gatt_dsc *descriptor,
    void *arg)
{
    (void)chr_val_handle;
    (void)arg;

    if (error->status == 0 && descriptor != NULL &&
        ble_uuid_cmp(&descriptor->uuid.u,
                     BLE_UUID16_DECLARE(BLE_GATT_DSC_CLT_CFG_UUID16)) == 0) {
        co2_cccd_handle = descriptor->handle;
        uint8_t enable_notifications[2] = {1, 0};
        int write_error = ble_gattc_write_flat(
            conn_handle, co2_cccd_handle, enable_notifications,
            sizeof(enable_notifications), hub_ble_subscription_written, NULL);
        if (write_error != 0) {
            ESP_LOGE(TAG, "Failed to enable CO2 notifications: %d", write_error);
        }
        return 0;
    }

    if (error->status != BLE_HS_EDONE) {
        ESP_LOGE(TAG, "Descriptor discovery failed: %d", error->status);
        ble_gap_terminate(conn_handle, BLE_ERR_REM_USER_CONN_TERM);
    }
    return 0;
}

// Confirms whether the collector accepted the notification subscription
static int hub_ble_subscription_written(uint16_t conn_handle,
                                        const struct ble_gatt_error *error,
                                        struct ble_gatt_attr *attr,
                                        void *arg)
{
    (void)attr;
    (void)arg;
    ESP_LOGI(TAG, "CO2 notifications %s on connection %u",
             error->status == 0 ? "enabled" : "failed", conn_handle);
    return 0;
}

// Handles the handshake between the hub and the collector
static int hub_ble_gap_event(struct ble_gap_event *event, void *arg)
{
    (void)arg;

    switch (event->type) {
    case BLE_GAP_EVENT_DISC: {
        struct ble_hs_adv_fields fields = {0};
        int error = ble_hs_adv_parse_fields(&fields, event->disc.data,
                                            event->disc.length_data);
        if (error == 0 && fields.name != NULL &&
            fields.name_len == sizeof(SCESM_COLLECTOR_NAME) - 1 &&
            memcmp(fields.name, SCESM_COLLECTOR_NAME,
                   sizeof(SCESM_COLLECTOR_NAME) - 1) == 0) {
            ble_gap_disc_cancel();
            error = ble_gap_connect(own_address_type, &event->disc.addr,
                                    30000, NULL, hub_ble_gap_event, NULL);
            if (error != 0) {
                ESP_LOGE(TAG, "Failed to connect to collector: %d", error);
                hub_ble_scan();
            }
        }
        return 0;
    }

    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status != 0) {
            ESP_LOGW(TAG, "Collector connection failed: %d",
                     event->connect.status);
            hub_ble_scan();
            return 0;
        }

        connection_handle = event->connect.conn_handle;
        ESP_LOGI(TAG, "Connected to collector: %u", connection_handle);
        return ble_gattc_disc_svc_by_uuid(
            connection_handle, &environment_service_uuid.u,
            hub_ble_service_discovered, NULL);

    case BLE_GAP_EVENT_DISCONNECT:
        connection_handle = BLE_HS_CONN_HANDLE_NONE;
        co2_value_handle = 0;
        co2_cccd_handle = 0;
        hub_ble_scan();
        return 0;

    case BLE_GAP_EVENT_NOTIFY_RX: {
        scesm_co2_notification_t payload = {0};
        if (OS_MBUF_PKTLEN(event->notify_rx.om) != sizeof(payload) ||
            os_mbuf_copydata(event->notify_rx.om, 0, sizeof(payload),
                             &payload) != 0) {
            ESP_LOGW(TAG, "Received invalid CO2 payload");
            return 0;
        }

        if (xQueueSend(co2_queue, &payload, 0) != pdTRUE) {
            ESP_LOGW(TAG, "CO2 queue full, notification dropped");
        }
        return 0;
    }

    default:
        return 0;
    }
}

// Sequences through all hub BLE setup
int16_t start_hub_ble_client(void)
{
    esp_err_t error = ble_services_stack_init(
        "SCESM-Hub", hub_ble_reset, hub_ble_sync);
    if (error != ESP_OK) {
        return error;
    }

    co2_queue = xQueueCreate(10, sizeof(scesm_co2_notification_t));
    if (co2_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create CO2 queue");
        return 1;
    }

    BaseType_t task_result = xTaskCreatePinnedToCore(
        hub_receive_telemetry,
        "hub_ble_rx",
        4096,
        NULL,
        1,
        NULL,
        1);

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create hub BLE receive task");
        return 1;
    }

    ble_services_stack_start();
    return 0;
}

// Reads CO2 notifications from the hub queue for later processing
static void hub_receive_telemetry(void *arg)
{
    (void)arg;
    scesm_co2_notification_t payload;

    while (true) {
        if (xQueueReceive(co2_queue, &payload, portMAX_DELAY) != pdTRUE) {
            ESP_LOGE(TAG, "CO2 queue receive failed");
            continue;
        }

        ESP_LOGI(TAG, "CO2 notification seq=%" PRIu32 " co2=%d temp=%u rh=%u",
                 payload.sequence, payload.co2_raw, payload.temperature_raw,
                 payload.relative_humidity_raw);
    }
}
