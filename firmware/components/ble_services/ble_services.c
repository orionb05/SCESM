#include "ble_services.h"

#include "esp_log.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_store.h"
#include "services/gap/ble_svc_gap.h"

static const char *TAG = "ble_services";

void ble_store_config_init(void);

esp_err_t ble_services_stack_init(const char *device_name,
                                  ble_services_reset_fn *reset_cb,
                                  ble_services_sync_fn *sync_cb)
{
    esp_err_t error = nvs_flash_init();
    if (error == ESP_ERR_NVS_NO_FREE_PAGES ||
        error == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        error = nvs_flash_init();
    }
    if (error != ESP_OK) {
        return error;
    }

    error = nimble_port_init();
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "NimBLE initialization failed: %s", esp_err_to_name(error));
        return error;
    }

    ble_hs_cfg.reset_cb = reset_cb;
    ble_hs_cfg.sync_cb = sync_cb;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_store_config_init();

    ble_svc_gap_init();
    error = ble_svc_gap_device_name_set(device_name);
    if (error != 0) {
        ESP_LOGE(TAG, "Failed to set BLE device name: %d", error);
        return ESP_FAIL;
    }

    return ESP_OK;
}

void ble_services_host_task(void *arg)
{
    (void)arg;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void ble_services_stack_start(void)
{
    nimble_port_freertos_init(ble_services_host_task);
}
