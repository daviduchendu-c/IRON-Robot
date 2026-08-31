#include "TouchTrigger.h"

#include <Arduino.h>

#include "Config.h"
#include "Pins.h"
#include "VoiceAssistant.h"

namespace {
  int lastLevel = LOW;
  unsigned long lastChangeMs = 0;
}

namespace TouchTrigger {
  void begin() {
    pinMode(PIN_TOUCH, INPUT); // the TTP223 drives both HIGH and LOW actively, no pull needed
    lastLevel = digitalRead(PIN_TOUCH);
    Serial.printf("TouchTrigger: GPIO%d reads %s at boot\n", PIN_TOUCH, lastLevel == HIGH ? "HIGH" : "LOW");
  }

  void tick() {
    const int level = digitalRead(PIN_TOUCH);
    if (level == lastLevel || millis() - lastChangeMs < Config::TOUCH_DEBOUNCE_MS) return;

    lastChangeMs = millis();
    lastLevel = level;
    if (level == HIGH) VoiceAssistant::ask("touch");
  }
}
