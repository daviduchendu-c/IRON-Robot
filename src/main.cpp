#include <Arduino.h>
#include <WiFi.h>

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
#include "TouchTrigger.h"
#include "VoiceAssistant.h"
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

  Drive::begin();
  ServoRig::begin();
  EyeLights::begin();
  ObstacleSensor::begin();
  Speaker::begin();
  Mic::begin();
  VoiceAssistant::begin();
  TouchTrigger::begin();

  connectWiFi();
  WebUI::begin();
}

void loop() {
  static unsigned long lastBroadcastMs = 0;
  static unsigned long lastWifiPrintMs = 0;

  TouchTrigger::tick();
  VoiceAssistant::tick();

  const bool listening = VoiceAssistant::phase() == VoiceAssistant::Phase::LISTENING;

  switch (robotState.mode) {
    case RobotMode::AUTONOMOUS:
      // Motor whine swamps the mic (Implementation.md Stage 8 step 4), so the drive base
      // holds still for the couple of seconds a query is being recorded. Pausing the
      // state machine also preserves any reverse/pivot time still owed.
      AutonomousDrive::setPaused(listening);
      if (!listening) AutonomousDrive::tick();
      break;

    case RobotMode::STATIC_SHOW:
      // The idle show chirps through the same amp and paints the same LEDs the voice
      // session needs, so it pauses for the session and picks up where it left off.
      if (!VoiceAssistant::busy()) StaticShow::tick();
      break;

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
