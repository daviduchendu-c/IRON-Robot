#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>

#include "AutonomousDrive.h"
#include "Config.h"
#include "DriveController.h"
#include "EyeLights.h"
#include "Mic.h"
#include "ObstacleSensor.h"
#include "Pins.h"
#include "RobotState.h"
#include "ServoRig.h"
#include "Speaker.h"
#include "StaticShow.h"
#include "WebUI.h"
#include "secrets.h"

namespace {
  void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to Wi-Fi");

    unsigned long attemptStartMs = millis();
    while (WiFi.status() != WL_CONNECTED) {
      delay(300);
      Serial.print(".");
      if (millis() - attemptStartMs > Config::WIFI_CONNECT_TIMEOUT_MS) {
        Serial.println();
        Serial.println("Wi-Fi connect timed out, retrying...");
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        attemptStartMs = millis();
      }
    }

    Serial.println();
    Serial.print("IRON is online at http://");
    Serial.println(WiFi.localIP());
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  Drive::begin();
  ServoRig::begin();
  EyeLights::begin();
  ObstacleSensor::begin();
  Speaker::begin();
  Mic::begin();

  connectWiFi();
  WebUI::begin();
}

void loop() {
  static unsigned long lastBroadcastMs = 0;
  static unsigned long lastWifiPrintMs = 0;

  switch (robotState.mode) {
    case RobotMode::AUTONOMOUS: AutonomousDrive::tick(); break;
    case RobotMode::STATIC_SHOW: StaticShow::tick(); break;
    case RobotMode::MANUAL: break; // driven entirely by WebUI websocket commands
  }

  if (millis() - lastBroadcastMs >= Config::STATE_BROADCAST_MS) {
    WebUI::broadcastState();
    lastBroadcastMs = millis();
  }

  if (millis() - lastWifiPrintMs >= Config::WIFI_STATUS_PRINT_MS) {
    Serial.print("IRON is online at http://");
    Serial.println(WiFi.localIP());
    lastWifiPrintMs = millis();
  }
}
