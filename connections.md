# Circuit Connections

| Component | Signal | ESP32 |
|---|---|---:|
| Approach pushbutton | Input | GPIO 32 |
| Clearance pushbutton | Input | GPIO 33 |
| HC-SR04 | TRIG | GPIO 22 |
| HC-SR04 | ECHO | GPIO 23 |
| Servo | PWM | GPIO 18 |
| Active buzzer | Signal | GPIO 25 |
| Red LED | Control | GPIO 26 |
| Green LED | Control | GPIO 27 |

Power and ground connections are represented in `diagram.json`. The firmware configures the two pushbuttons as `INPUT_PULLUP`.

**Physical build caution:** HC-SR04 ECHO is typically 5 V; level-shift it before the ESP32 input. Use a suitable external servo supply with common ground.
