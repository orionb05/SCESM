#ifndef SCESM_BLE_PROTOCOL_H
#define SCESM_BLE_PROTOCOL_H

#include <stdint.h>

#define SCESM_COLLECTOR_NAME "SCESM-Collector"

#define SCESM_ENV_SERVICE_UUID16 0x181A

/* UUID bytes use the NimBLE BLE_UUID128_INIT ordering. */
#define SCESM_ENV_CO2_CHAR_UUID \
    0x9b, 0x6e, 0x3a, 0x11, 0x42, 0x7c, 0x4f, 0x91, \
    0x88, 0x20, 0x51, 0x62, 0x73, 0x84, 0x95, 0xa6

/* All multi-byte fields are little-endian on the wire. */
typedef struct __attribute__((packed)) {
    uint8_t version;
    uint32_t sequence;
    int16_t co2_raw;
    uint16_t temperature_raw;
    uint16_t relative_humidity_raw;
    uint16_t sensor_status;
} scesm_co2_notification_t;

#define SCESM_CO2_NOTIFICATION_VERSION 1

#endif
