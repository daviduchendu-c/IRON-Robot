#pragma once

#include <Arduino.h>

namespace Config {

  // Drive motors
  constexpr int MOTOR_PWM_FREQ = 20000; // above audible range
  constexpr int MOTOR_PWM_RESOLUTION = 8; // 0-255 duty

  // PCA9685 servos
  constexpr uint8_t PCA9685_ADDR = 0x40;
  constexpr int SERVO_PWM_FREQ = 60;
  constexpr int SERVO_PULSE_MIN = 150; // ~0.5ms @ 50Hz/4096 ticks - calibrate per servo
  constexpr int SERVO_PULSE_MAX = 625; // ~2.5ms @ 50Hz/4096 ticks - calibrate per servo
  constexpr int PCA_CH_PAN = 0;
  constexpr int PCA_CH_TILT = 1;
  constexpr int PCA_CH_HATCH = 2;

  // Set true, flash, and power up to hold every servo at 90deg so horns/linkages can be mounted
  // at their mechanical center. Set back to false and reflash for normal operation afterward.
  constexpr bool CALIBRATE_SERVOS_ON_BOOT = false;

  // Soft end-stops (Implementation.md Stage 6) - calibrate against the neck mechanism
  constexpr int PAN_MIN_DEG = 20;
  constexpr int PAN_MAX_DEG = 160;
  constexpr int TILT_MIN_DEG = 40;
  constexpr int TILT_MAX_DEG = 140;
  constexpr int HATCH_CLOSED_DEG = 0;
  constexpr int HATCH_OPEN_DEG = 90;
  constexpr unsigned long HATCH_AUTO_CLOSE_MS = 8000;

  // Obstacle avoidance (Implementation.md Stage 5) - tune against real clutter
  constexpr int OBSTACLE_THRESHOLD_MM = 250;
  constexpr unsigned long AVOID_REVERSE_MS = 400;
  constexpr unsigned long AVOID_PIVOT_MS = 500;
  constexpr int AUTO_DRIVE_SPEED = 160; // 0-255
  constexpr int AUTO_TURN_SPEED = 170;

  // Manual-drive dead-man switch: stop motors if no drive command arrives in time
  constexpr unsigned long DRIVE_CMD_TIMEOUT_MS = 500;

  // Static-mode idle blink + speaker chirp (docs/Iron.md Section 9.3)
  constexpr unsigned long BLINK_INTERVAL_MIN_MS = 2500;
  constexpr unsigned long BLINK_INTERVAL_MAX_MS = 6000;
  constexpr unsigned long BLINK_RISE_MS = 90;
  constexpr unsigned long BLINK_HOLD_MS = 60;
  constexpr unsigned long BLINK_FALL_MS = 120;
  constexpr uint8_t BLINK_PEAK_WHITE = 220;
  constexpr int BLINK_CHIRPS_EVERY = 3; // chirp on every Nth blink only - keeps speaker output minimal

  // Speaker (MAX98357A on I2S1) - short soft tones only, not the Stage 11 TTS playback path
  constexpr int SPEAKER_SAMPLE_RATE = 16000;
  constexpr uint16_t CHIRP_FREQ_HZ = 880;
  constexpr uint16_t CHIRP_DURATION_MS = 90;
  constexpr float CHIRP_VOLUME = 0.12f; // 0..1

  // Mic (INMP441 on I2S0) - Implementation.md Stage 8 record/playback loopback bench test.
  // Shares the speaker's sample rate so the recorded buffer can be played back as-is.
  constexpr int MIC_SAMPLE_RATE = SPEAKER_SAMPLE_RATE;
  constexpr uint16_t MIC_LOOPBACK_MS = 2000;

  // ---------------------------------------------------------------------------
  // Voice assistant (docs/Iron.md Section 7.3, Implementation.md Stage 11)
  // ---------------------------------------------------------------------------

  // Capture. The recorder stops on VOICE_SILENCE_MS of quiet rather than always
  // running the full VOICE_MAX_RECORD_MS, so short questions upload sooner.
  constexpr uint16_t VOICE_MAX_RECORD_MS = 6000;   // hard cap; also sizes the PSRAM buffer
  constexpr uint16_t VOICE_MIN_RECORD_MS = 800;    // silence cannot end a query before this
  constexpr unsigned long VOICE_SILENCE_MS = 900;  // trailing quiet that ends the query
  constexpr uint16_t VOICE_SETTLE_MS = 150;        // dropped up front (mic bias + stale DMA); doubles as the room measurement
  constexpr uint16_t VOICE_MIN_USEFUL_MS = 400;    // anything shorter is a bump, not speech

  // Voice-activity threshold = the room floor measured during the settle window,
  // times OPEN_RATIO, but never below MIN_LEVEL - otherwise a dead-quiet room sets a
  // threshold so low that the mic's own hiss keeps the recorder open forever.
  constexpr float VOICE_VAD_OPEN_RATIO = 3.5f;
  constexpr int VOICE_VAD_MIN_LEVEL = 250;

  // Upload level. Whisper transcribes quiet audio poorly, so the recording is
  // peak-normalized before upload - capped, because gain lifts the noise floor by
  // exactly as much as the speech (see the notes in test/audio_demo/main.cpp).
  constexpr float VOICE_TARGET_PEAK = 0.90f; // fraction of full scale
  constexpr float VOICE_MAX_GAIN = 8.0f;

  // Gemini handles audio transcription and the reply in one multimodal request.
  constexpr const char* GEMINI_MODEL = "gemini-2.5-flash";
  constexpr const char* GEMINI_API_BASE =
      "https://generativelanguage.googleapis.com/v1beta/models/";
  constexpr int VOICE_MAX_REPLY_TOKENS = 160;  // includes transcript + reply JSON
  constexpr float VOICE_TEMPERATURE = 0.6f;
  constexpr const char* VOICE_PERSONA =
      "You are I.R.O.N., a small four-wheeled robot with a pan/tilt head, glowing eye LEDs "
      "and a hidden compartment behind a motorized hatch. Your answer is spoken aloud through "
      "a tiny speaker, so reply in at most two short sentences of plain conversational text - "
      "no lists, markdown, emoji or stage directions. If you are asked to do something you "
      "cannot do, say so briefly instead of pretending.";

  // ElevenLabs streaming TTS. pcm_16000 arrives as raw 16-bit mono PCM at exactly the
  // speaker's I2S rate, so it goes straight to the amp with no decoding step - the
  // whole reason for choosing it over the default MP3 output.
  constexpr const char* ELEVEN_TTS_MODEL = "eleven_flash_v2_5"; // lowest-latency model
  constexpr const char* ELEVEN_OUTPUT_FORMAT = "pcm_16000";
  constexpr uint32_t ELEVEN_SAMPLE_RATE = 16000; // must match ELEVEN_OUTPUT_FORMAT
  constexpr float ELEVEN_STABILITY = 0.4f;
  constexpr float ELEVEN_SIMILARITY = 0.75f;

  constexpr unsigned long VOICE_CONNECT_TIMEOUT_MS = 8000;
  constexpr unsigned long VOICE_HTTP_TIMEOUT_MS = 25000; // Section 7.5 budgets 9-18s end to end

  // Session feedback. The cue tones are louder than the Static-mode chirp because
  // they have to be heard from across a room, over the drive motors.
  constexpr float VOICE_CUE_VOLUME = 0.35f;
  constexpr unsigned long VOICE_FAILED_HOLD_MS = 2000; // how long the red "failed" eye holds before idling
  constexpr unsigned long VOICE_BREATHE_PERIOD_MS = 1600;
  constexpr uint8_t VOICE_LED_LISTENING[3] = {0, 190, 255};  // cyan, breathing
  constexpr uint8_t VOICE_LED_THINKING[3] = {255, 150, 0};   // amber, breathing
  constexpr uint8_t VOICE_LED_SPEAKING[3] = {40, 255, 90};   // green, steady
  constexpr uint8_t VOICE_LED_FAILED[3] = {255, 0, 0};       // red, steady

  // TTP223 touch activation (Implementation.md Stage 9)
  constexpr unsigned long TOUCH_DEBOUNCE_MS = 40; // the module debounces on-board; this is belt-and-braces

  // Web UI live-state broadcast interval
  constexpr unsigned long STATE_BROADCAST_MS = 250;

  // Wi-Fi connection diagnostics
  constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000; // retry WiFi.begin() if not up within this window
  constexpr unsigned long WIFI_STATUS_PRINT_MS = 10000; // periodic IP reminder on Serial
}
