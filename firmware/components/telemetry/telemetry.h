#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>     // printf

typedef enum {
    SENSOR_CO2,
    SENSOR_BME,
    SENSOR_COUNT
} sensor_type_t;

typedef struct {
    int16_t co2_concentration_raw;
    uint16_t temperature_raw;
    uint16_t relative_humidity_raw;
} co2_reading_t;

typedef union {
    co2_reading_t co2;
} sensor_payload_t;

typedef struct {
    sensor_type_t type;
    int16_t status;
    //int64_t timestamp;
    sensor_payload_t payload;
} sensor_packet_t;

#endif
