// Standalone integration harness for the production AI voice pipeline.
//
// Build and run:
//   pio run -e ai-voice-test -t upload -t monitor
//
// Press Enter (or any serial key) to record a question. This deliberately omits
// the drive base, autonomous mode, obstacle sensor and web server so voice testing
// cannot start the motors and serial output stays focused on the cloud pipeline.

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>

#include "Config.h"
#include "EyeLights.h"
#include "Mic.h"
#include "Pins.h"
#include "RobotState.h"
#include "ServoRig.h"
#include "Speaker.h"
#include "VoiceAssistant.h"
#include "secrets.h"

namespace {
  const char* lastPhase = nullptr;

  void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("Connecting to Wi-Fi %s", WIFI_SSID);

    const unsigned long startedAt = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - startedAt < Config::WIFI_CONNECT_TIMEOUT_MS) {
      delay(300);
      Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("Wi-Fi ready: %s\n", WiFi.localIP().toString().c_str());
    } else {
      Serial.println("Wi-Fi timed out; voice requests will report offline.");
    }
  }

  void printResult() {
    const char* phase = VoiceAssistant::phaseName();
    if (phase == lastPhase) return;
    lastPhase = phase;
    Serial.printf("[voice] %s\n", phase);

    if (VoiceAssistant::phase() == VoiceAssistant::Phase::IDLE) {
      const String heard = VoiceAssistant::transcript();
      const String said = VoiceAssistant::reply();
      if (!heard.isEmpty()) Serial.printf("  heard: %s\n", heard.c_str());
      if (!said.isEmpty()) Serial.printf("  reply: %s\n", said.c_str());
      if (!said.isEmpty()) Serial.printf("  latency to speech: %lums\n", VoiceAssistant::lastLatencyMs());
      Serial.println("Press Enter to ask another question.");
    } else if (VoiceAssistant::phase() == VoiceAssistant::Phase::FAILED) {
      Serial.printf("  error: %s\n", VoiceAssistant::error().c_str());
    }
  }
}

void setup() {
  Serial.begin(115200);
  // Native USB serial often reconnects after reset. Give the monitor time to
  // reattach, then do Wi-Fi first so all hardware diagnostics remain visible.
  delay(1500);
  Serial.println("\n=== I.R.O.N. AI voice integration test ===");

  connectWiFi();

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  robotState.mode = RobotMode::MANUAL;
  ServoRig::begin();
  EyeLights::begin();
  Speaker::begin();
  Serial.println("Speaker self-test: three beeps...");
  for (int i = 0; i < 3; ++i) {
    Speaker::chirp(880, 180, 0.8f);
    Speaker::drain();
    delay(120);
  }
  Mic::begin();
  VoiceAssistant::begin();

  Serial.println("Press Enter, wait for the two listening beeps, then speak.");
}

void loop() {
  VoiceAssistant::tick();
  ServoRig::tick();
  printResult();

  if (Serial.available()) {
    while (Serial.available()) Serial.read();
    VoiceAssistant::ask("serial");
  }

  delay(10);
}
