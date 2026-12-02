# Central-hub application

The hub acts as the BLE central for collector telemetry.

- `hub_main.c` starts the shared bring-up routine and BLE central client.
- `hub_ble.c` scans for the collector service, connects, subscribes to
  notifications, and processes received telemetry.
