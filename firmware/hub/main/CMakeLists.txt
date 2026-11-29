idf_component_register(
    SRCS
        "hub_main.c"
        "hub_ble.c"
    INCLUDE_DIRS "."
    REQUIRES common ble_services
)
