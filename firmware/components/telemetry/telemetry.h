/**
 * @file telemetry.h
 * @brief Shared sensor packet and payload definitions.
 */

#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdbool.h>
#include <stdint.h>     // printf

#include "bm_types.h"

typedef enum {
    SENSOR_CO2,
    SENSOR_CO,
    SENSOR_BME,
    SENSOR_COUNT
} sensor_type_t;

typedef struct {
    int16_t co2_concentration_raw;
    uint16_t temperature_raw;
    uint16_t relative_humidity_raw;
    int16_t status;
} co2_reading_t;

typedef struct {
    bm_readings_t readings;
    bm_status_t status;
} co_reading_t;

typedef union {
    co2_reading_t co2;
    co_reading_t co;
} sensor_payload_t;

typedef struct {
    sensor_type_t type;
    //int64_t timestamp;
    sensor_payload_t payload;
} sensor_packet_t;

#endif
