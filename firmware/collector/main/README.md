# Collector application

The collector application coordinates sensor tasks, telemetry queues, and BLE
notifications.

- `collector_main.c` starts sensor processing, sensor fusion, and BLE service.
- `sensors.c` initializes and reads the STCC4 and BM22S3221 sensors.
- `collector_ble.c` advertises the collector service and sends telemetry.
- `sensor_fusion.c` is the integration point for combining sensor data.
