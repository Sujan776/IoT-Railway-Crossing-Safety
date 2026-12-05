#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Servo.h>
#include <PubSubClient.h>

// ==========================================
// IOT RAILWAY CROSSING SAFETY SYSTEM
// VERSION 3.1 - WIFI + MQTT
// ==========================================

// Wi-Fi
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// MQTT broker
const char* MQTT_SERVER = "test.mosquitto.org";
const int MQTT_PORT = 1883;

const char* MQTT_TOPIC =
  "railway-demo/crossing-7f3a/telemetry";

// MQTT objects
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// ==========================================
// PIN CONFIGURATION
// ==========================================

#define APPROACH_BUTTON 32
#define CLEARANCE_BUTTON 33

#define TRIG_PIN 22
#define ECHO_PIN 23

#define SERVO_PIN 18
#define BUZZER_PIN 25

#define RED_LED 26
#define GREEN_LED 27

// ==========================================
// SYSTEM SETTINGS
// ==========================================

#define OPEN_ANGLE 0
#define CLOSED_ANGLE 90

#define OBSTACLE_LIMIT 20

const unsigned long SENSOR_INTERVAL = 250;
const unsigned long GATE_CLOSE_TIME = 1000;
const unsigned long BUZZER_INTERVAL = 500;
const unsigned long DEBOUNCE_TIME = 50;
const unsigned long MQTT_INTERVAL = 2000;
const unsigned long MQTT_RETRY_INTERVAL = 5000;

// ==========================================
// SERVO
// ==========================================

Servo gateServo;

// ==========================================
// GATE STATES
// ==========================================

enum GateState {
  OPEN_STATE,
  CLOSING_STATE,
  CLOSED_STATE
};

GateState gateState = OPEN_STATE;

// ==========================================
// SENSOR VARIABLES
// ==========================================

float distanceCm = -1;

bool sensorValid = false;
bool obstacleDetected = false;

// ==========================================
// TIMERS
// ==========================================

unsigned long lastSensorRead = 0;
unsigned long gateCloseStart = 0;
unsigned long lastBuzzerToggle = 0;

unsigned long lastMQTTPublish = 0;
unsigned long lastMQTTRetry = 0;

// ==========================================
// BUZZER
// ==========================================

bool buzzerState = false;

// ==========================================
// BUTTON STRUCTURE
// ==========================================

struct Button {
  int pin;
  bool stableState;
  bool lastReading;
  unsigned long lastChange;
};

Button approachButton = {
  APPROACH_BUTTON, HIGH, HIGH, 0
};

Button clearanceButton = {
  CLEARANCE_BUTTON, HIGH, HIGH, 0
};

// ==========================================
// WIFI CONNECTION
// ==========================================

void connectWiFi() {

  Serial.println();
  Serial.println("CONNECTING TO WI-FI...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED &&
         attempts < 20) {

    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {

    Serial.println();
    Serial.println("WI-FI CONNECTED");

    Serial.print("IP ADDRESS: ");
    Serial.println(WiFi.localIP());

  } else {

    Serial.println();
    Serial.println("WI-FI CONNECTION FAILED");
    Serial.println("LOCAL CONTROL REMAINS AVAILABLE");
  }
}

// ==========================================
// MQTT CONNECTION
// ==========================================

void maintainMQTT() {

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!mqttClient.connected()) {

    if (millis() - lastMQTTRetry >=
        MQTT_RETRY_INTERVAL) {

      lastMQTTRetry = millis();

      Serial.print("CONNECTING TO MQTT BROKER... ");

      if (mqttClient.connect(
            "railway-crossing-esp32-7f3a")) {

        Serial.println("MQTT CONNECTED");

      } else {

        Serial.print("MQTT CONNECTION FAILED. STATE: ");
        Serial.println(mqttClient.state());
      }
    }
  }

  if (mqttClient.connected()) {
    mqttClient.loop();
  }
}

// ==========================================
// MQTT TELEMETRY
// ==========================================

void publishTelemetry() {

  if (!mqttClient.connected()) {
    return;
  }

  if (millis() - lastMQTTPublish <
      MQTT_INTERVAL) {
    return;
  }

  lastMQTTPublish = millis();

  const char* gateStatus;

  if (gateState == OPEN_STATE) {
    gateStatus = "OPEN";
  }
  else if (gateState == CLOSING_STATE) {
    gateStatus = "CLOSING";
  }
  else {
    gateStatus = "CLOSED";
  }

  char payload[200];

  snprintf(
    payload,
    sizeof(payload),
    "{\"gate\":\"%s\",\"distance_cm\":%.1f,"
    "\"sensor_valid\":%s,\"obstacle\":%s}",
    gateStatus,
    distanceCm,
    sensorValid ? "true" : "false",
    obstacleDetected ? "true" : "false"
  );

  if (mqttClient.publish(
        MQTT_TOPIC,
        payload)) {

    Serial.print("MQTT PUBLISHED: ");
    Serial.println(payload);

  } else {

    Serial.println("MQTT PUBLISH FAILED");
  }
}

// ==========================================
// BUTTON DEBOUNCE
// ==========================================

bool buttonPressed(Button &button) {

  bool reading = digitalRead(button.pin);

  if (reading != button.lastReading) {

    button.lastChange = millis();
    button.lastReading = reading;
  }

  if (millis() - button.lastChange >=
      DEBOUNCE_TIME) {

    if (reading != button.stableState) {

      button.stableState = reading;

      if (button.stableState == LOW) {
        return true;
      }
    }
  }

  return false;
}

// ==========================================
// ULTRASONIC SENSOR
// ==========================================

float readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

void updateSensor() {

  if (millis() - lastSensorRead <
      SENSOR_INTERVAL) {
    return;
  }

  lastSensorRead = millis();

  distanceCm = readDistance();

  sensorValid = distanceCm >= 0;

  obstacleDetected =
    sensorValid &&
    distanceCm <= OBSTACLE_LIMIT;

  if (!sensorValid) {

    Serial.println(
      "DISTANCE: SENSOR FAULT - NO ECHO");

  } else {

    Serial.print("DISTANCE: ");
    Serial.print(distanceCm, 1);
    Serial.println(" cm");
  }

  if (gateState != OPEN_STATE) {

    if (!sensorValid) {

      Serial.println("WARNING: SENSOR FAULT");

    } else if (obstacleDetected) {

      Serial.println("WARNING: OBSTACLE DETECTED");
    }
  }
}

// ==========================================
// GATE CLOSING
// ==========================================

void startClosingGate() {

  Serial.println();
  Serial.println("TRAIN APPROACH DETECTED");
  Serial.println("WARNING SIGNAL ACTIVATED");
  Serial.println("GATE CLOSING...");

  digitalWrite(RED_LED, HIGH);
  digitalWrite(GREEN_LED, LOW);

  gateServo.write(CLOSED_ANGLE);

  gateState = CLOSING_STATE;

  gateCloseStart = millis();
}

void finishClosingGate() {

  if (gateState == CLOSING_STATE &&
      millis() - gateCloseStart >=
      GATE_CLOSE_TIME) {

    gateState = CLOSED_STATE;

    Serial.println("GATE CLOSED");
    Serial.println("OBSTACLE MONITORING ACTIVE");
  }
}

// ==========================================
// GATE OPENING
// ==========================================

void openGate() {

  gateServo.write(OPEN_ANGLE);

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);

  digitalWrite(BUZZER_PIN, LOW);

  buzzerState = false;

  gateState = OPEN_STATE;

  Serial.println();
  Serial.println("TRAIN CLEARED");
  Serial.println("GATE OPEN");
}

// ==========================================
// BUZZER CONTROL
// ==========================================

void updateBuzzer() {

  if (gateState == OPEN_STATE) {

    digitalWrite(BUZZER_PIN, LOW);
    buzzerState = false;

    return;
  }

  if (millis() - lastBuzzerToggle >=
      BUZZER_INTERVAL) {

    lastBuzzerToggle = millis();

    buzzerState = !buzzerState;

    digitalWrite(BUZZER_PIN, buzzerState);
  }
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  // Button pins
  pinMode(APPROACH_BUTTON, INPUT_PULLUP);
  pinMode(CLEARANCE_BUTTON, INPUT_PULLUP);

  // Ultrasonic sensor
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Output pins
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  // Servo
  gateServo.setPeriodHertz(50);
  gateServo.attach(SERVO_PIN, 500, 2400);
  gateServo.write(OPEN_ANGLE);

  Serial.println();
  Serial.println("================================");
  Serial.println("IOT RAILWAY CROSSING SYSTEM");
  Serial.println("VERSION 3.1 - WIFI + MQTT");
  Serial.println("================================");

  Serial.println("ESP32 INITIALIZED");
  Serial.println("GATE OPEN");

  // Wi-Fi
  connectWiFi();

  // MQTT configuration
  mqttClient.setServer(
    MQTT_SERVER,
    MQTT_PORT
  );

  mqttClient.setBufferSize(256);

  Serial.println();
  Serial.println("SYSTEM READY");
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  // Sensor
  updateSensor();

  // Buttons
  bool approachPressed =
    buttonPressed(approachButton);

  bool clearancePressed =
    buttonPressed(clearanceButton);

  // Train approach
  if (approachPressed) {

    if (gateState == OPEN_STATE) {

      startClosingGate();

    } else {

      Serial.println(
        "APPROACH IGNORED: GATE NOT OPEN");
    }
  }

  // Gate closing completion
  finishClosingGate();

  // Train clearance
  if (clearancePressed) {

    if (gateState == CLOSED_STATE) {

      Serial.println();
      Serial.println("CLEARANCE SIGNAL RECEIVED");

      if (!sensorValid) {

        Serial.println(
          "GATE LOCKED: SENSOR FAULT");

      } else if (obstacleDetected) {

        Serial.println(
          "GATE LOCKED: OBSTACLE PRESENT");

      } else {

        openGate();
      }

    } else {

      Serial.println(
        "CLEARANCE IGNORED: GATE NOT CLOSED");
    }
  }

  // Buzzer
  updateBuzzer();

  // MQTT
  maintainMQTT();
  publishTelemetry();
}
