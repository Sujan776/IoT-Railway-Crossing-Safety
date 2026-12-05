# Testing Results

The following behaviours were demonstrated in the Wokwi simulation and MQTTBridge session:

- ESP32 firmware initialized.
- Wi-Fi connectivity was available in the simulation.
- MQTT broker connection and telemetry publishing were observed.
- Distance readings appeared in MQTTBridge.
- Obstacle state was observed as `true` at a close distance (example: 1.9 cm).
- Obstacle state returned to `false` when the measured distance was clear (example: 55.4 cm).
- Gate state, sensor validity, obstacle state, and distance appeared as dashboard fields.
- MQTTBridge displayed a distance history chart.

These are simulation observations, not certification or validation for real railway use.
