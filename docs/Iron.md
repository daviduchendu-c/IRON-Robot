# I.R.O.N. — Interactive Road Obstacle Navigator
## Product Requirements Document

## 1. Product Overview

A small mobile robot that autonomously drives around while avoiding obstacles and can also be talked to — it answers questions using a cloud LLM voice assistant, reacts with animatronic head movement and LED expressions, and hides a secret note behind a motorized hatch.

## 2. Features & Functionalities

| Feature | Description |
|---|---|
| Voice assistant | Wake-word / touch activated; sends speech to a cloud LLM API pipeline and speaks the response back |
| Self-driving / obstacle avoidance | Fully offline — uses a single ultrasonic distance sensor to steer around obstacles via differential (skid) drive |
| Phone control | Manual drive override via Wi-Fi (local web app) |
| Head animatronics | 2-axis neck (pan + tilt) reacts to voice interaction and driving events |
| Hatch door | Motorized flap opens/closes to reveal a hidden compartment |
| Expressions | RGB + white "eye" LEDs show pre-programmed moods/states (idle, listening, thinking, alert, etc.) |

## 3. Hardware Components & Bill of Materials

| # | Component | Qty | Purpose |
|---|---|---|---|
| 1 | ESP32-S3-WROOM-1 N16R8 | 1 | Main controller — Wi-Fi, dual-core, enough GPIO/PWM/I2C for all peripherals |
| 2 | INMP441 (I2S MEMS mic) | 1 | Voice capture for wake-word + speech |
| 3 | MAX98357A (I2S amp) | 1 | Drives a small speaker for voice responses |
| 4 | HC-SR04 (ultrasonic distance sensor) | 1 | Obstacle detection for self-driving (GPIO trig/echo) |
| 5 | Servo motor | 3 | Neck pan (1), neck tilt (1), hatch door (1) |
| 6 | PCA9685 (16-ch PWM/servo driver) | 1 | Drives all 3 servos over I2C — offloads PWM generation from the ESP32 |
| 7 | BO motor (gear motor) | 4 | Drive wheels (differential/skid steering — no separate steering servo) |
| 8 | MX1508 / L298-mini dual motor driver | 2 | Drives the 4 BO motors |
| 9 | RGB LED | 1 | Eye/expression color |
| 10 | White LED | 1 | Eye/expression accent |
| 11 | 3.7V Li-ion cell | 3 (parallel) | Main power — 3A combined rating, pack has built-in battery protection |
| 12 | TTP223 touch sensor | 1 | Activates voice assistant via touch |
| 13 | TP4056 charging module | 2 (parallel) | Charges the 3P Li-ion pack, split across two modules |
| 14 | Boost converter (5V) | 1 | Logic/servo rail |
| 15 | Boost converter (6V) | 1 | Motor rail |

> **Note on steering:** the robot has no dedicated steering servo. Direction changes come from the differential speed between the left- and right-side BO motors (skid-steering), as in a typical tank-drive robot.

## 4. Pinout

### Reserved / avoided ESP32-S3 pins

| Pins | Reason |
|---|---|
| GPIO0 | Boot mode strap (BOOT button) |
| GPIO3 | Strapping pin (JTAG source select) |
| GPIO19, GPIO20 | Native USB D-/D+ |
| GPIO26–32 | Internal SPI flash — not broken out |
| GPIO33–37 | Confirmed — used by octal PSRAM on the N16R8 module |
| GPIO43, GPIO44 | UART0 TX/RX — flashing & serial monitor |
| GPIO45, GPIO46 | Strapping pins (VDD_SPI / boot select) |

### Pin map

| Peripheral | Signal | GPIO / Bus | Notes |
|---|---|---|---|
| INMP441 mic (I2S0) | WS (LRCLK) | GPIO1 | |
| INMP441 mic (I2S0) | SCK (BCLK) | GPIO2 | |
| INMP441 mic (I2S0) | SD (data out) | GPIO4 | |
| INMP441 mic (I2S0) | L/R select | — | → GND (fixed) |
| MAX98357A amp (I2S1) | BCLK | GPIO5 | |
| MAX98357A amp (I2S1) | LRC | GPIO6 | |
| MAX98357A amp (I2S1) | DIN | GPIO7 | |
| MAX98357A amp (I2S1) | SD (enable) | — | → 3.3V (fixed, always-on) |
| I2C bus | SDA | GPIO8 | |
| I2C bus | SCL | GPIO9 | |
| HC-SR04 ultrasonic (head pan/tilt bracket) | TRIG | GPIO41 | |
| HC-SR04 ultrasonic (head pan/tilt bracket) | ECHO | GPIO42 | Via voltage divider/level shifter — HC-SR04 ECHO is 5V, ESP32-S3 GPIO is 3.3V-logic |
| PCA9685 | on I2C bus | addr 0x40 (default) | |
| PCA9685 | → Servo ch 0 | — | Neck pan |
| PCA9685 | → Servo ch 1 | — | Neck tilt |
| PCA9685 | → Servo ch 2 | — | Hatch door |
| PCA9685 | V+ (servo power) | — | 5V rail |
| Motor driver 1 (front L/R) | FL IN1 | GPIO10 | |
| Motor driver 1 (front L/R) | FL IN2 | GPIO11 | |
| Motor driver 1 (front L/R) | FR IN1 | GPIO12 | |
| Motor driver 1 (front L/R) | FR IN2 | GPIO13 | |
| Motor driver 2 (rear L/R) | RL IN1 | GPIO14 | |
| Motor driver 2 (rear L/R) | RL IN2 | GPIO15 | |
| Motor driver 2 (rear L/R) | RR IN1 | GPIO16 | |
| Motor driver 2 (rear L/R) | RR IN2 | GPIO17 | |
| RGB "eye" LED | Red | GPIO18 | |
| RGB "eye" LED | Green | GPIO21 | |
| RGB "eye" LED | Blue | GPIO38 | |
| White accent LED | — | GPIO39 | |
| TTP223 touch | Digital in | GPIO40 | |

### Pin connection diagram

```mermaid
graph LR
  MCU["ESP32-S3-WROOM-1 N16R8"]

  I2C(("I2C Bus<br/>SDA=GPIO8, SCL=GPIO9"))
  MCU --- I2C
  I2C --- PCA["PCA9685<br/>addr 0x40"]
  PCA -->|ch0| PAN["Neck Pan Servo"]
  PCA -->|ch1| TILT["Neck Tilt Servo"]
  PCA -->|ch2| HATCH["Hatch Servo"]

  MCU -->|"TRIG=41, ECHO=42"| US["HC-SR04 Ultrasonic"]

  MCU -->|"WS=1, SCK=2, SD=4"| MIC["INMP441 Mic (I2S0)"]
  MCU -->|"BCLK=5, LRC=6, DIN=7"| AMP["MAX98357A Amp (I2S1)"]

  MCU -->|"IN1=10, IN2=11"| FL["FL Motor (Driver 1)"]
  MCU -->|"IN1=12, IN2=13"| FR["FR Motor (Driver 1)"]
  MCU -->|"IN1=14, IN2=15"| RL["RL Motor (Driver 2)"]
  MCU -->|"IN1=16, IN2=17"| RR["RR Motor (Driver 2)"]

  MCU -->|GPIO18| RED["RGB LED - Red"]
  MCU -->|GPIO21| GRN["RGB LED - Green"]
  MCU -->|GPIO38| BLU["RGB LED - Blue"]
  MCU -->|GPIO39| WHT["White accent LED"]
  MCU -->|GPIO40| TCH["TTP223 Touch"]
```

Driver 1 handles the front motors, Driver 2 the rear motors; the left-side pair (FL+RL) and right-side pair (FR+RR) are always driven together for skid-steering, per Section 3's note on steering.

## 5. Power System

- **Battery:** 3× 3.7V Li-ion cells in parallel (3P), 3A combined rating, with built-in battery protection (over-charge/over-discharge/over-current) → nominal 3.7V pack, higher combined capacity, same voltage as a single cell.
- **Charging:** 2× TP4056 modules in parallel, each with its own current-sense resistor, both tied to the 3P pack — splits charge current across two modules instead of overdriving a single module's resistor rating.
- **Boost converters:**
  - 5V rail — ESP32-S3 logic, mic, amp, PCA9685 logic + servo power (V+), HC-SR04 ultrasonic
  - 6V rail — BO drive motors (via the two motor drivers)
- **Motor rail:** BO motors run off the 6V boost supply.
- **Servo rail:** All 3 servos are powered from the PCA9685's V+ pin, fed by the 5V rail — keep this separate from the motor 6V rail so motor current spikes don't cause servo brownouts/jitter.

## 6. Technology Stack

- **Connectivity:** Wi-Fi (built into ESP32-S3-WROOM-1 N16R8) for web control and cloud LLM access.
- **Onboard / offline capable:**
  - Self-driving & obstacle avoidance — runs fully locally using HC-SR04 ultrasonic readings, no internet required.
  - Wake-word detection / touch activation — runs locally on-device.
  - Pre-programmed expressions (LED patterns, head gestures) — stored on-device, no internet required.

### Summary behavior

| Internet available? | Self-driving | Voice assistant | Expressions |
|---|---|---|---|
| No | ✅ Works | ❌ Disabled | ✅ Works |
| Yes | ✅ Works | ✅ Works | ✅ Works |

## 7. Voice Assistant Software Implementation Guide

Reference: "Build Iron: DIY ESP32-S3 AI Voice Assistant" tutorial. Details the software/firmware build for the voice assistant feature in Section 2.

### 7.1 Hardware Connections (I2S Protocol)

The ESP32-S3 serves as the brain, utilizing its dual I2S peripherals to manage bidirectional digital audio.

- **INMP441 microphone (audio input):** streams 16-bit mono digital audio to the ESP32-S3 over I2S.
- **MAX98357A DAC & amplifier (audio output):** converts digital audio streams back into raw signals for the 3-ohm speaker.

### 7.2 Local Wake Word Engine for "Iron"

To trigger the assistant, the ESP32-S3 runs TensorFlow Lite Micro locally and offline to listen for the name "Iron".

- **Acoustic spectrogram:** audio is captured at 16 kHz and divided into 30 ms slices with a 20 ms stride (10 ms overlap). An FFT algorithm outputs 40 frequency bins over 49 time slices (≈1 second of audio) to form a 1,960-element spectrogram image.
- **CNN model:** a quantized neural network (19 KB) runs inference directly on the CPU to detect the wake word with high efficiency.

### 7.3 Cloud API Assistant Pipeline

Once Iron detects its name, it plays a pre-recorded tone and records the query:

- **Speech-to-text:** the recorded query is sent as a multipart/form-data audio payload to the Groq Whisper API for transcription.
- **LLM brain:** the transcribed text is sent inside a JSON payload to the Groq Chat Completion API — configurable to use Llama 3.3 (70B dense transformer) or GPT-OSS (120B Mixture of Experts).
- **Text-to-speech:** the text response is sent to the ElevenLabs API as a JSON payload containing the text, authorized via the XI-API-KEY header. The streamed audio response is fed directly back to the MAX98357A DAC for playback.

### 7.4 Dual-Model Firmware Architecture

The ESP32-S3 N16R8's 16MB of PSRAM bypasses the strict audio/LLM response buffer limits found on standard ESP32 boards. Internally, the firmware runs two models:

- **Audio pre-processor model** (16 KB tensor arena) — converts raw audio into the spectrogram.
- **Main wake word/command model** (30 KB tensor arena) — performs inference.

### 7.5 Latency & Cost Breakdown

| Metric | Value |
|---|---|
| End-to-end latency (query end → Iron speaking) | Averages 14–15 s (range: 9–18 s) |
| Groq-hosted Whisper (STT) | ≈ $0.04 / hour |
| Groq-hosted Llama models (LLM) | $0.59–$0.79 / million tokens |
| ElevenLabs (TTS) | ≈ $1 / 10,000 characters (free tier available) |

### 7.6 As-built firmware

The cloud pipeline of Section 7.3 is implemented in `src/VoiceAssistant.cpp`, with capture in
`src/Mic.cpp` and playback in `src/Speaker.cpp`. Every tunable — models, persona, recording
limits, voice-activity thresholds, phase colors — lives in the voice block of `include/Config.h`;
API keys live in `include/secrets.h` (untracked; see `secrets.h.example`).

| Aspect | As built |
|---|---|
| Triggers | TTP223 touch (GPIO40, Stage 9) and an "Ask I.R.O.N." button in the web UI. The Section 7.2 wake word is **not** built — it needs a trained TFLite model on the device, so `VoiceAssistant::ask()` is the seam it will call |
| Capture | 16 kHz mono, ends on ~0.9 s of silence rather than always recording the full 6 s cap; high-passed and peak-normalized before upload |
| Upload | One PSRAM buffer holds the multipart body and the mic records straight into the middle of it, so a 6 s query costs one ~190 KB allocation and no copy |
| STT / LLM | Groq Whisper, then Groq chat completions, both over HTTPS with certificate verification disabled (no CA store on the robot) |
| TTS | ElevenLabs `/stream` with `output_format=pcm_16000` — raw PCM at the speaker's own I2S rate, pushed to the amp as it arrives, so speech starts before the download finishes |
| Threading | The pipeline runs on its own task pinned to core 0; `loop()` keeps driving on core 1. The task touches only I2S and the network — servo work is queued as an intent and run from `loop()`, since the I2C bus belongs to it |
| Feedback | Two rising beeps = start talking, one high beep = heard you, two falling beeps = failed. Eyes breathe cyan (listening) / amber (thinking), hold green (speaking), hold red (failed), then hand the LEDs back to whatever mode owns them |
| Intents | The transcript is keyword-matched locally for the Section 9.2 hatch trigger ("open/close the hatch"), which costs no extra latency or tokens; I.R.O.N. still answers out loud either way |
| Offline | A session with no Wi-Fi or no API key fails immediately with the falling-beep cue and a message in the web UI, per the Section 6 table |

## 8. Open Items / Recommendations Carried Over from Review

Still open:

- Confirm servo stall current draw doesn't exceed the 5V boost converter's rating alongside ESP32/mic/amp/PCA9685 logic load.

## 9. Web Control Interface

The local web app (Section 2, "Phone control") serves a single mobile-friendly page directly from the ESP32-S3 and exposes the robot's runtime behavior through three mutually exclusive operating modes, selected from that same page. Switching modes always stops the drive motors first, so there is no transition where the robot keeps moving under the previous mode's command.

### 9.1 Manual Mode

Full teleoperation from a phone or browser on the same Wi-Fi network as the robot:

| Control | Behavior |
|---|---|
| Drive | On-screen joystick drives the skid-steer base (arcade-style throttle/turn mixing), streamed continuously over WebSocket while touched |
| Hatch | Open/close toggle for the motorized compartment door |
| Head | Pan and tilt sliders drive the neck servos directly, clamped to the soft end-stops from Implementation.md Stage 6 |
| Eye lights | RGB color picker plus white-accent brightness slider |

A dead-man timeout (default 500 ms) stops the drive motors automatically if the phone's connection drops mid-drive. Hatch, head, and eye-light commands are rejected (HTTP 409) whenever a mode other than Manual is active — those actuators belong to whichever mode currently owns them.

### 9.2 Autonomous Mode

Hands the drive base to the Stage 5 offline obstacle-avoidance state machine (drive → detect → stop → reverse → pivot → resume) driven by the HC-SR04 reading. The one action still available from the UI in this mode is opening the hatch — the integration point for the Stage 11 cloud voice pipeline, so that a recognized "open the hatch" voice intent triggers it directly. That pipeline now exists (Section 7.6): saying "open the hatch" during a voice session opens it with the same timed auto-close, in any mode except Static. The manual "voice-command test" button stays alongside it as the no-network way to verify that behavior, and both paths run the same timer in `ServoRig`.

Voice sessions themselves are not mode-specific — the assistant owns the mic, speaker and eye LEDs for the length of a session and hands them back afterwards, so it can be triggered from any of the three modes. While a query is being recorded, Autonomous mode holds the drive motors still so the motor whine does not swamp the mic, and Static mode pauses its chirping/LED animation for the session.

### 9.3 Static Mode

Plays a fixed, non-interactive idle "show" — selected from the same three-mode switcher as Manual and Autonomous — standing in for the Section 2 "Expressions" mood palette until the full behavior state machine (Stage 13) exists. Drive motors and the hatch are held off for the duration of this mode. Three animations run concurrently:

| Animation | Behavior |
|---|---|
| Head pose | Loops through a fixed sequence of pan/tilt poses, each held for a few seconds before moving to the next |
| RGB color | The eye's R/G/B channels continuously crossfade from the current pose's mood color into the next one's for the full length of the hold, so the color cycle reads as one smooth flow rather than snapping between poses |
| White blink | Independent of the RGB crossfade, the white channel runs its own rise/hold/fall pulse on a randomized 2.5-6s cadence, mimicking an eye blink. On roughly every third blink, a short, quiet chirp plays through the speaker (Section 7.1's MAX98357A amp) in place of a full audio response — Static mode never speaks, it only gives a minimal audible tick to reinforce the blink |

The chirp path is a synthesized tone only (a few hundred milliseconds, low volume) — it does not depend on the wake-word/cloud voice pipeline (Section 7.2, Implementation.md Stage 10-11) and works whether or not that pipeline exists yet. It reuses the amp wiring from Implementation.md Stage 8 ahead of that stage's full mic+speaker loopback bring-up.

### 9.4 Safety Rules Across Modes

- Switching modes always issues a full motor stop before handing control to the new mode's logic.
- Manual-only actuators (hatch, head, eye lights) reject requests made while Autonomous or Static mode owns them.
- The manual-drive dead-man timeout prevents a dropped phone connection from leaving motors running.
