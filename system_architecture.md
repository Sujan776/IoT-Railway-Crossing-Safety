# System Architecture

1. The HC-SR04 measures the simulated distance in front of the crossing.
2. The approach pushbutton starts the gate-closing sequence.
3. The ESP32 commands the servo to close the barrier and activates warning outputs.
4. The controller checks sensor validity and the configured 20 cm obstacle threshold.
5. The clearance pushbutton opens the gate only when the sensor reading is valid and no obstacle is detected.
6. The ESP32 connects to Wi-Fi and publishes JSON telemetry over MQTT.
7. MQTTBridge subscribes to the telemetry topic and displays the received fields and distance history.

```text
HC-SR04 + Pushbuttons
        |
        v
      ESP32 ----> Servo barrier
        |  ----> Red/Green LEDs
        |  ----> Buzzer
        |
      Wi-Fi
        |
        v
   MQTT broker
        |
        v
   MQTTBridge dashboard
```

The pushbuttons simulate approach and clearance inputs. This prototype does not detect actual trains.
