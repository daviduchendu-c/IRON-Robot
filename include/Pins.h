#pragma once

// I2C bus (PCA9685 @0x40) - docs/Iron.md Section 4
constexpr int PIN_I2C_SDA = 8;
constexpr int PIN_I2C_SCL = 9;

// HC-SR04 ultrasonic distance sensor (head pan/tilt bracket) - docs/Iron.md Section 4
constexpr int PIN_ULTRASONIC_TRIG = 41;
constexpr int PIN_ULTRASONIC_ECHO = 42;

// Motor driver 1 - front L/R
constexpr int PIN_FL_IN1 = 10;
constexpr int PIN_FL_IN2 = 11;
constexpr int PIN_FR_IN1 = 12;
constexpr int PIN_FR_IN2 = 13;
// Motor driver 2 - rear L/R
constexpr int PIN_RL_IN1 = 14;
constexpr int PIN_RL_IN2 = 15;
constexpr int PIN_RR_IN1 = 16;
constexpr int PIN_RR_IN2 = 17;

// Eye LEDs
constexpr int PIN_EYE_R = 18;
constexpr int PIN_EYE_G = 21;
constexpr int PIN_EYE_B = 38;
constexpr int PIN_EYE_W = 39;

// MAX98357A amp (I2S1) - docs/Iron.md Section 4/7.1.
constexpr int PIN_SPK_BCLK = 5;
constexpr int PIN_SPK_LRC = 6;
constexpr int PIN_SPK_DIN = 7;

// INMP441 mic (I2S0) - docs/Iron.md Section 4/7.1, Implementation.md Stage 8.
// L/R pin tied to GND selects the left channel slot.
constexpr int PIN_MIC_WS = 1;
constexpr int PIN_MIC_SCK = 2;
constexpr int PIN_MIC_SD = 4;

// Touch sensor - reserved for Stage 9/11 voice activation, not used by the web UI
constexpr int PIN_TOUCH = 40;
