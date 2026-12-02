idf_component_register(
    SRCS
        "bm_uart_hal.c"
    INCLUDE_DIRS "."
    REQUIRES freertos log esp_driver_uart
)
