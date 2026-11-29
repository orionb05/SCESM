#ifndef SCESM_BLE_SERVICES_H
#define SCESM_BLE_SERVICES_H

#include "esp_err.h"

typedef void ble_services_reset_fn(int reason);
typedef void ble_services_sync_fn(void);

esp_err_t ble_services_stack_init(const char *device_name,
                                  ble_services_reset_fn *reset_cb,
                                  ble_services_sync_fn *sync_cb);

void ble_services_host_task(void *arg);
void ble_services_stack_start(void);

#endif
