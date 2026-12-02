# STCC4 component

This component provides the Sensirion STCC4 CO2 driver used by the collector.
It is built as an ESP-IDF component and communicates over I2C.

The STCC4 uses I2C address `0x64`. The collector configures the bus in
`sensors.c` and uses the public interface in `stcc4_i2c.h`.

The main source groups are:

- `stcc4_i2c.[ch]`: STCC4 commands and measurements.
- `sensirion_i2c.[ch]`: Sensirion frame and CRC helpers.
- `sensirion_i2c_hal.[ch]`: ESP32 I2C transport layer.
- `sensirion_common.[ch]`: Shared conversion helpers.
