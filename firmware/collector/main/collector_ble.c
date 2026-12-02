/**
 * @file collector_ble.c
 * @brief BLE peripheral service and telemetry notification handling.
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "ble_protocol.h"
#include "ble_services.h"
#include "collector_ble.h"
#include "esp_log.h"
#include "host/ble_gatt.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "os/os_mbuf.h"
#include "services/gatt/ble_svc_gatt.h"
#include "telemetry.h"

static const char *TAG = "collector_ble";
static QueueHandle_t telemetry_queue;
static uint16_t connection_handle = BLE_HS_CONN_HANDLE_NONE;
static uint16_t co2_value_handle;
static bool notify_enabled;
static uint32_t sequence;

static const ble_uuid16_t environment_service_uuid =
    BLE_UUID16_INIT(SCESM_ENV_SERVICE_UUID16);
static const ble_uuid128_t environment_co2_uuid =
    BLE_UUID128_INIT(SCESM_ENV_CO2_CHAR_UUID);

static int collector_ble_gap_event(struct ble_gap_event *event, void *arg);
static void collector_send_telemetry(void *arg);
static void collector_receive_telemetry(void *arg);

static int collector_gatt_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt,
                                 void *arg);

static const struct ble_gatt_svc_def collector_services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &environment_service_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &environment_co2_uuid.u,
                .access_cb = collector_gatt_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &co2_value_handle,
            },
            { 0 }
        },  
    },
    { 0 }
};

static void collector_ble_advertise(void);

static void collector_ble_reset(int reason)
{
    ESP_LOGE(TAG, "NimBLE reset: %d", reason);
}

// Available as a callback for general connections
static void collector_ble_sync(void)
{
    int error = ble_hs_util_ensure_addr(0);
    if (error != 0) {
        ESP_LOGE(TAG, "Failed to establish BLE address: %d", error);
        return;
    }

    collector_ble_advertise();
}

// Sets up a payload and buffer to send when the hub requests
static int collector_gatt_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt,
                                 void *arg)
{
    (void)conn_handle;
    (void)arg;

    if (ctxt->op != BLE_GATT_ACCESS_OP_READ_CHR ||
        attr_handle != co2_value_handle) {
        return BLE_ATT_ERR_UNLIKELY;
    }

    scesm_co2_notification_t empty_payload = {0};
    int error = os_mbuf_append(ctxt->om, &empty_payload, sizeof(empty_payload));
    return error == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

// Personalizes the collector BLE entity and waits for connection events
static void collector_ble_advertise(void)
{
    struct ble_gap_adv_params params = {0};
    struct ble_hs_adv_fields fields = {0};
    ble_uuid16_t advertised_uuid = environment_service_uuid;

    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (uint8_t *)SCESM_COLLECTOR_NAME;
    fields.name_len = sizeof(SCESM_COLLECTOR_NAME) - 1;
    fields.name_is_complete = 1;
    fields.uuids16 = &advertised_uuid;
    fields.num_uuids16 = 1;
    fields.uuids16_is_complete = 1;

    int error = ble_gap_adv_set_fields(&fields);
    if (error != 0) {
        ESP_LOGE(TAG, "Failed to set advertising fields: %d", error);
        return;
    }

    params.conn_mode = BLE_GAP_CONN_MODE_UND;
    params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    error = ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, NULL, BLE_HS_FOREVER,
                              &params, collector_ble_gap_event, NULL);
    if (error != 0) {
        ESP_LOGE(TAG, "Failed to start advertising: %d", error);
    }
}

// Handles the handshake between the collector and other BLE devices
static int collector_ble_gap_event(struct ble_gap_event *event, void *arg)
{
    (void)arg;

    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            connection_handle = event->connect.conn_handle;
            ESP_LOGI(TAG, "Hub connected: %u", connection_handle);
        } else {
            ESP_LOGW(TAG, "Connection failed: %d", event->connect.status);
            collector_ble_advertise();
        }
        return 0;

    case BLE_GAP_EVENT_DISCONNECT:
        connection_handle = BLE_HS_CONN_HANDLE_NONE;
        notify_enabled = false;
        collector_ble_advertise();
        return 0;

    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == co2_value_handle) {
            notify_enabled = event->subscribe.cur_notify != 0;
            ESP_LOGI(TAG, "CO2 notifications %s",
                     notify_enabled ? "enabled" : "disabled");
        }
        return 0;

    default:
        return 0;
    }
}

// Sets up a payload and buffer to send when the collector chooses
static int collector_ble_notify(const sensor_packet_t *packet)
{
    if (!notify_enabled || connection_handle == BLE_HS_CONN_HANDLE_NONE ||
        packet->type != SENSOR_CO2) {
        return BLE_HS_ENOTCONN;
    }

    scesm_co2_notification_t payload = {
        .version = SCESM_CO2_NOTIFICATION_VERSION,
        .sequence = sequence++,
        .co2_raw = packet->payload.co2.co2_concentration_raw,
        .temperature_raw = packet->payload.co2.temperature_raw,
        .relative_humidity_raw = packet->payload.co2.relative_humidity_raw,
        .sensor_status = (uint16_t)packet->payload.co2.status,
    };

    struct os_mbuf *om = os_msys_get_pkthdr(sizeof(payload), 0);
    if (om == NULL || os_mbuf_append(om, &payload, sizeof(payload)) != 0) {
        if (om != NULL) {
            os_mbuf_free_chain(om);
        }
        return BLE_HS_ENOMEM;
    }

    return ble_gatts_notify_custom(connection_handle, co2_value_handle, om);
}

// Sequences through all collector BLE setup
int16_t start_ble_service(QueueHandle_t ble_queue)
{
    telemetry_queue = ble_queue;

    // Sets up callbacks and BLE details
    esp_err_t error = ble_services_stack_init(
        SCESM_COLLECTOR_NAME, collector_ble_reset, collector_ble_sync);
    if (error != ESP_OK) {
        return error;
    }

    // Helps prep for official BLE stack start
    ble_svc_gatt_init();
    error = ble_gatts_count_cfg(collector_services);
    if (error != 0) {
        return error;
    }
    error = ble_gatts_add_svcs(collector_services);
    if (error != 0) {
        return error;
    }

    // Starts BLE tasks based on initialization and advertizing implementations above
    ble_services_stack_start();

    BaseType_t task_result = xTaskCreatePinnedToCore(
        collector_send_telemetry, "collector_ble_tx", 4096,
        NULL, 0, NULL, 1);
    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create collector BLE send task.");
        return 1;
    }

    task_result = xTaskCreatePinnedToCore(
        collector_receive_telemetry, "collector_ble_rx", 4096,
        NULL, 1, NULL, 1);
    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create collector BLE receive task.");
        return 1;
    }

    return 0;
}

static void collector_send_telemetry(void *arg)
{
    (void)arg;
    sensor_packet_t packet;

    while (true) {
        if (xQueueReceive(telemetry_queue, &packet, portMAX_DELAY) != pdTRUE) {
            ESP_LOGE(TAG, "Telemetry queue receive failed.");
            continue;
        }

        //ESP_LOGI(TAG, "Sending packet over BLE.");
        collector_ble_notify(&packet);
    }
}

static void collector_receive_telemetry(void *arg)
{
    (void)arg;
    vTaskDelete(NULL);
}
