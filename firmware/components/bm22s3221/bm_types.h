/**
 * @file bm_types.h
 * @brief BM22S3221 readings and status types shared with telemetry.
 */

#ifndef BM_TYPES_H
#define BM_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t ad_value;
    uint16_t powered_on_reference;
    uint16_t concentration;
} bm_readings_t;

typedef struct {
    bool preheating_done;
    bool calibration_in_progress;
    bool calibration_complete;
    bool zero_calibration_complete;
    bool gas_calibration_complete;
    bool sensor_fault;
    bool alarm_active;
} bm_status_t;

#endif
