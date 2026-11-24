idf_component_register(
    SRCS
        "sensirion_common.c"
        "sensirion_i2c.c"
        "sensirion_i2c_hal.c"
        "stcc4_i2c.c"
    INCLUDE_DIRS "."
    REQUIRES i2cdev freertos log
)
