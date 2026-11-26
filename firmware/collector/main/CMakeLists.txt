idf_component_register(
    SRCS
        "collector_main.c"
        "collector_ble.c"
        "sensors.c"
        "sensor_fusion.c"
    INCLUDE_DIRS "."
    REQUIRES freertos i2cdev common stcc4 telemetry ble_services
)
