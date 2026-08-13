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

  // Web UI live-state broadcast interval
  constexpr unsigned long STATE_BROADCAST_MS = 250;

  // Wi-Fi connection diagnostics
  constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000; // retry WiFi.begin() if not up within this window
  constexpr unsigned long WIFI_STATUS_PRINT_MS = 10000; // periodic IP reminder on Serial
}
