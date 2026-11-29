# Telemetry component

Shared sensor data types used by the collector and hub firmware live here.

`telemetry.h` defines sensor identifiers, sensor readings, packet payloads, and
the packet structure passed between sensor, fusion, and BLE tasks. The
collector populates these structures before sending telemetry through BLE.

