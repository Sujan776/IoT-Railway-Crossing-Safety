# IoT-Based Railway Crossing Safety System

An ESP32-based educational simulation of a railway level-crossing controller. The prototype combines ultrasonic distance sensing, a servo-operated barrier, warning LEDs, a buzzer, Wi-Fi connectivity, MQTT telemetry, and a browser dashboard using MQTTBridge.

## Project links

- **Wokwi simulation:** https://wokwi.com/projects/482496007487063041
- **MQTTBridge:** https://www.mqttbridge.site/

## Features demonstrated

- Ultrasonic distance measurement using an HC-SR04.
- Approach and clearance inputs using two pushbuttons.
- Servo barrier states: `OPEN`, `CLOSING`, and `CLOSED`.
- Red/green LED indications and buzzer warning.
- Obstacle threshold configured to 20 cm.
- Clearance is refused if the sensor is invalid or an obstacle is detected.
- Wi-Fi connection using the Wokwi guest network.
- MQTT telemetry published to a public test broker.
- MQTTBridge displays gate status, distance, sensor validity, obstacle status, and a distance history chart.

## Hardware / Wokwi parts

- ESP32 DevKit V1 (Wokwi part: ESP32 DevKit C V4)
- HC-SR04 ultrasonic sensor
- SG90-style servo
- Red LED and green LED
- Two 220 ohm resistors
- Active buzzer
- Two pushbuttons

## Pin mapping

| Function | ESP32 GPIO |
|---|---:|
| Approach button | 32 |
| Clearance button | 33 |
| HC-SR04 TRIG | 22 |
| HC-SR04 ECHO | 23 |
| Servo signal | 18 |
| Buzzer | 25 |
| Red LED | 26 |
| Green LED | 27 |

The `diagram.json` file preserves the circuit description supplied for the Wokwi project. If you edit the circuit, update this table and the diagram together.

## Software and libraries

- Arduino framework for ESP32
- `ESP32Servo`
- `PubSubClient`
- Built-in ESP32 `WiFi` library

The Wokwi library manifest is `libraries.txt`.

## MQTT configuration

The supplied firmware publishes JSON telemetry using:

- Broker: `test.mosquitto.org`
- Port: `1883`
- Topic: `railway-demo/crossing-7f3a/telemetry`
- MQTT client ID: `railway-crossing-esp32-7f3a`

Example payload:

```json
{
  "gate": "CLOSED",
  "distance_cm": 1.9,
  "sensor_valid": true,
  "obstacle": true
}
```

This is a **public test broker and public topic**. Anyone may be able to read messages published there. Do not publish personal, confidential, or security-sensitive information. For a longer-term deployment, use a private broker, unique credentials, and TLS.

## Run in Wokwi

1. Open the Wokwi project link above.
2. Ensure `sketch.ino`, `diagram.json`, and `libraries.txt` are present.
3. Start the simulation.
4. Open the Serial Monitor.
5. Observe distance readings and MQTT connection/publish messages.
6. Use the approach button to initiate gate closing.
7. Set the ultrasonic distance below or equal to 20 cm to simulate an obstacle.
8. Press the clearance button while an obstacle is present; the gate should remain locked.
9. Move the simulated object beyond 20 cm and press clearance again; the gate can open when the sensor is valid.
10. Open MQTTBridge and subscribe to the topic above to view telemetry.

## Dashboard

MQTTBridge was used to view the JSON telemetry as live fields and a distance chart. The dashboard should show:

- `gate`
- `distance_cm`
- `sensor_valid`
- `obstacle`

The dashboard is a separate web service; this repository contains the device firmware and Wokwi circuit files, not the service's private account configuration.

## Safety and physical-hardware notes

This is an educational simulation/prototype, **not a certified railway signalling or safety controller**. Train approach and clearance are represented by pushbuttons; the prototype does not detect real trains or control real railway infrastructure.

For physical hardware:
- The HC-SR04 ECHO output is typically 5 V. Use a suitable voltage divider or level shifter before connecting it to an ESP32 GPIO.
- Power the servo from a suitable external supply and connect the supply ground to ESP32 ground.
- Do not connect this prototype to real railway equipment or rely on it for public safety.

## Repository contents

- `sketch.ino` — supplied ESP32 Version 3.1 Wi-Fi + MQTT firmware.
- `diagram.json` — supplied Wokwi circuit description.
- `libraries.txt` — Wokwi library dependencies.
- `docs/` — wiring, architecture, and test notes.
- `screenshots/` — place your own Wokwi and MQTTBridge screenshots here.

## Author

Sri Sujan V.M.
