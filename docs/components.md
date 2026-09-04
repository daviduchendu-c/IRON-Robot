# I.R.O.N. — Component Deep-Dive Reference

A hands-on, beginner-to-intermediate electronics/robotics teaching reference for every component in the I.R.O.N. (Interactive Road Obstacle Navigator) build. Each entry follows the same structure — Overview, Key Specifications, Pinout, How It Works, Wiring with Microcontrollers, Example Code, Notes & Practical Tips, Flaws/Limitations, Comparison, and Demo Project Ideas — covering Arduino Uno/Nano, ESP32(-S3), and Raspberry Pi Pico, with the ESP32 wiring/code sections tied to this project's actual pin assignments (see `Iron.md` §4 and `Implementation.md`) wherever the component is part of this specific build.

> Companion documents in this folder: `Iron.md` (PRD) and `Implementation.md` (build-stage plan).

## Table of Contents

1. [ESP32-S3-WROOM-1 (N16R8)](#esp32-s3-wroom-1-n16r8) — main controller
2. [3.7V Li-ion Cell](#component-a-37v-li-ion-cell-18650-class-cylindrical-cell) — battery
3. [TP4056 Li-ion Charging Module](#component-b-tp4056-li-ion-charging-module) — charger
4. [Boost Converter Module (5V/6V)](#generic-adjustable-dc-dc-boost-step-up-converter-module-mt3608-class) — power regulation
5. [Micro Servo Motor](#micro-servo-motor-sg90-class-hobby-servo) — neck pan/tilt
6. [BO/TT Gear Motor](#bott-gear-motor-brushed-dc-gear-motor) — drive wheels
7. [MX1508 / L298N-mini Dual H-Bridge Driver](#mx1508-l298n-mini--dual-h-bridge-dc-motor-driver-module) — motor driver
8. [VL53L0X Time-of-Flight Sensor](#vl53l0x--time-of-flight-laser-distance-sensor) — obstacle sensing
9. [PCA9685 16-Channel PWM Driver](#pca9685--16-channel-i2c-pwmservo-driver) — servo driver
10. [RGB LED & White LED](#leds--single-color-white-led-and-rgb-led) — eye expressions
11. [TTP223 Capacitive Touch Sensor](#ttp223-capacitive-touch-sensor-module) — touch activation
12. [INMP441 I2S MEMS Microphone](#inmp441-i2s-mems-microphone) — voice capture
13. [MAX98357A I2S Class-D Amplifier](#max98357a-i2s-class-d-audio-amplifier) — voice playback

---

## ESP32-S3-WROOM-1 (N16R8)

### 1️⃣ Overview

The **ESP32-S3-WROOM-1 (N16R8)** is the brain of the I.R.O.N. robot. Unlike every other component in this document — the time-of-flight sensor, the servos, the LEDs, the motor drivers — this is not a peripheral that gets *controlled*. It is the thing doing the controlling. Everything else in the robot exists to be read from or written to by this chip.

To unpack the name piece by piece:

- **ESP32-S3** is a *System-on-Chip (SoC)* designed by **Espressif Systems**, a Shanghai-based semiconductor company. A SoC packs a CPU, memory controllers, radio hardware, and dozens of peripheral controllers (SPI, I2C, ADC, timers, etc.) onto a single silicon die. The ESP32-S3 specifically contains:
  - A **dual-core Xtensa LX7** CPU, clocked up to 240 MHz.
  - A 2.4 GHz **Wi-Fi (802.11 b/g/n)** radio.
  - A **Bluetooth 5 (LE)** radio.
  - A set of **AI/ML-oriented vector instructions** (Espressif calls this out as "AI acceleration") that speed up the kind of matrix/convolution math used in small neural networks — directly relevant to a robot that wants to do on-device wake-word or keyword detection.
- **WROOM-1** is not part of the chip — it's the *module* built around the chip. Espressif (and its module-manufacturing partners, most commonly Espressif itself or licensed factories) takes the bare ESP32-S3 die, adds the crystal oscillator, RF matching network, a **printed circuit-trace antenna**, decoupling capacitors, and — critically for this variant — the external flash and PSRAM chips, all in one shielded, solderable module. "WROOM" modules use an on-board PCB antenna (contrast with "WROVER" or "-U" suffixed modules, which expose a U.FL connector for an external antenna).
- **N16R8** is Espressif's shorthand for the memory configuration soldered inside that module:
  - **N16** = 16 MB of NOR flash (program storage — your compiled firmware, and on MicroPython, the filesystem).
  - **R8** = 8 MB of **octal-SPI PSRAM** (external RAM used to extend the chip's small amount of internal SRAM).

So, read as a whole: *"a 32-bit Espressif chip, third-generation S-series, in the WROOM-1 module form factor, built with 16 MB of flash and 8 MB of octal PSRAM."*

**What it does, in simple terms:** it's a tiny low-power computer that runs your code, reads sensors, drives motors and servos, blinks LEDs, listens to a microphone, talks to a speaker, and — because it has Wi-Fi and Bluetooth built in — can do all of that while also talking to your phone, a web browser, a home network, or a voice-assistant cloud service, with no separate networking chip required.

**Typical use cases:** Wi-Fi/Bluetooth IoT sensors and smart-home devices, robotics controllers, wearables, camera/vision modules (the S3 has a camera interface), and — increasingly — small "AI at the edge" devices that run a compact neural network locally instead of shipping raw audio/video to the cloud. Wake-word detection (the "Hey, IRON" moment before a cloud speech API takes over) is the textbook example, and it's exactly why this variant with extra PSRAM was chosen for I.R.O.N.: a keyword-spotting model and its audio buffers need more RAM than the chip has built in.

**History and origin.** Espressif's first breakout product was the original **ESP8266** (2014), a cheap Wi-Fi SoC that took over the maker/IoT hobby scene because nothing else offered Wi-Fi that inexpensively. The classic **ESP32** followed in 2016, adding a second CPU core, Bluetooth, and far more peripherals. The **ESP32-S3**, announced around 2020 and reaching mainstream availability in 2021–2022, is positioned as a successor/sibling to the original ESP32 aimed specifically at two gaps the original chip had:

1. **On-device AI.** The S3 added dedicated vector instructions for signal processing and neural-network inference, plus official support for Espressif's own **ESP-DL** library and for **TensorFlow Lite Micro**, so small models (wake-word spotting, simple image classification) can run directly on the chip.
2. **More I/O and native USB.** The S3 increased the GPIO count and — new for the ESP32 family — added a **native USB OTG** peripheral, so the chip can present itself as a USB device (e.g., a USB microphone/speaker, a HID device, or a virtual serial port) without an external USB-to-serial bridge chip. It also gained a **second I2S interface**, letting a design use one I2S bus for a microphone and a separate one for a speaker/amplifier simultaneously — again, very relevant to a voice-assistant robot.

I'm confident in the broad strokes above (Espressif as the company, the ESP8266 → ESP32 → ESP32-S3 lineage, the AI-instruction and native-USB motivations, and the WROOM-1/N16R8 naming decode) because these are consistently documented by Espressif and widely repeated across the hobbyist ecosystem. I'm less certain about exact internal engineering motivations or unpublished roadmap details inside Espressif, so I've stuck to what's publicly documented rather than speculating about internal decision-making.

---

### 2️⃣ Key Specifications

| Parameter | Value | Notes |
|---|---|---|
| Operating voltage | 3.0 V – 3.6 V (nominal 3.3 V) | **Not** directly Li-ion-cell-safe (a fresh cell can exceed 4.2 V) — needs a regulator. |
| Active current (Wi-Fi transmitting) | Datasheet cites peaks in the low hundreds of mA (order of ~300–500 mA during TX bursts) | Highly bursty — this is the number that browns out weak 3.3 V rails. Treat as approximate; confirm against Espressif's current-consumption app note for your exact use. |
| Active current (CPU running, radio idle/modem-sleep) | Roughly 20–70 mA, workload-dependent | Two cores at 240 MHz draw more than one core at a lower clock. |
| Light-sleep current | Roughly hundreds of µA (order of ~0.2–0.8 mA), config-dependent | RAM retained, fast wake. |
| Deep-sleep current | Roughly single-digit to tens of µA (order of ~7 µA with RTC timer active) | Most RAM contents lost; only RTC memory/ULP survive. |
| CPU | Dual-core Xtensa LX7, up to 240 MHz | Plus a separate low-power RISC-V co-processor (ULP) for ultra-low-power sensor polling during sleep. |
| Internal SRAM | 512 KB | Shared between code execution, stack, and data — this is why PSRAM matters. |
| Internal ROM | 384 KB | Boot ROM / low-level drivers, fixed at fabrication. |
| Flash (this module) | 16 MB (external NOR flash, "N16") | Holds firmware image + (optionally) a filesystem (SPIFFS/LittleFS/FAT) for MicroPython files, config, sound clips, etc. |
| PSRAM (this module) | 8 MB octal-SPI PSRAM ("R8") | Extends usable RAM for large buffers: audio sample buffers, camera frame buffers, ML "tensor arena" workspace. |
| GPIO count | 45 physical GPIO pins on the chip; **fewer usable** on this module once flash/PSRAM/strapping/USB pins are subtracted (see §3 and §8) | |
| Wi-Fi | 802.11 b/g/n, 2.4 GHz only (no 5 GHz) | Station, AP, and Wi-Fi-Direct modes supported. |
| Bluetooth | Bluetooth 5, **BLE only** (no classic/BR-EDR audio profiles) | Good for BLE sensor/telemetry links, not for classic Bluetooth audio streaming. |
| I2C | 2x hardware I2C controllers | Can be remapped to almost any GPIO via the GPIO matrix. |
| I2S | **2x I2S controllers** | **Standout feature for this project** — one I2S bus can feed the microphone (I2S input) while a second, independent I2S bus drives the speaker amplifier (I2S output) at the same time, with no software time-sharing needed. |
| SPI | Multiple general-purpose SPI controllers (beyond the one reserved internally for flash/PSRAM) | |
| UART | 3x hardware UART controllers | UART0 is the default console/programming UART. |
| USB | Native USB OTG (device + host-capable) via GPIO19/20, **and** a separate USB-Serial/JTAG controller | Lets the board act as a USB peripheral (e.g., composite HID/CDC) without an external USB-UART bridge chip, and/or expose USB debugging. |
| ADC | 2x 12-bit SAR ADCs (ADC1, ADC2), up to ~20 input channels combined | See ADC2/Wi-Fi caveat in §3. |
| PWM / motor-friendly outputs | LEDC (LED/PWM controller, many channels) + MCPWM (motor-control PWM) peripheral | The dedicated MCPWM unit is genuinely useful for driving DC motor H-bridges and servo PWM without hand-rolled timer code. |
| Touch sensing | Up to 14 capacitive touch-sensing GPIOs | Not used in a typical I.R.O.N. build, but available. |
| **AI/ML acceleration** | Dedicated vector instructions for DSP/NN math; supported by ESP-DL and TensorFlow Lite Micro | **Standout feature** — this is what makes an on-device wake-word model realistic on a chip this small and cheap. |

The two items called out as standout for I.R.O.N. specifically are the **dual I2S** (simultaneous mic input + speaker output on independent buses) and the **AI vector instructions + PSRAM combo** (enough scratch RAM and enough compute to run a small keyword-spotting neural network locally, rather than streaming raw audio to the cloud just to detect "did anyone say the wake word").

---

### 3️⃣ Pinout

The physical chip exposes 45 GPIOs, but on the **WROOM-1 N16R8 module**, a meaningful chunk of those are permanently claimed internally and are not available on the module's exposed pins. The table below focuses on the pins that matter for wiring decisions.

| Pin / GPIO | Function / Notes | Electrical notes |
|---|---|---|
| **GPIO0** | Strapping pin — **boot mode select**. Sampled at reset: pulled HIGH → normal boot (run firmware from flash); pulled LOW → download/UART bootloader mode. This is the pin behind the "BOOT" button on most dev boards. | Has an internal weak pull-up; add a real pull-up resistor (and the BOOT button to GND) in a bare-module design. Never tie this permanently high or low with a strong external signal. |
| **GPIO3** | Strapping pin — selects the **JTAG signal source** at boot (in combination with eFuse settings). | Leave unconnected/floating in most designs unless you specifically need to force a JTAG configuration; avoid driving it externally at reset. |
| **GPIO45** | Strapping pin — selects **VDD_SPI voltage domain** (roughly: pulled one way = 3.3 V flash/PSRAM supply, the other = 1.8 V). Pre-set correctly by the module manufacturer for the flash/PSRAM actually installed. | Do not repurpose as a general output that could be pulled the "wrong" way at reset — this can make the module fail to boot entirely. |
| **GPIO46** | Strapping pin — controls whether the **ROM bootloader prints diagnostic messages** at boot, and contributes to boot-mode selection alongside GPIO0. | Input-only on the classic ESP32; on the S3 it's a strapping input sampled at reset — treat it the same as the others: no fighting pull resistors. |
| **GPIO19 / GPIO20** | **Native USB OTG** — USB_D− / USB_D+ | Used automatically when native USB (CDC/HID/MSC or USB-Serial/JTAG) is enabled in firmware; don't repurpose while using native USB features. |
| **GPIO26–GPIO32** | Internal SPI connection to the **flash** chip. **Not broken out** on the module — there is no header pin for these. | Do not attempt to use; on some dev boards these physical pads exist but must never be driven, or the module will crash/fail to boot. |
| **GPIO33–GPIO37** | On **this R8 (octal PSRAM) variant specifically**, these five pins are consumed internally for the extra data/control lines octal PSRAM needs beyond what quad-SPI flash alone uses. **Not available** as general-purpose I/O on N16R8/…R8 modules. | On non-PSRAM or quad-PSRAM ESP32-S3 modules these same pins *are* usable GPIO — this is a real, easy-to-miss difference between module variants. |
| **GPIO43 / GPIO44** | **UART0 TX / RX** — default serial console and, on many boards, the pins a USB-UART bridge chip connects to for programming. | Usable as general GPIO if you don't need the console, but you lose your easiest debugging channel. |
| **GPIO1–GPIO10** | **ADC1** channels (ADC1_CH0…CH9) | ADC1 remains reliable even while Wi-Fi is active. |
| **GPIO11–GPIO20** | **ADC2** channels (ADC2_CH0…CH9) | **Caveat carried over from the classic ESP32**: the Wi-Fi driver periodically takes over the ADC2 hardware for internal calibration/operation, so ADC2 readings can be **unreliable or unavailable while Wi-Fi is active**. For a robot that's on Wi-Fi for voice/telemetry, prefer ADC1 pins for anything analog (and I.R.O.N.'s time-of-flight sensor is digital/I2C anyway, so this mostly affects any future analog sensor addition). |
| Any other GPIO not listed above | General purpose — mappable to almost any digital peripheral (I2C, SPI, I2S, UART, PWM, etc.) via the GPIO matrix | See §4 for how pin muxing works. |

**Practical takeaway:** when you look at a "38-pin" or "44-pin" ESP32-S3-WROOM-1 dev board pinout diagram, remember the *silicon* has 45 GPIOs, but the *module* has already spent several of them (flash, and — for this R8 variant — PSRAM) before you even start wiring your own sensors and servos.

---

### 4️⃣ How It Works

**SoC vs. module — an analogy.** Think of the bare ESP32-S3 *chip* as a car engine: powerful, but useless bolted to nothing. The *module* (WROOM-1) is that engine dropped into a chassis with a fuel tank (flash), a spare fuel tank (PSRAM), an antenna mast (the PCB trace antenna), and all the wiring harnesses already run and bundled — so you, the builder, just need to bolt on wheels (your sensors/actuators) and turn the key. That's the practical difference between "a chip" and "a module": the module manufacturer has already solved the hard, easy-to-get-wrong parts (RF layout, memory chip selection and wiring, power filtering) so a hobbyist can just solder header pins and go.

**How the two CPU cores split work.** The Xtensa LX7 is a *dual*-core chip, but the two cores are not symmetric in how Espressif's software stack typically uses them. In the common Arduino-ESP32 / ESP-IDF setup:
- **Core 0** is where the Wi-Fi and Bluetooth protocol stacks run by default — radio timing is finicky and needs a core that can service it promptly.
- **Core 1** is left largely free for *your* application code (`loop()` in Arduino terms, or a FreeRTOS task you pin there).

This matters for I.R.O.N. because it means the robot can be listening for BLE commands or serving a Wi-Fi control webpage on one core while the other core is busy reading the distance sensor and driving servos — the two jobs don't have to fight over the same CPU timeslice the way they would on a single-core chip. In practice this is managed for you by **FreeRTOS**, the real-time operating system baked into the Arduino-ESP32 core and ESP-IDF: it's what lets "core 0 does Wi-Fi, core 1 does robot logic" actually happen without you writing a scheduler by hand.

**The GPIO matrix — why "any pin can do almost anything."** On an old-school AVR chip like the ATmega328P (classic Arduino Uno), each peripheral is wired to specific, fixed pins at the silicon level — hardware SPI is *always* on pins 11/12/13, hardware I2C is *always* on A4/A5, full stop. The ESP32-S3 instead has a **GPIO matrix**: a configurable switchboard sitting between the peripheral controllers (I2C, SPI, I2S, UART, PWM…) and the physical pins. When your code says "start I2C on GPIO8 and GPIO9," it isn't discovering a fixed wire — it's programming the matrix to connect the I2C controller's signal lines to *those particular* pins, out of nearly any pin on the chip. This is enormously convenient for board layout (route your PCB however's most convenient, then tell the firmware which pins you used) but it does mean two peripherals can't be routed through the *exact same* matrix slot at the exact same time, and a few pins (the ones spoken for by flash/PSRAM/strapping/USB, per §3) are off-limits to the matrix entirely because they're needed for fixed, dedicated jobs.

**Boot mode selection via strapping pins.** "Strapping pins" are just ordinary GPIOs that do double duty: for a brief moment during power-on or reset, the chip's boot ROM reads their voltage level (high or low) to decide *how* to boot — normal execution from flash, or a special download mode for programming. Once that instant passes, the pin reverts to whatever job your firmware assigns it. This is why external circuitry on these pins is dangerous: if you put a pull resistor on GPIO0 that disagrees with what the onboard BOOT button or auto-reset circuit is trying to do, the chip can randomly boot into the wrong mode, or fail to boot at all, and the symptom looks exactly like "the board is broken" when actually it's a wiring conflict at a moment that only lasts milliseconds.

**Why PSRAM matters for this project.** The chip's internal SRAM (512 KB) is fast but small, and it has to be shared by *everything* — your program's stack, your variables, network buffers, and any library's internal state. A short audio clip, a camera frame, or the "tensor arena" scratch memory a TensorFlow Lite Micro wake-word model needs to do its math can easily be larger than what's left over after the OS and Wi-Fi stack take their share. **PSRAM** (Pseudo-Static RAM) is external memory, connected over a fast serial bus, that the chip maps into its address space so code can use it *almost* like more internal RAM — slightly slower to access, but there's a lot more of it (8 MB here, versus 512 KB internal). For I.R.O.N.'s voice assistant, this is the difference between "can hold a few hundred milliseconds of audio and a small keyword model" and "can't fit either." It's also why choosing the **N16R8** variant instead of a plain WROOM-1 (no PSRAM) was the right call for a robot doing on-device audio/ML work, even though it costs a handful of GPIOs (§3, §8).

---

### 5️⃣ Wiring with Microcontrollers

This component *is* the microcontroller — there's no "sensor to MCU" wiring diagram to draw. Instead, this section covers (a) the module's own minimum life-support wiring to boot and be programmable at all, and (b) how that compares to the wiring/role of other beginner boards you might have reached for instead.

**(a) Minimum required external wiring for the bare module**

| Pin | Connects to | Purpose |
|---|---|---|
| 3V3 (module power in) | Output of a dedicated 3.3 V regulator (linear or switching), **not** directly to a raw Li-ion cell | Supplies clean, correctly-bounded power. A Li-ion cell can sit anywhere from ~3.0 V (empty) to ~4.2 V (full) — the top of that range exceeds the chip's absolute maximum, so a regulator is mandatory, not optional. |
| GND | Common ground plane, shared with every other subsystem in the robot | All voltage references are relative to this. |
| 3V3 pin ↔ GND | 100 nF ceramic decoupling capacitor close to the pin, plus a larger (10–22 µF) bulk capacitor nearby | Absorbs the fast current spikes from Wi-Fi TX bursts so the local voltage doesn't sag and reset the chip. |
| EN (a.k.a. CHIP_PU / reset) | 10 kΩ pull-up to 3V3, plus a small (~0.1 µF) capacitor to GND, plus (optionally) a push-button to GND | Holds the chip out of reset by default; the button gives a manual reset; the capacitor creates a brief auto-reset pulse that many USB-to-serial programming circuits rely on. |
| GPIO0 | 10 kΩ pull-up to 3V3, plus (optionally) a push-button to GND ("BOOT" button) | Ensures normal boot by default; pressing the button (and asserting reset) forces download mode for reprogramming. |
| GPIO3, GPIO45, GPIO46 | Left unconnected (floating) unless you have a specific, documented reason to strap them | These are also boot-mode-related; on most designs the module's own factory-fitted passives already handle GPIO45's needs (VDD_SPI voltage), and the other two are best left alone. |
| GPIO43/GPIO44 (UART0) *or* native USB (GPIO19/20) | Either: a USB-to-UART bridge chip (e.g., CP2102/CH340) wired to a host PC, or the chip's own native USB pins routed to a USB connector | This is how you actually flash firmware and see serial debug output. Dev boards include one of these two circuits already; a bare module needs you to add it. |

**(b) Main-controller wiring/role comparison across three common beginner boards**

| Board | Logic voltage | How you flash it | Typical power source |
|---|---|---|---|
| **Arduino Uno / Nano (ATmega328P)** | 5 V (Nano has 3.3 V variants too, but classic Uno/Nano are 5 V logic) | Built-in USB-to-serial bridge (or, on very old Nanos, a separate FTDI-style adapter); the bootloader on the chip receives new firmware over serial | USB from a PC, or a 7–12 V input to an onboard linear/switching regulator (barrel jack or VIN pin) — very forgiving of "whatever wall adapter you have" |
| **ESP32 / ESP32-S3** | 3.3 V (GPIOs are **not** 5 V tolerant — a real risk when mixing with 5 V Arduino-era sensor modules) | Native USB (S3 only) or an onboard USB-to-serial bridge chip feeding UART0, combined with the EN/GPIO0 strapping dance described above | A regulated 3.3 V rail, usually derived on the dev board itself from 5 V USB or from a Li-ion/Li-Po cell via a dedicated charge/boost circuit — **raw Li-ion is not safe to feed directly into most 3.3V-labeled pins** |
| **Raspberry Pi Pico (RP2040)** | 3.3 V (with an onboard regulator that can also accept a wider input range on VSYS) | Drag-and-drop: hold BOOTSEL while plugging in USB, the chip enumerates as a USB mass-storage drive, and you copy a `.uf2` firmware file onto it — no separate programmer or driver dance needed | USB, or 1.8–5.5 V into VSYS (the Pico's onboard buck-boost regulator handles a wide range, including a single Li-ion cell more gracefully than a typical ESP32 dev board) |

The practical lesson for I.R.O.N.: because the whole robot's electronics are 3.3 V-centric around the ESP32-S3, every peripheral you add (the ToF sensor, servos' signal lines if not tolerant, LEDs, mic/speaker boards) needs to either be natively 3.3 V or go through proper level-shifting/regulation — you cannot casually reuse "5 V Arduino-era" wiring habits here.

---

### 6️⃣ Example Code

Both examples below do the universal microcontroller "hello world": blink an LED and print to the serial console, so you can confirm the module is alive, correctly flashed, and talking over serial before wiring up anything else.

**Arduino-style C++ (Arduino-ESP32 core)**

```cpp
/*
  ESP32-S3-WROOM-1 (N16R8) - Bring-up "Hello World"
  ---------------------------------------------------
  Purpose: confirm the board is flashed correctly, boots, and can
  talk over serial, before any I.R.O.N. subsystem wiring is attempted.
  Blinks the onboard LED (or an external LED on LED_PIN) and prints
  a heartbeat message + detected PSRAM size to the Serial Monitor.

  Arduino IDE setup required BEFORE uploading:
    1. File > Preferences > "Additional Boards Manager URLs" -> add the
       Espressif Arduino core index URL (search "esp32 by Espressif Systems"
       in Boards Manager once the URL is added, then install it).
    2. Tools > Board > select "ESP32S3 Dev Module"
       (this specific board entry exposes the PSRAM option below).
    3. Tools > PSRAM -> set to "OPI PSRAM" (this module uses octal/OPI
       PSRAM - selecting the wrong PSRAM mode is a common reason PSRAM
       "doesn't show up" even though the chip physically has it).
    4. Tools > Flash Size -> "16MB (128Mb)" to match the N16 flash.
    5. Tools > Port -> select the COM/tty port that appears once the
       board is plugged in (install CP210x/CH340 drivers first if the
       board uses a USB-UART bridge chip rather than native USB).
    6. No extra libraries are required for this specific sketch - it
       only uses built-in Arduino core functions.
*/

#define LED_PIN 2      // Change to match your board's onboard LED GPIO,
                       // or wire an external LED (+ resistor) to this pin.

unsigned long lastToggle = 0;   // Tracks last time we flipped the LED,
                                 // without using a blocking delay() for the print.
bool ledState = false;

void setup() {
  Serial.begin(115200);         // Start the serial console at 115200 baud.
  delay(1000);                  // Give the USB/serial link a moment to settle.

  pinMode(LED_PIN, OUTPUT);     // Configure the LED pin as a digital output.

  Serial.println();
  Serial.println("=== I.R.O.N. ESP32-S3-WROOM-1 (N16R8) bring-up ===");

  // psramFound() confirms the firmware actually detected and initialized
  // PSRAM at boot - this only returns true if BOTH the module has PSRAM
  // AND the Arduino IDE "PSRAM" setting above was configured correctly.
  if (psramFound()) {
    Serial.printf("PSRAM detected: %u bytes free\n", ESP.getFreePsram());
  } else {
    Serial.println("WARNING: PSRAM NOT detected - check board/PSRAM IDE settings!");
  }

  Serial.printf("Free internal heap: %u bytes\n", ESP.getFreeHeap());
  Serial.printf("CPU frequency: %u MHz\n", ESP.getCpuFreqMHz());
}

void loop() {
  unsigned long now = millis();

  if (now - lastToggle >= 500) {   // Non-blocking toggle every 500 ms.
    lastToggle = now;
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
    Serial.printf("Heartbeat - LED is now %s\n", ledState ? "ON" : "OFF");
  }
}
```

**MicroPython**

```python
"""
ESP32-S3-WROOM-1 (N16R8) - Bring-up "Hello World"
---------------------------------------------------
Purpose: confirm the board is flashed with MicroPython correctly and
can run a script, before any I.R.O.N. subsystem wiring is attempted.
Blinks an LED on LED_PIN and prints a heartbeat + free-memory report,
including PSRAM, to the REPL/serial console.

How to get MicroPython onto this module first (one-time setup):
  1. On your PC: pip install esptool  (and, for step 4, "pip install
     adafruit-ampy" or use Thonny's built-in file manager instead).
  2. Put the board in download mode: hold BOOT (GPIO0), tap RESET
     (EN), then release BOOT - or just plug in via native USB if your
     board's bootloader auto-triggers this over USB CDC.
  3. Erase flash first (important - stale data can cause boot issues):
       esptool.py --chip esp32s3 --port COM5 erase_flash
  4. Download the correct firmware .bin from micropython.org's
     downloads page - specifically the build listed for
     "ESP32-S3 with SPIRAM/OCTAL PSRAM" (matching this N16R8 module),
     NOT the plain ESP32-S3 build with no PSRAM support, then flash it:
       esptool.py --chip esp32s3 --port COM5 --baud 460800 write_flash \
           -z 0x0 esp32s3-spiram-octal-<date>.bin
     PSRAM is then auto-detected by that firmware build at boot - you
     do not configure PSRAM in code, the build you chose already knows
     how to initialize octal PSRAM on this variant.
  5. Open Thonny (Tools > Options > Interpreter > MicroPython (ESP32)),
     select the port, and it will connect to the REPL automatically.
     Alternatively, use ampy to push this file:
       ampy --port COM5 put main.py
"""

import machine
import time
import gc

LED_PIN = 2  # Change to match your board's onboard LED GPIO.

led = machine.Pin(LED_PIN, machine.Pin.OUT)  # Configure LED pin as output.

print()
print("=== I.R.O.N. ESP32-S3-WROOM-1 (N16R8) bring-up ===")

# gc.mem_free() reports free heap; on a PSRAM-enabled MicroPython build,
# the heap already INCLUDES PSRAM automatically merged in by the firmware -
# there's no separate "psram" object to check, unlike in Arduino/C++.
print("Free heap (internal SRAM + PSRAM, if the build supports it):",
      gc.mem_free(), "bytes")

print("CPU frequency:", machine.freq(), "Hz")

led_state = False
last_toggle = time.ticks_ms()   # Millisecond timestamp for non-blocking timing.

while True:
    now = time.ticks_ms()
    if time.ticks_diff(now, last_toggle) >= 500:   # Toggle every 500 ms.
        last_toggle = now
        led_state = not led_state
        led.value(led_state)                       # Drive the pin high/low.
        print("Heartbeat - LED is now", "ON" if led_state else "OFF")
    time.sleep_ms(10)   # Small sleep to avoid pegging the CPU at 100%.
```

---

### 7️⃣ Notes & Practical Tips

**Do:**
- Use a genuine, adequately-rated **3.3 V regulator** between the Li-ion pack and the ESP32-S3 — never wire a raw Li-ion cell straight to 3V3.
- In the Arduino IDE (or `idf.py menuconfig` for ESP-IDF), explicitly select the board/PSRAM/flash settings that match this exact module (**ESP32S3 Dev Module**, **OPI PSRAM**, **16 MB flash**). PSRAM being physically present does not mean the firmware will use it — that's a build-time choice.
- Give the strapping pins (GPIO0, 3, 45, 46) simple, well-understood pull resistors (or leave them floating, per §3/§5) and nothing more exotic.
- Add generous decoupling capacitance near the 3V3 pin, especially given Wi-Fi's current-spike behavior, and especially in a robot where the same battery also feeds motors.
- Keep a dedicated, adequately-sized regulator (or a separate battery tap) for the ESP32-S3 logic rail, isolated from the noisy motor-driver rail where practical.

**Don't:**
- Don't fight the boot process by adding external pull resistors on strapping pins that disagree with the board's built-in ones — this is one of the most common "my board won't boot after I added a wire to pin X" bugs.
- Don't assume "the chip has 8 MB of PSRAM" automatically means your code can use it — wrong IDE/board settings silently disable it, and your program will simply behave as if it has 512 KB of RAM (and may crash mysteriously once buffers get large).
- Don't power high-current peripherals (motors, servos under load) from the exact same unregulated rail as the ESP32-S3's 3V3 supply without separate regulation/filtering — a motor stall current draw can sag the rail enough to reset the chip (a **brownout reset**).
- Don't assume every ESP32-S3-WROOM-1 pinout diagram you find online applies to *this* module — plenty of published pinouts are for the non-PSRAM or quad-PSRAM variant, which *does* expose GPIO33–37 as usable pins. This module (R8, octal PSRAM) does not.

**Common beginner mistakes:**
1. Selecting a generic "ESP32 Dev Module" (classic ESP32) board profile instead of "ESP32S3 Dev Module" in the Arduino IDE — the sketch may still compile, but PSRAM, native USB, and pin-mapping details will be wrong or unavailable.
2. Forgetting that GPIO33–37 simply don't exist as usable I/O on this variant, and wondering why a peripheral wired there "does nothing" or hangs the boot.
3. Brownout resets during motor stall/startup, misdiagnosed as "buggy firmware" when it's actually a shared, under-filtered power rail.
4. Leaving the module powered directly from USB 5V-to-3V3 breakout regulators that can't supply the Wi-Fi TX current spike, leading to intermittent resets specifically when Wi-Fi is active (and only then) — a classic "works fine until it talks over the network" symptom.

**Timing/voltage warnings:** GPIOs are strictly 3.3 V logic with **no 5 V tolerance** — connecting any 5 V-logic sensor or leftover Arduino-era module directly to a GPIO risks permanent damage to that pin (or the whole chip). Strapping-pin states are only sampled for a brief window around power-on/reset, but that window is real — a "temporary" test wire clipped onto GPIO0 while the board happens to reset can be enough to send it into the wrong boot mode.

---

### 8️⃣ Flaws, Limitations, and What's Missing

| Limitation | Why it matters |
|---|---|
| 3.3 V-only GPIO, no native 5 V tolerance | Any accidental 5 V signal (common in older Arduino-ecosystem sensor boards) risks pin or chip damage; always level-shift. |
| ADC2 shares hardware with the Wi-Fi driver | Analog readings on GPIO11–20 can be unreliable or blocked while Wi-Fi is active — plan analog sensing around ADC1 (GPIO1–10) instead. |
| Native USB current sourcing is limited | The chip's own USB peripheral is not a substitute for a powered USB hub or a proper 5 V supply if you're trying to power something *from* the board over USB — it's meant for data, not as a robust power source for downstream devices. |
| Octal-PSRAM (R8) variant loses 5 extra GPIOs vs. plain/quad-PSRAM WROOM-1 modules | GPIO33–37 are claimed for PSRAM data lines on this variant specifically — a real, easy-to-miss trade-off for the extra RAM. |
| Wi-Fi TX current spikes can brown out a weak supply | A regulator or USB port that's borderline-adequate for "steady state" current can still reset the chip the instant Wi-Fi transmits a burst. |
| Strapping pins constrain external circuitry | GPIO0/3/45/46 can't be freely repurposed for arbitrary sensor/actuator wiring without care, slightly reducing the "any pin does anything" promise of the GPIO matrix. |
| Not hard-real-time | FreeRTOS + Wi-Fi/BLE stack interrupts mean occasional non-deterministic latency spikes; not suited to microsecond-precision control loops. |
| Comparatively power-hungry at rest vs. dedicated ultra-low-power MCUs | Even in its best sleep modes, it's not competitive with a purpose-built coin-cell-class MCU for multi-year battery life. |

**When NOT to use this chip:**
- **Hard real-time control** requiring guaranteed microsecond-level determinism (e.g., closed-loop motor commutation at very high frequency, or safety-critical timing) — a dedicated microcontroller with a simpler, more predictable interrupt model (or an external RTOS-free MCU, or an FPGA/dedicated motor-control IC) is a better fit than a chip also juggling Wi-Fi/BLE stacks under FreeRTOS.
- **Ultra-low-power, coin-cell-powered designs** meant to run for months/years unattended — even the ESP32-S3's deep-sleep current, while low, is generally higher than chips purpose-built for that niche (e.g., some ultra-low-power ARM Cortex-M0+ designs).
- **Designs needing native >3.3 V-tolerant I/O** without adding external level-shifting circuitry — if your sensors/actuators are fundamentally 5 V-logic and you want zero extra parts, a 5 V-native MCU is simpler.

---

### 9️⃣ Comparison

| Aspect | ESP32-S3 (N16R8) | Classic ESP32 (WROOM-32) | Raspberry Pi Pico (RP2040) |
|---|---|---|---|
| CPU | Dual-core Xtensa LX7 @ up to 240 MHz | Dual-core Xtensa LX6 @ up to 240 MHz | Dual-core ARM Cortex-M0+ @ up to 133 MHz |
| Wi-Fi / BLE | Wi-Fi 4 (2.4 GHz) + BLE 5 | Wi-Fi 4 (2.4 GHz) + Bluetooth Classic & BLE 4.2 | None on the base Pico (the Pico W adds Wi-Fi only, no Bluetooth on original Pico W; later Pico 2 W adds BLE) |
| On-chip AI acceleration | Yes — dedicated vector instructions, ESP-DL/TFLite Micro support | No dedicated AI instructions | No dedicated AI instructions |
| RAM | 512 KB internal + 8 MB PSRAM (this variant) | 520 KB internal (PSRAM optional on WROVER variants, less common) | 264 KB internal SRAM, no PSRAM |
| Flash | 16 MB (this variant) | Commonly 4 MB (varies by module) | 2 MB (typical Pico), external QSPI flash |
| Native USB | Yes (USB OTG) | No (requires external USB-UART bridge) | Yes (USB, plus famous BOOTSEL drag-and-drop flashing) |
| Ease of flashing | Arduino IDE / ESP-IDF / MicroPython, via bridge chip or native USB | Same tooling, always via a USB-UART bridge chip | Drag-and-drop `.uf2`, extremely beginner-friendly |
| Cost | Low-to-moderate | Lowest of the three | Lowest of the three |
| Ecosystem maturity | Large and fast-growing (newer chip, strong current focus from Espressif) | Very large, oldest and most battle-tested in this group | Large and very active, especially in the C/C++ SDK and MicroPython/CircuitPython communities |
| Best-fit role | Wireless + on-device-AI capable robotics/IoT brain | General-purpose Wi-Fi/BLE IoT where AI acceleration/native-USB/extra-GPIO aren't needed | Cost-sensitive or USB-drag-and-drop-friendly projects, especially where wireless isn't required (or where Pico W/2 W's simpler wireless suffices) |

**Recommendation:** For a project like I.R.O.N. — Wi-Fi connectivity, a voice assistant that benefits from local wake-word detection, and enough GPIO/peripheral variety to run motors, servos, a ToF sensor, and LEDs simultaneously — the **ESP32-S3 (N16R8)** is the right choice specifically *because of* the PSRAM and AI-instruction combination. A classic ESP32 would work for the non-voice parts of the robot but would strain badly (or simply be unable) to hold a keyword-spotting model's tensor arena in RAM. A Raspberry Pi Pico is an excellent choice if you strip away the wireless/voice requirements entirely and just want a cheap, dead-simple, USB-drag-and-drop motor/sensor controller — but it isn't a natural fit for this particular robot's wireless-and-voice ambitions without bolting on extra wireless hardware.

---

### 🔟 Demo Project Ideas

1. **Wi-Fi web-controlled rover** — Host a small web server directly on the ESP32-S3 (using the Wi-Fi radio) serving a page with directional buttons; button presses drive motors via the MCPWM/LEDC peripheral. Demonstrates Wi-Fi networking + PWM motor control on one chip with no separate Wi-Fi module.
2. **Local wake-word voice assistant** — Capture audio via I2S microphone input, hold a rolling audio buffer and a small TensorFlow Lite Micro keyword-spotting model in **PSRAM**, and only wake up a cloud speech API once the wake word is locally detected. Demonstrates dual I2S, PSRAM, and the AI vector instructions working together — this is essentially I.R.O.N.'s own voice pipeline in miniature.
3. **BLE sensor logger** — Read a sensor (e.g., the same time-of-flight sensor used elsewhere in this project) and broadcast readings over Bluetooth LE to a phone app or BLE scanner, with no Wi-Fi network required. Demonstrates the BLE radio and low-power BLE advertising as an alternative to full Wi-Fi.
4. **Dual-core producer/consumer demo** — Pin one FreeRTOS task to Core 0 to continuously sample a sensor into a shared queue, and a second task on Core 1 to consume/process that data (e.g., smoothing, thresholding) and drive an actuator — a hands-on way to see the two-core split from §4 in action rather than just reading about it.
5. **USB-native HID gadget** — Use the native USB OTG peripheral to make the board present itself to a PC as a USB keyboard/game controller (e.g., wire up a couple of buttons or a joystick and send HID reports), no separate USB-serial chip required. Demonstrates the "native USB, not just native USB-programming" side of the S3 that the classic ESP32 doesn't have.
6. **Expression-LED + servo "personality" demo** — Combine the LEDC PWM peripheral driving addressable/expression LEDs with a couple of hobby servos (pan/tilt), sequenced from a simple state machine, to prototype I.R.O.N.'s "personality" behaviors in isolation before integrating the full robot.

**Summary — what it's best used for, who should use it, what to consider:**
The ESP32-S3-WROOM-1 (N16R8) is best used as the **central brain of a wireless-connected, moderately compute-hungry embedded project** — especially one that wants a taste of on-device AI (wake-word detection, simple vision/audio classification) without a Raspberry Pi-class single-board computer. It suits **hobbyists and intermediate makers** who are comfortable with 3.3 V-logic wiring discipline and who want Wi-Fi/BLE and decent RAM/AI headroom without stepping up to a full Linux SBC. Before choosing it, weigh: does the project actually need PSRAM and AI acceleration (if not, a cheaper classic ESP32 or even a Pico may suffice)? Can the power design supply Wi-Fi's current spikes without brownouts? And is the timing-sensitivity of the control loop compatible with a FreeRTOS-plus-wireless-stack chip, or does it demand harder real-time guarantees than this chip is built to provide?

---

**Further reading (canonical sources, named rather than linked where I'm not fully certain of a stable URL):**
- Espressif's official **ESP32-S3 Series Datasheet** and **ESP32-S3-WROOM-1/WROOM-1U Datasheet** (espressif.com documentation section) — the authoritative source for exact electrical specs, strapping-pin truth tables, and the full pinout.
- The **Arduino-ESP32 core** GitHub repository (`espressif/arduino-esp32`) — for board definitions, library APIs (`psramFound()`, `ESP.getFreePsram()`, etc.), and example sketches.
- The **MicroPython downloads page** (micropython.org) — for the ESP32-S3-specific firmware builds, including the SPIRAM/octal-PSRAM build referenced in §6.
- Espressif's **ESP-IDF Programming Guide** — for the deeper current-consumption figures and GPIO/strapping-pin reference tables cited (with appropriate hedging on exact numbers) in §2 and §3 of this document.


---

## Component A: 3.7V Li-ion Cell (18650-Class Cylindrical Cell)

### 1️⃣ Overview

A **3.7V Li-ion cell** is the basic rechargeable energy-storage unit that powers the I.R.O.N. robot. It is not a "battery pack" by itself — it's a single electrochemical cell. In I.R.O.N., three of these cells are wired in **parallel** (3P) to form one pack that still outputs the same 3.7V nominal voltage as a single cell, but with roughly three times the capacity (mAh) and safe continuous current draw. This pack is the sole energy source feeding two downstream boost converters: a 5V rail for logic/servos and a 6V rail for motors.

**What it does, simply:** A Li-ion cell stores electrical energy chemically and releases it as a controlled flow of electrons when a circuit is connected across its terminals. Charging reverses the chemical process, pushing stored energy back in.

**Typical use cases:** cordless power tools, laptops, e-bikes and e-scooters, flashlights, drones, RC vehicles, grid-scale and home battery storage (e.g., many cylindrical cells banked together), and — as in this project — small mobile robotics platforms that need a lightweight, rechargeable, reasonably energy-dense power source.

**History and origin:** Lithium-ion battery chemistry traces back to research in the 1970s–80s (including work by John B. Goodenough, M. Stanley Whittingham, and Akira Yoshino, who were jointly awarded the 2019 Nobel Prize in Chemistry for developing the technology), but it was **Sony that commercialized the first practical lithium-ion battery in 1991**, initially for camcorders. This was a turning point for portable electronics: Li-ion offered roughly 2–3x the energy density of the nickel-cadmium (NiCd) and nickel-metal-hydride (NiMH) batteries that dominated the market at the time, and — critically — Li-ion does **not** suffer from the "memory effect" that plagued NiCd cells (where partial-discharge cycling caused a cell to "remember" a reduced capacity). These two advantages made Li-ion the default choice for laptops, phones, and eventually almost all portable rechargeable electronics.

The **"18650"** name (used here as the representative example format, since I.R.O.N.'s cells are 18650-class) is a dimension code, not a brand or chemistry: it means the cylindrical cell is approximately **18mm in diameter and 65.0mm in length**, with the trailing "0" indicating a cylindrical (round) form factor — a naming convention that originated with early Japanese cell manufacturers (Sony/Panasonic-style numbering) and has since become an informal industry standard describing the can size, used across many brands and chemistries.

### 2️⃣ Key Specifications

| Specification | Typical Value | Notes |
|---|---|---|
| Nominal voltage | 3.7V (some datasheets state 3.6V) | The "resting"/average voltage across a discharge cycle |
| Full charge voltage | 4.2V ±0.05V | Absolute ceiling for standard Li-ion cobalt-type chemistry — do not exceed |
| Minimum safe cutoff voltage | ~3.0V (per cell) | Discharging below this risks permanent capacity loss; many protection circuits cut off between 2.5–3.0V |
| Typical capacity (18650-class) | ~1500–3500 mAh per cell | Varies significantly by brand/chemistry; this project's pack is 3P, so combined capacity ≈ 3× a single cell's rating |
| Max continuous discharge current | ~1A–10A+ per cell, model-dependent | "High-drain" cells are rated much higher than basic capacity-focused cells; always check the specific cell's datasheet |
| Typical cycle life | ~300–500 full cycles to ~80% original capacity | Shortened by full charges (4.2V), deep discharges, and heat |
| Charge temperature range | ~0°C to 45°C | Charging below 0°C can permanently damage most Li-ion cells |
| Discharge temperature range | ~ -20°C to 60°C | Cold weather significantly reduces usable capacity and max current |
| Communication interface | **None** | This is a passive electrochemical/analog power component — it has no digital bus, no sensor output, and no communication protocol. Any "smart" monitoring (voltage, temperature) has to be added externally (see Section 5) |

### 3️⃣ Pinout

A bare cylindrical Li-ion cell has only two electrical terminals; there is no pinout in the microcontroller-peripheral sense.

| Terminal | Function | Electrical Notes |
|---|---|---|
| B+ (Positive) | Positive terminal — current flows out here during discharge, in during charge | On a bare cylindrical cell this is usually the raised metal button on the top; on assembled pack modules it's often a wire lead labeled `B+` or `PACK+` |
| B- (Negative) | Negative terminal / return path | The flat metal can (often the entire body) on a bare cylindrical cell; a wire lead labeled `B-` or `PACK-` on assembled packs |
| NTC / Thermistor (optional, pack-level) | Temperature sensing wire used by some smart chargers/BMS circuits to detect overheating during charge | **Not present on a bare cylindrical cell itself.** Only found as a third wire on some assembled multi-cell pack modules (e.g., laptop-style packs). Keep this general — verify per your specific pack, if it has one |
| P+ / P- (protected output, if applicable) | Output terminals *after* a built-in protection circuit module (PCM) | Present on "protected" cells/pack modules, including this project's 3P pack, which has pack-level over-charge/over-discharge/over-current cutoff rated at a combined ~3A sitting between the raw cells and these terminals |

### 4️⃣ How It Works

**The electrochemistry, simply:** Inside a Li-ion cell there are two electrodes (a graphite-based negative electrode and a metal-oxide-based positive electrode) separated by an electrolyte that lithium ions can move through, but electrons cannot. Think of it like **two water tanks connected by a narrow channel that only lets a specific type of "water" (lithium ions) through**:

1. **Discharge (powering the robot):** Lithium ions flow from the negative electrode, through the electrolyte, to the positive electrode — like water draining from a full tank to an empty one. This ion movement is chemically "downhill" and releases energy. Because ions can't take the external wire, the electrons that balance them out are forced through the external circuit instead — that electron flow through your robot's wiring is the usable electrical current that powers motors, the ESP32-S3, and everything else.
2. **Charge (recharging):** A charger forces the ions back "uphill" — from the positive electrode back to the negative electrode — against their natural direction. This is like pumping water back up into the high tank: it takes external energy input (from the TP4056 modules, in this project), and that energy is stored chemically, ready to be released again on the next discharge.

**Why parallel wiring (this project) behaves differently than series wiring — a common point of confusion:**

- **Parallel (this project's 3P pack):** All three cells' positive terminals connect together, and all three negative terminals connect together. Voltage stays the same as a single cell (3.7V nominal) because you haven't stacked any cells "on top of" each other electrically — you've just given the current more parallel paths to flow through. What increases is **combined capacity (mAh) and safe combined current draw** — roughly 3x, since each cell contributes its own share of the total current and total stored charge.
- **Series (not used in this project, mentioned for contrast):** Cells are chained positive-to-negative, so their voltages *add up* (e.g., 3 cells in series = ~11.1V nominal), but the **capacity stays that of a single cell** — you haven't added more "tanks," you've stacked them to raise the pressure (voltage), not the total volume (capacity).

In short: **parallel = same voltage, more capacity/current capability; series = more voltage, same capacity.** I.R.O.N. uses parallel specifically because the downstream boost converters are designed to step up from a ~3.7V input, not a higher series voltage.

### 5️⃣ Wiring with Microcontrollers

A bare Li-ion cell is not normally "wired to" a microcontroller as a peripheral — there's no data pin to connect. The one legitimate, optional MCU interaction is **monitoring pack voltage through a resistor voltage divider into an ADC pin**, so your firmware can estimate charge level or trigger a low-battery cutoff. This is entirely optional circuitry you add yourself; it is not part of the cell or the TP4056 modules.

The divider ratio must be chosen based on each board's ADC reference voltage — this is the key reason the resistor values differ between an Arduino (5V-referenced ADC) and an ESP32/Pico (3.3V-referenced ADC): the pack's worst-case voltage (4.2V, fully charged) must be divided down to comfortably sit *under* whatever the target board's ADC can safely read.

**(a) Arduino Uno/Nano** (5V ADC reference, divider ratio 0.5, using R1=10kΩ, R2=10kΩ — 4.2V max pack voltage divides down to a safe 2.1V):

| Signal | Connects To | Electrical Notes |
|---|---|---|
| Pack B+ | Top of R1 (10kΩ) | Carries full pack voltage, ~3.0–4.2V |
| R1/R2 junction | Arduino `A0` | Divided voltage; max ~2.1V at full charge, well under the 5V ADC ceiling |
| R2 (10kΩ) bottom | Arduino `GND` | Common ground node for the divider |
| Pack B- | Arduino `GND` | **Must** share ground with the Arduino for a valid reading |

**(b) ESP32** (3.3V ADC reference, divider ratio 0.333, using R1=20kΩ, R2=10kΩ — 4.2V max divides down to a safe 1.4V):

| Signal | Connects To | Electrical Notes |
|---|---|---|
| Pack B+ | Top of R1 (20kΩ) | Carries full pack voltage |
| R1/R2 junction | ESP32 `GPIO34` (ADC1_CH6) | Use an ADC1, input-only pin; max ~1.4V at full charge, safely under the 3.3V ADC ceiling |
| R2 (10kΩ) bottom | ESP32 `GND` | Common ground node |
| Pack B- | ESP32 `GND` | Shared ground required |

**(c) Raspberry Pi Pico** (3.3V ADC reference, same ratio as ESP32 since both use a 3.3V reference — R1=20kΩ, R2=10kΩ):

| Signal | Connects To | Electrical Notes |
|---|---|---|
| Pack B+ | Top of R1 (20kΩ) | Carries full pack voltage |
| R1/R2 junction | Pico `GP26` / `A0` (ADC0) | Max ~1.4V at full charge, safe under the 3.3V ADC ceiling |
| R2 (10kΩ) bottom | Pico `GND` | Common ground node |
| Pack B- | Pico `GND` | Shared ground required |

Add a small ceramic capacitor (e.g., 0.1µF) across the ADC input to GND at each board if readings look noisy — a common, optional refinement, not shown above for simplicity.

### 6️⃣ Example Code

All five examples below implement the same optional voltage-divider monitoring circuit described in Section 5, adapted per platform. **Voltage-based state-of-charge (SoC) estimation is approximate** — a Li-ion discharge curve is fairly flat through the middle of its range (roughly 3.7–3.9V), so two meaningfully different charge levels can produce very similar voltage readings. Treat the reported percentage as a rough indicator, not a precise fuel gauge.

**Arduino Uno/Nano (C++, Arduino IDE):**

```cpp
/*
  Purpose: Read I.R.O.N.'s 3.7V Li-ion pack voltage via a resistor-divider
           into an Arduino Uno/Nano analog pin, then estimate charge %.
  Wiring / divider used (5V ADC reference):
     Battery+ ---[R1 10k]---+---[R2 10k]--- Battery- (GND)
                              |
                             A0  (Arduino analog input)
     Divider ratio = R2/(R1+R2) = 0.5  ->  Vadc = Vbatt * 0.5
     Max pack voltage 4.2V -> Vadc max = 2.1V (safe, well under 5V limit)
  Required library: none (uses built-in analogRead)
  NOTE: Voltage-based State-of-Charge (SoC) is APPROXIMATE. Li-ion discharge
        curves are fairly flat in the 3.7-3.9V midrange, so two very
        different charge levels can read very similar voltages.
*/

const int ADC_PIN = A0;
const float ADC_REF_VOLTAGE = 5.0;      // Arduino Uno/Nano default ADC reference
const int   ADC_RESOLUTION  = 1023;     // 10-bit ADC (0-1023)
const float DIVIDER_RATIO   = 0.5;      // R2 / (R1 + R2), R1=10k, R2=10k

// Approximate Li-ion single-cell discharge curve (voltage -> % SoC).
// Same curve applies to this pack because the cells are wired in PARALLEL
// (3P), not series -- pack voltage always tracks single-cell voltage.
const float socVoltage[] = {3.00, 3.45, 3.68, 3.74, 3.77, 3.79, 3.82, 3.87, 3.92, 3.98, 4.06, 4.20};
const int   socPercent[] = {0,    0,    10,   20,   30,   40,   50,   60,   70,   80,   90,   100};
const int   SOC_POINTS = 12;

float estimateSoC(float voltage) {
  if (voltage <= socVoltage[0]) return 0;
  if (voltage >= socVoltage[SOC_POINTS - 1]) return 100;
  for (int i = 0; i < SOC_POINTS - 1; i++) {
    if (voltage >= socVoltage[i] && voltage <= socVoltage[i + 1]) {
      // Linear interpolation between the two nearest table points
      float span = socVoltage[i + 1] - socVoltage[i];
      float frac  = (voltage - socVoltage[i]) / span;
      return socPercent[i] + frac * (socPercent[i + 1] - socPercent[i]);
    }
  }
  return 0;
}

void setup() {
  Serial.begin(9600);
}

void loop() {
  int raw = analogRead(ADC_PIN);                                  // 0-1023
  float vAdc  = (raw / (float)ADC_RESOLUTION) * ADC_REF_VOLTAGE;   // volts at pin
  float vBatt = vAdc / DIVIDER_RATIO;                              // undo the divider

  float soc = estimateSoC(vBatt);

  Serial.print("Pack Voltage: ");
  Serial.print(vBatt, 2);
  Serial.print(" V   Est. SoC: ");
  Serial.print(soc, 0);
  Serial.println(" %  (approximate)");

  delay(1000);
}
```

**ESP32 (C++, Arduino IDE):**

```cpp
/*
  Purpose: Read I.R.O.N.'s 3.7V Li-ion pack voltage via a resistor-divider
           into an ESP32 ADC pin, then estimate charge %.
  Wiring / divider used (3.3V ADC reference -- lower than Arduino's 5V,
  so a bigger division ratio is needed to stay under the ADC's max input):
     Battery+ ---[R1 20k]---+---[R2 10k]--- Battery- (GND)
                              |
                             GPIO34 (ADC1_CH6, input-only pin, ESP32 Dev Kit)
     Divider ratio = R2/(R1+R2) = 10/30 = 0.333 -> Vadc = Vbatt * 0.333
     Max pack voltage 4.2V -> Vadc max = 1.4V (safe under 3.3V limit)
  Required library / setup: ESP32 board package installed via
     Arduino IDE > Boards Manager > "esp32" (Espressif Systems). No extra
     third-party library needed -- analogReadMilliVolts() is built in.
  NOTE: ESP32 ADCs are somewhat non-linear near 0V and near 3.3V; using
        analogReadMilliVolts() applies Espressif's calibration for better
        accuracy than a raw analogRead() count.
  NOTE: Voltage-based SoC is APPROXIMATE (see Li-ion discharge curve note).
*/

const int ADC_PIN = 34;                 // GPIO34, ADC1 channel, input-only
const float DIVIDER_RATIO = 0.333;      // R2 / (R1 + R2), R1=20k, R2=10k

const float socVoltage[] = {3.00, 3.45, 3.68, 3.74, 3.77, 3.79, 3.82, 3.87, 3.92, 3.98, 4.06, 4.20};
const int   socPercent[] = {0,    0,    10,   20,   30,   40,   50,   60,   70,   80,   90,   100};
const int   SOC_POINTS = 12;

float estimateSoC(float voltage) {
  if (voltage <= socVoltage[0]) return 0;
  if (voltage >= socVoltage[SOC_POINTS - 1]) return 100;
  for (int i = 0; i < SOC_POINTS - 1; i++) {
    if (voltage >= socVoltage[i] && voltage <= socVoltage[i + 1]) {
      float frac = (voltage - socVoltage[i]) / (socVoltage[i + 1] - socVoltage[i]);
      return socPercent[i] + frac * (socPercent[i + 1] - socPercent[i]);
    }
  }
  return 0;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);             // 0-4095
}

void loop() {
  uint32_t mv = analogReadMilliVolts(ADC_PIN);  // calibrated millivolts at the pin
  float vAdc  = mv / 1000.0;
  float vBatt = vAdc / DIVIDER_RATIO;

  float soc = estimateSoC(vBatt);

  Serial.printf("Pack Voltage: %.2f V   Est. SoC: %.0f %% (approximate)\n", vBatt, soc);
  delay(1000);
}
```

**ESP32 (MicroPython):**

```python
"""
Purpose: Read I.R.O.N.'s 3.7V Li-ion pack voltage via a resistor-divider
         into an ESP32 ADC pin (MicroPython), then estimate charge %.

Wiring / divider used (3.3V ADC reference):
   Battery+ ---[R1 20k]---+---[R2 10k]--- Battery- (GND)
                            |
                           GPIO34 (ADC1_CH6, input-only pin)
   Divider ratio = R2/(R1+R2) = 0.333 -> Vadc = Vbatt * 0.333
   Max pack voltage 4.2V -> Vadc max = 1.4V (safe under 3.3V limit)

Required software: MicroPython firmware flashed onto the ESP32
   (download from micropython.org/download, flash with esptool.py or
   Thonny's built-in installer). No extra .py library needed; 'machine'
   is a built-in MicroPython module.

NOTE: Voltage-based SoC is APPROXIMATE -- see Li-ion discharge-curve caveat.
"""

from machine import ADC, Pin
import time

adc = ADC(Pin(34))            # GPIO34
adc.atten(ADC.ATTN_11DB)      # allows full 0-3.3V input range
adc.width(ADC.WIDTH_12BIT)    # 0-4095 counts

DIVIDER_RATIO = 0.333         # R2 / (R1 + R2), R1=20k, R2=10k

soc_voltage = [3.00, 3.45, 3.68, 3.74, 3.77, 3.79, 3.82, 3.87, 3.92, 3.98, 4.06, 4.20]
soc_percent = [0,    0,    10,   20,   30,   40,   50,   60,   70,   80,   90,   100]

def estimate_soc(voltage):
    if voltage <= soc_voltage[0]:
        return 0
    if voltage >= soc_voltage[-1]:
        return 100
    for i in range(len(soc_voltage) - 1):
        if soc_voltage[i] <= voltage <= soc_voltage[i + 1]:
            frac = (voltage - soc_voltage[i]) / (soc_voltage[i + 1] - soc_voltage[i])
            return soc_percent[i] + frac * (soc_percent[i + 1] - soc_percent[i])
    return 0

while True:
    raw = adc.read()                      # 0-4095 (12-bit)
    v_adc = (raw / 4095) * 3.3            # convert counts to volts at the pin
    v_batt = v_adc / DIVIDER_RATIO        # undo the divider

    soc = estimate_soc(v_batt)
    print("Pack Voltage: {:.2f} V   Est. SoC: {:.0f} % (approximate)".format(v_batt, soc))
    time.sleep(1)
```

**Raspberry Pi Pico (C++, Arduino-Pico core):**

```cpp
/*
  Purpose: Read I.R.O.N.'s 3.7V Li-ion pack voltage via a resistor-divider
           into a Raspberry Pi Pico ADC pin (Arduino-Pico core), then
           estimate charge %.
  Wiring / divider used (3.3V ADC reference, same as ESP32):
     Battery+ ---[R1 20k]---+---[R2 10k]--- Battery- (GND)
                              |
                             GP26 / A0  (Pico ADC0)
     Divider ratio = R2/(R1+R2) = 0.333 -> Vadc = Vbatt * 0.333
     Max pack voltage 4.2V -> Vadc max = 1.4V (safe under 3.3V limit)
  Required library / setup: "Raspberry Pi Pico/RP2040" board package
     (arduino-pico core by Earle Philhower) added via Arduino IDE
     Boards Manager URL, then select "Raspberry Pi Pico" as the board.
     No extra third-party library needed.
  NOTE: Voltage-based SoC is APPROXIMATE -- see Li-ion discharge-curve caveat.
*/

const int ADC_PIN = A0;                  // GP26, ADC0
const float DIVIDER_RATIO = 0.333;       // R2 / (R1 + R2), R1=20k, R2=10k

const float socVoltage[] = {3.00, 3.45, 3.68, 3.74, 3.77, 3.79, 3.82, 3.87, 3.92, 3.98, 4.06, 4.20};
const int   socPercent[] = {0,    0,    10,   20,   30,   40,   50,   60,   70,   80,   90,   100};
const int   SOC_POINTS = 12;

float estimateSoC(float voltage) {
  if (voltage <= socVoltage[0]) return 0;
  if (voltage >= socVoltage[SOC_POINTS - 1]) return 100;
  for (int i = 0; i < SOC_POINTS - 1; i++) {
    if (voltage >= socVoltage[i] && voltage <= socVoltage[i + 1]) {
      float frac = (voltage - socVoltage[i]) / (socVoltage[i + 1] - socVoltage[i]);
      return socPercent[i] + frac * (socPercent[i + 1] - socPercent[i]);
    }
  }
  return 0;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);              // RP2040 ADC is 12-bit (0-4095)
}

void loop() {
  int raw = analogRead(ADC_PIN);
  float vAdc  = (raw / 4095.0) * 3.3;    // volts at the pin
  float vBatt = vAdc / DIVIDER_RATIO;

  float soc = estimateSoC(vBatt);

  Serial.printf("Pack Voltage: %.2f V   Est. SoC: %.0f %% (approximate)\n", vBatt, soc);
  delay(1000);
}
```

**Raspberry Pi Pico (MicroPython):**

```python
"""
Purpose: Read I.R.O.N.'s 3.7V Li-ion pack voltage via a resistor-divider
         into a Raspberry Pi Pico ADC pin (MicroPython), then estimate
         charge %.

Wiring / divider used (3.3V ADC reference):
   Battery+ ---[R1 20k]---+---[R2 10k]--- Battery- (GND)
                            |
                           GP26 (ADC0)
   Divider ratio = R2/(R1+R2) = 0.333 -> Vadc = Vbatt * 0.333
   Max pack voltage 4.2V -> Vadc max = 1.4V (safe under 3.3V limit)

Required software: MicroPython firmware (.uf2) for Raspberry Pi Pico,
   downloaded from micropython.org/download and copied onto the Pico
   while it's in BOOTSEL mode. No extra .py library needed; 'machine'
   is built in.

NOTE: Voltage-based SoC is APPROXIMATE -- see Li-ion discharge-curve caveat.
"""

from machine import ADC, Pin
import time

adc = ADC(Pin(26))            # GP26 / ADC0
DIVIDER_RATIO = 0.333         # R2 / (R1 + R2), R1=20k, R2=10k

soc_voltage = [3.00, 3.45, 3.68, 3.74, 3.77, 3.79, 3.82, 3.87, 3.92, 3.98, 4.06, 4.20]
soc_percent = [0,    0,    10,   20,   30,   40,   50,   60,   70,   80,   90,   100]

def estimate_soc(voltage):
    if voltage <= soc_voltage[0]:
        return 0
    if voltage >= soc_voltage[-1]:
        return 100
    for i in range(len(soc_voltage) - 1):
        if soc_voltage[i] <= voltage <= soc_voltage[i + 1]:
            frac = (voltage - soc_voltage[i]) / (soc_voltage[i + 1] - soc_voltage[i])
            return soc_percent[i] + frac * (soc_percent[i + 1] - soc_percent[i])
    return 0

while True:
    raw = adc.read_u16()                  # 0-65535 (Pico ADC is oversampled to 16-bit)
    v_adc = (raw / 65535) * 3.3           # volts at the pin
    v_batt = v_adc / DIVIDER_RATIO

    soc = estimate_soc(v_batt)
    print("Pack Voltage: {:.2f} V   Est. SoC: {:.0f} % (approximate)".format(v_batt, soc))
    time.sleep(1)
```

### 7️⃣ Notes & Practical Tips

**Do:**
- Keep every cell within its 3.0V–4.2V safe window at all times; prefer protected cells or a BMS/pack-level protection circuit whenever there's any chance of over-discharge.
- Use cells from the same batch/matched capacity and internal resistance when wiring multiple cells in parallel (or series) — mismatched cells age and behave differently, which stresses the pack unevenly.
- For long-term storage, keep cells at a partial charge (roughly 3.7–3.8V, ~40–60% SoC), not sitting at a full 4.2V for weeks or months.
- Charge on a fireproof surface — a dedicated LiPo/Li-ion charging bag, a ceramic tile, or a metal container are common, cheap hobbyist best practices.
- Never leave a charging pack completely unattended, especially the first few charge cycles on a new pack or after any physical impact.
- Visually inspect cells before use; retire anything swollen, dented, or with damaged outer wrap.

**Don't:**
- Never charge or discharge a Li-ion cell outside its safe voltage window (below ~3.0V or above 4.2V per cell).
- Never solder directly onto bare/unprotected cylindrical cell tabs with a standard iron without proper technique — the heat can damage the internal seals/separator. Use spot-welded nickel strip (or a proper battery holder with spring contacts) if you're building packs.
- Never puncture, crush, or short the terminals of a cell, even briefly.
- Never mix old/degraded cells with new ones in the same parallel or series pack.

**Common beginner mistakes:**
- Assuming any cylindrical "18650" cell is automatically protected — many bare cells sold for flashlights or vape devices have **no** internal protection circuitry at all.
- Confusing what parallel vs. series wiring actually changes (see Section 4) — parallel raises capacity/current capability at the *same* voltage; series raises voltage at the *same* capacity.
- Storing a pack fully charged at 4.2V for extended periods, which measurably accelerates capacity fade compared to storing partially charged.

### 8️⃣ Flaws, Limitations, and What's Missing

| Flaw / Limitation | Description | When It Matters |
|---|---|---|
| Capacity fade over cycles | Usable capacity typically drops to ~80% of original after a few hundred full charge cycles; accelerated by full 4.2V charges, deep discharges, and heat | Long-running projects should expect gradual runtime reduction and eventual cell replacement |
| Thermal runaway risk | Physical damage, overcharging past ~4.25V, short-circuiting, or crushing can trigger self-heating that cascades into venting, fire, or explosion | Any wiring mistake, charger fault, crash/impact, or puncture |
| Cold-temperature performance drop | Usable capacity and max discharge current fall significantly below ~0°C; charging below 0°C can permanently damage most Li-ion cells | Outdoor robot operation in cold weather |
| **Parallel pack with only pack-level protection (this project's exact configuration)** | Three raw cells are wired in parallel behind a single pack-level protection IC rated ~3A combined, with no per-cell fusing. If one cell develops an internal short or degrades faster than its neighbors, the healthy cells can dump current *into* the weak one — a single pack-level protection IC may not react fast enough to prevent localized heating in that cell before it trips, especially with mismatched/unmatched cells | **Genuine open risk in this build.** Mitigate with matched cells (same batch/capacity), consider adding per-cell fusing, or prefer a pre-built protected multi-cell pack over bare parallel cells where practical |

**When NOT to use:** don't use bare, unprotected cells wired in parallel without either closely matched cells plus per-cell fusing, or a pre-built protected multi-cell pack; don't charge or store cells at temperature extremes; don't reuse a cell that has been physically damaged, punctured, or previously discharged below its safe cutoff voltage.

### 9️⃣ Comparison

| Aspect | Li-ion (cylindrical, e.g. 18650) | LiPo (pouch) | LiFePO4 |
|---|---|---|---|
| Energy density | High (~150–250 Wh/kg) | High, slightly packaging-limited (~130–200 Wh/kg) | Lower (~90–160 Wh/kg) |
| Nominal voltage | 3.6–3.7V | 3.6–3.7V (same core chemistry, different packaging) | 3.2V |
| Safety margin | Moderate — rigid metal can offers some mechanical protection, but same underlying chemistry risk as LiPo | Moderate to lower — flexible pouch is more prone to puncture/swelling damage | High — much more thermally stable chemistry, significantly lower fire/venting risk |
| Cycle life | ~300–500 cycles typical | ~300–500 cycles typical | ~2000–5000+ cycles |
| Cost | Generally lowest cost per Wh | Moderate | Higher cost per Wh, but lower cost per cycle over its lifetime |
| Typical hobby use | Robotics, flashlights, general portable electronics (this project) | Drones, wearables, anywhere a thin/flexible form factor matters | Solar storage, long-life/high-cycle applications, safety-critical designs |

**Recommendation:** cylindrical Li-ion cells (like this project's 18650-class 3P pack) are a strong general-purpose choice for hobby robotics needing decent energy density with a mechanically robust, easy-to-source form factor. Choose LiPo pouch cells when flat/lightweight form factor outweighs ruggedness (e.g., drones). Choose LiFePO4 when safety margin and cycle life matter more than raw energy density or up-front cost — e.g., a permanently-deployed sensor node or solar backup system.

### 🔟 Demo Project Ideas

1. **Portable USB power bank build** — pair the parallel Li-ion pack with a boost converter and USB output to make a functional power bank, reinforcing how boost conversion and battery capacity interact.
2. **Battery-powered sensor node with voltage-based low-battery cutoff** — use the ADC voltage-divider circuit from Section 6 to have an MCU put itself (or shut down a load) into deep sleep once pack voltage drops near the safe cutoff.
3. **Solar-charged battery backup demo** — feed a small solar panel through a charge controller into the Li-ion pack and observe day/night charge behavior.
4. **Capacity/runtime testing rig** — discharge the pack through a known constant-current load while timing it, then compare the measured mAh delivered against the cells' rated capacity.
5. **Series-vs-parallel pack comparison experiment** — build a small 2S pack and a small 2P pack from otherwise identical cells, then measure and compare resulting voltage, capacity, and runtime to directly observe the Section 4 distinction in practice.
6. **Cold-weather performance test (bonus)** — compare discharge capacity of a cell at room temperature vs. refrigerated, illustrating the temperature limitation from Section 8.

**Summary — 3.7V Li-ion Cell:** Best used as the primary rechargeable energy source for small-to-medium 3.3–5V-class portable electronics and robotics, especially where a parallel (not series) configuration keeps system voltage simple and low. Best suited for hobbyists who are willing to follow basic Li-ion safety practices (respecting the voltage window, safe charging setup, cell inspection) — not recommended as a "set and forget" component for anyone unfamiliar with Li-ion risks without first learning the fundamentals in this section. Before choosing it, weigh whether your pack needs per-cell protection or a pre-built protected multi-cell pack given the parallel-wiring risk described in Section 8, and confirm the capacity/current needs actually justify multiple cells rather than one larger single cell.

---

## Component B: TP4056 Li-ion Charging Module

### 1️⃣ Overview

The **TP4056** is a widely-used linear Li-ion battery charger IC, most commonly found on small breakout boards (often bundled with a micro-USB or USB-C input jack) that hobbyists use to safely recharge a single-cell (1S) Li-ion or LiPo battery from a standard 5V USB source. In I.R.O.N., **two** TP4056 modules are wired in parallel to the same 3P Li-ion pack specifically to split the total charge current across two linear chargers, rather than pushing one module past its comfortable thermal/current rating.

**What it does, simply:** it takes a 5V USB-style input and turns it into a precisely-controlled charging profile for a Li-ion cell — regulating both the charge current and the final voltage so the cell charges quickly but safely, then automatically stops.

**Why a dedicated charger IC is needed instead of just applying a fixed voltage:** Li-ion cells cannot simply be connected to a fixed voltage source and left alone. A deeply discharged cell connected to a raw voltage source can pull excessive, uncontrolled current; and if a cell is ever pushed past its 4.2V ceiling, it risks permanent damage, venting, or in the worst case, fire. Li-ion charging *requires* a precise, two-stage **CC/CV (Constant-Current, then Constant-Voltage)** profile with a defined termination point — exactly what a dedicated charger IC like the TP4056 automates. Without it, you'd need a carefully-tuned, actively-monitored bench power supply to charge a cell safely — impractical for an embedded, always-available charging circuit.

**Typical use cases:** hobbyist Li-ion charging breakouts for Arduino/ESP32-class projects, small USB-rechargeable gadgets and power banks, flashlight rechargeable conversions, and — as in this project — a dual-module parallel charging setup for a multi-cell parallel pack.

**Origin notes:** despite the part-number style resembling a major-brand IC, the TP4056 is **not** a Texas Instruments part. It's best described as a widely-used **generic/commodity linear charger IC**, produced and sold by multiple manufacturers under the same "TP4056" designation (commonly-circulated datasheets attribute it to Nanjing Extension Microelectronics, among others), and it's cloned extensively — many breakout boards use unbranded or third-party silicon under the same part number and pinout. Its low cost and simplicity are exactly why it became a de facto hobbyist standard for basic single-cell Li-ion charging.

### 2️⃣ Key Specifications

| Specification | Typical Value | Notes |
|---|---|---|
| Input voltage range | ~4.5V–5.5V (5V USB typical) | Designed around standard USB power sources |
| Charge current range | Roughly 130mA–1000mA+ (board-dependent) | **Set externally via the PROG pin's resistor (Rprog)** — not fixed in the IC itself |
| How charge current is set | `Ibat ≈ 1200V / Rprog` (approx., per common TP4056 application notes) | Smaller Rprog = higher charge current; must be chosen within both the cell's and the module's safe limits |
| CC (constant current) phase | Fixed current (set by Rprog) until cell approaches ~4.2V | "Bulk" charge stage |
| CV (constant voltage) phase | Holds ~4.2V ±1% while current naturally tapers | Terminates around ~10% of the set charge current |
| Recharge threshold | Restarts a charge cycle if voltage droops below ~4.0–4.1V | Automatic, no user action needed |
| Onboard protection (board-dependent) | Many (not all) breakout boards add a separate **DW01A + FS8205A** protection IC/MOSFET pair for over-discharge, over-current, and short-circuit protection | **Important distinction: this protection is a feature of many BOARDS, not the bare TP4056 IC itself.** The bare TP4056 chip only handles charging — it has no built-in discharge-side protection |
| Communication interface | **None** | This is an analog/power component with two status LED outputs (CHRG/STDBY) — it has no digital bus or protocol. Any digital "status reporting" is done by reading those LED-driver pins as simple GPIO logic levels (see Section 5) |

### 3️⃣ Pinout

| Pin | Function | Electrical Notes |
|---|---|---|
| IN+ | Positive power input (USB 5V typical) | Accepts roughly 4.5V–5.5V |
| IN- | Input ground | Common ground with OUT-/B- |
| OUT+ / B+ | Positive connection to the battery | Wired directly to the cell/pack's B+ terminal |
| OUT- / B- | Negative connection to the battery | Wired directly to the cell/pack's B- terminal, shares ground with IN- |
| PROG | Sets charge current via a resistor to GND (Rprog) | Smaller resistor = higher charge current; must stay within the cell's and module's rated limits |
| TEMP / NTC (if present) | Optional thermistor input for temperature-qualified charging | Many hobby breakout boards leave this disabled or omit it entirely; only meaningful if your pack includes an NTC wire |
| CHRG | Status output, active LOW while actively charging | Open-drain output, typically drives a status LED through an onboard resistor |
| STDBY | Status output, active LOW when charge is complete/standby | Open-drain output, typically drives a second status LED |

### 4️⃣ How It Works

The TP4056 implements the classic **CC/CV (Constant-Current, then Constant-Voltage)** Li-ion charge algorithm, step by step:

1. **Trickle charge (if deeply discharged):** if the connected cell is below roughly 2.9V, the IC first applies a small trickle/pre-charge current to gently bring it back up before allowing full-current charging — protecting a badly depleted cell from a current shock.
2. **Constant Current (CC) — "bulk" phase:** once above the trickle threshold, the IC delivers a **fixed current**, set by the Rprog resistor, into the battery. Cell voltage rises steadily during this phase. **CHRG LED is ON (lit)**; STDBY LED is off. This is the fastest part of the charge, analogous to pouring water into a tank at a steady, controlled rate.
3. **Transition to Constant Voltage (CV):** as the cell voltage approaches 4.2V, the IC switches strategy — it now **holds the voltage fixed at 4.2V** and lets the current naturally decrease as the cell becomes less willing to accept more charge (much like a tank that's nearly full accepting water more and more slowly even at constant water pressure).
4. **Termination:** once the tapering current drops to roughly **10% of the originally-set charge current**, the IC considers the cell "full" and stops actively charging. **CHRG LED turns off, STDBY LED turns on**, indicating charge complete/standby.
5. **Automatic recharge:** if the cell's voltage later sags below roughly 4.0–4.1V (from self-discharge or a connected load), the IC will automatically restart a charge cycle without user intervention.

### 5️⃣ Wiring with Microcontrollers

Like the Li-ion cell itself, a TP4056 module isn't normally "wired to" a microcontroller as a data peripheral. The one legitimate, optional interaction is reading its **CHRG and STDBY status outputs as simple digital inputs**, so firmware can report charge state (charging / complete / fault) without a human needing to look at the onboard LEDs. (The Li-ion pack's own voltage-divider monitoring circuit is covered fully in Component A, Section 5 — it applies unchanged here since both TP4056 modules charge the same pack.)

**Important safety note before wiring this to a 3.3V-logic board:** on many TP4056 boards, CHRG/STDBY are open-drain outputs pulled up (through the status LED and a resistor) toward the **IN+ input rail — typically ~5V**, not a regulated 3.3V rail. That means the "high" logic level presented on these pins can sit close to 5V. This is safe for 5V-logic boards (Arduino Uno/Nano) but **may exceed the absolute maximum input voltage on 3.3V-only GPIOs (ESP32, Raspberry Pi Pico)**. Before wiring directly to a 3.3V board, verify your specific board's idle/high voltage on these pins with a multimeter; add a resistor divider if it exceeds ~3.3V.

**(a) Arduino Uno/Nano** (5V logic — direct connection is safe):

| Signal | Connects To | Electrical Notes |
|---|---|---|
| TP4056 CHRG | Arduino `D2` | Open-drain, active LOW; use `INPUT_PULLUP` on the Arduino pin as a defined-level safety net |
| TP4056 STDBY | Arduino `D3` | Same as above |
| TP4056 GND | Arduino `GND` | Shared ground required for a valid digital reading |

**(b) ESP32** (3.3V logic — verify pull-up rail voltage first, see safety note above):

| Signal | Connects To | Electrical Notes |
|---|---|---|
| TP4056 CHRG | ESP32 `GPIO16` | Open-drain, active LOW; confirm idle-HIGH level is at/under 3.3V before direct connection, or add a divider |
| TP4056 STDBY | ESP32 `GPIO17` | Same caveat as above |
| TP4056 GND | ESP32 `GND` | Shared ground required |

**(c) Raspberry Pi Pico** (3.3V logic — same caveat as ESP32):

| Signal | Connects To | Electrical Notes |
|---|---|---|
| TP4056 CHRG | Pico `GP6` | Open-drain, active LOW; confirm idle-HIGH level is safe for 3.3V logic before direct connection |
| TP4056 STDBY | Pico `GP7` | Same caveat as above |
| TP4056 GND | Pico `GND` | Shared ground required |

### 6️⃣ Example Code

The following five examples read the TP4056's CHRG and STDBY status pins as digital inputs (per the wiring in Section 5) and report a human-readable charge state over serial. Exact CHRG/STDBY behavior (particularly the "both HIGH" case) can vary slightly between clone boards — verify against your specific board's silkscreen/datasheet if the reported state seems off.

**Arduino Uno/Nano (C++, Arduino IDE):**

```cpp
/*
  Purpose: Read the TP4056 module's CHRG and STDBY status outputs as
           digital inputs on an Arduino Uno/Nano to report charge state
           in software (Serial Monitor).
  Wiring used:
     TP4056 CHRG  -> Arduino D2
     TP4056 STDBY -> Arduino D3
     TP4056 GND   -> Arduino GND (shared ground -- required for a valid
                     digital reading)
     CHRG/STDBY are open-drain outputs, active LOW, with pull-ups already
     on most TP4056 boards (through the status LEDs). INPUT_PULLUP is
     used here anyway for a clean, defined level if the board's onboard
     pull-up path is ever missing or the LED is removed.
  Required library: none (built-in digitalRead)
  NOTE: Exact CHRG/STDBY behavior (esp. the "both high" case) varies
        slightly between clone boards -- verify against your specific
        board's silkscreen/datasheet.
*/

const int CHRG_PIN  = 2;
const int STDBY_PIN = 3;

void setup() {
  Serial.begin(9600);
  pinMode(CHRG_PIN, INPUT_PULLUP);
  pinMode(STDBY_PIN, INPUT_PULLUP);
}

void loop() {
  bool chrgActive  = (digitalRead(CHRG_PIN)  == LOW); // LOW = actively charging
  bool stdbyActive = (digitalRead(STDBY_PIN) == LOW); // LOW = charge complete

  if (chrgActive && !stdbyActive) {
    Serial.println("Status: CHARGING");
  } else if (!chrgActive && stdbyActive) {
    Serial.println("Status: CHARGE COMPLETE (standby)");
  } else {
    Serial.println("Status: NO INPUT POWER / NO BATTERY / FAULT (check board)");
  }

  delay(1000);
}
```

**ESP32 (C++, Arduino IDE):**

```cpp
/*
  Purpose: Read the TP4056 module's CHRG and STDBY status outputs as
           digital inputs on an ESP32 to report charge state in software.
  Wiring used:
     TP4056 CHRG  -> ESP32 GPIO16
     TP4056 STDBY -> ESP32 GPIO17
     TP4056 GND   -> ESP32 GND (shared ground)
     Open-drain, active LOW outputs -- INPUT_PULLUP used on the ESP32 side
     as a defined-level safety net alongside the board's own pull-ups.
     IMPORTANT: verify with a multimeter that this board's CHRG/STDBY
     idle-HIGH level does not exceed 3.3V before wiring directly -- some
     boards pull up toward the 5V IN+ rail (see Section 5 safety note).
  Required library / setup: ESP32 board package (Boards Manager > "esp32").
     No extra third-party library needed.
  NOTE: exact CHRG/STDBY truth table can vary slightly by clone board.
*/

const int CHRG_PIN  = 16;
const int STDBY_PIN = 17;

void setup() {
  Serial.begin(115200);
  pinMode(CHRG_PIN, INPUT_PULLUP);
  pinMode(STDBY_PIN, INPUT_PULLUP);
}

void loop() {
  bool chrgActive  = (digitalRead(CHRG_PIN)  == LOW);
  bool stdbyActive = (digitalRead(STDBY_PIN) == LOW);

  if (chrgActive && !stdbyActive) {
    Serial.println("Status: CHARGING");
  } else if (!chrgActive && stdbyActive) {
    Serial.println("Status: CHARGE COMPLETE (standby)");
  } else {
    Serial.println("Status: NO INPUT POWER / NO BATTERY / FAULT (check board)");
  }

  delay(1000);
}
```

**ESP32 (MicroPython):**

```python
"""
Purpose: Read the TP4056 module's CHRG and STDBY status outputs as digital
         inputs on an ESP32 (MicroPython) to report charge state.

Wiring used:
   TP4056 CHRG  -> ESP32 GPIO16
   TP4056 STDBY -> ESP32 GPIO17
   TP4056 GND   -> ESP32 GND (shared ground)
   Open-drain, active-LOW outputs -- Pin.PULL_UP used on the ESP32 side.
   IMPORTANT: verify this board's CHRG/STDBY idle-HIGH level is under
   3.3V before wiring directly (see Section 5 safety note).

Required software: MicroPython firmware flashed onto the ESP32 (see
   micropython.org/download). No extra .py library needed.

NOTE: exact CHRG/STDBY truth table can vary slightly by clone board.
"""

from machine import Pin
import time

chrg_pin  = Pin(16, Pin.IN, Pin.PULL_UP)
stdby_pin = Pin(17, Pin.IN, Pin.PULL_UP)

while True:
    chrg_active  = (chrg_pin.value() == 0)   # 0 = LOW = actively charging
    stdby_active = (stdby_pin.value() == 0)  # 0 = LOW = charge complete

    if chrg_active and not stdby_active:
        print("Status: CHARGING")
    elif not chrg_active and stdby_active:
        print("Status: CHARGE COMPLETE (standby)")
    else:
        print("Status: NO INPUT POWER / NO BATTERY / FAULT (check board)")

    time.sleep(1)
```

**Raspberry Pi Pico (C++, Arduino-Pico core):**

```cpp
/*
  Purpose: Read the TP4056 module's CHRG and STDBY status outputs as
           digital inputs on a Raspberry Pi Pico (Arduino-Pico core).
  Wiring used:
     TP4056 CHRG  -> Pico GP6
     TP4056 STDBY -> Pico GP7
     TP4056 GND   -> Pico GND (shared ground)
     Open-drain, active LOW -- INPUT_PULLUP used on the Pico side.
     IMPORTANT: verify this board's CHRG/STDBY idle-HIGH level is under
     3.3V before wiring directly (see Section 5 safety note).
  Required library / setup: "Raspberry Pi Pico/RP2040" board package
     (arduino-pico core) via Boards Manager URL. No extra library needed.
  NOTE: exact CHRG/STDBY truth table can vary slightly by clone board.
*/

const int CHRG_PIN  = 6;   // GP6
const int STDBY_PIN = 7;   // GP7

void setup() {
  Serial.begin(115200);
  pinMode(CHRG_PIN, INPUT_PULLUP);
  pinMode(STDBY_PIN, INPUT_PULLUP);
}

void loop() {
  bool chrgActive  = (digitalRead(CHRG_PIN)  == LOW);
  bool stdbyActive = (digitalRead(STDBY_PIN) == LOW);

  if (chrgActive && !stdbyActive) {
    Serial.println("Status: CHARGING");
  } else if (!chrgActive && stdbyActive) {
    Serial.println("Status: CHARGE COMPLETE (standby)");
  } else {
    Serial.println("Status: NO INPUT POWER / NO BATTERY / FAULT (check board)");
  }

  delay(1000);
}
```

**Raspberry Pi Pico (MicroPython):**

```python
"""
Purpose: Read the TP4056 module's CHRG and STDBY status outputs as digital
         inputs on a Raspberry Pi Pico (MicroPython).

Wiring used:
   TP4056 CHRG  -> Pico GP6
   TP4056 STDBY -> Pico GP7
   TP4056 GND   -> Pico GND (shared ground)
   Open-drain, active-LOW -- Pin.PULL_UP used on the Pico side.
   IMPORTANT: verify this board's CHRG/STDBY idle-HIGH level is under
   3.3V before wiring directly (see Section 5 safety note).

Required software: MicroPython firmware (.uf2) for Raspberry Pi Pico.
   No extra .py library needed.

NOTE: exact CHRG/STDBY truth table can vary slightly by clone board.
"""

from machine import Pin
import time

chrg_pin  = Pin(6, Pin.IN, Pin.PULL_UP)
stdby_pin = Pin(7, Pin.IN, Pin.PULL_UP)

while True:
    chrg_active  = (chrg_pin.value() == 0)
    stdby_active = (stdby_pin.value() == 0)

    if chrg_active and not stdby_active:
        print("Status: CHARGING")
    elif not chrg_active and stdby_active:
        print("Status: CHARGE COMPLETE (standby)")
    else:
        print("Status: NO INPUT POWER / NO BATTERY / FAULT (check board)")

    time.sleep(1)
```

### 7️⃣ Notes & Practical Tips

**Do:**
- Choose Rprog based on **both** the cell's rated max charge current **and** the module's own thermal limits — don't leave a default ~1A Rprog on a small-capacity cell or a poorly-ventilated module.
- Provide heatsinking or airflow if charging near the module's max rated current for extended periods — remember this is a *linear* regulator, so the current difference between input and battery voltage is dissipated as heat.
- Confirm which variant of "TP4056 module" you actually have — some are charge-only, some bundle a separate protection IC.
- Use a good-quality USB cable/power source rated to comfortably supply the current your setup will draw.

**Don't:**
- Don't assume every "TP4056 module" includes over-discharge/short-circuit protection — many common boards are **charge-only** and rely on a separate protection IC that not all boards include.
- Don't wire multiple modules in parallel and assume perfectly even current sharing without periodically checking (see Section 8) — component tolerances mean the split is rarely exactly 50/50.
- Don't set Rprog for a current that exceeds either the specific cell's or the pack's rated max charge current.

**Common beginner mistakes:**
- Treating a TP4056 board as a complete battery management system (BMS) — at best it only handles the charge side; discharge-side protection (if present at all) comes from a separate IC on some boards.
- Attempting to use a TP4056 on a series multi-cell pack (2S/3S+) — it is a **single-cell (1S)** charger only; a series pack's higher voltage requires a fundamentally different charger design (see Section 9).
- Forgetting to share ground between the TP4056 module and any MCU used to monitor its status pins, which produces meaningless digital readings.

### 8️⃣ Flaws, Limitations, and What's Missing

| Flaw / Limitation | Description | When It Matters |
|---|---|---|
| Linear (not switching) topology | The IC's internal pass transistor dissipates the input-to-battery voltage difference as heat; efficiency drops noticeably as charge current rises | High charge currents (>~1A) need heatsinking/airflow, or should use a lower Rprog current |
| Slow relative to switching fast-charge designs | Bulk CC phase is limited to whatever Rprog sets, typically on the order of ~1A max on common boards; no multi-amp fast-charge modes | Time-sensitive charging needs won't be well served |
| **Dual-module, no current-sharing control (this project's exact configuration)** | Two TP4056 modules wired in parallel to the same pack have no active balancing or current-sharing control between them. Assume roughly even current split thanks to similarly-valued sense resistors, but this is **not guaranteed or monitored** — slight component tolerance differences mean one module may terminate charging (switch to standby) before the other, or may supply more current than the other throughout the charge | **Genuine open risk in this build.** Mitigate by using the same batch/model of module for both, and periodically spot-checking both modules' status LEDs (and, if possible, temperatures) during a charge cycle |
| Protection features are board-dependent, not IC-inherent | Many boards add a DW01A + FS8205A protection pair; many clone boards omit this section entirely, leaving the board charge-only | Always verify your specific board's schematic/markings before assuming any discharge-side or short-circuit protection exists |

**When NOT to use:** don't use a bare, charge-only TP4056 board as the *sole* safety component protecting a pack on the discharge side — pair it with a genuinely protected pack or a separate protection IC; don't set Rprog for a current exceeding the specific cells'/pack's rated max charge current; don't rely on two paralleled modules to enforce a truly even current split without occasionally checking.

### 9️⃣ Comparison

| Aspect | TP4056 (linear, 1S) | 2S/3S BMS module | BQ24074-class PMIC |
|---|---|---|---|
| Cell count supported | 1S only (single cell, or a same-voltage parallel pack like this project's) | Purpose-built for series packs (2S, 3S, or more) | Usually 1S, with integrated power-path management |
| Balancing | Not applicable (single cell voltage) | Often includes passive cell balancing across the series string | Not applicable (1S) |
| Topology | Linear (dissipative) | Protection-only; typically paired with a separate charger | Often linear charger combined with integrated power-path (system can run directly from input while battery charges) |
| Protection | Charge-only on the bare IC; discharge/short-circuit protection is board-dependent (see Section 2/8) | Built-in over-charge/over-discharge/over-current/short-circuit protection, often per-cell monitored | Varies by part; typically includes thermal regulation and input current limiting |
| Cost / complexity | Very low cost, very simple to use | Moderate cost and complexity; must match the pack's exact cell count | Higher cost, more complex, but better system integration |
| Typical use case | Single-cell or same-voltage parallel hobby packs (this project) | Series multi-cell packs — drones, e-bikes, power tools | Products needing simultaneous charge-and-power-path behavior |

**Recommendation:** for this project's 3P (parallel, still 1S-equivalent voltage) pack, TP4056 modules are an appropriate and cost-effective choice. A 2S/3S BMS would be the *necessary* choice only if the pack were wired in series, which it is not here. A BQ24074-class PMIC would be worth its extra cost/complexity for a more product-grade design that needs simultaneous charge-and-power-path behavior (running the system load directly from USB while the battery charges).

### 🔟 Demo Project Ideas

1. **Basic single-cell charger station** — a single TP4056 module, USB input, single-cell holder, and status LEDs; the simplest possible working demonstration of Section 4's CC/CV cycle.
2. **Dual-module parallel charging setup (like this project)** — two TP4056 modules wired to one parallel pack; measure each module's individual charge current with a multimeter to see how evenly (or unevenly) they actually split the load in practice.
3. **Charge-status LED/indicator project** — read CHRG/STDBY with an MCU (Section 6) and drive an external RGB LED or small OLED display that shows the current charge phase in a more visible/custom way than the tiny onboard LEDs.
4. **USB-C power bank charger board** — combine a TP4056, a boost converter, and a USB-C breakout to build a simple, functional rechargeable power bank.
5. **Charge-current-limiting experiment with different PROG resistors** — swap several Rprog values and measure the resulting charge current with a multimeter/ammeter to build intuition for the `Ibat ≈ 1200V / Rprog` relationship.
6. **CC/CV curve logging project (bonus)** — log battery voltage and current throughout a full charge cycle using an MCU plus a current sensor (e.g., an INA219 breakout), then plot the classic CC-then-CV curve described in Section 4.

**Summary — TP4056 Li-ion Charging Module:** Best used for charging a single Li-ion cell, or a same-voltage parallel pack (exactly like this project's 3P pack), at modest currents — typically under roughly 1–1.5A per module — where simplicity and low cost matter more than charge speed. Best suited for hobbyists building small 1S (or parallel-only) battery-powered projects; not appropriate for series multi-cell (2S/3S+) packs, which need a genuinely different charger architecture (Section 9). Before choosing it, confirm whether your specific board includes the DW01A/FS8205A protection pair or is charge-only, and whether paralleling multiple modules is actually necessary for your current budget versus simply selecting a single module rated for the full required current.


---

## Generic Adjustable DC-DC Boost (Step-Up) Converter Module (MT3608-Class)

### 1️⃣ Overview

A boost converter (also called a step-up converter) is a small circuit that takes a lower DC voltage in and produces a higher DC voltage out. In plain terms: you feed it, say, 3.7V from a Li-ion battery, and it hands you back a steady 5V, 6V, 9V, or whatever you've dialed in — at the cost of drawing more current on the input side than it delivers on the output side (there is no free energy here; more on that trade-off in Section 8). On the generic hobby breakout boards this document covers — the ubiquitous small green or blue PCBs sold on Amazon/AliExpress with an inductor, a Schottky diode, a small IC, a few capacitors, and a tiny trimmer potentiometer — the output voltage is *adjustable*, set once with a screwdriver and (ideally) left alone.

**Typical use cases:** powering a 5V logic rail from a single Li-ion cell (3.7V nominal), stepping a 3.7-7.4V battery up to 9V or 12V for accessories, building USB power banks, driving small LED strips or laser diodes that need more voltage than a battery provides, and — as in this project — creating a dedicated higher-voltage rail for motors or servos that need more headroom than the raw battery can give.

**In this project specifically:** the I.R.O.N. robot runs from a 3.7V nominal Li-ion pack (three cells wired in parallel for capacity, not series — so the pack voltage stays at single-cell level, roughly 3.0V–4.2V across a discharge cycle). Two separate boost modules are used, both drawing from that same 3.7V pack:
- One trimmed to **5V**, feeding the logic/servo rail — ESP32-S3, microphone, amplifier, PCA9685 logic supply, and servo power.
- One trimmed to **6V**, feeding the motor rail — four BO (brushed, gearbox-output) drive motors through two H-bridge driver modules.

**History / origin.** The boost converter is one of the three fundamental non-isolated switch-mode power supply (SMPS) topologies, alongside the buck (step-down) converter and the buck-boost converter (which can do either). All three trace back to the same basic idea developed through the mid-20th century as power electronics matured: instead of wasting excess voltage as heat (the linear regulator approach), store energy in a magnetic field for a fraction of a microsecond and release it into a different voltage domain. Switch-mode conversion became practical once cheap, fast switching transistors and diodes were available, and it took off through the 1970s-90s in everything from PC power supplies to camera flash circuits (camera flashes are one of the oldest mass-market boost-converter applications — stepping a couple of AA batteries up to hundreds of volts to charge a flash capacitor).

The **MT3608** is a specific, extremely common integrated boost controller IC that many of these generic breakout boards are built around (other similar cheap boost ICs exist, but the MT3608 is by far the most frequently seen on hobbyist modules). It's a small 6-pin SOT23 chip that handles the switching transistor, oscillator, error amplifier, and feedback comparison internally, needing only an external inductor, diode, a couple of capacitors, and a feedback resistor divider (the trimmer pot) to form a complete adjustable boost supply. Because the IC itself costs pennies in bulk and the surrounding parts are equally cheap, fully-assembled "MT3608 boost module" boards became a $1-2 commodity item — which is exactly why they're everywhere in hobbyist projects that need to turn "one Li-ion cell's worth of voltage" into "something a 5V logic chip, a 6-12V motor, or a 9V effects pedal actually wants." Buying a finished, pre-soldered module is almost always cheaper and faster than sourcing the individual parts and hand-winding/hand-placing an inductor, which is why these unbranded boards displaced most DIY discrete boost circuits in hobby electronics.

---

### 2️⃣ Key Specifications

| Specification | Typical Value (MT3608-class module) | Notes |
|---|---|---|
| Input voltage range | ~2V – 24V DC | Practical hobby range is usually 2-5 cells of Li-ion (2V-24V per datasheet, but efficiency and regulation get poor near the extremes) |
| Output voltage range | ~5V – 28V DC, continuously adjustable | Set via the onboard trimmer potentiometer; some boards top out lower (~24V) depending on layout/inductor |
| Max output current | Commonly advertised as "up to 2A" | **This figure is only true at low boost ratios.** See explanation below. |
| Switching frequency | ~1.2 MHz (fixed) | Set by the IC's internal oscillator; not user-adjustable on these modules |
| Efficiency | ~80-93% typical at moderate load | Drops at very light loads, very heavy loads, and at extreme boost ratios |
| Communication interface | **None** | This is a pure analog/power component — no I2C, SPI, UART, or any digital signal in or out. It has no way to report its own state. |

**Why output current capability drops as the boost ratio increases:** the IC has a fixed internal current limit on its switching transistor (and on the inductor current it can push through that switch each cycle — commonly around 4A peak for the MT3608). The *input* current is what that switch is actually limiting, not the output current directly. Because input current and output current are related by roughly `Iin ≈ Iout × (Vout/Vin) ÷ efficiency`, a bigger boost ratio (Vout/Vin) means each amp of output current demands proportionally more input (switch) current. So as you dial the trimmer up to a higher output voltage relative to the same input, you hit the IC's fixed switch-current ceiling at a *lower* output current. A module confidently rated "2A" at a 5V-in/9V-out setting (roughly 2x ratio) might only deliver a few hundred milliamps if you push it to 3.7V-in/24V-out (roughly 6.5x ratio) before it can no longer maintain regulation or starts overheating. **The current rating printed on the sticker is not a flat number across the whole adjustable range** — it's a best-case figure at a modest boost ratio.

**Standout feature:** the onboard trimmer potentiometer. It forms part of a resistive feedback divider between the output and the IC's feedback (FB) pin. Turning it changes the divider ratio, which changes what output voltage the IC's internal reference "thinks" corresponds to its target — letting you dial in essentially any output voltage in range with a small screwdriver, with no code and no extra parts. This single passive component is what turns a fixed-function chip into a general-purpose, field-adjustable supply, and it's the reason these boards are sold as one generic "adjustable boost module" SKU instead of a dozen fixed-voltage variants.

---

### 3️⃣ Pinout

| Terminal | Function | Electrical Notes |
|---|---|---|
| **IN+** (VIN / +) | Input power, positive | Connects to the raw battery positive (e.g., ~3.0-4.2V from the Li-ion pack). Carries the *input-side* current, which is higher than the output current (see Section 8). |
| **IN-** (GND, input side) | Input power, negative/return | Connects to battery negative. On these modules, input and output grounds are **the same net** — there is no isolation barrier (see Section 4 & 7). |
| **OUT+** (VOUT / +) | Regulated boosted output, positive | Delivers the trimmed output voltage (e.g., 5V or 6V in this project) to the downstream rail. Carries the *output-side* current — the number your load actually draws. |
| **OUT-** (GND, output side) | Regulated output, negative/return | Electrically the same node as IN- internally; both are just "ground" on this board. |
| Trimmer potentiometer | On-board adjustment (not a wired external pin) | A small multi-turn or single-turn pot mounted directly on the PCB, forming part of the feedback voltage divider. Adjusted with a small screwdriver; not connected to any external wire. Setting it changes the DC output voltage the IC regulates to. It carries only tiny feedback-sensing current (microamps), never load current. |

Some boards additionally break out a small **EN** (enable) pad or a **feedback test point**, but on the vast majority of the generic $1-2 modules, the four terminals above (IN+, IN-, OUT+, OUT-) plus the trimmer pot are the entirety of the interface.

---

### 4️⃣ How It Works

Think of the inductor in a boost converter like a bucket of water on the end of a rope that you're swinging faster and faster: while you're actively swinging it (energy going in), it just spins with you. But the moment you let the rope play out suddenly, all the momentum you built up doesn't just vanish — it flings the bucket (and the water in it) upward, higher than your hand ever was. An inductor does the same trick with electrical current instead of momentum: it "resists" a sudden change in current the same way a swinging bucket resists a sudden change in direction, and that resistance is what lets you get a voltage *higher* than the one you started with.

Step by step, one switching cycle (repeating on the order of a million times per second):

1. **Switch closes.** The IC's internal transistor connects the inductor to ground for a brief moment. Current from the battery flows through the inductor, ramping up, and the inductor stores that energy in its magnetic field. During this instant, the output capacitor is briefly disconnected from this charging path — it's supplying the load current on its own reserve.
2. **Switch opens.** The IC's transistor turns off. The inductor, true to its nature, refuses to let its current stop abruptly — it keeps pushing that current forward, and because the only path left is through the Schottky diode into the output capacitor, it drives current into a node it charges up to a voltage *higher* than the input. This is the "fling the bucket upward" moment: the energy stored in the magnetic field gets dumped into the output at a higher potential than where it came from.
3. **Repeat, thousands of times per second**, with the output capacitor smoothing these pulses into a fairly steady DC output voltage.
4. **Feedback keeps it steady.** The trimmer potentiometer, wired as part of a resistive divider from OUT+ down through the pot and a fixed resistor to ground, taps off a small fraction of the output voltage and feeds it to the IC's feedback (FB) pin. The IC compares that fed-back voltage against an internal fixed reference (a fraction of a volt) and adjusts how long the switch stays closed each cycle (the **duty cycle**) to keep that feedback voltage exactly matching its internal reference. Turn the trimmer one way, and a *smaller* fraction of Vout satisfies the reference at the FB pin — which means Vout itself has to rise higher before the divider produces that same fraction, so the IC pushes the output voltage up. Turn it the other way, and Vout comes down. This is the entire mechanism behind "adjustable" — you're not touching the switching behavior directly, you're changing what output voltage the feedback loop considers "correct."
5. **The duty cycle relationship.** For an ideal boost converter, the relationship between duty cycle (D, the fraction of each cycle the switch spends closed, from 0 to just under 1) and the voltages is approximately:

   **Vout ≈ Vin / (1 − D)**

   You don't need to derive this to use these modules, but it's worth having the intuition: as D approaches 1 (switch closed almost the whole time), the theoretical output voltage climbs sharply — which is also why these converters can't be pushed to arbitrarily extreme boost ratios in practice; real inductors, diodes, and switches have losses that make very-high-D operation inefficient and eventually make the whole thing stop regulating properly.

---

### 5️⃣ Wiring with Microcontrollers

This is a pure power component with no data pins, so there's nothing to wire to a microcontroller's GPIO, I2C bus, or SPI bus for the converter's own operation. Wiring it "correctly" is entirely about the power tree: battery in, regulated rail out, one shared ground reference.

**(a) Power tree wiring — battery to boost module to load rail**

| From | To | Notes |
|---|---|---|
| Battery pack (+) | Boost module IN+ | Add an inline fuse and/or the pack's BMS/protection circuit ahead of this, as appropriate for your pack |
| Battery pack (−) | Boost module IN− | This is also the master ground reference point for the whole system |
| Boost module OUT+ | Downstream rail's V+ rail (e.g., ESP32-S3 5V pin, or motor driver VMOTOR pin) | Verify the trimmed voltage with a multimeter, **under no load**, before connecting anything (see Section 7) |
| Boost module OUT− | Downstream rail's GND, tied back to the common ground point | In this project: the 5V module's OUT− and the 6V module's OUT− both ultimately return to the same battery negative — see the star-grounding discussion in Section 8 |
| Downstream load's GND (e.g., ESP32-S3 GND, H-bridge GND) | Common ground point | Route as directly as practical rather than daisy-chaining ground through unrelated boards |

**(b) Optional: monitoring the boosted output rail with a microcontroller ADC**

A boost module has no digital telemetry (Section 2), but you can tap its output with a simple resistor voltage divider and read that with any microcontroller's analog-to-digital converter (ADC) — exactly the same pattern used for battery-voltage monitoring elsewhere in this project, just pointed at the *regulated* rail instead of the raw battery. This is genuinely useful here: it lets firmware confirm the 5V or 6V rail hasn't sagged under load (for example, during a motor stall event on the 6V rail), rather than assuming the boost module is always holding its trimmed voltage.

Divider used in the examples below: **R1 = 20kΩ** (from the rail down to the ADC pin) and **R2 = 10kΩ** (from the ADC pin down to ground), giving a divide ratio of R2/(R1+R2) = 1/3. A 6V rail becomes 2.0V at the ADC pin; a 5V rail becomes 1.67V — safely inside every board's ADC input range below, with headroom to spare even if the rail overshoots.

*Arduino Uno / Nano:*

| Boost module OUT+ (via R1=20kΩ) | Arduino pin | Notes |
|---|---|---|
| Divider midpoint (between R1 and R2) | A0 | Vadc = Vrail ÷ 3; Uno/Nano ADC reference is 5V, max safe Vrail with this divider ≈ 15V |
| R2 (10kΩ) other end | GND | Shared with Arduino GND and the rest of the system ground |
| — | — | Optional: 100nF ceramic capacitor from A0 to GND to filter switching noise coupled onto the rail |

*ESP32 (Arduino core or MicroPython):*

| Boost module OUT+ (via R1=20kΩ) | ESP32 pin | Notes |
|---|---|---|
| Divider midpoint | GPIO34 (an ADC1 channel) | Use an **ADC1** pin (GPIO32-39), not ADC2 — ADC2 pins are unavailable while Wi-Fi is active |
| R2 (10kΩ) other end | GND | Shared system ground |
| — | — | Optional: 100nF filter capacitor from GPIO34 to GND |

*Raspberry Pi Pico (Arduino-Pico core or MicroPython):*

| Boost module OUT+ (via R1=20kΩ) | Pico pin | Notes |
|---|---|---|
| Divider midpoint | GPIO26 / ADC0 (labeled "A0" in Arduino-Pico core) | 3.3V-referenced, 12-bit-capable ADC |
| R2 (10kΩ) other end | GND | Shared system ground |
| — | — | Optional: 100nF filter capacitor from GPIO26 to GND |

---

### 6️⃣ Example Code

All five sketches below implement the same optional output-voltage-monitoring circuit from Section 5: read the divided voltage, scale it back up to the real rail voltage, and print a warning if the rail has sagged below 90% of its nominal trimmed value. Set `NOMINAL_RAIL_VOLTAGE` to `5.0` for the logic/servo rail or `6.0` for the motor rail depending on which module you're probing.

**Arduino Uno / Nano (C++, Arduino IDE)**

```cpp
/*
 * Purpose: Monitor a boost-converter output rail (5V or 6V in this project)
 *          through a resistor divider + the Uno/Nano's built-in ADC, and
 *          print a warning if the rail sags below 90% of its trimmed
 *          nominal voltage -- e.g. during a motor stall event pulling the
 *          6V rail down.
 *
 * Wiring / divider assumed:
 *   Boost OUT+ --[R1 20k]--+--[R2 10k]-- GND
 *                           |
 *                          A0
 *   Divider ratio = R2/(R1+R2) = 1/3  ->  Vadc = Vrail / 3
 *
 * Required library: none (uses built-in analogRead()).
 */

const float NOMINAL_RAIL_VOLTAGE = 6.0;    // set to 5.0 or 6.0 depending on which rail is probed
const float DIVIDER_RATIO         = 1.0 / 3.0;  // R2 / (R1 + R2)
const float ADC_REF_VOLTAGE       = 5.0;   // Uno/Nano default analog reference (board's own 5V)
const int   ADC_RESOLUTION        = 1024;  // 10-bit ADC -> 0..1023
const int   SENSE_PIN             = A0;
const float WARNING_THRESHOLD     = 0.90;  // warn below 90% of nominal

void setup() {
  Serial.begin(9600);
}

void loop() {
  int rawAdc = analogRead(SENSE_PIN);                                   // 0-1023 raw ADC count
  float vAtPin = (rawAdc / (float)ADC_RESOLUTION) * ADC_REF_VOLTAGE;    // voltage actually present at A0
  float vRail = vAtPin / DIVIDER_RATIO;                                 // scale back up to true rail voltage

  Serial.print("Rail voltage: ");
  Serial.print(vRail, 2);
  Serial.println(" V");

  if (vRail < NOMINAL_RAIL_VOLTAGE * WARNING_THRESHOLD) {
    Serial.println("WARNING: rail sagged below 90% of nominal set point!");
  }

  delay(500);   // sample twice a second; tighten this if you need to catch fast stall transients
}
```

**ESP32-S3 (C++, Arduino core)**

```cpp
/*
 * Purpose: Monitor a boost-converter output rail on an ESP32(-S3) using its
 *          calibrated millivolt ADC reading, and warn if the rail sags below
 *          90% of its trimmed nominal voltage.
 *
 * Wiring / divider assumed:
 *   Boost OUT+ --[R1 20k]--+--[R2 10k]-- GND
 *                           |
 *                        GPIO34 (must be an ADC1 pin: GPIO32-39)
 *   Divider ratio = R2/(R1+R2) = 1/3  ->  Vadc = Vrail / 3
 *
 * Required library: none beyond the standard ESP32 Arduino core (board
 * package "esp32" by Espressif, installed via Arduino IDE Boards Manager).
 * Uses analogReadMilliVolts(), which applies the chip's built-in ADC
 * calibration for a more accurate reading than a raw analogRead().
 */

const float NOMINAL_RAIL_VOLTAGE = 6.0;          // set to 5.0 or 6.0 depending on which rail is probed
const float DIVIDER_RATIO         = 1.0 / 3.0;   // R2 / (R1 + R2)
const int   SENSE_PIN             = 34;          // ADC1 channel, safe to use alongside Wi-Fi
const float WARNING_THRESHOLD     = 0.90;        // warn below 90% of nominal

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);   // use full 12-bit range (0-4095) for finer resolution
}

void loop() {
  int mv = analogReadMilliVolts(SENSE_PIN);   // calibrated millivolts actually seen at GPIO34
  float vAtPin = mv / 1000.0;                 // convert to volts
  float vRail = vAtPin / DIVIDER_RATIO;       // scale back up to true rail voltage

  Serial.printf("Rail voltage: %.2f V\n", vRail);

  if (vRail < NOMINAL_RAIL_VOLTAGE * WARNING_THRESHOLD) {
    Serial.println("WARNING: rail sagged below 90% of nominal set point!");
  }

  delay(500);
}
```

**ESP32-S3 (MicroPython)**

```python
"""
Purpose: Monitor a boost-converter output rail on an ESP32(-S3) running
         MicroPython, and warn if the rail sags below 90% of its trimmed
         nominal voltage.

Wiring / divider assumed:
  Boost OUT+ --[R1 20k]--+--[R2 10k]-- GND
                          |
                       GPIO34 (an ADC1-capable pin)
  Divider ratio = R2/(R1+R2) = 1/3  ->  Vadc = Vrail / 3

Required library: none beyond the built-in `machine` module that ships
with standard MicroPython firmware for ESP32.
"""
from machine import ADC, Pin
import time

NOMINAL_RAIL_VOLTAGE = 6.0        # set to 5.0 or 6.0 depending on which rail is probed
DIVIDER_RATIO = 1 / 3             # R2 / (R1 + R2)
WARNING_THRESHOLD = 0.90          # warn below 90% of nominal

adc = ADC(Pin(34))
adc.atten(ADC.ATTN_11DB)          # allow the full 0-3.3V input range
adc.width(ADC.WIDTH_12BIT)        # 12-bit resolution -> raw reading 0..4095

while True:
    raw = adc.read()                          # 0-4095 raw ADC count
    v_at_pin = (raw / 4095) * 3.3             # voltage actually seen at GPIO34
    v_rail = v_at_pin / DIVIDER_RATIO         # scale back up to true rail voltage

    print("Rail voltage: {:.2f} V".format(v_rail))

    if v_rail < NOMINAL_RAIL_VOLTAGE * WARNING_THRESHOLD:
        print("WARNING: rail sagged below 90% of nominal set point!")

    time.sleep(0.5)
```

**Raspberry Pi Pico (C++, Arduino-Pico core)**

```cpp
/*
 * Purpose: Monitor a boost-converter output rail on a Raspberry Pi Pico
 *          using the Arduino-Pico core, and warn if the rail sags below
 *          90% of its trimmed nominal voltage.
 *
 * Wiring / divider assumed:
 *   Boost OUT+ --[R1 20k]--+--[R2 10k]-- GND
 *                           |
 *                       GPIO26 / "A0"
 *   Divider ratio = R2/(R1+R2) = 1/3  ->  Vadc = Vrail / 3
 *
 * Required library: none beyond the "Raspberry Pi Pico/RP2040" board
 * package by Earle Philhower (installed via Arduino IDE Boards Manager).
 */

const float NOMINAL_RAIL_VOLTAGE = 6.0;         // set to 5.0 or 6.0 depending on which rail is probed
const float DIVIDER_RATIO         = 1.0 / 3.0;  // R2 / (R1 + R2)
const int   SENSE_PIN             = A0;         // GPIO26
const float ADC_REF_VOLTAGE       = 3.3;        // Pico ADC reference
const float WARNING_THRESHOLD     = 0.90;       // warn below 90% of nominal

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);   // use the RP2040 ADC's full 12-bit range (0-4095)
}

void loop() {
  int rawAdc = analogRead(SENSE_PIN);                              // 0-4095 raw ADC count
  float vAtPin = (rawAdc / 4095.0) * ADC_REF_VOLTAGE;               // voltage actually seen at GPIO26
  float vRail = vAtPin / DIVIDER_RATIO;                             // scale back up to true rail voltage

  Serial.print("Rail voltage: ");
  Serial.print(vRail, 2);
  Serial.println(" V");

  if (vRail < NOMINAL_RAIL_VOLTAGE * WARNING_THRESHOLD) {
    Serial.println("WARNING: rail sagged below 90% of nominal set point!");
  }

  delay(500);
}
```

**Raspberry Pi Pico (MicroPython)**

```python
"""
Purpose: Monitor a boost-converter output rail on a Raspberry Pi Pico
         running MicroPython, and warn if the rail sags below 90% of its
         trimmed nominal voltage.

Wiring / divider assumed:
  Boost OUT+ --[R1 20k]--+--[R2 10k]-- GND
                          |
                       GPIO26 / ADC0
  Divider ratio = R2/(R1+R2) = 1/3  ->  Vadc = Vrail / 3

Required library: none beyond the built-in `machine` module that ships
with the official Raspberry Pi Pico MicroPython firmware.
"""
from machine import ADC, Pin
import time

NOMINAL_RAIL_VOLTAGE = 6.0        # set to 5.0 or 6.0 depending on which rail is probed
DIVIDER_RATIO = 1 / 3             # R2 / (R1 + R2)
WARNING_THRESHOLD = 0.90          # warn below 90% of nominal

adc = ADC(Pin(26))                # ADC0

while True:
    raw = adc.read_u16()                      # 0-65535 raw ADC count on the Pico
    v_at_pin = (raw / 65535) * 3.3            # voltage actually seen at GPIO26
    v_rail = v_at_pin / DIVIDER_RATIO         # scale back up to true rail voltage

    print("Rail voltage: {:.2f} V".format(v_rail))

    if v_rail < NOMINAL_RAIL_VOLTAGE * WARNING_THRESHOLD:
        print("WARNING: rail sagged below 90% of nominal set point!")

    time.sleep(0.5)
```

---

### 7️⃣ Notes & Practical Tips

**Do:**
- Always verify and adjust the output voltage with a multimeter **before** connecting any load, and specifically **with no load attached** — the no-load voltage is what the trimmer pot is actually setting; loaded voltage will sag slightly and is not what you should be tuning against.
- Re-check the output voltage after the module has been handled, shipped, or bumped — the trimmer is a mechanical part and can shift.
- Add a bulk/decoupling capacitor at the output (and ideally locally at noisy loads like motor drivers) — a few hundred µF electrolytic plus a small ceramic — to absorb fast current transients rather than forcing the boost module's feedback loop to react to them.
- Size the module's current rating with margin, and remember that margin needs to account for the boost ratio you're actually running at (see Section 2 and Section 8), not just the sticker's headline "2A."
- Let the module have airflow/heatsinking if you're running it near its current limit — the IC and diode both get warm under sustained load.

**Don't:**
- Don't exceed the module's realistic max current for your specific boost ratio. Past that point it will either overheat, or simply fail to maintain regulation (output voltage sags under load even though the trimmer says it should be higher).
- Don't assume the input and output are electrically isolated. They are not — see below.
- Don't treat the trimmer setting as permanent and forget about it. It can drift or get bumped, silently changing your output voltage with no warning (see Section 8 — this is exactly why the optional ADC monitoring in Sections 5-6 is worth adding).

**Common beginner mistakes:**
1. **Assuming the max current rating is flat across the adjustable range.** It isn't — it's highest at low boost ratios (output only modestly higher than input) and drops sharply as you dial the output voltage further above the input voltage.
2. **Forgetting these modules are non-isolated.** Input ground and output ground are the same electrical node. This is usually fine and even desirable for a single-battery system (it's what lets you use one shared ground reference at all — see Section 8), but it means you cannot use one of these boards where you actually need galvanic isolation between two power domains.
3. **Not noticing trimmer drift.** Because there's no digital readback, a pot that's crept out of adjustment (from vibration, an accidental screwdriver touch, thermal cycling) gives zero warning — the rail is simply wrong until someone checks it with a meter or, better, until firmware monitoring (Section 6) flags the sag.

**Warnings:** never assume "it's a 3.7V battery, the output can't be dangerous" — a boost module set to 24-28V can absolutely damage 3.3V/5V logic if miswired or if the trimmer has drifted upward. And because there's no soft-start on most of these boards, expect a brief inrush current spike at power-on as the output capacitor charges — this is normal, but is worth knowing about if you're also fusing the input.

---

### 8️⃣ Flaws, Limitations, and What's Missing

| Flaw / Limitation | Why It Matters |
|---|---|
| No output disconnect / no soft-start | At power-on, the output capacitor charges through an inrush current spike. There's also no way to fully "disable" the output — the inductor-diode path forms a direct (if lossy) connection from input to output even when the IC isn't actively switching, so you can't treat the EN function (where present) as a clean disconnect the way you could with, say, a linear regulator's shutdown pin. |
| No thermal shutdown on the cheapest boards | Some boards will simply keep drawing current and heating up until something fails, rather than gracefully cutting back. |
| Trimmer pot is a mechanical analog component | It can drift over time (vibration, thermal cycling) or get bumped during assembly/handling, silently changing the output voltage with zero indication unless someone checks it. |
| No digital voltage readback / telemetry | The module cannot tell you its own output voltage, temperature, or load current. Any monitoring has to be bolted on externally (Section 5-6). |
| Output current capability drops sharply as boost ratio increases | Concretely: the IC's internal switch current limit caps *input*-side current, and `Iin ≈ Iout × (Vout/Vin) ÷ efficiency`. A bigger ratio means each output amp costs more input amps, so the same switch-current ceiling is reached at a lower output current. A "2A" module at a 2x ratio might only manage a few hundred mA at a 6x+ ratio. |

**This project's specific open design considerations:**

**1. Shared ground domain and rail interaction under load.** Both boost modules return to the *same* battery negative terminal — there is no literal second, isolated return path here, nor could there easily be one without adding a fully isolated DC-DC converter (transformer + optocoupler feedback), which is unnecessary complexity for this build. So when project documentation says the two rails should "not share a return path," that's a bit imprecise as literally written — with a single shared battery, they inherently do share a return path at some point. What's actually achievable and actually matters is **star grounding**: routing each rail's return wire independently from its load back to one central ground point (at or very near the battery negative / a ground bus), rather than daisy-chaining one board's ground off another's. Combined with **bulk and decoupling capacitors at each boost module's output** (and locally at the noisiest loads — the H-bridges on the motor rail, the PCA9685 on the logic rail), this keeps a fast current spike from the motor rail (e.g., a stall event pulling a sudden surge through the H-bridges) from creating a voltage drop along shared wiring that shows up as a glitch or sag on the logic rail's ground reference. The capacitors supply the instantaneous transient locally instead of forcing it through a long, shared, resistive/inductive wire path back to the battery. This is a genuinely open item worth revisiting once the physical wiring harness is finalized — check where the two rails' returns physically meet, and confirm decoupling capacitance is present right at each boost module's OUT- /load ground.

**2. Input-side current amplification.** Every watt delivered on the output side has to come from more amps on the input side, because input voltage is lower than output voltage. Specifically:

`I_input ≈ I_output × (V_out / V_in) ÷ efficiency`

Worked example for this project's motor rail: if the four BO motors draw a combined 2A at the 6V output under load, and the pack is sitting at a nominal 3.7V with the boost module running at roughly 85% efficiency:

`I_input ≈ 2A × (6V / 3.7V) ÷ 0.85 ≈ 2A × 1.62 ÷ 0.85 ≈ 3.8A`

That's very close to *double* the output-side current — drawn straight from the battery. Doing the same calculation for the 5V logic/servo rail (say it draws 1A under load):

`I_input ≈ 1A × (5V / 3.7V) ÷ 0.85 ≈ 1A × 1.35 ÷ 0.85 ≈ 1.6A`

Combined, worst-case simultaneous draw from the battery could be on the order of **5.4A**, even though the two rails only deliver 3A combined to their loads. This matters enormously for **sizing the battery pack's continuous discharge current rating**, the input fuse (if any), and the wiring gauge between the battery and the boost modules. A common mistake is to size all of that based on the motor's rated *output-side* current draw and forget that the boost stage roughly doubles what the battery actually has to supply for the 6V rail. With three cells in parallel, the pack's aggregate discharge rating needs headroom above this combined input-side figure, not just above the combined output-side figure.

**When NOT to use this kind of module:**
- Precision or reference-grade applications (e.g., an analog reference voltage for a sensitive ADC) — the output has ripple, load-dependent regulation accuracy, and no calibration, none of which suit a precision reference.
- High-current motor rails beyond the module's realistic (boost-ratio-adjusted) current rating — pick a module explicitly rated with margin at your actual boost ratio, or use a purpose-built motor-rail boost/buck-boost regulator.
- Any application genuinely requiring galvanic isolation between input and output power domains — these modules are non-isolated by design.

---

### 9️⃣ Comparison

| Aspect | Generic Adjustable Boost Module (MT3608-class) | Fixed-Output Boost Module (e.g., dedicated 5V USB boost board) | Linear Regulator (step-down only) |
|---|---|---|---|
| Can it step voltage up? | Yes | Yes | **No — physically incapable of this** (see below) |
| Voltage adjustability | Fully adjustable via trimmer pot | Fixed at the factory (e.g., always 5V), no adjustment | Fixed or adjustable, but only ever *below* input voltage |
| Efficiency | Good (80-93% typical) but drops at extreme ratios/light load | Often similarly good, sometimes tuned/optimized for its one fixed voltage | Poor at large Vin-Vout gaps — wastes the difference as heat |
| Protections | Usually minimal — no soft-start, sometimes no thermal shutdown | Varies; dedicated single-purpose boards (e.g., USB power boards) sometimes add current limiting or better protections since the design is narrower in scope | Often has thermal shutdown and current limiting built into the IC |
| Flexibility | High — one board, many possible output voltages | Low — one board, one voltage, by design | Flexible for step-down, but irrelevant here since it can't step up at all |
| Complexity/cost | Very low cost, minimal parts | Similarly low cost | Very low cost, extremely simple |
| Best for | Prototyping, projects needing a specific non-standard voltage, or projects (like this one) needing more than one custom rail | Projects that just need "a reliable 5V from a battery" and never need to change that | Any step-*down* regulation task; never applicable for step-up |

**Why a linear regulator can't do this job at all:** a linear regulator (e.g., a 7805, an LDO like the AMS1117) works by acting as a variable resistor between Vin and Vout, burning off the *difference* between input and output voltage as heat to hold Vout steady. That mechanism can only ever subtract voltage — it has no way to add energy to push Vout above Vin. Feed a linear regulator 3.7V and ask it for 5V, and it simply cannot regulate; its output will just sag down toward roughly the input voltage (minus its own small quiescent drop), never reaching 5V. Any step-up task fundamentally requires an energy-storage-and-release mechanism like the inductor in a boost converter — there's no linear-regulator equivalent for going up in voltage.

**Recommendation:** for this project's two custom, project-specific rails (5V and 6V, both nonstandard combinations relative to off-the-shelf fixed boards), the generic adjustable module is the right and arguably only practical off-the-shelf choice. If a future revision only ever needed a plain 5V USB-style rail with no tuning required, a fixed-output boost board would trade away flexibility for slightly simpler bring-up (no trimmer to accidentally bump). Linear regulators remain the right tool only for stepping a rail *down*, never for this project's up-conversion needs.

---

### 🔟 Demo Project Ideas

1. **Single-cell-to-5V USB power bank.** Combine one Li-ion cell (with proper protection circuitry), a boost module trimmed to 5.1V, and a USB output. Practice the no-load voltage-check-before-connecting-a-load habit from Section 7 on real hardware with a phone as the test load.
2. **Adjustable bench power supply.** Wire a boost module's output to binding posts, keep a multimeter permanently on the output, and use it as a variable-voltage supply for testing other modules. A great hands-on way to feel how the trimmer, load current, and output voltage interact — and to watch the voltage sag once you push past the module's realistic current limit at your chosen ratio.
3. **Solar-panel-to-boost experiment.** Feed a small solar panel's low, variable output into a boost module and observe how the achievable output voltage/current changes with light level. (Treat this strictly as a boosting/voltage-behavior experiment, not a battery charging circuit — a raw boost module is not a substitute for a proper solar charge controller if you actually intend to charge a battery from it.)
4. **Dual-rail power tree, just like this project.** Build two boost modules off one shared battery — one trimmed to 5V, one to 6V — and deliberately practice star grounding and output decoupling capacitors from Section 8. Use the ADC-monitoring code from Section 6 on both rails and watch what happens to each rail's reading when you deliberately stall a small motor on the 6V side.
5. **LED strip voltage-boost driver.** Use a boost module to step a low-voltage battery (e.g., 2xAA, ~3V) up to 12V to drive a short run of a 12V LED strip, learning firsthand how current availability shrinks at that larger boost ratio compared to a gentler 3.7V-to-5V conversion.
6. **Extreme-ratio "dying battery" demo.** Take a nearly-dead single AA cell (well below its ADC-monitoring warning threshold!) and use a boost module to still light an LED or run a small logic circuit, as a vivid illustration of just how much current amplification (and how much stress on the input side) an aggressive boost ratio really demands.

**Summary:** a generic adjustable boost module is the right tool whenever a project has a single low-voltage source (most often one Li-ion cell) and needs one or more higher, custom voltages that don't match any off-the-shelf fixed-output board. It's ideal for hobbyists and students who want a cheap, quick, no-code way to generate a specific voltage rail, and it's exactly what this project uses to get both its 5V logic/servo rail and 6V motor rail out of a single 3.7V pack. Before choosing one, be honest about the *actual* current you need at your *actual* boost ratio (not the sticker's best-case number), plan for the fact that the battery-side current draw will be noticeably higher than the load-side current draw, and budget for basic good practice — no-load voltage verification, output decoupling capacitance, and (for anything with multiple rails sharing one battery, as here) a deliberate star-ground layout rather than assuming "non-isolated" and "don't worry about it" mean the same thing.


---

# I.R.O.N. Component Reference: The Two "Motors" of the Robot

I.R.O.N. (Interactive Road Obstacle Navigator) uses two fundamentally different kinds of motors, and beginners very often confuse them because both are "small motors that spin something." They are not interchangeable, and understanding *why* they're different is one of the most useful lessons in hobby robotics:

- The **micro servo motor** (an SG90-class hobby servo) is a **positional** actuator. Tell it an angle, and it goes there and holds. It powers the neck pan and neck tilt mechanisms — anywhere I.R.O.N. needs to point or hold something at a specific angle.
- The **BO/TT gear motor** is a **continuous-rotation** actuator. Tell it a direction and a speed, and it spins that way indefinitely — it has no idea what angle it's at. It powers all four drive wheels.

Servos know where they are (closed-loop position control) but can't spin forever. Gear motors can spin forever but have no idea where they are (open-loop, no feedback at all). Keep that contrast in mind as you read — it explains almost every design decision in this document.

---

## Micro Servo Motor (SG90-Class Hobby Servo)

### 1️⃣ Overview

A micro servo is a small, self-contained actuator that rotates a shaft (called the *output horn* or *spline*) to a commanded angle — typically somewhere within a 0°–180° range — and then holds that position under load. Unlike a plain DC motor, a servo is not "just a motor"; it's a small closed-loop control system in a box: a motor, a gear train, a position sensor, and a control chip, all wired to expose a single, simple interface to the outside world (power, ground, and one signal wire).

**What it does, simply:** you send it a pulse that says "go to 45 degrees," and a few tens of milliseconds later, the shaft is at 45 degrees and staying there, resisting anything that tries to push it away (up to its torque limit).

**Typical use cases:** camera pan/tilt mounts, robot arm joints, RC car steering, control surfaces on RC planes and boats (ailerons, rudders, throttle linkages), animatronics (eyes, jaws, ears), small hatch/door/flap mechanisms, and — in this project — the neck pan axis and neck tilt axis.

**History and origin:** The servo's ancestry is *radio-controlled model aircraft*. In the mid-20th century (1950s–1960s), as proportional RC systems replaced simple on/off ("bang-bang") radio control, modelers needed an actuator that could move a control surface to a *proportional* position matching a transmitter stick's position, not just snap between two states. Companies building RC gear (Futaba and JR among the most historically prominent in this space) developed the now-familiar package: a DC motor, reduction gears, a feedback potentiometer ganged to the output shaft, and a small analog control circuit, all driven by a train of PWM pulses from the receiver. This became the de facto RC servo standard, and the reason it "won" as an interface is simplicity and robustness: a single wire carrying a repeating pulse (roughly a 20 ms frame, with the *pulse width* — not amplitude, not frequency — encoding the commanded angle) is easy to generate with cheap analog or digital electronics, easy to daisy-chain conceptually across many channels, and tolerant of some noise and cable length. That same 3-wire/PWM interface, designed decades before microcontrollers were a hobbyist item, is exactly what Arduino, ESP32, and Raspberry Pi Pico projects still use today — one of the more remarkable examples of an interface outliving the technology generation it was designed for.

**"SG90" naming:** SG90 is a model name closely associated with **TowerPro**, a Taiwanese/Chinese manufacturer of small hobby servos that is widely credited (in the hobbyist community) with popularizing this exact micro-servo size and price point. However, "SG90" today functions more like a *de facto size/spec class* than a single trademarked product — the tiny blue-and-white-cased, 9-gram, plastic-gear servo sold under the "SG90" name is manufactured by numerous factories and rebranded by many resellers, with wide variation in build quality, gear material, and real-world torque/speed performance even though the nameplate spec sheet often looks identical. Treat "SG90" the way you'd treat "AA battery" — a widely recognized form factor and spec target rather than a guarantee of a single manufacturer's quality. If a project needs a guaranteed-quality version of this servo class, sourcing from a reputable distributor (Adafruit, SparkFun, Pololu) that stands behind a specific SKU is safer than a generic marketplace listing.

---

### 2️⃣ Key Specifications

| Spec | Typical Value (SG90-class) | Notes |
|---|---|---|
| Operating voltage | 4.8 V – 6.0 V | Most run acceptably at 5 V; the project's servo rail is a dedicated 5 V boost converter feeding both servos' V+ wires directly. |
| Idle current | ~5–10 mA | Holding position, no external load. |
| Running current | ~100–250 mA | While actively moving/under light load. |
| Stall current | ~500–750 mA (varies by clone/voltage) | Drawn when the servo is commanded to hold a position but something is physically preventing it from getting there. Sustained stall risks overheating and gear damage. |
| Stall torque | ~1.8 kg·cm @4.8 V, ~2.2–2.5 kg·cm @6 V (commonly published figures) | Real-world torque on cheap clones is often lower than the datasheet number. |
| Speed | ~0.1 s/60° @4.8 V, ~0.08 s/60° @6 V (commonly published figures) | |
| Rotation range | ~0°–180° (mechanically stopped) | Standard SG90-class servos are *positional*, not continuous-rotation. |
| Control interface | PWM pulse-width, ~50 Hz frame, ~500–2400 µs pulse (900–2100 µs safest baseline) | Pulse *width*, not frequency or amplitude, encodes the target angle. |
| Weight | ~9 g | |
| Gear material | Plastic (nylon/derlin composite), some premium variants use metal gears | Standout weakness — see Section 8. |
| Feedback | Internal potentiometer, closed-loop | **Standout feature**: unlike almost every other cheap hobby actuator, a servo knows its own position and self-corrects — this is true closed-loop control in a $2 part. |

---

### 3️⃣ Pinout

| Wire / Pin | Typical Color | Function | Electrical Notes |
|---|---|---|---|
| Signal | Orange or Yellow (some brands: white) | PWM control input | 3.3 V logic from an ESP32/Pico is generally recognized fine by most servos (they're tolerant of both 3.3 V and 5 V logic highs), but check your specific unit if behavior is unreliable. |
| VCC / V+ | Red | Power for the internal motor + control chip | This is the wire that draws the real current (hundreds of mA) — never take it from a microcontroller's onboard 3.3 V/5 V regulator for more than one small servo. |
| GND | Brown or Black | Ground / return path | Must be common with the microcontroller's ground even when servo power comes from a separate supply — this is the single most common cause of "servo doesn't respond" or jittery behavior. |

Color convention differs slightly by manufacturer lineage (Futaba-style connectors commonly use red/black/white; JR-style commonly use red/brown/orange), but SG90-class servos sold to hobbyists overwhelmingly follow **orange = signal, red = V+, brown/black = GND**. Always verify with a multimeter or datasheet if colors look unusual — reversing V+ and GND on a cheap servo can destroy it instantly.

---

### 4️⃣ How It Works

Think of a servo as a tiny, purpose-built version of a home thermostat — except instead of regulating temperature to a setpoint, it regulates *shaft angle* to a setpoint.

**Step by step:**

1. **You send a command.** Your microcontroller outputs a repeating pulse, roughly every 20 ms (50 Hz), where the *width* of each high pulse (typically 500–2400 µs) encodes a target angle. A ~1500 µs pulse conventionally means "go to the center" (~90°); shorter pulses mean rotate one way, longer pulses mean rotate the other way.
2. **The internal chip decodes the pulse.** A small control IC inside the servo case measures the incoming pulse width and converts it into a target-angle value.
3. **The potentiometer reports the actual angle.** A tiny potentiometer is mechanically coupled (geared) to the output shaft. As the shaft turns, the potentiometer's resistance/voltage changes proportionally — this is the servo's only sensor, and it's the entire reason a servo can "know" where it is.
4. **The chip computes an error and drives the motor.** The control chip compares "where you told me to go" (from the pulse) against "where the potentiometer says I actually am." If there's a difference (an *error*), it drives a small internal DC motor through an internal H-bridge, in whichever direction reduces that error.
5. **The gear train amplifies torque.** The internal DC motor spins fast but weak; a small plastic (or metal, on premium units) gear train reduces that speed and multiplies torque, turning the output shaft/horn.
6. **The loop repeats continuously.** This isn't a one-shot move — the servo is *constantly* re-checking the potentiometer against the target and correcting, many times per second. That's what "holding position" actually is: the servo is always making tiny corrective motions to fight disturbances (gravity, an external push, friction), the same way a thermostat cycles the furnace on and off to hold a temperature rather than heating once and stopping.
7. **When error reaches (near) zero, the motor stops actively driving** (though it may still be under slight holding torque if a load is trying to push the shaft away from the setpoint).

This is a genuine **closed-loop feedback system** — the same conceptual pattern used in cruise control, thermostats, and industrial servo drives, just implemented with a $0.30 potentiometer and a simple analog/digital control chip instead of a full digital controller.

---

### 5️⃣ Wiring with Microcontrollers

#### Standard direct-to-GPIO wiring (single servo, general case)

**Arduino Uno / Nano**

| Servo Wire | Connects To | Notes |
|---|---|---|
| Signal (orange) | Digital pin 9 (or any digital pin — the `Servo` library uses timer interrupts, not `analogWrite`) | Pick any pin; convention favors pins near the header labeled with PWM `~`, but it's not a hardware requirement for this library. |
| VCC (red) | 5V pin | Fine for **one** small servo powered briefly off USB/onboard regulator; do **not** power multiple servos this way. |
| GND (black/brown) | GND | Must share ground with the Arduino. |

**ESP32 Dev Board**

| Servo Wire | Connects To | Notes |
|---|---|---|
| Signal (orange) | Any GPIO capable of PWM output (e.g., GPIO18) | ESP32's PWM peripheral is called **LEDC**; libraries like `ESP32Servo` configure it for you. |
| VCC (red) | 5V / VIN pin (if the board exposes a real 5 V rail, not just 3.3 V) | Many small dev-board 5 V pins are just passed-through USB power through a small trace/fuse — fine for one SG90, not for several. |
| GND (black/brown) | GND | Shared ground is mandatory. |

**Raspberry Pi Pico**

| Servo Wire | Connects To | Notes |
|---|---|---|
| Signal (orange) | Any GPIO (e.g., GP15) — RP2040 PWM slices can be mapped to most GPIOs | |
| VCC (red) | VBUS (pin 40, 5 V) | VBUS is only present/regulated when the Pico is USB-powered or you've supplied 5 V to it externally; on battery-only setups via VSYS you need to confirm a real 5 V is available. |
| GND (black/brown) | GND | Shared ground is mandatory. |

**Power reality check (applies to all three platforms):** a single SG90-class servo can often get away with being powered from a microcontroller board's 5 V pin for quick tests, because idle/light-load current (tens of mA) is within what most onboard regulators or USB ports can supply. Add a second servo, or run either servo into any real load/stall, and current draw can spike into the hundreds of mA *per servo* — well beyond what a microcontroller's regulator or a computer's USB port is designed to sustain. This is precisely why I.R.O.N. still powers its two servos from a dedicated 5 V boost converter rather than the ESP32's own 5V/3.3V pins, even though the *signal* wires do connect straight to the ESP32-S3 (see below).

#### Project Spotlight — how I.R.O.N. actually drives its servos: direct GPIO hardware PWM, no driver IC

I.R.O.N. only has **two** servos (neck pan, neck tilt) — small enough a count that it doesn't need a separate PWM driver chip at all. Each servo's signal wire connects **directly to an ESP32-S3 GPIO** (GPIO8 for pan, GPIO9 for tilt), and the **ESP32Servo** library configures the chip's built-in **LEDC** PWM peripheral to generate a proper ~50 Hz, 500–2500 µs servo pulse on each pin in hardware — no PCA9685, no I2C bus, no external driver board in the loop at all. Power is still kept separate from signal, exactly as the general rule below recommends: both servos' V+ wires run to the shared 5 V boost converter rail (not the ESP32's own 5V pin), while only the signal and ground wires go to the ESP32-S3.

| Connection | From | To | Notes |
|---|---|---|---|
| Pan signal | ESP32-S3 GPIO8 | Neck pan servo signal wire | Hardware PWM via the ESP32's LEDC peripheral, configured by the `ESP32Servo` library — no timer bit-banging in software. |
| Tilt signal | ESP32-S3 GPIO9 | Neck tilt servo signal wire | Same LEDC-based hardware PWM, independent channel from pan. |
| Servo power rail | 5V boost converter output | Both servos' V+ wires | Sized for both servos' combined stall current, not just idle current — a dedicated rail, not the ESP32's onboard regulator. |
| Ground | Boost converter GND, ESP32-S3 GND | All tied together | Still mandatory even without a driver IC in the picture — the ESP32's GPIO signal only means anything relative to a shared ground. |

**Why direct GPIO PWM instead of a driver IC here:** a PWM driver chip like the PCA9685 earns its keep when a project needs *many* servos sharing just two control wires, or needs to free up every one of the microcontroller's own PWM-capable pins/timers for other work. With only two servos, neither pressure applies — the ESP32-S3 has LEDC channels to spare, and `ESP32Servo` handles the hardware-PWM setup with a couple of `attach()` calls. That makes a driver IC pure added complexity (an extra board, an I2C bus, two more failure points) for no real benefit. The general-purpose lesson still holds either way: whenever you have *several* servos, or a servo alongside other meaningful 5V loads, a PWM driver IC with its own dedicated power rail is the professional pattern — direct GPIO wiring, as I.R.O.N. uses today, is the right call specifically for a small, fixed number of servos (one or two) in a simple, low-current project.

---

### 6️⃣ Example Code

#### Arduino Uno / Nano — C++ (sweep + position control)

```cpp
// PURPOSE: Sweep an SG90-class servo back and forth, then hold a commanded angle.
// WIRING: Servo signal -> D9 | Servo V+ -> 5V (single small servo only!) | Servo GND -> GND
// LIBRARY: "Servo" — built into the standard Arduino AVR core, no install needed.
//          (Sketch > Include Library > Servo, if not already visible)

#include <Servo.h>

Servo neckServo;          // one Servo object per physical servo

void setup() {
  neckServo.attach(9);    // attach() starts generating pulses on this pin
}

void loop() {
  // Sweep 0 -> 180 degrees
  for (int pos = 0; pos <= 180; pos++) {
    neckServo.write(pos);   // command an angle; library handles pulse-width timing
    delay(15);               // give the servo time to physically get there
  }
  // Sweep 180 -> 0 degrees
  for (int pos = 180; pos >= 0; pos--) {
    neckServo.write(pos);
    delay(15);
  }
}
```

#### ESP32 — C++ (Arduino core, using the ESP32Servo library)

```cpp
// PURPOSE: Position-control an SG90-class servo on an ESP32 dev board.
// WIRING: Servo signal -> GPIO18 | Servo V+ -> external 5V (NOT the dev board's onboard 5V for
//         more than one servo) | Servo GND -> common GND with ESP32 and the 5V supply.
// LIBRARY: "ESP32Servo" by Kevin Harrington — install via Arduino IDE Library Manager
//          (Sketch > Include Library > Manage Libraries... > search "ESP32Servo").
//          Plain Arduino Servo.h does NOT work on ESP32; it relies on AVR-specific timers.

#include <ESP32Servo.h>

Servo neckServo;
const int SERVO_PIN = 18;

void setup() {
  ESP32PWM::allocateTimer(0);          // ESP32's LEDC peripheral needs a timer allocated
  neckServo.setPeriodHertz(50);        // standard 50 Hz servo frame
  neckServo.attach(SERVO_PIN, 500, 2400); // pin, min pulse (us), max pulse (us)
}

void loop() {
  neckServo.write(0);    // move to 0 degrees
  delay(1000);
  neckServo.write(90);   // move to center
  delay(1000);
  neckServo.write(180);  // move to 180 degrees
  delay(1000);
}
```

#### ESP32 — MicroPython (using machine.PWM directly)

```python
# PURPOSE: Position-control an SG90-class servo on ESP32 running MicroPython.
# WIRING: Servo signal -> GPIO18 | Servo V+ -> external 5V supply | Servo GND -> common GND.
# LIBRARY: No extra install needed -- "machine" is built into MicroPython's ESP32 firmware.
#          Flash a recent MicroPython build (e.g. from micropython.org) with esptool/Thonny first.

from machine import Pin, PWM
from time import sleep

servo = PWM(Pin(18))
servo.freq(50)  # 50 Hz frame, i.e. a 20,000 us (20 ms) period

def set_angle(angle):
    # Map 0-180 degrees onto a 500-2400 us pulse width, then onto a 16-bit duty value.
    pulse_us = 500 + (angle / 180) * (2400 - 500)
    duty_u16 = int((pulse_us / 20000) * 65535)
    servo.duty_u16(duty_u16)

set_angle(0)
sleep(1)
set_angle(90)
sleep(1)
set_angle(180)
sleep(1)
```

#### Raspberry Pi Pico — C++ (Arduino-Pico core, Servo.h)

```cpp
// PURPOSE: Position-control an SG90-class servo on a Raspberry Pi Pico.
// WIRING: Servo signal -> GP15 | Servo V+ -> external 5V supply (VBUS only if USB-powered
//         and current is modest) | Servo GND -> common GND.
// LIBRARY: "Servo" -- included with the Arduino-Pico board core by Earle Philhower.
//          Install via Boards Manager: add URL
//          https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
//          then Tools > Board > Boards Manager > search "Raspberry Pi Pico/RP2040".

#include <Servo.h>

Servo neckServo;
const int SERVO_PIN = 15;

void setup() {
  neckServo.attach(SERVO_PIN);   // RP2040 hardware PWM slices handle the pulse generation
}

void loop() {
  neckServo.write(0);
  delay(1000);
  neckServo.write(90);
  delay(1000);
  neckServo.write(180);
  delay(1000);
}
```

#### Raspberry Pi Pico — MicroPython (machine.PWM)

```python
# PURPOSE: Position-control an SG90-class servo on a Pico running MicroPython.
# WIRING: Servo signal -> GP15 | Servo V+ -> external 5V supply | Servo GND -> common GND.
# LIBRARY: No extra install needed -- "machine" is built into the official Raspberry Pi Pico
#          MicroPython firmware (download from micropython.org/download/RPI_PICO/).

from machine import Pin, PWM
from time import sleep

servo = PWM(Pin(15))
servo.freq(50)

def set_angle(angle):
    pulse_us = 500 + (angle / 180) * (2400 - 500)
    duty_u16 = int((pulse_us / 20000) * 65535)
    servo.duty_u16(duty_u16)

set_angle(0)
sleep(1)
set_angle(90)
sleep(1)
set_angle(180)
sleep(1)
```

#### Bonus — Project Spotlight: driving I.R.O.N.'s real servos directly off the ESP32-S3

```cpp
// PURPOSE: Drive I.R.O.N.'s two actual servos (neck pan, neck tilt) directly off
//          ESP32-S3 GPIOs, exactly as wired in the real robot -- no driver IC, no I2C.
// WIRING: GPIO8 -> neck pan servo signal | GPIO9 -> neck tilt servo signal
//         Both servos' V+ -> 5V boost converter rail (never the ESP32's own 5V pin)
//         All GNDs common (boost converter, ESP32-S3, both servos)
// LIBRARY: "ESP32Servo" -- install via Arduino IDE Library Manager. Wraps the ESP32's
//          native LEDC PWM peripheral so it behaves like the classic Arduino Servo API.

#include <ESP32Servo.h>

#define NECK_PAN_PIN   8
#define NECK_TILT_PIN  9

Servo panServo;
Servo tiltServo;

void setup() {
  panServo.setPeriodHertz(50);    // 50 Hz standard servo frame
  tiltServo.setPeriodHertz(50);
  panServo.attach(NECK_PAN_PIN, 500, 2500);   // min/max pulse width in microseconds
  tiltServo.attach(NECK_TILT_PIN, 500, 2500);
}

void loop() {
  panServo.write(90);    // center the neck pan
  tiltServo.write(45);   // tilt partway up
  delay(2000);
}
```

---

### 7️⃣ Notes & Practical Tips

- **Never power more than one servo from a microcontroller's own 5 V pin.** That pin is fed by a small onboard regulator (or USB) never designed to source the combined stall current of multiple servos. Use a dedicated external 5 V supply (as I.R.O.N. does with its boost converter) once you have more than one.
- **Always share ground** between the servo power supply and the microcontroller, even when they're on separate rails — an ungrounded signal reference is a top cause of "servo twitches randomly" or "servo doesn't move at all."
- **Servo jitter** is almost always one of: (1) insufficient/unstable power (the servo's motor draws current in pulses that sag a marginal supply, which resets the control chip's reference and causes twitching), (2) a noisy/long unshielded signal wire picking up interference, or (3) a genuinely worn potentiometer inside a cheap/old servo. Try a better power supply and a shorter signal wire before assuming the servo is broken.
- **Decouple your power rail.** A capacitor (e.g., 100–470 µF) across V+ and GND near the servo (or near the boost converter's output, as on I.R.O.N.'s shared 5V servo rail) smooths out the current spikes servos draw when they start moving, and meaningfully reduces jitter.
- **Don't stall a servo for long.** Holding a servo against a hard mechanical stop, or trying to move a load beyond its torque, draws stall current continuously — this heats the internal motor and control chip and can strip the plastic gear teeth.
- **Mind your pulse-width range.** Sending pulses below/above a given servo's safe range can drive it to try to rotate past its physical end-stop, straining or stripping gears. Start with a conservative range (900–2100 µs) before pushing toward the wider 500–2400 µs extremes.
- **Timing:** the standard ~50 Hz (20 ms) frame rate is a convention, not a hard physical law — some digital servos tolerate higher refresh rates, but sticking to 50 Hz is the safe default for SG90-class analog servos.

---

### 8️⃣ Flaws, Limitations, and What's Missing

| Flaw / Limitation | Why It Happens | Practical Impact |
|---|---|---|
| Limited rotation range (~180°) | Standard hobby servos are built as *positional* devices with a mechanical/electrical end-stop | Cannot be used to drive a wheel or anything needing continuous rotation, without modification (see comparison section — "continuous rotation" servos are a distinct, deliberately modified variant) |
| Positional accuracy limited by a cheap potentiometer | The feedback element is a low-cost analog pot, not a precision encoder | Expect a few degrees of real-world inaccuracy/backlash, not laboratory precision |
| Plastic gears strip under stall/overload | Cost-driven material choice; nylon/derlin gears have limited tooth strength | A servo pushed against a hard stop or overloaded repeatedly will eventually fail mechanically (grinding noise, then free-spinning with no torque) |
| No true "soft" overload protection on cheap units | Analog control chip has no current-limiting intelligence | Sustained stalls can overheat the motor/chip in addition to breaking gears |
| Unit-to-unit inconsistency (esp. clones) | No single manufacturer, wide quality variance | Two "identical" SG90s from different batches may have measurably different center points, torque, and speed |

**When NOT to use a micro servo:** don't use it for continuous, high-speed rotation (driving wheels, spinning a flywheel, etc.) — that's fundamentally the wrong tool; use a continuous-rotation servo, a geared DC motor, or a stepper/BLDC instead. Also avoid it where you need genuinely precise, repeatable positioning (sub-degree accuracy) or where you need to know load/torque feedback beyond "did it get stuck" — a servo simply doesn't expose that data.

---

### 9️⃣ Comparison

| | Micro Servo (positional, e.g. SG90) | Continuous-Rotation Servo | Stepper Motor |
|---|---|---|---|
| Motion type | Fixed range (~0–180°), holds an angle | Full 360° continuous spin, speed set by pulse width (no position feedback) | Full continuous rotation, moves in precise discrete steps |
| Feedback | Closed-loop internally (potentiometer) | None (the pot is removed/disconnected in the conversion) | None built-in (open-loop) unless paired with an encoder |
| Position accuracy | Moderate (a few degrees) | N/A — it doesn't hold position | Excellent (fractions of a degree, per step, if not skipping steps) |
| Control complexity | Very simple (one PWM pulse) | Very simple (one PWM pulse, but meaning changes to speed/direction) | More complex (needs a stepper driver + multi-wire coil sequencing) |
| Torque at low speed | Good for its size | Good for its size | Excellent (steppers are strong at low speed) |
| Best for | Pan/tilt mounts, arm joints, control surfaces, anything needing a held angle | Simple continuous drives where you don't need speed precision, e.g. small conveyor rollers, simple wheels using a servo-shaped mechanical mount | CNC axes, 3D printer axes, precise indexing, anything needing repeatable exact positioning without drift |
| Cost | Very low | Very low (same hardware, modified) | Low–moderate (motor) + driver board required |

| | Brushed BO/TT Gear Motor (no feedback) | Brushed DC Motor + Encoder | Brushless (BLDC) Motor |
|---|---|---|---|
| Feedback | None | Encoder gives position/speed | Often paired with Hall sensors/encoders for control, though can run sensorless |
| Efficiency | Lower (brush friction/wear) | Lower (same brush losses) plus sensor overhead | Higher — no brushes, less friction loss |
| Lifespan | Shorter (brushes wear) | Shorter (same brush wear) | Longer (no brush wear) |
| Control complexity | Very simple (H-bridge, 2 wires) | Simple motor control + extra wiring/logic to read the encoder | More complex (needs an electronic speed controller, ESC) |
| Cost | Very low | Low–moderate (adds encoder hardware) | Moderate–high (motor + ESC) |
| Best for | Cheap, simple continuous drive where you don't need to know exact speed/position — I.R.O.N.'s drive wheels | Robots needing wheel odometry, PID speed control, or precise distance tracking | High-efficiency, high-speed, or long-runtime applications (drones, higher-end rovers) where cost/complexity is justified |

**Recommendation:** for a robot needing to *point* something at an angle and hold it there — pan/tilt, arm joints, hatch/door mechanisms — a micro servo like the SG90 is almost always the right first choice, exactly as I.R.O.N. uses it for its neck pan/tilt. Reach for a continuous-rotation servo only when you want servo-style single-wire simplicity but need indefinite spin without position holding. Reach for a stepper only when you need real positional precision without external feedback hardware.

---

### 🔟 Demo Project Ideas

1. **Pan/tilt camera or sensor mount** — two servos (pan + tilt) holding a small camera or ultrasonic sensor, controlled by a joystick or serial commands. (Directly mirrors I.R.O.N.'s neck.)
2. **Simple robotic arm joint** — a single servo as an elbow or wrist joint, demonstrating position control and load-holding under a small weight.
3. **Automatic pet feeder flap** — a servo-actuated flap/door that opens on a timer or sensor trigger and closes again, a common project use of the same actuator I.R.O.N. uses for its neck pan/tilt.
4. **RC-style steering rig** — a servo turning a small steering linkage on a toy chassis, controlled by a potentiometer or RC-style transmitter input.
5. **Analog gauge/needle display** — a servo sweeping a needle across a printed dial to visualize a sensor reading (temperature, distance, light level) as an "analog" display.

**Summary — Micro Servo (SG90-class):** Best used whenever you need to *point* or *hold an angle*, not spin continuously. Great for beginners because the interface (one PWM pulse) is about as simple as motor control gets, and results are immediately visible. Before choosing a servo, consider: do you actually need continuous rotation instead (wrong tool if so), do you need more torque than a 9 g micro servo provides (look at larger/metal-gear servos), and do you have — or can you add — a real external power rail if you need more than one?

---

## BO/TT Gear Motor (Brushed DC Gear Motor)

### 1️⃣ Overview

A BO/TT gear motor is a small, inexpensive brushed DC motor with a plastic (occasionally metal) reduction gearbox permanently attached to its output shaft, sold as a single unit. Apply DC voltage across its two terminals and the shaft spins continuously; reverse the polarity and it spins the other way. There is no position sensor, no speed sensor, and no internal "smarts" of any kind — it is the simplest possible electromechanical actuator: current in, rotation out.

**What it does, simply:** it's a spinning shaft with real torque, driven by nothing more than a battery-level DC voltage, and it will happily spin in whichever direction current flows through it, for as long as power is applied.

**Typical use cases:** drive wheels on hobby rovers and "smart car" chassis kits, simple conveyor rollers, toy mechanisms (opening/closing, spinning), fans, pumps, and anywhere a project needs cheap, continuous rotary motion without caring about precise speed or position. In this project, four of these motors drive I.R.O.N.'s four wheels in a skid-steer configuration.

**History and origin:** this class of motor doesn't trace back to a single inventor or company the way the RC servo does — it's better understood as a *commodity product category* that emerged from the low-cost toy and hobby-electronics manufacturing ecosystem (heavily centered in Chinese and, for retail distribution, Indian hobby-electronics markets), designed to be the cheapest possible "motor that turns wheels" for toys, science-fair projects, and beginner robotics kits. The names **"BO motor"** and **"TT motor"** (or "TT gearbox motor") are informal, trade/market naming conventions rather than terms from an official standards body or a single manufacturer's datasheet — you'll find them used fairly consistently across hobby-electronics retailers, but the exact origin of the abbreviations is not something that can be traced to one authoritative source with confidence. A commonly repeated (though informally sourced) explanation is that **"BO" stands for "Battery Operated"** — describing this whole family as simple motors meant to run directly off small battery packs — but treat that as commonly cited market terminology, not a verified etymology from a manufacturer. **"TT"** is generally used to describe a specific, very common gearbox/motor package shape (a compact rectangular yellow plastic gearbox with a side-facing output shaft, frequently sold pre-mounted with a plastic wheel) that shows up in nearly every "2WD"/"4WD smart car chassis" kit on the market; whether "TT" itself expands into a specific phrase is likewise not something to state with confidence — it's best treated as an informal product-family label. In short: unlike the SG90 servo (which at least traces to a real lineage of RC servo manufacturers), BO/TT motors are best understood as a generic, multi-source commodity part, and any confident claim about the exact meaning of the initials beyond "informal hobby/toy industry naming" should be treated with skepticism.

---

### 2️⃣ Key Specifications

| Spec | Typical Value (BO/TT-class hobby gear motor) | Notes |
|---|---|---|
| Operating voltage | 3 V – 12 V (commonly rated/sold around 6 V nominal) | Actual usable range varies a lot between individual products sold under this generic name — there is no single governing datasheet. |
| No-load current | ~70–250 mA | Just spinning freely, no mechanical load. |
| Stall current | ~700 mA – 1.5 A+ (voltage- and unit-dependent) | Drawn when the shaft is physically prevented from turning (e.g., wheel jammed against an obstacle) — this is the number that matters for driver/power-supply sizing, not the running current. |
| No-load speed | Commonly sold in fixed ranges like ~60, ~150, ~200, ~300 RPM @6V depending on gearbox ratio | Different gear ratios are sold as different product variants — always check the specific unit's rated RPM. |
| Torque | Low-to-moderate, increases as rated RPM decreases (gear ratio trade-off) | See Section 4 for why. |
| Control interface | Simple DC voltage (on/off), or PWM duty cycle through a driver for variable speed | There's no "protocol" here — it's just electrical power. |
| Feedback | **None** | **Standout limitation**: this is a fully open-loop actuator. If you need to know actual speed or shaft position, you must add your own sensor (e.g., a wheel encoder). |
| Standout feature | Extremely simple, extremely cheap, genuinely good torque-for-price via the built-in gearbox | This is why it's the default choice for beginner rover chassis kits. |

---

### 3️⃣ Pinout

| Terminal | Typical Wire Color | Function | Electrical Notes |
|---|---|---|---|
| Terminal 1 | Red (commonly) | Motor power lead #1 | Not inherently "positive" — this motor is fully reversible. Whichever terminal current flows *into* determines spin direction. |
| Terminal 2 | Black or Blue (commonly) | Motor power lead #2 | Same as above — colors are a convention for keeping wiring consistent across a build (e.g., "always wire red to driver OUT1"), not a true polarity marking like you'd see on an LED or electrolytic capacitor. |

Unlike a servo, there's no signal wire and no ground wire distinct from the power leads — it's just two terminals carrying whatever current the driver circuit pushes through the windings. Swapping the two leads simply reverses the direction the shaft spins; nothing is damaged by doing so.

---

### 4️⃣ How It Works

Think of a brushed DC motor as a merry-go-round that keeps re-timing its own push at exactly the right moment to keep spinning, using only a fixed source of push (the battery/power supply) — no external "conductor" telling it when to push.

**Step by step:**

1. **Fixed magnets, spinning coil.** Inside the motor, permanent magnets are fixed to the outer case (the *stator*). A wound coil of wire sits on the rotating shaft (the *rotor* or *armature*).
2. **Current creates a magnetic field in the coil.** When current flows through the coil, it becomes an electromagnet, and its field interacts with the fixed permanent magnets — like poles repel, opposite poles attract, producing a turning force (torque) on the shaft.
3. **The commutator switches the current at just the right moment.** As the shaft (and coil) rotate, a segmented ring called the **commutator** rotates with it. Spring-loaded contacts called **brushes** press against the commutator and feed it current from the two external terminals. As the commutator segments rotate past the brushes, the connection flips — reversing the current direction through the coil at precisely the point where, if it *didn't* flip, the magnetic force would start pulling the rotor backward instead of pushing it forward.
4. **This switching is what sustains continuous rotation.** Without the commutator's automatic re-timing, the coil would just snap into alignment with the magnets and stop, like a compass needle settling — the commutator/brush arrangement is the whole trick that turns "a coil that wants to align with a magnet" into "a motor that spins indefinitely."
5. **Reversing the two external leads reverses everything downstream.** Flip which terminal current enters from, and every force in the motor flips direction too — the shaft simply spins the other way. This is why these motors need no special "reverse" circuitry of their own — an H-bridge driver achieves reversal purely by swapping which terminal is high and which is low.
6. **The gearbox trades speed for torque.** The bare motor, unloaded, spins very fast but with relatively little torque at the shaft — not enough to move a robot chassis efficiently. A gear train (the "gearbox" bolted onto the BO/TT motor) uses a sequence of small-to-large gear meshes to slow the rotational speed down by a fixed ratio while multiplying torque by roughly that same ratio (ignoring small mechanical losses) — the exact mechanical-advantage trade you get from bicycle gearing, just fixed at the factory instead of adjustable. A "200 RPM" BO/TT motor and a "60 RPM" BO/TT motor might use the *identical* bare motor inside, with different gear ratios bolted on — slower output means more usable torque, faster output means less.

---

### 5️⃣ Wiring with Microcontrollers

**This is the single most important rule in this entire document: never wire a DC motor's power leads directly to a microcontroller GPIO pin.** A GPIO pin is designed to source/sink a few milliamps to a few tens of milliamps at most, to drive logic-level signals — not to power a motor that draws hundreds of mA running and can spike over an amp when stalled. Beyond the current mismatch, a spinning motor is also an *inductive* load: when current through it is suddenly interrupted (e.g., the GPIO switches low), the motor's winding generates a brief high-voltage reverse spike called **back-EMF** (or a "flyback" spike) as its magnetic field collapses. A GPIO pin has no protection against this spike and can be damaged or destroyed by it almost instantly. A proper motor driver (an H-bridge IC/module) is built specifically to source the real current the motor needs and to clamp/absorb back-EMF spikes safely — this is not an optional nicety, it's the difference between a working robot and a dead microcontroller.

#### What NOT to do

```
[GPIO Pin] ----------------------> [Motor Terminal 1]
[GND]      ----------------------> [Motor Terminal 2]
```
**Never do this.** The GPIO cannot supply the current the motor needs, and the motor's back-EMF has a direct, unprotected path back into the microcontroller's pin.

#### Correct pattern: microcontroller GPIO → H-bridge driver (logic only) → motor (power)

Below, "driver" refers to a generic dual H-bridge module — common examples are the **L298N** (higher current, runs hotter, needs a separate logic supply consideration), **L9110S**, or **DRV8833** (smaller, more efficient, common on compact robot chassis). Pin names (`IN1`/`IN2`/`ENA`) are the typical labels found on most such breakout boards.

**Arduino Uno / Nano**

| Signal | Connects To | Notes |
|---|---|---|
| Digital pin (e.g., D5) | Driver `IN1` | Sets direction bit 1 (HIGH/LOW logic only — no motor current flows through this wire). |
| Digital pin (e.g., D6) | Driver `IN2` | Sets direction bit 2. |
| PWM pin (e.g., D9) | Driver `ENA` (enable/speed) | `analogWrite()` here controls speed via PWM duty cycle. |
| Arduino GND | Driver logic GND | Must be common ground between Arduino and driver. |
| — | Driver motor power input (e.g., `+12V`/`VM` screw terminal) | **From a separate battery/supply — never from the Arduino.** |
| — | Driver `OUT1`/`OUT2` | To the two motor terminals (either order — swapping just reverses default direction). |

**ESP32 Dev Board**

| Signal | Connects To | Notes |
|---|---|---|
| GPIO (e.g., GPIO16) | Driver `IN1` | Logic-level signal only. |
| GPIO (e.g., GPIO17) | Driver `IN2` | Logic-level signal only. |
| GPIO (e.g., GPIO18, PWM-capable) | Driver `ENA` | LEDC-generated PWM for speed control. |
| ESP32 GND | Driver logic GND | Common ground required. |
| — | Driver motor power input | From a separate supply (e.g., the project's boost converter), sized for stall current. |
| — | Driver `OUT1`/`OUT2` | To motor terminals. |

**Raspberry Pi Pico**

| Signal | Connects To | Notes |
|---|---|---|
| GPIO (e.g., GP10) | Driver `IN1` | Logic-level signal only. |
| GPIO (e.g., GP11) | Driver `IN2` | Logic-level signal only. |
| GPIO (e.g., GP12, PWM-capable) | Driver `ENA` | RP2040 PWM slice drives speed. |
| Pico GND | Driver logic GND | Common ground required. |
| — | Driver motor power input | From a separate supply. |
| — | Driver `OUT1`/`OUT2` | To motor terminals. |

**Important logic-level note:** many small H-bridge modules (e.g., DRV8833 breakouts) are happy with 3.3 V logic from an ESP32/Pico directly. Others (some L298N boards in particular) are designed around 5 V logic thresholds — check your specific module; a logic-level mismatch can cause unreliable direction switching even though "it's probably fine" often works in practice.

#### Project Spotlight — how I.R.O.N. actually drives its wheels: via two H-bridge driver modules

I.R.O.N. uses **two separate dual H-bridge driver modules** — one driving the **front pair** of BO/TT wheel motors, one driving the **rear pair**. Each dual H-bridge module has two independent channels (so one module alone can independently control two motors), which is why two modules cover all four wheels.

| Connection | From (ESP32-S3) | To | Notes |
|---|---|---|---|
| Front-left motor direction | GPIO10, GPIO11 | Driver #1, `IN1`/`IN2` | Logic-only signal pins. |
| Front-right motor direction | GPIO12, GPIO13 | Driver #1, `IN3`/`IN4` | Same driver module, second channel. |
| Rear-left motor direction | GPIO14, GPIO15 | Driver #2, `IN1`/`IN2` | Second driver module, first channel. |
| Rear-right motor direction | GPIO16, GPIO17 | Driver #2, `IN3`/`IN4` | Second driver module, second channel. |
| Motor power (both drivers) | 6V boost converter output | Both drivers' motor-power input (`VM`/`+V`) | Sized for the combined stall current of whichever motors are driven simultaneously — **never** sourced from the ESP32. |
| Logic power (both drivers) | ESP32-S3 3.3V (or 5V, per module spec) | Both drivers' logic VCC | Powers only the driver chip's internal logic, not the motors. |
| Ground | 6V boost converter GND, ESP32-S3 GND, both drivers' GND | All tied together | A shared ground reference across the logic domain and the motor-power domain is mandatory — without it, direction signals become unreliable and current can find unintended return paths. |
| Motor outputs | Driver `OUT` pins | Each of the four BO/TT motor's two terminals | |

Notice that **GPIO10–17 never touch motor power at all** — they only carry small logic-level direction/enable signals into the driver chips, exactly the pattern the "what not to do" diagram above warns you to always follow. All the real current (running and stall) flows entirely within the boost-converter → driver → motor loop, isolated from the ESP32.

---

### 6️⃣ Example Code

#### Arduino Uno / Nano — C++ (forward/reverse/stop/speed via generic H-bridge)

```cpp
// PURPOSE: Drive one BO/TT gear motor forward, reverse, stop, and at variable speed,
//          through a generic dual H-bridge driver (e.g., L298N/L9110S/DRV8833).
// WIRING: D5 -> driver IN1 | D6 -> driver IN2 | D9 -> driver ENA (PWM speed)
//         Driver motor-power input -> separate battery supply (NOT the Arduino)
//         Driver OUT1/OUT2 -> motor's two terminals | Arduino GND -> driver logic GND
// LIBRARY: None required -- plain digitalWrite()/analogWrite() on standard Arduino pins.

const int IN1 = 5;
const int IN2 = 6;
const int ENA = 9;   // must be a PWM-capable pin for speed control

void motorForward(int speed) {       // speed: 0-255
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, speed);
}

void motorReverse(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, speed);
}

void motorStop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
}

void loop() {
  motorForward(200);   // drive forward at ~78% speed
  delay(2000);
  motorStop();
  delay(500);
  motorReverse(200);    // drive backward at the same speed
  delay(2000);
  motorStop();
  delay(500);
}
```

#### ESP32 — C++ (Arduino core, generic H-bridge)

```cpp
// PURPOSE: Drive one BO/TT gear motor forward/reverse/stop/speed on ESP32,
//          through a generic dual H-bridge driver.
// WIRING: GPIO16 -> driver IN1 | GPIO17 -> driver IN2 | GPIO18 -> driver ENA (PWM)
//         Driver motor-power input -> separate 6V supply | Driver OUT1/OUT2 -> motor
//         ESP32 GND -> driver logic GND
// LIBRARY: None required -- analogWrite() is supported directly on recent ESP32 Arduino
//          core versions (3.x). If using an older core, replace analogWrite() with the
//          ledcAttach()/ledcWrite() LEDC API instead.

const int IN1 = 16;
const int IN2 = 17;
const int ENA = 18;

void motorForward(int speed) {        // speed: 0-255
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, speed);
}

void motorReverse(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, speed);
}

void motorStop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
}

void loop() {
  motorForward(200);
  delay(2000);
  motorStop();
  delay(500);
  motorReverse(200);
  delay(2000);
  motorStop();
  delay(500);
}
```

#### ESP32 — MicroPython (generic H-bridge)

```python
# PURPOSE: Drive one BO/TT gear motor forward/reverse/stop/speed on ESP32 MicroPython,
#          through a generic dual H-bridge driver.
# WIRING: GPIO16 -> driver IN1 | GPIO17 -> driver IN2 | GPIO18 -> driver ENA (PWM)
#         Driver motor-power input -> separate 6V supply | Driver OUT1/OUT2 -> motor
# LIBRARY: No extra install needed -- "machine" is built into MicroPython's ESP32 firmware.

from machine import Pin, PWM
from time import sleep

in1 = Pin(16, Pin.OUT)
in2 = Pin(17, Pin.OUT)
ena = PWM(Pin(18))
ena.freq(1000)   # 1 kHz PWM is a common safe default for small H-bridge modules

def motor_forward(duty):       # duty: 0-65535
    in1.value(1)
    in2.value(0)
    ena.duty_u16(duty)

def motor_reverse(duty):
    in1.value(0)
    in2.value(1)
    ena.duty_u16(duty)

def motor_stop():
    in1.value(0)
    in2.value(0)
    ena.duty_u16(0)

motor_forward(50000)   # roughly 76% speed
sleep(2)
motor_stop()
sleep(0.5)
motor_reverse(50000)
sleep(2)
motor_stop()
```

#### Raspberry Pi Pico — C++ (Arduino-Pico core, generic H-bridge)

```cpp
// PURPOSE: Drive one BO/TT gear motor forward/reverse/stop/speed on Raspberry Pi Pico,
//          through a generic dual H-bridge driver.
// WIRING: GP10 -> driver IN1 | GP11 -> driver IN2 | GP12 -> driver ENA (PWM)
//         Driver motor-power input -> separate 6V supply | Driver OUT1/OUT2 -> motor
//         Pico GND -> driver logic GND
// LIBRARY: None required beyond the Arduino-Pico board core (Earle Philhower) --
//          analogWrite() maps to RP2040 hardware PWM slices automatically.

const int IN1 = 10;
const int IN2 = 11;
const int ENA = 12;

void motorForward(int speed) {      // speed: 0-255 by default
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, speed);
}

void motorReverse(int speed) {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, speed);
}

void motorStop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
}

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);
}

void loop() {
  motorForward(200);
  delay(2000);
  motorStop();
  delay(500);
  motorReverse(200);
  delay(2000);
  motorStop();
  delay(500);
}
```

#### Raspberry Pi Pico — MicroPython (generic H-bridge)

```python
# PURPOSE: Drive one BO/TT gear motor forward/reverse/stop/speed on Pico MicroPython,
#          through a generic dual H-bridge driver.
# WIRING: GP10 -> driver IN1 | GP11 -> driver IN2 | GP12 -> driver ENA (PWM)
#         Driver motor-power input -> separate 6V supply | Driver OUT1/OUT2 -> motor
# LIBRARY: No extra install needed -- "machine" is built into the official Pico
#          MicroPython firmware.

from machine import Pin, PWM
from time import sleep

in1 = Pin(10, Pin.OUT)
in2 = Pin(11, Pin.OUT)
ena = PWM(Pin(12))
ena.freq(1000)

def motor_forward(duty):
    in1.value(1)
    in2.value(0)
    ena.duty_u16(duty)

def motor_reverse(duty):
    in1.value(0)
    in2.value(1)
    ena.duty_u16(duty)

def motor_stop():
    in1.value(0)
    in2.value(0)
    ena.duty_u16(0)

motor_forward(50000)
sleep(2)
motor_stop()
sleep(0.5)
motor_reverse(50000)
sleep(2)
motor_stop()
```

#### Bonus — Project Spotlight: driving all four of I.R.O.N.'s wheels

```cpp
// PURPOSE: Drive all four BO/TT wheel motors on I.R.O.N. through its two real dual
//          H-bridge driver modules, exactly as wired in the robot (skid-steer style:
//          left-side wheels together, right-side wheels together).
// WIRING: GPIO10/11 -> Driver #1 IN1/IN2 (front-left) | GPIO12/13 -> Driver #1 IN3/IN4 (front-right)
//         GPIO14/15 -> Driver #2 IN1/IN2 (rear-left)  | GPIO16/17 -> Driver #2 IN3/IN4 (rear-right)
//         Both drivers' motor-power input -> 6V boost converter rail (never the ESP32)
// LIBRARY: None required -- plain digitalWrite()/analogWrite() (ESP32 Arduino core 3.x).

const int FL_IN1 = 10, FL_IN2 = 11;
const int FR_IN1 = 12, FR_IN2 = 13;
const int RL_IN1 = 14, RL_IN2 = 15;
const int RR_IN1 = 16, RR_IN2 = 17;

void setWheel(int inA, int inB, int speed) {   // speed: -255..255, sign = direction
  if (speed > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
  } else if (speed < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
  } else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
  }
  // NOTE: this simplified example toggles direction only; add a shared PWM enable pin
  // per driver channel for true variable speed control, as in the earlier examples.
}

void driveSkidSteer(int leftSpeed, int rightSpeed) {
  setWheel(FL_IN1, FL_IN2, leftSpeed);
  setWheel(RL_IN1, RL_IN2, leftSpeed);
  setWheel(FR_IN1, FR_IN2, rightSpeed);
  setWheel(RR_IN1, RR_IN2, rightSpeed);
}

void setup() {
  int pins[] = {FL_IN1, FL_IN2, FR_IN1, FR_IN2, RL_IN1, RL_IN2, RR_IN1, RR_IN2};
  for (int p : pins) pinMode(p, OUTPUT);
}

void loop() {
  driveSkidSteer(255, 255);   // straight forward
  delay(2000);
  driveSkidSteer(255, -255);  // spin turn (skid steer): left side forward, right side reverse
  delay(1000);
  driveSkidSteer(0, 0);       // stop
  delay(1000);
}
```

---

### 7️⃣ Notes & Practical Tips

- **Never wire a BO/TT motor's terminals directly to a microcontroller GPIO.** Always go through a proper H-bridge driver IC/module — this is not a "best practice," it's a hard requirement to avoid destroying the GPIO (and possibly the whole microcontroller) via excess current draw and back-EMF.
- **Always give the driver its own motor-power supply**, separate from the microcontroller's logic supply, and always tie the grounds together between the two. A shared ground is required for the direction/PWM logic signals to mean anything to the driver chip; a shared *power rail* is not required (and usually shouldn't be shared) between logic and motor power.
- **Flyback protection**: proper H-bridge driver ICs/modules already include internal protection diodes across their output transistors to absorb back-EMF safely — this is a major reason to use a real driver instead of, say, a bare transistor with no protection. If you ever build a driver from discrete transistors, you must add your own flyback (freewheeling) diodes across the motor terminals.
- **Stall current can brown out your whole system.** If a wheel jams against an obstacle, the motor's current draw can spike well above its normal running current. On an underspecced power supply, this voltage sag can reset the microcontroller or driver — always size your motor-power supply (and its wiring gauge) for worst-case stall current across all simultaneously-driven motors, not just typical running current.
- **PWM frequency matters a little.** Very low PWM frequencies (tens of Hz) can make a small DC motor audibly whine or run roughly at partial duty cycles; frequencies in the hundreds of Hz to a few kHz are a comfortable default for small brushed motors through most driver ICs.
- **Unit-to-unit speed variance is real.** Because these motors are an unregulated commodity part, don't assume two "identical" BO/TT motors on the same PWM duty cycle will spin at exactly the same RPM — for a 4-wheel rover, this is a common cause of "why does my robot curve instead of driving straight," and is a great motivating example for why closed-loop correction (encoders + PID, or at minimum manual per-wheel trim) matters in real robotics.

---

### 8️⃣ Flaws, Limitations, and What's Missing

| Flaw / Limitation | Why It Happens | Practical Impact |
|---|---|---|
| No position or speed feedback at all | It's a bare motor + gearbox with zero sensors | Cannot know actual RPM, distance traveled, or whether the wheel is even turning, without adding an external encoder |
| Brush wear over time | Physical spring-loaded brushes continuously rub against the rotating commutator | Motors slowly lose efficiency/torque over their lifespan and eventually fail; not designed for extremely long continuous duty cycles |
| Inconsistent speed across "identical" units | Commodity manufacturing with loose tolerances, no per-unit calibration | Multi-wheel drivetrains can pull to one side even when all motors receive identical control signals |
| No built-in overcurrent/stall protection | Fully passive electromechanical device | A jammed wheel will draw high current indefinitely until something else (driver thermal limit, fuse, or software) intervenes |
| Limited torque without a gearbox | Bare small DC motors spin fast but weak | The gearbox is doing a lot of the useful work here — a "motor" spec without checking the attached gear ratio is close to meaningless |

**When NOT to use a BO/TT gear motor:** don't use it anywhere you need precise position or speed feedback — closed-loop line-following distance control, accurate odometry, or synchronized multi-wheel speed — unless you're prepared to add your own encoder and control loop on top of it. It's also a poor choice for applications needing long, continuous, high-duty-cycle operation (brush wear becomes a real lifespan concern) or genuinely high efficiency (a lot of energy is lost to brush friction and heat compared to brushless alternatives).

---

### 9️⃣ Comparison

*(See the shared comparison table under the Micro Servo section above for the positional-actuator comparison — micro servo vs. continuous-rotation servo vs. stepper — and the brushed-motor family comparison table, reproduced here for convenience.)*

| | Brushed BO/TT Gear Motor (no feedback) | Brushed DC Motor + Encoder | Brushless (BLDC) Motor |
|---|---|---|---|
| Feedback | None | Encoder gives position/speed | Often paired with Hall sensors/encoders for control, though can run sensorless |
| Efficiency | Lower (brush friction/wear) | Lower (same brush losses) plus sensor overhead | Higher — no brushes, less friction loss |
| Lifespan | Shorter (brushes wear) | Shorter (same brush wear) | Longer (no brush wear) |
| Control complexity | Very simple (H-bridge, 2 wires) | Simple motor control + extra wiring/logic to read the encoder | More complex (needs an electronic speed controller, ESC) |
| Cost | Very low | Low–moderate (adds encoder hardware) | Moderate–high (motor + ESC) |
| Best for | Cheap, simple continuous drive where you don't need to know exact speed/position — I.R.O.N.'s drive wheels | Robots needing wheel odometry, PID speed control, or precise distance tracking | High-efficiency, high-speed, or long-runtime applications (drones, higher-end rovers) where cost/complexity is justified |

**Recommendation:** for a first rover, a simple maze-runner, or any project where "roughly the same speed on all wheels, roughly straight line" is good enough, a bare BO/TT gear motor through an H-bridge is the cheapest and simplest path — exactly why I.R.O.N. uses it for all four wheels. Upgrade to encoder-equipped brushed motors the moment a project needs real distance/speed accuracy (precise turns, odometry-based navigation). Reach for brushless motors only when efficiency, longevity, or high speed under sustained load actually justify the added cost and the need for an ESC.

---

### 🔟 Demo Project Ideas

1. **2WD or 4WD rover chassis** — the classic beginner build: two or four BO/TT motors on a chassis kit, driven through one or two H-bridge modules, controlled by a microcontroller — the same basic drivetrain pattern used in I.R.O.N.
2. **Line-following robot** — BO/TT-driven wheels with IR/line sensors feeding differential speed commands to each side, demonstrating basic closed-loop *steering* even though the motors themselves remain open-loop.
3. **Small conveyor belt demo** — a single BO/TT motor turning a belt loop via a pulley, useful for teaching continuous-duty operation and speed control via PWM duty cycle.
4. **Simple winch or lift mechanism** — a BO/TT motor spooling a string/thread around its shaft (or a small drum) to raise and lower a light load, demonstrating torque and gear-ratio tradeoffs directly.
5. **Bumper-car style speed-control demo** — a small chassis with one or two BO/TT motors and a potentiometer-driven H-bridge speed control, teaching PWM-duty-to-speed intuition and forward/reverse switching hands-on.

**Summary — BO/TT Gear Motor:** Best used for cheap, simple, continuous rotary motion where you don't need to know exact speed or position — the default choice for beginner drivetrains, exactly as I.R.O.N. uses it for all four wheels. Great for beginners because the control concept (just apply voltage, reverse polarity to reverse direction) is about as simple as electromechanics gets, once you internalize the non-negotiable rule of always using a proper H-bridge driver rather than a raw GPIO connection. Before choosing a BO/TT motor, consider: do you need to know actual speed/distance (add an encoder, or choose a different motor family), do you need long continuous duty cycles (brush wear may matter), and have you sized your power supply and driver for worst-case stall current, not just running current?


---

## MX1508 / L298N-mini — Dual H-Bridge DC Motor Driver Module

### 1️⃣ Overview

A microcontroller GPIO pin is a weakling. An ESP32-S3, an Arduino, or a Raspberry Pi Pico pin can source or sink only a few tens of milliamps at 3.3V or 5V before it either can't drive the load at all or damages itself trying. A small DC gear motor, on the other hand, is a bully by comparison: even a modest "BO-series" hobby gear motor can draw several hundred milliamps while spinning freely and a full amp or more when its shaft is stalled (jammed against an obstacle, or under heavy load). If you wired a motor directly to a GPIO pin, at best nothing would happen; at worst you'd destroy the pin, and possibly the whole microcontroller.

A **motor driver** solves this by acting as a current/voltage translator and a directional switch. You feed it a tiny, safe logic-level signal from the microcontroller, and it uses that signal to control a completely separate, higher-power circuit that actually delivers current to the motor. The microcontroller pin never touches the motor's real current or voltage — it only tells the driver what to do. A **dual H-bridge** module packages two of these driver circuits on one chip or board, so a single small module can independently control two DC motors (or drive both windings of a single stepper), each with full forward, reverse, stop, and variable-speed control.

**What it does, simply:** lets a low-power microcontroller GPIO control a higher-power, higher-current motor without frying the microcontroller — and, as a bonus of the H-bridge topology, gives you *reverse* direction control, not just on/off.

**Typical use cases:** hobby robotics (2WD/4WD rovers, skid-steer platforms exactly like this I.R.O.N. build), RC car and toy conversions, small conveyor belts and winches, educational electronics kits, and general "Arduino starter kit" motor-control projects. These are budget, low-to-moderate current parts — they are the default choice for a first robotics project, not for industrial or high-current applications.

**History and origin, in two parts:**

- **The H-bridge concept itself** is a generic, decades-old power-electronics topology, not tied to any one manufacturer. It arranges four switches (originally relays or discrete transistors, later integrated into chips, and today often MOSFETs) around a load in the shape of the letter "H," so that closing different diagonal pairs of switches reverses the polarity of voltage applied across the load. This basic idea predates any specific IC and scales from tiny toy-motor drivers up to industrial servo amplifiers and electric-vehicle inverters — the version discussed here is simply the small, cheap, hobby-grade end of that spectrum.
- **The L298N** is a real, well-documented integrated circuit manufactured by STMicroelectronics (the company was originally SGS-Thomson before a 1990s rebrand), and it is widely cited in hobbyist and datasheet literature as having been around since at least the 1990s. It became a hobbyist staple because it was cheap, robust, and easy to source in a through-hole package. The "L298N mini module" that hobbyists buy today on breakout boards (with screw terminals, a small heatsink, and often a jumper-selectable onboard 5V regulator) is a third-party carrier board built *around* that chip — sometimes a genuine ST part, sometimes a clone from another fab — not a different chip design.
- **MX1508** is a newer, smaller, and cheaper dual H-bridge driver IC in a compact SOP16 surface-mount package. It's produced by several Chinese IC manufacturers and became popular through low-cost toy-grade robotics and hobby kits, broadly from the mid-2010s onward, as the market wanted a smaller and cheaper alternative to the L298N for driving small, low-current motors. Public documentation and manufacturer branding for MX1508 is much thinner and less consistent than for the L298N, so treat exact origin details for this chip with more caution than the L298N's well-documented history.

Because sellers use "MX1508 module" and "L298N mini module" almost interchangeably in cheap-motor-driver listings, and because this project's own bill of materials lists them as one interchangeable line item, this section treats them as one component family — but the two ICs are genuinely different parts with different capabilities, and the rest of this document calls out those differences explicitly wherever they matter.

---

### 2️⃣ Key Specifications

| Specification | MX1508-based module | L298N-based "mini" module |
|---|---|---|
| Driver IC package | SOP16 (small surface-mount) | Multiwatt15 or PowerSO20 (larger, with a metal heat-tab) |
| Logic operating voltage | Shares the same supply as the motor stage — no separate logic pin on most boards (roughly 2V–9.6V combined) | Separate logic supply pin (Vss), nominal 5V, datasheet range ~4.5V–7V |
| Motor supply voltage range | ~2V–9.6V (chip's single combined supply) | Datasheet absolute max up to ~46V; most breakout boards' screw terminals/capacitors are realistically rated up to ~35V; commonly run at 6–12V in hobby projects |
| Per-channel current (continuous) | ~0.8A (thermally limited on a tiny unheatsinked SOP16 package) | ~2A (with adequate cooling/heatsink) |
| Per-channel current (peak, brief) | ~1.5A (short pulses only) | ~2.5–3A non-repetitive peak per most datasheets/vendor listings |
| Control interface | IN1–IN4 only (2 pins per channel); **no separate enable/PWM pin** — speed control is done by PWM-ing the input pins directly | IN1–IN4 (direction) **plus** ENA/ENB (1 enable/PWM pin per channel) — 3 usable pins per channel, though many builds jumper ENA/ENB high and PWM the inputs instead |
| Onboard voltage regulator | Typically none | Often yes — a jumper-selectable linear regulator (commonly a 78M05-style part) that can derive 5V logic from VM, *if* VM has enough headroom (roughly >7–8V) |
| Thermal considerations | No heatsink; current is limited more by heat buildup on the small package than by the chip's design margin — easy to overheat with a stalled motor | Needs a heatsink at higher sustained currents because the internal bipolar output transistors have a real, non-trivial voltage drop that turns straight into heat |
| Typical combined voltage drop across the bridge | Lower than L298N in absolute terms, but still non-negligible at higher currents | ~2V is a commonly cited figure (some datasheets show a range of roughly 1.4–3.2V depending on current) — this meaningfully reduces the voltage the motor actually sees |
| Built-in flyback/catch diodes | Likely integrated on-chip (typical for this class of small motor-driver IC), though public documentation is limited | The bare L298N IC does **not** include internal flyback diodes — the datasheet explicitly calls for external fast-recovery diodes, which is why L298N breakout boards include a visible diode array chip or discrete diodes next to the IC |
| Typical size / cost | Very small (~20×17mm), very cheap | Larger (~43×43mm plus a heatsink), moderately cheap |

**Key practical takeaway:** an L298N-based board can drive roughly two to three times more current per channel than an MX1508-based board, but it pays for that with a bigger footprint, a heatsink, and a bigger voltage drop eating into your motor voltage. For small BO-series gear motors with a stall current comfortably under ~0.8A, MX1508 is fine and cheaper; for motors that can stall above that, an L298N-mini board (or, better yet, a modern MOSFET driver — see Section 9) is the safer choice.

---

### 3️⃣ Pinout

| Pin name | On MX1508 board? | On L298N-mini board? | Function | Electrical notes |
|---|---|---|---|---|
| VCC / VM / "+" (motor power) | Yes — this single pin is both motor and logic supply | Yes — but this pin is *only* the motor-power domain (Vs) on this board type | Feeds the H-bridge's switching stage that actually drives the motor | Motor-power domain. Sized/rated for the motor's real current draw, not just logic-level current. |
| 5V / logic supply pin | Not present as a separate pin on most MX1508 boards | Yes — a distinct pin (Vss) feeding the L298N chip's internal logic translators, separate from VM | Powers the chip's internal logic only, not the motor outputs | Logic domain. On boards with the onboard regulator jumper, this may double as a "5V OUT" you can tap for other logic — don't also feed external 5V into it at the same time, or you risk backfeeding two supplies against each other. |
| GND | Yes | Yes | Common ground reference | Must be tied to the microcontroller's ground **and** to the motor-power supply's ground — this is not optional. |
| IN1 / IN2 (channel A control) | Yes | Yes | Set channel A direction; can also be PWM-ed directly for speed | Logic domain, digital input. Both chip families accept a 3.3V logic HIGH per their datasheet thresholds, so no level-shifting is needed for the control lines themselves. |
| IN3 / IN4 (channel B control) | Yes | Yes | Same as IN1/IN2, for the second motor channel | Same notes as above. |
| ENA / ENB (enable/PWM pins) | **Not present** — MX1508 has no separate enable pin | Yes | Enables/disables each bridge; often shipped jumpered permanently HIGH; remove the jumper to PWM speed here instead of on the IN pins | Logic domain, digital/PWM input. This is the main structural pinout difference between the two chip families. |
| OUT1 / OUT2 (channel A motor terminals) | Yes | Yes | Switched high-current output feeding motor A's two leads | Motor-power domain, output. Voltage swings between roughly 0V and (VM minus the bridge's internal drop). |
| OUT3 / OUT4 (channel B motor terminals) | Yes | Yes | Same as OUT1/OUT2, for motor B | Same notes as above. |
| Onboard 5V-regulator enable jumper | No | Yes, on many (not all) boards | Selects whether the board self-generates 5V logic from VM | Physical jumper cap, not a wired connector pin. |
| Heatsink tab | No | Yes (visible metal tab, sometimes with a small finned heatsink glued on) | Passive heat dissipation for the IC | Physical feature, not electrical, but a strong visual way to tell the two board families apart at a glance. |

This project's own driver boards expose only IN1/IN2 per channel in the wiring notes (no ENA/ENB mentioned), which matches the simpler "PWM directly on the input pins" control style used throughout this document — see Section 8 for a specific, unresolved question about what feeds each board's separate logic-supply pin in this build.

---

### 4️⃣ How It Works

**The garden-hose analogy.** Picture four valves arranged around a rectangle, with a motor connected as a pipe running between the midpoints of the left and right sides, and a pump (the power supply) connected across the top and bottom. If you open the top-left valve and the bottom-right valve (leaving the other two shut), water flows through the motor-pipe in one direction — say, making it spin clockwise. Close those two and instead open the top-right and bottom-left valves, and the water now flows through the *same* motor-pipe but in the opposite direction, spinning it counter-clockwise. Nothing about the pump or the pipe changed — only which pair of valves is open. An H-bridge does exactly this with electrical current instead of water, using transistors as the valves.

**The formal topology.** Four switches (historically bipolar transistors inside chips like the L298N; MOSFETs in modern drivers) are arranged in two vertical "legs." Each leg has a high-side switch (connecting to the positive supply) and a low-side switch (connecting to ground). The motor is wired between the midpoint of the left leg and the midpoint of the right leg. Turning on one diagonal pair of switches (top-left + bottom-right, or top-right + bottom-left) determines which direction current flows through the motor — hence "H-bridge," from the H-shaped switch arrangement with the motor as the crossbar.

**IN1/IN2 truth table (per channel):**

| IN1 | IN2 | Result |
|---|---|---|
| HIGH | LOW | Forward — one diagonal pair of switches conducts |
| LOW | HIGH | Reverse — the other diagonal pair conducts |
| LOW | LOW | Coast/freewheel — outputs disconnected from the supply; the motor spins down under its own inertia and friction |
| HIGH | HIGH | Brake (on chips/boards that support it) — motor terminals are effectively shorted together, rapidly dissipating the motor's kinetic energy as heat; **behavior for this state is chip-specific and not guaranteed identical across every clone board, so always check before relying on it** |

**Speed control via PWM.** Rapidly switching one of the inputs (or the ENABLE pin, on L298N boards) on and off — typically somewhere between a few hundred Hz and tens of kHz — varies the *average* voltage the motor sees. A 50% duty cycle delivers roughly half the supply voltage's worth of driving force to the motor; 100% duty cycle is full speed. The motor's mechanical inertia and electrical inductance smooth the rapid switching into what feels like a continuously adjustable speed, *as long as the PWM frequency is well above the motor's own mechanical response rate* — too low a frequency and the motor will audibly buzz or whine at the switching rate (see Section 7).

There are two common ways to apply that PWM:
1. **PWM directly on IN1 or IN2**, holding the other input LOW. This is the *only* option on MX1508 boards (no enable pin exists), and it also works fine on L298N boards if the ENA/ENB jumpers are left in place (always-enabled). This is the method used throughout this document's wiring and code, matching this project's actual pinout.
2. **PWM on ENA/ENB instead**, with IN1/IN2 held at fixed direction levels. Available only on L298N-style boards with the enable jumpers removed. Some consider this "cleaner" because direction and speed live on separate pins, and the bridge's off-time during PWM is a clean, gated disconnect rather than depending on the specific low-side behavior of the IN pins.

**Why flyback diodes matter.** A motor's winding is an inductor. Every time current through an inductor is suddenly interrupted — which happens constantly during PWM switching, and also whenever direction is reversed or power is cut — the collapsing magnetic field induces a brief, high-voltage reverse-polarity spike (back-EMF) trying to keep current flowing. Without somewhere safe for that spike's current to go, its voltage can exceed a switching transistor's breakdown rating and destroy it almost instantly. Flyback (or "catch"/"snubber") diodes are wired across each output in reverse bias during normal operation, doing nothing — but the instant back-EMF tries to reverse the voltage, the diode turns on and gives that current a safe path to recirculate, clamping the spike to a harmless level. On both board families, this protection is built in: the L298N chip itself has none internally (its datasheet explicitly calls for the external diode array visible on L298N-mini boards), while MX1508-class ICs are commonly understood to integrate this protection on-chip. Either way, a beginner normally does **not** need to add their own external flyback diodes for a single motor — but it's worth knowing they're there, and why, before assuming a bare, unprotected transistor could do this job safely.

---

### 5️⃣ Wiring with Microcontrollers

Three points apply across every platform below:
- **Common ground is mandatory.** The driver's logic ground and motor-power ground must be tied to the microcontroller's ground. A "floating" ground reference between the two power domains is one of the most common reasons a driver board appears completely dead or behaves erratically.
- **PWM-capable pins matter on classic AVR boards (Uno/Nano)**, which only support hardware PWM on a fixed subset of pins. ESP32 and RP2040-based boards (Pico) route their PWM peripheral to essentially any GPIO, so this restriction mostly disappears on those platforms.
- **Never power the driver's motor (VM/VCC) pin from the microcontroller board's own 5V or 3.3V regulator pin.** Motor stall/startup currents (easily an amp or more) are far beyond what a dev board's onboard regulator or USB port is designed to supply, and trying it commonly causes brownouts or resets on the microcontroller itself. Motor power should always come from its own battery pack or converter rail — exactly as this project does with its dedicated 6V boost-converter rail.

#### Arduino Uno/Nano

| Uno/Nano pin | Driver pin | Notes |
|---|---|---|
| D5 (PWM ~) | IN1 | Must be one of Uno's PWM-marked pins (3, 5, 6, 9, 10, 11) if used for speed |
| D6 (PWM ~) | IN2 | Same PWM requirement |
| D9 (PWM ~) | IN3 | Second channel, if used |
| D10 (PWM ~) | IN4 | Second channel, if used |
| 5V | Driver 5V/logic pin | L298N-mini boards only — MX1508 boards have no separate logic pin |
| GND | Driver GND | Also tie to the motor battery's negative terminal |
| — | VM/VCC screw terminal | From a separate battery pack, **not** the Uno's 5V pin |

#### ESP32 (worked example — this project's real Driver 1, front motors)

| ESP32-S3 GPIO | Driver 1 pin | Motor | Notes |
|---|---|---|---|
| GPIO10 | FL IN1 | Front-left | PWM via LEDC peripheral, available on essentially any GPIO |
| GPIO11 | FL IN2 | Front-left | |
| GPIO12 | FR IN1 | Front-right | |
| GPIO13 | FR IN2 | Front-right | |
| — | Driver 1 VM screw terminal | — | 6V boost-converter rail, shared with Driver 2 |
| — | Driver 1 logic-supply pin | — | **Unconfirmed in this project's docs — see Section 8** |
| — | GND | — | Common with ESP32-S3 GND and the boost converter's return |

Driver 2 (rear motors) follows the same pattern one GPIO block over: RL IN1=GPIO14, RL IN2=GPIO15, RR IN1=GPIO16, RR IN2=GPIO17, sharing the same 6V motor rail and facing the identical logic-supply question. The ESP32-S3's GPIOs output 3.3V logic; both MX1508 and L298N datasheets specify logic-HIGH thresholds comfortably below 3.3V, so the *control* signals themselves should register correctly without level-shifting — this is separate from, and does not resolve, the logic-*supply*-pin question in Section 8.

#### Raspberry Pi Pico

| Pico GPIO | Driver pin | Notes |
|---|---|---|
| GP2 | IN1 | RP2040's PWM peripheral reaches virtually any GPIO |
| GP3 | IN2 | |
| GP4 | IN3 | Second channel, if used |
| GP5 | IN4 | Second channel, if used |
| — | Driver VM screw terminal | From a separate battery/rail, never Pico's VBUS or 3V3 |
| GND | Driver GND | Common ground |

---

### 6️⃣ Example Code

All five examples below drive a single motor channel through forward, reverse, coast-stop, brake-stop, and a PWM speed ramp, using the "PWM directly on IN1/IN2" method described in Section 4 — the same method this project's actual wiring uses.

**Arduino Uno/Nano (C++):**

```cpp
/*
  MX1508 / L298N-mini Dual H-Bridge Motor Driver - Arduino Uno/Nano Example
  ---------------------------------------------------------------------------
  PURPOSE:
    Drives ONE DC motor channel (channel A) through forward, reverse,
    coast-stop, brake-stop, and a PWM speed ramp.

  WIRING SUMMARY (Uno/Nano -> driver board):
    D5  (PWM-capable) -> IN1   (channel A input 1)
    D6  (PWM-capable) -> IN2   (channel A input 2)
    5V                -> driver 5V / logic pin  (L298N-mini boards only;
                          MX1508 boards have no separate logic pin - see notes)
    GND               -> driver GND, AND to the motor battery's negative
                          terminal (common ground is mandatory)
    Motor battery (+) -> driver VM / VCC screw terminal (NEVER the Uno's 5V pin)
    Motor battery (-) -> driver GND (shared with Uno GND above)

  REQUIRED LIBRARY:
    None. Uses only built-in digitalWrite()/analogWrite().
*/

const int IN1 = 5;   // must be a PWM-capable pin on Uno/Nano (marked with ~)
const int IN2 = 6;   // must also be PWM-capable for symmetric ramp control

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
}

void motorForward(int pwmValue) {      // pwmValue: 0-255
  analogWrite(IN1, pwmValue);          // PWM on IN1 sets speed
  digitalWrite(IN2, LOW);              // IN2 held low sets direction = forward
}

void motorReverse(int pwmValue) {      // pwmValue: 0-255
  digitalWrite(IN1, LOW);
  analogWrite(IN2, pwmValue);
}

void motorCoastStop() {
  digitalWrite(IN1, LOW);              // both inputs low = outputs float
  digitalWrite(IN2, LOW);              // motor coasts to a stop under its own inertia
}

void motorBrakeStop() {
  // CAUTION: only use if your specific driver board's datasheet documents
  // this as a supported brake state - see Section 7 for warnings.
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
}

void loop() {
  // Forward ramp: 0 -> full speed
  for (int speed = 0; speed <= 255; speed += 5) {
    motorForward(speed);
    delay(30);
  }
  delay(500);
  motorCoastStop();
  delay(1000);

  // Reverse ramp: 0 -> full speed
  for (int speed = 0; speed <= 255; speed += 5) {
    motorReverse(speed);
    delay(30);
  }
  delay(500);
  motorBrakeStop();     // demonstrate active brake instead of coast this time
  delay(1000);
}
```

**ESP32 (Arduino-style C++, using this project's real Driver 1 pins):**

```cpp
/*
  MX1508 / L298N-mini Dual H-Bridge Motor Driver - ESP32-S3 Example (Arduino core)
  ---------------------------------------------------------------------------------
  PURPOSE:
    Matches the real I.R.O.N. robot's Driver 1 wiring (front motors).
    Demonstrates forward / reverse / coast-stop / brake-stop / PWM speed ramp
    on the front-LEFT motor channel.

  WIRING SUMMARY (ESP32-S3-WROOM-1 N16R8 -> Driver 1, channel A):
    GPIO10 -> FL IN1
    GPIO11 -> FL IN2
    Driver 1 VM         -> 6V boost-converter output (shared motor-power rail)
    Driver 1 logic pin  -> *** UNCONFIRMED - see Section 8 documentation gap ***
    GND                 -> common with ESP32-S3 GND and boost-converter return

  REQUIRED LIBRARY / TOOLCHAIN:
    None beyond the standard "esp32" board package (by Espressif Systems),
    installed through Arduino IDE Boards Manager. Requires core version
    2.0.0 or newer for analogWrite() support; on older cores use the
    ledcAttach()/ledcWrite() API instead.
*/

const int FL_IN1 = 10;
const int FL_IN2 = 11;

void setup() {
  pinMode(FL_IN1, OUTPUT);
  pinMode(FL_IN2, OUTPUT);

  // Optional: raise PWM frequency to reduce audible motor whine.
  // Default analogWrite() frequency on arduino-esp32 is ~1000Hz.
  // analogWriteFrequency(FL_IN1, 20000);   // uncomment on core >= 3.x
}

void motorForward(int duty) {          // duty: 0-255
  analogWrite(FL_IN1, duty);           // PWM sets speed
  digitalWrite(FL_IN2, LOW);           // direction = forward
}

void motorReverse(int duty) {
  digitalWrite(FL_IN1, LOW);
  analogWrite(FL_IN2, duty);
}

void motorCoastStop() {
  digitalWrite(FL_IN1, LOW);
  digitalWrite(FL_IN2, LOW);
}

void motorBrakeStop() {
  // See Section 7: confirm your specific board supports this before relying on it.
  digitalWrite(FL_IN1, HIGH);
  digitalWrite(FL_IN2, HIGH);
}

void loop() {
  for (int duty = 0; duty <= 255; duty += 5) {
    motorForward(duty);
    delay(30);
  }
  delay(500);
  motorCoastStop();
  delay(1000);

  for (int duty = 0; duty <= 255; duty += 5) {
    motorReverse(duty);
    delay(30);
  }
  delay(500);
  motorBrakeStop();
  delay(1000);
}
```

**ESP32 (MicroPython):**

```python
"""
MX1508 / L298N-mini Dual H-Bridge Motor Driver - ESP32-S3 Example (MicroPython)
---------------------------------------------------------------------------------
PURPOSE:
    Same front-left motor channel demo as the Arduino version: forward,
    reverse, coast-stop, brake-stop, PWM speed ramp.

WIRING SUMMARY (ESP32-S3-WROOM-1 N16R8 -> Driver 1, channel A):
    GPIO10 -> FL IN1
    GPIO11 -> FL IN2
    Driver 1 VM        -> 6V boost-converter rail
    Driver 1 logic pin -> UNCONFIRMED, see Section 8
    GND                -> common ground

REQUIRED LIBRARY / FIRMWARE:
    None beyond stock MicroPython. Flash the official ESP32-S3 generic
    firmware (.bin) from micropython.org using esptool.py, e.g.:
        esptool.py --chip esp32s3 erase_flash
        esptool.py --chip esp32s3 write_flash -z 0x0 ESP32_S3_GENERIC.bin
    The 'machine' module used below is built into that firmware -
    no extra library install needed.
"""

from machine import Pin, PWM
import time

FL_IN1 = PWM(Pin(10))   # PWM-capable on virtually any ESP32 GPIO
FL_IN2 = PWM(Pin(11))

FL_IN1.freq(1000)       # 1kHz PWM; raise toward 20kHz to reduce audible whine
FL_IN2.freq(1000)

def motor_forward(duty):        # duty: 0-1023 with .duty(); 0-65535 with .duty_u16()
    FL_IN1.duty(duty)
    FL_IN2.duty(0)

def motor_reverse(duty):
    FL_IN1.duty(0)
    FL_IN2.duty(duty)

def motor_coast_stop():
    FL_IN1.duty(0)
    FL_IN2.duty(0)

def motor_brake_stop():
    # Confirm your specific board supports both-inputs-high as a brake state.
    FL_IN1.duty(1023)
    FL_IN2.duty(1023)

while True:
    for duty in range(0, 1024, 20):
        motor_forward(duty)
        time.sleep_ms(30)
    time.sleep_ms(500)
    motor_coast_stop()
    time.sleep_ms(1000)

    for duty in range(0, 1024, 20):
        motor_reverse(duty)
        time.sleep_ms(30)
    time.sleep_ms(500)
    motor_brake_stop()
    time.sleep_ms(1000)
```

**Raspberry Pi Pico (Arduino-Pico core, C++):**

```cpp
/*
  MX1508 / L298N-mini Dual H-Bridge Motor Driver - Raspberry Pi Pico Example
  (Arduino-Pico core by Earle F. Philhower, III)
  ---------------------------------------------------------------------------
  PURPOSE:
    Forward / reverse / coast-stop / brake-stop / PWM speed ramp on one
    motor channel, written for the Pico using the Arduino-style API.

  WIRING SUMMARY (Pico -> driver board, channel A):
    GP2 -> IN1
    GP3 -> IN2
    Separate battery/rail (NOT Pico's 3V3 or VBUS) -> driver VM
    GND -> common ground with Pico and motor supply

  REQUIRED LIBRARY / TOOLCHAIN:
    None beyond the "Raspberry Pi Pico/RP2040" board package
    (Arduino-Pico core, github.com/earlephilhower/arduino-pico),
    added via Arduino IDE Boards Manager additional-URL, then installed
    from Boards Manager. Uses only digitalWrite()/analogWrite().
*/

const int IN1 = 2;
const int IN2 = 3;

void setup() {
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  analogWriteFreq(2000);      // optional: raise PWM freq above audible whine range
}

void motorForward(int duty) {     // duty: 0-255 by default resolution
  analogWrite(IN1, duty);
  digitalWrite(IN2, LOW);
}

void motorReverse(int duty) {
  digitalWrite(IN1, LOW);
  analogWrite(IN2, duty);
}

void motorCoastStop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}

void motorBrakeStop() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, HIGH);
}

void loop() {
  for (int duty = 0; duty <= 255; duty += 5) {
    motorForward(duty);
    delay(30);
  }
  delay(500);
  motorCoastStop();
  delay(1000);

  for (int duty = 0; duty <= 255; duty += 5) {
    motorReverse(duty);
    delay(30);
  }
  delay(500);
  motorBrakeStop();
  delay(1000);
}
```

**Raspberry Pi Pico (MicroPython):**

```python
"""
MX1508 / L298N-mini Dual H-Bridge Motor Driver - Raspberry Pi Pico Example
(MicroPython)
---------------------------------------------------------------------------
PURPOSE:
    Forward / reverse / coast-stop / brake-stop / PWM speed ramp on one
    motor channel.

WIRING SUMMARY (Pico -> driver board, channel A):
    GP2 -> IN1
    GP3 -> IN2
    Separate battery/rail -> driver VM (never Pico's VBUS/3V3)
    GND -> common ground

REQUIRED LIBRARY / FIRMWARE:
    None beyond stock MicroPython. Flash the official Raspberry Pi Pico
    UF2 firmware from micropython.org / raspberrypi.com (hold BOOTSEL,
    drag-and-drop the .uf2 file onto the mass-storage drive that appears).
    The 'machine' module is built in - no extra library install needed.
"""

from machine import Pin, PWM
import time

IN1 = PWM(Pin(2))
IN2 = PWM(Pin(3))

IN1.freq(2000)
IN2.freq(2000)

def motor_forward(duty):        # duty: 0-65535 (duty_u16)
    IN1.duty_u16(duty)
    IN2.duty_u16(0)

def motor_reverse(duty):
    IN1.duty_u16(0)
    IN2.duty_u16(duty)

def motor_coast_stop():
    IN1.duty_u16(0)
    IN2.duty_u16(0)

def motor_brake_stop():
    IN1.duty_u16(65535)
    IN2.duty_u16(65535)

while True:
    for duty in range(0, 65536, 1300):
        motor_forward(duty)
        time.sleep_ms(30)
    time.sleep_ms(500)
    motor_coast_stop()
    time.sleep_ms(1000)

    for duty in range(0, 65536, 1300):
        motor_reverse(duty)
        time.sleep_ms(30)
    time.sleep_ms(500)
    motor_brake_stop()
    time.sleep_ms(1000)
```

---

### 7️⃣ Notes & Practical Tips

**Do:**
- Tie all grounds together — logic supply ground, motor supply ground, and microcontroller ground all need to share the same reference. A "floating" ground between the motor and logic power domains is one of the most common reasons a driver board appears to do nothing at all.
- Measure or estimate your motor's actual **stall current** before assuming a driver can handle it. Small BO-series gear motors can pull several times their free-running current when stalled (e.g., a wheel jammed against an obstacle) — this is the single most common way to cook a cheap driver board.
- Add a bulk/decoupling capacitor across the motor supply near the driver if you see erratic microcontroller resets when motors start — motor inrush current can sag the supply rail momentarily.
- Verify motor polarity/direction on the bench, one motor at a time, before final assembly. On a 4-motor skid-steer chassis it's easy to end up with one motor spinning "backward" relative to the others when commanded forward; a per-motor software direction-inversion flag is a common, simple fix.

**Don't:**
- Don't power the driver's motor-power (VM) pin from the microcontroller board's own 5V/3.3V regulator pin — use a separate battery pack or converter rail sized for the motors' real current draw.
- Don't drive IN1 and IN2 both HIGH unless you've confirmed — via datasheet or careful bench testing — that your specific board supports that combination as an intentional brake state. On some cheap clone boards this combination is undocumented/undefined and can stress the output stage.
- Don't assume a "PWM works" test at no load proves the driver can handle your real load — always test under the motor's actual working conditions, including a deliberate stall test if your application risks stalling (e.g., an obstacle-navigating rover).

**Common beginner mistakes:**
- Assuming every board labeled "L298N mini" performs identically to a full-size, well-cooled L298N reference design — many mini boards use thinner PCB traces and no proper heatsink, and will throttle or overheat well below the bare IC's absolute datasheet maximum current.
- Forgetting that the driver's own voltage drop reduces the effective motor voltage. An L298N-mini board can eat roughly 2V out of the supply, so a "6V" motor rail might only deliver something closer to 4V at the motor terminals — noticeably less speed and torque than expected from the label on the battery.
- Using too low a PWM frequency (a few hundred Hz or less), which makes the motor coil audibly buzz or whine at the switching rate. Raising the frequency (ideally toward or above 20kHz, near the top of human hearing) usually cures this — but check the specific driver IC's maximum practical switching frequency first, since older bipolar drivers like the L298N have a lower ceiling than modern MOSFET drivers.
- Mixing up "channel A/B" board silkscreen labels with the actual OUT-pin numbering — always confirm with a multimeter or a slow, low-speed test before wiring a full drivetrain.

**Voltage/current/timing warnings:**
- Never exceed the board's absolute maximum motor-supply voltage, even momentarily.
- Never exceed the per-channel current rating beyond the datasheet's stated peak duration — "peak" current figures are typically for brief pulses only, not sustained operation.
- Avoid slamming directly from full-forward PWM to full-reverse PWM at high duty cycle; briefly commanding a coast-stop before reversing reduces the mechanical shock and the brief current spike that can occur as the motor's back-EMF momentarily fights the newly applied opposite-direction voltage.

---

### 8️⃣ Flaws, Limitations, and What's Missing

| Known flaw | Why it matters | Mitigation |
|---|---|---|
| Linear/bipolar output stage (L298N) wastes power as heat | The ~2V combined saturation drop means real power is dissipated in the driver chip itself rather than doing useful work on the motor — worse the higher the current, and especially costly on battery-powered mobile robots | Use a modern MOSFET-based driver (DRV8833, TB6612FNG) when efficiency or battery runtime matters — see Section 9 |
| MX1508's low current ceiling | Easy to exceed with a stalled BO-series gear motor (stall currents of 0.5–1.5A+ are common depending on gearing/voltage), risking silent overheating or IC failure | Measure/estimate stall current before committing to MX1508; prefer an L298N-mini board or a modern driver for anything beyond very light loads |
| No current sensing/feedback on either chip family | Software has no electrical way to detect a stalled or overloaded motor; stall detection must be inferred indirectly (encoder feedback, RPM timeout, etc.) | Add external current-sense hardware (shunt resistor + amplifier, or a driver IC with a built-in current-sense pin) if stall detection matters for the application |
| No over-current or thermal-shutdown protection on cheap clone boards | A stalled motor or a wiring short can overheat and destroy the driver silently, with no automatic cutoff | Add your own fusing or current limiting, or move to a driver IC that documents built-in thermal/over-current protection |
| No galvanic isolation between logic and motor grounds | Motor electrical noise (brush/commutation noise) can couple back into the shared ground plane, occasionally causing logic-side glitches on noisy motors | Add ground-plane decoupling capacitors near the driver; route motor wiring away from sensitive signal wiring; consider ferrite beads on motor leads for particularly noisy motors |
| **This project's undocumented logic-supply pin (specific real gap)** | The I.R.O.N. build's wiring notes specify motor power (the 6V boost-converter rail) for VM on both driver modules, but do **not** specify what feeds each module's separate logic-supply pin. Two concrete risks follow from this: (1) if these are L298N-mini boards with a jumper-selectable onboard 5V regulator fed from VM, that regulator typically needs several volts of headroom above 5V to regulate cleanly — at only 6V VM, that headroom is marginal to insufficient, so the regulator may not produce a clean, stable 5V; (2) even where 5V logic is supplied correctly, it must be explicitly confirmed compatible with the ESP32-S3's 3.3V GPIO output — both chip families' datasheets specify logic-HIGH thresholds comfortably below 3.3V, so this is *likely* fine, but "likely fine" is not the same as *confirmed* for the exact board in hand | **Resolve before wiring:** identify exactly which pin(s) on each purchased board are logic-supply vs. motor-supply; feed logic from a separate, stable 3.3V or 5V rail if at all possible (recommended over relying on an onboard regulator fed by only 6V); and bench-verify with a multimeter/logic analyzer that a 3.3V GPIO HIGH is reliably read as a valid HIGH by the specific boards purchased |

**When NOT to use these drivers:** motors with a realistic sustained or stall current above the driver's rated capacity (large 12V+ gearmotors well beyond small hobby BO motors); applications that need current sensing or built-in over-current/thermal protection (safety-critical designs, or anywhere driving an expensive motor); battery-efficiency-critical designs (drones, long-runtime mobile robots) where the roughly 2V+ drop and resistive/switching losses meaningfully cut usable runtime; and anywhere requiring precise closed-loop current or torque control, which these open-loop drivers cannot provide on their own.

---

### 9️⃣ Comparison

| Aspect | MX1508 / L298N-mini | Modern MOSFET driver (DRV8833, TB6612FNG) |
|---|---|---|
| Switching element | Bipolar transistors (L298N) or a small bipolar-style output stage (MX1508) | Low-Rds(on) MOSFETs |
| Typical voltage drop | L298N ~2V combined; MX1508 lower but still notable at higher current | Often well under 0.5V combined at moderate currents — much less voltage "wasted" in the driver |
| Per-channel current | L298N ~2A continuous (brief peaks higher); MX1508 ~0.8A continuous | DRV8833 ~1.5A continuous (2A peak); TB6612FNG ~1.2A continuous (3.2A peak) — roughly comparable to or better than L298N in a much smaller package |
| Efficiency | Lower — resistive/bipolar losses turn into real heat, especially at higher currents | Notably higher — less wasted heat, longer battery runtime for the same motor work |
| Built-in protection | Typically none beyond passive flyback diodes | Often includes thermal shutdown, undervoltage lockout, and cross-conduction protection built into the IC |
| Price / size | Very cheap, widely available; L298N boards are physically larger (plus heatsink), MX1508 boards are tiny | Slightly higher cost; small SMD breakout boards, no heatsink needed |
| Logic supply arrangement | L298N-mini boards need a separate logic-supply pin fed correctly (a real gotcha — see Section 8); MX1508 shares one supply, simpler but voltage-limited | Typically simpler and more forgiving single/dual-rail logic schemes |

**Recommendation:**
- Pick **MX1508** for the cheapest possible small-toy-motor projects where current draw is confidently under ~0.8A per channel and efficiency/heat don't matter — simple demo bots, first learning projects.
- Pick **L298N-mini** when you need a bit more current headroom (~1–2A per channel), want the option of separate ENA/ENB PWM control, don't mind the larger size/heat/voltage-drop tradeoffs, or — as in this I.R.O.N. project — it's simply what's already specified in the build's BOM.
- Pick a **DRV8833 or TB6612FNG** for any *new* design not constrained by an existing BOM or parts bin, whenever efficiency, battery runtime, smaller footprint, or built-in protection matter more than the lowest possible sticker price.

---

### 🔟 Demo Project Ideas

1. **Basic 2WD/4WD rover forward/reverse/turn demo.** Drive matching motors forward together, reverse together, and differential-steer by running the left and right sides at different speeds or opposite directions — directly usable as a first smoke test on this I.R.O.N. skid-steer chassis.
2. **PWM speed-ramp motor test bench.** Use the ramp code from Section 6 together with a multimeter and, ideally, a simple tachometer to characterize a specific gear motor's speed-vs-duty-cycle curve and measure its real stall current — directly informs whether MX1508 or L298N-mini is actually sufficient for that motor (ties straight back to the stall-current flaw in Section 8).
3. **Joystick-controlled tank-drive robot.** Read an analog joystick (or a pair of potentiometers) on the microcontroller's ADC and map stick position to left/right motor PWM duty cycle and direction, for classic teleoperated tank-drive control.
4. **Line follower using differential motor speed.** IR/photodiode line sensors feed a simple proportional control loop that speeds up one side and slows the other to steer along a line — no steering servo needed, since it's the same differential-steering principle already used by this chassis.
5. **Small conveyor or winch with brake-on-stop behavior.** Deliberately use the coast-vs-brake distinction from Sections 4 and 6: a winch or conveyor holding a lifted weight benefits from an active brake command on stop rather than simply cutting power, since coasting would let gravity or momentum continue moving the mechanism.
6. **Bonus — obstacle-avoidance demo.** Combine an ultrasonic or IR distance sensor with the 4-motor differential drive to implement simple reactive obstacle avoidance, a natural next step once the base drivetrain from this component is validated.

**Summary:** MX1508/L298N-mini drivers are best suited to low-cost, low-to-moderate current brushed DC motor control for hobby and educational robotics — particularly when an existing BOM already specifies one of these families, as in this I.R.O.N. build, or when budget and parts-bin availability matter more than efficiency. They suit beginners learning H-bridge and motor-driver fundamentals, and hobbyists building small skid-steer or 2WD/4WD rovers with small gear motors. Before choosing one, weigh: the *measured* stall current of your actual motors against the board's *real* (not just advertised) current rating, whether the extra voltage drop and heat loss fit your voltage and runtime budget, whether the application needs current sensing or protection features these boards don't offer, and — specific to this project — resolving the undocumented logic-supply-pin wiring gap in Section 8 before powering anything up.


---

# I.R.O.N. Component Reference — VL53L0X Time-of-Flight Sensor & PCA9685 PWM Driver

Both parts covered here are included as **general I2C reference material** rather than as a description of I.R.O.N.'s current live wiring — neither is actually on I.R.O.N.'s bus today (the robot's real distance sensor is an HC-SR04 ultrasonic sensor on GPIO41/42, and its two neck servos are driven by direct GPIO hardware PWM, not a PCA9685), so there is no shared I2C bus "inside I.R.O.N." for peripherals at all right now. They're grouped together here because they're a natural pairing for anyone *building* a bus like this: the VL53L0X is a common choice for a robot's "eye" for obstacle distance, and the PCA9685 is the standard go-to once a project needs to drive more servos ("muscles") than a microcontroller has spare PWM pins for. Because they'd share a bus in that kind of build, I2C fundamentals are introduced once (in the VL53L0X's "How It Works" section) and referenced briefly in the PCA9685's.

---

## VL53L0X — Time-of-Flight Laser Distance Sensor

### 1️⃣ Overview

The VL53L0X is a miniature **laser-ranging (time-of-flight) distance sensor** made by **STMicroelectronics (ST)**. In plain terms: it shines an invisible, low-power laser pulse at whatever is in front of it and measures how long the light takes to bounce back, then converts that time into a millimeter-accurate distance reading — all inside a chip smaller than a grain of rice, reported over I2C as a simple number.

**What it does, simply:** point it at something, ask it over I2C "how far away is that?", and it answers in millimeters, dozens of times per second.

**Typical uses:** short-range obstacle detection on robots, "hand-wave" gesture sensing, proximity-based screen wake/dim on phones and laptops, drone altitude hold at low altitude, liquid-level and bin-fill sensing, industrial part-presence detection, and — as in this project — a lightweight single-point "how close is the wall/obstacle in front of me" sensor mounted on a pan/tilt head.

**History and why it exists:** Before parts like the VL53L0X existed, hobbyists and even many commercial products relied on two much older techniques for short-range distance sensing: **IR-reflectance sensors** (an LED shines infrared light and a photodiode/phototransistor measures how much bounces back — e.g., the classic Sharp GP2Y0A21) and **ultrasonic sensors** (a speaker/microphone pair times a sound echo, e.g., the HC-SR04). Both have real weaknesses: IR-reflectance sensors don't actually measure distance directly — they infer it from reflected light *intensity*, which is heavily distorted by the target's color, texture, and angle (a black sock reads "farther away" than a white wall at the same true distance). Ultrasonic sensors measure real time-of-flight but of *sound*, which is slow, has a wide/inconsistent beam, is disturbed by soft/absorbent materials, and is sensitive to air temperature and humidity.

ST's answer, developed under their **"FlightSense"** technology brand, was to put a genuine laser emitter and a matching single-photon receiver array on one small silicon/optical module, then do all the timing math on-chip, so the sensor hands back an actual, calibrated distance value instead of a raw analog voltage the host has to interpret. The VL53L0X (released to the market around 2016) was one of the first commercially accessible, low-cost, single-chip ToF ranging sensors of this kind, and it kicked off ST's broader "VL5" ToF sensor family — later members include the longer-range VL53L1X, and further generations such as the VL53L3CX, VL53L4CD, and multi-zone "imaging" sensors like the VL53L5CX/VL53L7CX that return a small grid of distances instead of one point. The "VL" prefix is ST's general optical-sensor naming convention (VCSEL/photonics-based Vertical-something Laser lineage); "53L0X" identifies this specific ranging-sensor generation.

### 2️⃣ Key Specifications

| Parameter | Value |
|---|---|
| Manufacturer | STMicroelectronics |
| Communication interface | I2C (Standard 100 kHz / Fast mode 400 kHz), default address `0x29` |
| Operating voltage (bare die) | 2.6 V – 3.5 V (most breakout boards add a regulator/level-shifter accepting 3–5 V in) |
| Current consumption | ~20 mA average while actively ranging (brief higher current spikes during laser pulses); a few µA in standby/shutdown (XSHUT held low) |
| Ranging distance | Up to ~2 m in "long range" mode under favorable (dark, high-reflectance target) conditions; ~1.2 m typical usable range in default mode |
| Accuracy | Roughly ±3% of reading under good conditions (varies with target color/reflectivity/angle and ambient light) |
| Field of view (FOV) | ~25° (fixed cone — this is a single-point sensor, not a scanning one) |
| Update / ranging rate | ~20 ms – 33 ms per reading depending on mode (roughly 20–50 Hz); configurable "timing budget" trades speed for accuracy |
| Supported ranging modes | Default range, High accuracy, Long range, High speed (via ST API "timing budget" and VCSEL period settings) |
| Package | Tiny optical LGA module, ~4.4 × 2.4 × 1.4 mm, integrated cover glass over the emitter/receiver optics |
| Standout feature | **True laser time-of-flight ranging** — measures actual photon flight time, not reflected-light intensity like older IR-reflectance sensors, giving much more consistent accuracy across different target colors/materials |

### 3️⃣ Pinout

Most hobbyists use a breakout board (Adafruit, Pololu, or generic "GY-VL53L0X" modules) rather than the bare chip. Typical breakout pinout:

| Pin | Function | Electrical notes |
|---|---|---|
| VIN / VCC | Power input | Board-dependent; many breakouts accept 3.3–5 V thanks to an onboard regulator, but confirm your specific board — the bare sensor die itself is 2.6–3.5 V only |
| GND | Ground | Common ground with the microcontroller |
| SCL | I2C clock line | 3.3 V logic on the sensor side; needs a pull-up resistor to the sensor's logic voltage |
| SDA | I2C data line | 3.3 V logic on the sensor side; needs a pull-up resistor to the sensor's logic voltage |
| GPIO1 / INT | Interrupt output (optional) | Open-drain, active-low by default; only needed if you use threshold-interrupt ranging instead of polling; leave unconnected if unused |
| XSHUT | Shutdown / hardware reset, **active-low** | Pull low to force the sensor into hardware standby (no ranging, lowest power); must be high (tied to 3.3 V or driven by a GPIO) for the sensor to boot and respond on I2C. This is the "fixed-strap" pin used for multi-sensor address assignment — see Notes |

In I.R.O.N., **XSHUT is wired directly to 3.3 V** (not to a GPIO), so the sensor is always enabled and never held in reset. That's a valid simplification here because there is only one VL53L0X on the bus — no need to sequence power-up/address-reprogramming the way you would with multiple VL53L0X units sharing a bus (see Section 7).

### 4️⃣ How It Works

**I2C bus basics (applies to both components if wired onto a shared bus together):** I2C is a two-wire communication bus — **SDA** (data) and **SCL** (clock) — that lets a microcontroller ("master") talk to many chips ("slaves/peripherals") using only those two shared wires, as long as each chip has a unique **address** (a 7-bit number, like `0x29` for the VL53L0X or `0x40` for the PCA9685). Think of it like a party line telephone: everyone shares the same two wires, but the master "calls out" a specific address first, and only the chip that recognizes its own address responds — everyone else stays silent. Because SDA and SCL are **open-drain** lines (chips can only pull them low, not drive them high), the bus needs **pull-up resistors** (typically 2.2 kΩ–4.7 kΩ) to a logic-high voltage (3.3 V here) so the lines return to "high" when nothing is pulling them low. Microcontrollers usually have very weak internal pull-ups (tens of kΩ) meant only for a single, short, lightly-loaded bus — with two or more devices and real wiring capacitance sharing one bus, **external pull-up resistors are required**, not optional.

**How the VL53L0X measures distance:** Instead of guessing distance from how *bright* a reflection looks (like an IR-reflectance sensor does), the VL53L0X actually times how *long* light takes to travel.

1. A tiny **VCSEL (Vertical-Cavity Surface-Emitting Laser)** inside the module fires extremely short, invisible (~940 nm, near-infrared) laser pulses out through the cover-glass lens.
2. Those photons travel to the nearest object in the ~25° cone in front of the sensor, bounce off it, and some travel back to the module.
3. A **SPAD (Single-Photon Avalanche Diode) array** — essentially a tiny grid of ultra-sensitive photon detectors — catches the returning photons.
4. On-chip timing circuitry measures the elapsed time between "pulse sent" and "photons received," and since light travels at a known, constant speed, that elapsed time converts directly into a distance (distance = speed of light × time ÷ 2, accounting for the round trip).
5. ST's ranging algorithm (running on the sensor's internal logic) filters noise, applies calibration data, and hands the host microcontroller a clean millimeter value and a status/confidence code over I2C — no analog-to-digital conversion or lookup-table guessing required on the microcontroller's side.

**Analogy:** an old IR-reflectance sensor is like judging how far away a wall is by how loud your voice sounds when you shout at it — the "loudness" depends as much on what the wall is made of as on distance. The VL53L0X is like using a stopwatch to time an echo — a much more direct and universal measurement, largely independent of what color paint is on that wall.

This is exactly why the VL53L0X is much more consistent across different colored or textured surfaces than a basic analog IR-reflectance sensor: it's measuring *time*, not *reflected brightness*. It still has a real weak spot, though — very dark, glossy, or steeply angled surfaces absorb or specularly deflect the laser pulse away from the receiver instead of bouncing it straight back, so the sensor gets too few returning photons and its reading becomes noisy, delayed, or simply times out. (More in Sections 7–8.)

### 5️⃣ Wiring with Microcontrollers

All three platforms below have dedicated I2C hardware (an I2C peripheral accessed through a "Wire"-style library), so no software/bit-banged I2C is needed. **Every wiring option below still requires external pull-up resistors (~2.2 kΩ–4.7 kΩ) from SDA and SCL to the logic-supply voltage** if they aren't already present on your breakout board (many breakout boards, including common VL53L0X modules, include their own onboard pull-ups — check before adding a second set, since stacking multiple pull-up pairs on one bus makes them too strong and can distort the signal).

**Arduino Uno / Nano (ATmega328-based):**

| VL53L0X pin | Arduino pin | Notes |
|---|---|---|
| VIN | 5V (or 3.3V if your specific breakout requires it — check its regulator) | |
| GND | GND | |
| SCL | A4/A5 header... actually **A5** | Hardware I2C clock; Uno/Nano fix I2C to A4/A5 |
| SDA | **A4** | Hardware I2C data |
| XSHUT | 5V/3.3V or a spare digital pin | Tie high to keep sensor always on, or drive from a GPIO for reset/address control |
| GPIO1/INT | Not connected (optional) | Only needed for interrupt-driven ranging |

**ESP32-S3 (generic example wiring):** *(Note: on the current I.R.O.N. build, GPIO8/GPIO9 are used as direct hardware-PWM outputs for the neck pan/tilt servos, not as an I2C bus — I.R.O.N. does not currently carry a VL53L0X or any I2C peripheral bus at all; its real distance sensor is an HC-SR04 ultrasonic sensor on GPIO41/42. The pins below are a generic, otherwise-unused-pin example for readers wiring a VL53L0X onto an ESP32-S3 of their own.)*

| VL53L0X pin | ESP32-S3 pin | Notes |
|---|---|---|
| VIN | 3.3V | ESP32 is a 3.3 V-native part |
| GND | GND | |
| SCL | e.g. **GPIO9** (any free GPIO) | Bus clock — set in firmware via `Wire.begin(SDA, SCL)` since ESP32 I2C pins are software-assignable, not fixed; pick GPIOs that are actually free on your build |
| SDA | e.g. **GPIO8** (any free GPIO) | Bus data |
| XSHUT | 3.3V (direct) | Sensor always enabled — fine as long as it's the only ToF sensor on the bus |
| GPIO1/INT | Not connected (unused in this example) | |
| — | External 2.2–4.7 kΩ pull-ups, SDA & SCL to 3.3V | **Required** whenever the bus has more than one device (e.g., a PCA9685 sharing it); ESP32 internal pull-ups are too weak for a multi-device bus |

**Raspberry Pi Pico (RP2040):**

| VL53L0X pin | Pico pin | Notes |
|---|---|---|
| VIN | 3V3 (OUT) | Pico's I2C logic and the 3V3 rail are 3.3 V |
| GND | GND | |
| SCL | **GPIO5** (I2C0 SCL, common default) | RP2040 I2C pins are flexible across several GPIOs via alternate function — GPIO4/5 is a common default pairing |
| SDA | **GPIO4** (I2C0 SDA, common default) | |
| XSHUT | 3V3 or a spare GPIO | |
| GPIO1/INT | Not connected (optional) | |

### 6️⃣ Example Code

**Arduino Uno/Nano — C++**

```cpp
// Purpose: Poll a VL53L0X for distance and print mm readings over Serial.
// Wiring: VIN->5V, GND->GND, SDA->A4, SCL->A5, XSHUT->5V (always enabled).
// Library: "Adafruit VL53L0X" — install via Arduino IDE Library Manager
//          (Sketch > Include Library > Manage Libraries... > search "Adafruit VL53L0X").
#include <Wire.h>
#include "Adafruit_VL53L0X.h"

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

void setup() {
  Serial.begin(9600);
  while (!Serial) { delay(1); }

  // begin() initializes I2C comms and loads factory calibration from the sensor
  if (!lox.begin()) {
    Serial.println(F("Failed to boot VL53L0X - check wiring/address"));
    while (1) { delay(10); }
  }
  Serial.println(F("VL53L0X ready"));
}

void loop() {
  VL53L0X_RangingMeasurementData_t measure;

  // Blocking single-shot ranging measurement (false = don't print debug info)
  lox.rangingTest(&measure, false);

  // RangeStatus == 4 means "out of range" / invalid reading
  if (measure.RangeStatus != 4) {
    Serial.print("Distance (mm): ");
    Serial.println(measure.RangeMilliMeter);
  } else {
    Serial.println("Out of range");
  }

  delay(100); // simple polling rate; adjust to taste
}
```

**ESP32-S3 — C++ (Arduino framework, generic example GPIOs/address)**

```cpp
// Purpose: Read VL53L0X distance over I2C on a generic example bus (GPIO8/GPIO9).
// NOTE: These pins are illustrative only -- on I.R.O.N. itself, GPIO8/GPIO9 are used
//       as direct hardware-PWM outputs for the neck pan/tilt servos, not I2C. I.R.O.N.
//       does not currently carry a VL53L0X or any I2C peripheral bus.
// Wiring: VIN->3.3V, GND->GND, SDA->GPIO8, SCL->GPIO9, XSHUT->3.3V.
//         External 2.2-4.7k pull-ups required on SDA/SCL to 3.3V (shared with PCA9685, if present).
// Library: "Adafruit VL53L0X" — Arduino IDE Library Manager, same library as above.
#include <Wire.h>
#include "Adafruit_VL53L0X.h"

#define SDA_PIN 8
#define SCL_PIN 9
#define VL53L0X_ADDR 0x29 // default address, unchanged (only ToF sensor on this bus)

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

void setup() {
  Serial.begin(115200);
  delay(200);

  // ESP32 lets you choose I2C pins in software (unlike fixed-pin AVR boards)
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!lox.begin(VL53L0X_ADDR, false, &Wire)) {
    Serial.println("Failed to boot VL53L0X");
    while (1) { delay(10); }
  }
  Serial.println("VL53L0X ready on shared I2C bus");
}

void loop() {
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  if (measure.RangeStatus != 4) {
    Serial.printf("Distance: %d mm\n", measure.RangeMilliMeter);
  } else {
    Serial.println("Out of range");
  }
  delay(100);
}
```

**ESP32-S3 — MicroPython**

```python
# Purpose: Read VL53L0X distance over I2C on GPIO8 (SDA) / GPIO9 (SCL).
# Wiring: same as project bus - VIN->3.3V, GND->GND, SDA->GPIO8, SCL->GPIO9, XSHUT->3.3V.
#         External pull-ups (2.2-4.7k to 3.3V) required on SDA/SCL.
# Module: a community "vl53l0x" MicroPython driver (single .py file). Not always
#         in the mip package index by that exact name - either:
#           1) mip.install("github:<author>/<repo>")  from a REPL with network access, or
#           2) copy the driver's .py file to the board's filesystem (e.g. with Thonny)
#         and import it as shown below. Check the driver's own README for exact
#         method names if they differ slightly from this example.
from machine import Pin, I2C
import time
import vl53l0x  # community driver module - see note above

i2c = I2C(0, scl=Pin(9), sda=Pin(8), freq=400000)  # 400kHz I2C ("Fast mode")

tof = vl53l0x.VL53L0X(i2c)   # default address 0x29
tof.start()                  # begin continuous ranging

while True:
    distance_mm = tof.read()
    print("Distance (mm):", distance_mm)
    time.sleep_ms(100)
```

**Raspberry Pi Pico — C++ (Arduino-Pico core)**

```cpp
// Purpose: Same VL53L0X polling demo, targeting Pico's I2C0 on GPIO4/GPIO5.
// Wiring: VIN->3V3, GND->GND, SDA->GPIO4, SCL->GPIO5, XSHUT->3V3.
// Library: "Adafruit VL53L0X" — same Arduino library; Arduino-Pico core supports it
//          because it provides a compatible Wire/TwoWire implementation.
#include <Wire.h>
#include "Adafruit_VL53L0X.h"

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

void setup() {
  Serial.begin(115200);

  // Arduino-Pico core: explicitly assign I2C0 pins before begin()
  Wire.setSDA(4);
  Wire.setSCL(5);
  Wire.begin();

  if (!lox.begin()) {
    Serial.println("Failed to boot VL53L0X");
    while (1) { delay(10); }
  }
}

void loop() {
  VL53L0X_RangingMeasurementData_t measure;
  lox.rangingTest(&measure, false);

  if (measure.RangeStatus != 4) {
    Serial.print("Distance (mm): ");
    Serial.println(measure.RangeMilliMeter);
  } else {
    Serial.println("Out of range");
  }
  delay(100);
}
```

**Raspberry Pi Pico — MicroPython**

```python
# Purpose: VL53L0X distance polling on the Pico, using I2C0 on GPIO4/GPIO5.
# Wiring: VIN->3V3, GND->GND, SDA->GPIO4, SCL->GPIO5, XSHUT->3V3.
# Module: same community "vl53l0x" driver as the ESP32 MicroPython example -
#         copy the .py file to the Pico's filesystem (e.g. via Thonny) or mip.install
#         it if the author publishes a mip-compatible package.
from machine import Pin, I2C
import time
import vl53l0x

i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)

tof = vl53l0x.VL53L0X(i2c)
tof.start()

while True:
    print("Distance (mm):", tof.read())
    time.sleep_ms(100)
```

### 7️⃣ Notes & Practical Tips

- **Do** add external pull-up resistors (2.2 kΩ–4.7 kΩ) on SDA and SCL when sharing the bus with another device — forgetting this is the single most common "sensor not detected" / "random I2C errors" beginner mistake.
- **Do** check `measure.RangeStatus` (or your driver's equivalent status/validity flag) — don't blindly trust every distance number; a status other than "valid" means the reading is unreliable.
- **Don't** assume it works like an IR-reflectance sensor: it will still misbehave on **very dark/black surfaces** (absorbs the laser, too few photons return), **glossy/mirror-like surfaces** (specular reflection bounces the beam away instead of back), and **steep viewing angles** (the beam glances off instead of bouncing back) — expect noisy, missing, or "max range" readings in these cases.
- **Don't** forget the 25° FOV is fixed and fairly wide up close but still a single averaged point — it cannot distinguish "small object dead center" from "something at the edge of the cone"; don't expect scanning/imaging behavior from one sensor.
- **Address conflicts:** if you ever add a *second* VL53L0X to the same bus, both boot at the same default address (`0x29`) and will collide. The fix is to hold one sensor's XSHUT pin low (via GPIO, not tied to 3.3V) at boot, initialize the other and reassign its address in software, then release the first sensor's XSHUT and initialize it at the default address. This project sidesteps that entirely by having only one VL53L0X, hence XSHUT is safely hardwired straight to 3.3V.
- **Timing:** ranging isn't instantaneous — depending on mode, a reading takes ~20–33 ms; don't poll faster than the sensor can physically produce new data, and don't block your main loop excessively while waiting if you also need to service other real-time tasks (e.g., motor control).
- **Power:** double-check your breakout's actual input voltage tolerance before assuming "5V is fine" — the bare sensor die is 2.6–3.5 V only.

### 8️⃣ Flaws, Limitations, and What's Missing

| Limitation | Why it matters |
|---|---|
| Narrow ~25° field of view | It's a **single-point** rangefinder, not a scanning/imaging sensor — it tells you "something is X mm away somewhere in this cone," not where within the cone or how wide the obstacle is |
| Limited range (~1.2–2 m depending on mode/conditions) | Not suitable for medium/long-range obstacle mapping; a robot needing to "see" several meters ahead needs a different sensor (e.g., LiDAR, VL53L1X, or ultrasonic array) |
| Struggles with black/glossy/angled targets | Low-reflectance or specular surfaces return too few photons for a confident reading — false "out of range" or noisy results are common in real environments (dark furniture, glass, mirrors, steep wall angles) |
| Fixed default I2C address | Multi-sensor setups need careful XSHUT-based address reassignment at boot; not "plug and play" the way address-pin-selectable chips are |
| No wide-area coverage | A single unit gives no information about obstacles outside its narrow cone — moving/rotating it (e.g., on a pan/tilt head, as in this project) is often necessary to build any sense of surroundings |

**When not to use it:** don't rely on a single VL53L0X for wide-FOV obstacle mapping, room-scale distance sensing, or scanning a wide arc without physically moving the sensor — it answers "how far is the nearest thing directly ahead," nothing more.

### 9️⃣ Comparison

**VL53L0X vs. HC-SR04 (ultrasonic):**

| | VL53L0X | HC-SR04 |
|---|---|---|
| Ranging principle | Laser time-of-flight (light) | Sound (ultrasonic echo) time-of-flight |
| Interface | I2C (shares a bus, easy to add multiple sensors with address remapping) | 2 discrete digital GPIO pins (Trigger/Echo), one sensor per pin pair |
| Beam behavior | Narrow, fairly consistent ~25° cone | Wider, less consistent cone with side lobes; beam shape varies by unit |
| Accuracy on soft/angled/varied-color targets | Generally good except black/glossy/steep-angle targets | Poor on soft/sound-absorbing materials (foam, fabric); less affected by color |
| Minimum range | Very short (a few cm) | Has a real minimum range (~2 cm typical, but reliable readings usually need more) |
| Speed / update rate | ~20–33 ms per reading | Similar or slower per ping (~tens of ms), and datasheets often recommend gaps between pings to avoid echo interference |
| Cost | Low-cost but pricier than HC-SR04 | Extremely cheap |
| Environmental sensitivity | Largely unaffected by temperature/humidity | Speed of sound (and thus reading) shifts with temperature/humidity |

**vs. newer ST ToF sensors:** the **VL53L1X** is effectively the VL53L0X's successor — longer range (up to ~4 m) and an adjustable field of view/region-of-interest via SPAD subsetting. Newer still, parts like the **VL53L4CD** represent a further sensor generation aimed at cost-effective, fast, short/medium-range ranging with improved ambient-light immunity. For a simple point-and-read obstacle sensor on a hobby budget, the VL53L0X remains a very well-documented, inexpensive, "good enough" choice; reach for the VL53L1X/VL53L4CD family when you need more range or more control over the sensing cone.

**Recommendation:** pick the VL53L0X for short-range, single-point, indoor obstacle/proximity sensing where surface color consistency matters (e.g., robot obstacle avoidance, gesture sensing, presence detection). Pick an ultrasonic sensor like the HC-SR04 when budget is the top priority and you don't need I2C bus sharing. Step up to VL53L1X/VL53L4CD or a proper LiDAR/imaging ToF sensor when you need longer range or wider situational awareness.

### 🔟 Demo Project Ideas

1. **Parking-sensor buzzer/LED rig** — beep faster or light more LEDs as an object gets closer, just like a car's rear parking sensor.
2. **Simple autonomous obstacle-avoiding robot** — stop or turn when the VL53L0X reports a distance below a threshold (the core behavior this sensor plays in I.R.O.N.).
3. **Gesture-distance "theremin"** — map live distance readings to musical pitch or volume for a hand-wave instrument.
4. **Pan/tilt scanning distance mapper** — mount the sensor on two servos (driven by a PCA9685) and sweep it to build a crude point-by-point "radar" sweep, compensating for its narrow FOV by physically moving it — exactly the pan/tilt head approach used in this project.
5. **Non-contact fill-level sensor** — mount facing down into a bin/tank and track how the measured distance to the surface changes as it fills or empties.
6. **Smart lid/hatch trigger** — open a servo-driven lid or door automatically when an object (like a hand) is detected within range, a simple, popular pairing of this sensor with a servo actuator.

**Summary:** the VL53L0X is best used as a compact, inexpensive, single-point "is something close in front of me" sensor for indoor robotics, gesture sensing, and proximity triggers. It's a great first ToF sensor for beginners because the Adafruit library and I2C interface make it plug-and-play, but choose it with the understanding that it is not a scanning or wide-FOV sensor, and budget for unreliable readings on dark, glossy, or steeply angled surfaces — pan/tilt mounting (as in this project) is a common, effective way to work around its narrow field of view.

---

## PCA9685 — 16-Channel I2C PWM/Servo Driver

### 1️⃣ Overview

The PCA9685 is a **dedicated PWM-signal-generator chip**: you tell it, over I2C, what pulse pattern you want on each of its 16 output channels, and it generates and continuously maintains all 16 of those PWM signals in hardware — freeing the host microcontroller from having to do it in software. In plain terms: instead of your microcontroller juggling the precise timing needed to move 16 servos (or dim 16 LEDs) all at once, you hand that job to a small, purpose-built chip that does nothing else.

**What it does, simply:** send it a couple of I2C commands per channel ("channel 0: turn on at time X, turn off at time Y, repeat forever"), and it outputs a stable, continuously repeating PWM waveform on that pin — completely independent of whatever else your microcontroller's main program is doing.

**Typical uses:** multi-servo robots (robotic arms, hexapod/quadruped legs, pan/tilt camera mounts), RC-style servo banks, RGB/LED brightness and color control, and animatronics (moving eyes, jaws, props). It's covered here as general reference for any project needing more servos/PWM channels than a microcontroller has spare pins for — I.R.O.N. itself does not use one; its two neck servos are driven by direct GPIO hardware PWM instead (see the Micro Servo Motor section above).

**History and why it exists:** The chip was originally developed by **Philips Semiconductors** as an **LED driver/dimmer IC** — its native job is producing many independent, precisely-timed PWM channels to dim LEDs smoothly, which is a very similar timing problem to driving hobby servos (both are "give me a stable repeating pulse with a controllable on/off ratio, on many channels at once" problems). When Philips spun off its semiconductor division into **NXP Semiconductors** in 2006, the PCA9685 continued and became one of NXP's most widely used parts in this space. It was quickly adopted by the hobby-electronics and maker community (popularized in easy-to-use breakout form by companies like Adafruit) specifically *because* most microcontrollers only have a handful of hardware PWM-capable pins, and generating many stable PWM signals in software ("software PWM," toggling pins on a timer interrupt) eats CPU time and gets jittery as you add more channels. A dedicated PWM IC offloads that entire job: the microcontroller just sends short I2C messages, and the PCA9685's own internal oscillator and per-channel counters handle the actual waveform generation continuously and precisely, with zero ongoing CPU attention required.

### 2️⃣ Key Specifications

| Parameter | Value |
|---|---|
| Manufacturer | NXP Semiconductors (originally developed by Philips Semiconductors) |
| Communication interface | I2C (Standard/Fast mode), default address `0x40` |
| Channel count | **16 independent PWM outputs** per chip |
| PWM resolution | **12-bit** (4096 steps per cycle) per channel |
| PWM frequency range | Programmable, roughly **24 Hz – 1526 Hz** (typical servo usage: ~50 Hz) |
| Logic supply voltage (VCC) | ~2.3 V – 5.5 V (device logic/I2C side) |
| Output-stage supply (V+) | Separate pin, breakout boards commonly rate it up to ~6 V, used to power the servo rail — **not** the same pin or voltage domain as VCC |
| Current consumption (chip itself) | Only a few mA for logic/I2C operation — the chip does **not** supply servo motor current itself; that comes from V+ via the board's power traces |
| Internal oscillator | 25 MHz internal clock (external clock input also supported for higher precision) |
| Standout feature | **6 hardware address-select pins (A0–A5)** allow up to **62 PCA9685 boards** to share one I2C bus simultaneously — up to 992 PWM channels off two wires |

### 3️⃣ Pinout

Typical breakout board (e.g., Adafruit's 16-Channel PWM/Servo Driver) pinout:

| Pin | Function | Electrical notes |
|---|---|---|
| VCC | Logic/I2C power supply | 3.3–5 V input; powers the chip's internal logic and I2C interface only |
| GND | Ground | Common ground for logic and (usually) servo power |
| SCL | I2C clock line | Needs a pull-up resistor to logic voltage |
| SDA | I2C data line | Needs a pull-up resistor to logic voltage |
| OE | Output Enable, **active-low** | Optional; many boards have an onboard pull-down so outputs are enabled by default. Pull high externally to force all 16 outputs off (e.g., as an emergency-stop line) |
| V+ | Servo/output power rail, separate terminal | Up to ~6 V typical rating on common breakouts; feeds the "+" power pin of each of the 16 output headers directly — this is **not** run through the PCA9685 die itself |
| PWM0–PWM15 (3-pin headers) | 16 output channels, each with Signal / V+ / GND | Signal pin carries the PWM logic waveform; V+/GND pins carry servo power straight from the V+ terminal, bypassing the IC |
| A0–A5 | I2C address select solder pads | Bridging these with solder changes the chip's I2C address, allowing multiple boards on one bus |

### 4️⃣ How It Works

This chip shares the same I2C bus fundamentals covered in the VL53L0X section above (SDA/SCL, unique 7-bit addresses, required external pull-ups). What's different here is what happens *after* the I2C message arrives.

Internally, the PCA9685 has a **25 MHz oscillator** driving a free-running counter that repeatedly counts from 0 to 4095 (12-bit, i.e. 4096 steps) and then wraps back to 0 — this repeating count *is* the PWM cycle. For each of the 16 channels, the chip stores two 12-bit values in registers: an **ON count** (when in the 0–4095 cycle that channel's output should switch high) and an **OFF count** (when it should switch back low). Dedicated per-channel comparator hardware watches the running counter and flips each channel's output the instant the counter matches that channel's stored ON or OFF value — completely independently for all 16 channels, simultaneously, forever, with no further input needed until you write new values.

1. Host microcontroller sends a short I2C message: "channel 0, ON = 0, OFF = 307" (for example).
2. The PCA9685 stores those two 12-bit numbers in channel 0's registers.
3. The internal oscillator/counter keeps running at all times, and per-channel comparator logic drives channel 0's output pin high at count 0 and low at count 307, on every single cycle, indefinitely.
4. This repeats for all 16 channels independently — each with its own stored ON/OFF pair — all driven from the same shared counter and oscillator, so all 16 outputs stay in sync with each other and with the overall PWM frequency you configured.
5. The microcontroller only needs to send a new I2C message when it wants to *change* a channel's pulse width (e.g., to move a servo) — the chip keeps outputting the last commanded waveform on its own the rest of the time, using zero further CPU attention.

**Why this beats software PWM for many channels:** if a microcontroller tried to generate 16 independent, jitter-free PWM signals purely in software (flipping GPIO pins on a timer interrupt), it would need to interrupt its own main program extremely frequently and precisely for every single channel, leaving little CPU time for anything else — and any delay elsewhere in the code (a `delay()`, a blocking sensor read, a Wi-Fi radio interrupt) would show up as jitter/glitches in the servo signals. The PCA9685 sidesteps this entirely: the waveform generation lives in dedicated hardware on a separate chip, so it keeps running perfectly steady no matter what the main microcontroller's code is doing, and the microcontroller's only job is occasionally sending a brief "update this channel" I2C message.

**Analogy:** think of a microcontroller trying to run 16 kitchen timers by itself, having to personally watch a clock and flip each timer's switch at exactly the right second — while also trying to cook dinner. The PCA9685 is like handing all 16 timers to an assistant who just quietly manages them in the background; you only interrupt the assistant briefly when you want to reset one of the timers to a new duration.

### 5️⃣ Wiring with Microcontrollers

Like the VL53L0X, all three platforms below use hardware I2C, and **external pull-up resistors (2.2 kΩ–4.7 kΩ) on SDA/SCL are required** when sharing the bus with another device (see the VL53L0X's "How It Works" section for the full I2C explanation) — do not double up pull-ups if your VL53L0X breakout or PCA9685 breakout already includes its own set.

A critical wiring point specific to this chip: **VCC (logic power) and V+ (servo power) are separate pins with separate roles** — VCC just powers the I2C/logic side (3.3–5 V) while V+ supplies the actual servo motor power (rated up to ~6 V on common breakouts) routed straight to the output headers. Never assume tying V+ to VCC is "close enough" — feed V+ from a supply rail actually sized for your servos' current draw.

**Arduino Uno / Nano:**

| PCA9685 pin | Arduino pin | Notes |
|---|---|---|
| VCC | 5V | Logic supply only |
| GND | GND | Common ground |
| SCL | **A5** | Hardware I2C clock |
| SDA | **A4** | Hardware I2C data |
| V+ | External servo power supply (e.g., 5V/6V, sized for servo stall current) | **Not** the Arduino's 5V pin for anything beyond 1-2 tiny servos — use a proper external supply |
| OE | Not connected (leave floating/default enabled) | Optional |

**ESP32-S3 (generic example wiring):** *(I.R.O.N. itself does not use a PCA9685 — its two neck servos are wired directly to GPIO8/GPIO9 as hardware PWM outputs, described in the Micro Servo Motor section above. The wiring below is a generic example for a reader adding a PCA9685 to their own ESP32-S3 project, e.g. because they need more than a couple of servos.)*

| PCA9685 pin | ESP32-S3 pin | Notes |
|---|---|---|
| VCC | 3.3V | Logic/I2C side only |
| GND | GND | Common ground with ESP32 and the 5V boost converter's ground |
| SCL | e.g. **GPIO9** (any free GPIO) | Bus clock — shares the bus with any other I2C device present (e.g. a VL53L0X) |
| SDA | e.g. **GPIO8** (any free GPIO) | Bus data |
| V+ | A **5V boost converter output**, sized for the attached servos | Powers whichever channels have servos attached — **separate from I2C logic VCC** |
| OE | Not connected (default enabled) | Optional emergency-disable line if wired to a spare GPIO |
| — | External 2.2–4.7 kΩ pull-ups, SDA & SCL to 3.3V | **Required** if sharing the bus with another I2C device |

Example servo channel assignment used below: **channel 0 = servo A, channel 1 = servo B, channel 2 = servo C** — assign channels to whatever servos your own project actually has.

**Raspberry Pi Pico:**

| PCA9685 pin | Pico pin | Notes |
|---|---|---|
| VCC | 3V3 (OUT) | Logic side |
| GND | GND | |
| SCL | **GPIO5** (I2C0) | |
| SDA | **GPIO4** (I2C0) | |
| V+ | External 5–6V servo supply, sized for stall current | Not the Pico's 3V3 or VBUS pins for real servo loads |
| OE | Not connected (default enabled) | Optional |

### 6️⃣ Example Code

All examples below drive three example channels (0, 1, 2 — labeled generically, not tied to any specific I.R.O.N. mechanism) with a basic sweep, using placeholder pulse-width constants that **must be calibrated per physical servo** (see Section 7).

**Arduino Uno/Nano — C++**

```cpp
// Purpose: Sweep 3 servos (channels 0-2) on a PCA9685 between two pulse widths.
// Wiring: VCC->5V, GND->GND, SDA->A4, SCL->A5, V+ -> external servo supply (NOT Arduino 5V).
// Library: "Adafruit PWM Servo Driver Library" — install via Arduino IDE
//          Library Manager (search "Adafruit PWM Servo Driver").
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(); // default I2C address 0x40

// Pulse-width counts (out of 4096 per cycle at 50Hz) - typical hobby servo range.
// MUST be calibrated per servo; these are only starting-point placeholders.
#define SERVOMIN 150  // ~1ms pulse -> one end of travel
#define SERVOMAX 600  // ~2ms pulse -> other end of travel

#define SERVO_A 0
#define SERVO_B 1
#define SERVO_C 2

void setup() {
  pwm.begin();
  pwm.setPWMFreq(50); // 50Hz is the standard analog-servo frequency
  delay(10);
}

void loop() {
  // Sweep servo A from one end to the other
  for (int pulse = SERVOMIN; pulse <= SERVOMAX; pulse += 5) {
    pwm.setPWM(SERVO_A, 0, pulse); // (channel, ON count, OFF count)
    delay(15);
  }
  for (int pulse = SERVOMAX; pulse >= SERVOMIN; pulse -= 5) {
    pwm.setPWM(SERVO_A, 0, pulse);
    delay(15);
  }
}
```

**ESP32-S3 — C++ (Arduino framework, generic example GPIOs/address/channels)**

```cpp
// Purpose: Generic example -- drive 3 servos via PCA9685 over I2C (GPIO8/GPIO9).
// NOTE: This is generic PCA9685 reference code, not I.R.O.N.'s actual setup --
//       I.R.O.N.'s two neck servos are driven by direct GPIO hardware PWM (see the
//       Micro Servo Motor section's Project Spotlight), with no PCA9685 involved.
// Wiring: VCC->3.3V, GND->GND, SDA->GPIO8, SCL->GPIO9,
//         V+ -> a 5V boost converter (separate from VCC/logic!).
//         External 2.2-4.7k pull-ups required on SDA/SCL (shared with any other I2C device).
// Library: "Adafruit PWM Servo Driver Library" — same library as above.
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define SDA_PIN 8
#define SCL_PIN 9

// Constructor overload lets us pass address + a specific TwoWire instance
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40, Wire);

#define SERVOMIN 150
#define SERVOMAX 600
#define SERVO_A 0
#define SERVO_B 1
#define SERVO_C 2

int angleToPulse(int angleDeg) {
  // Map 0-180 degrees onto the SERVOMIN..SERVOMAX pulse-count range
  return map(angleDeg, 0, 180, SERVOMIN, SERVOMAX);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  pwm.begin();
  pwm.setPWMFreq(50); // 50Hz standard servo frequency

  // Center all three example servos at startup
  pwm.setPWM(SERVO_A, 0, angleToPulse(90));
  pwm.setPWM(SERVO_B, 0, angleToPulse(90));
  pwm.setPWM(SERVO_C, 0, angleToPulse(0));
}

void loop() {
  // Sweep servo C back and forth as a demo of independent channel control
  pwm.setPWM(SERVO_C, 0, angleToPulse(90));
  delay(1000);
  pwm.setPWM(SERVO_C, 0, angleToPulse(0));
  delay(1000);
}
```

**ESP32-S3 — MicroPython**

```python
# Purpose: Generic example -- drive PCA9685 channels 0-2 over I2C on GPIO8 (SDA) / GPIO9 (SCL).
# NOTE: This is generic PCA9685 reference code, not I.R.O.N.'s actual setup -- I.R.O.N.'s
#       two neck servos are driven by direct GPIO hardware PWM, with no PCA9685 involved.
# Wiring: VCC->3.3V, GND->GND, SDA->GPIO8, SCL->GPIO9,
#         V+ -> a 5V boost converter (separate supply from VCC).
#         External pull-ups (2.2-4.7k to 3.3V) required on SDA/SCL.
# Module: a community "pca9685" MicroPython driver (single .py file, commonly
#         distributed as pca9685.py). Install by either:
#           1) mip.install("github:<author>/<repo>") if the author publishes one, or
#           2) copying pca9685.py onto the board's filesystem (e.g. via Thonny).
#         Method names below (freq/pwm) follow the common convention for this
#         driver family - check your specific driver's README if they differ.
from machine import Pin, I2C
import time
from pca9685 import PCA9685  # community driver module - see note above

i2c = I2C(0, scl=Pin(9), sda=Pin(8), freq=400000)
pca = PCA9685(i2c, address=0x40)
pca.freq(50)  # 50Hz standard servo frequency

SERVO_A = 0
SERVO_B = 1
SERVO_C = 2

SERVOMIN = 150
SERVOMAX = 600

def angle_to_pulse(angle_deg):
    # Map 0-180 degrees onto the SERVOMIN..SERVOMAX pulse-count range
    return int(SERVOMIN + (SERVOMAX - SERVOMIN) * (angle_deg / 180))

# Center all three example servos
pca.pwm(SERVO_A, 0, angle_to_pulse(90))
pca.pwm(SERVO_B, 0, angle_to_pulse(90))
pca.pwm(SERVO_C, 0, angle_to_pulse(0))

while True:
    pca.pwm(SERVO_C, 0, angle_to_pulse(90))  # sweep one way
    time.sleep(1)
    pca.pwm(SERVO_C, 0, angle_to_pulse(0))   # sweep back
    time.sleep(1)
```

**Raspberry Pi Pico — C++ (Arduino-Pico core)**

```cpp
// Purpose: Same 3-channel servo demo, targeting Pico's I2C0 on GPIO4/GPIO5.
// Wiring: VCC->3V3, GND->GND, SDA->GPIO4, SCL->GPIO5,
//         V+ -> external servo-rated 5-6V supply (not Pico's 3V3/VBUS).
// Library: "Adafruit PWM Servo Driver Library" — same library, Arduino-Pico
//          core supports it via its Wire/TwoWire compatibility layer.
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define SERVOMIN 150
#define SERVOMAX 600
#define SERVO_A 0
#define SERVO_B 1
#define SERVO_C 2

void setup() {
  Wire.setSDA(4);
  Wire.setSCL(5);
  Wire.begin();

  pwm.begin();
  pwm.setPWMFreq(50);
}

void loop() {
  pwm.setPWM(SERVO_C, 0, SERVOMAX); // sweep one way
  delay(1000);
  pwm.setPWM(SERVO_C, 0, SERVOMIN); // sweep back
  delay(1000);
}
```

**Raspberry Pi Pico — MicroPython**

```python
# Purpose: PCA9685 3-channel servo demo on the Pico, I2C0 on GPIO4/GPIO5.
# Wiring: VCC->3V3, GND->GND, SDA->GPIO4, SCL->GPIO5,
#         V+ -> external servo-rated supply (not Pico's 3V3/VBUS).
# Module: same community "pca9685" driver as the ESP32 example above - copy
#         pca9685.py to the Pico's filesystem or mip.install it if available.
from machine import Pin, I2C
import time
from pca9685 import PCA9685

i2c = I2C(0, scl=Pin(5), sda=Pin(4), freq=400000)
pca = PCA9685(i2c, address=0x40)
pca.freq(50)

SERVO_C = 2
SERVOMIN = 150
SERVOMAX = 600

while True:
    pca.pwm(SERVO_C, 0, SERVOMAX)  # sweep one way
    time.sleep(1)
    pca.pwm(SERVO_C, 0, SERVOMIN)  # sweep back
    time.sleep(1)
```

### 7️⃣ Notes & Practical Tips

- **Do** keep VCC (logic) and V+ (servo power) mentally and physically separate — confusing them is one of the most common PCA9685 beginner mistakes. VCC is 3.3–5 V logic only; V+ can go up to ~6 V on common breakouts and is what actually powers the servos, wired straight through to the output headers rather than through the chip's silicon.
- **Do** size your servo power supply for **stall current**, not just running current — a servo pushed against resistance (or several servos moving at once) can draw far more current than its idle/no-load spec sheet number suggests. This is exactly the kind of headroom check worth doing before wiring up any multi-servo PCA9685 build (I.R.O.N. itself sidesteps this specific issue for the PCA9685 by not using one — its two neck servos run off direct GPIO PWM instead — but the same stall-current sizing discipline still applies to its 5V servo rail).
- **Don't** forget external I2C pull-ups when this chip shares a bus with another device (like a VL53L0X) — see the shared I2C explanation in that section.
- **Address conflicts:** the default address is `0x40`; if you add a second PCA9685 board, solder-bridge its A0–A5 address pads to give it a distinct address before wiring it onto the same bus, otherwise both boards will respond to the same commands.
- **Calibrate per servo:** the `SERVOMIN`/`SERVOMAX` pulse-count constants in the example code are only starting points — every physical servo model (and sometimes every individual unit) has a slightly different usable pulse-width range; feeding a value outside a servo's real range can grind its gears against a mechanical stop.
- **Timing/frequency:** most analog hobby servos expect ~50 Hz; changing `setPWMFreq()`/`freq()` affects *all 16 channels at once* since they share one internal oscillator/prescaler — you cannot run different channels at different frequencies on one chip.
- **OE pin:** if you wire the Output Enable pin to a spare GPIO, pulling it high is a handy hardware-level "kill all servo motion instantly" safety switch, independent of whatever the firmware is doing.

### 8️⃣ Flaws, Limitations, and What's Missing

| Limitation | Why it matters |
|---|---|
| No built-in current limiting or feedback for servo power | V+ is routed straight to the output headers; the chip does nothing to protect against over-current draw, stalled servos, or short circuits on the power rail — that's entirely on the designer's external power supply and wiring |
| Purely open-loop PWM generation | The chip has no idea whether a servo actually reached the commanded position — it just outputs the waveform you asked for and trusts the servo to follow it |
| No position feedback | There's no signal path back from the servo/load to the PCA9685 or the microcontroller — you cannot detect a jammed, disconnected, or stalled servo from the PWM driver itself |
| Shared frequency across all 16 channels | Cannot mix, say, 50 Hz analog servos and a different-frequency PWM device on separate channels of the same chip |
| Logic vs. power domain confusion is easy | VCC and V+ are separate rails with separate voltage limits and purposes — miswiring them is a common source of "servo doesn't move" or "chip resets under load" bugs |

**When not to use it:** don't reach for the PCA9685 when you need **closed-loop position control** (i.e., verified, feedback-confirmed servo/motor positioning) — pair it with separate position sensors (potentiometers, encoders, or smart/serial servos that report their own position) if that matters, since the PCA9685 itself offers no feedback path at all.

### 9️⃣ Comparison

**PCA9685 vs. direct microcontroller PWM pins:**

| | PCA9685 | Direct MCU PWM pins |
|---|---|---|
| Channel count | 16 per chip, chainable to up to 62 boards (992 channels) on one I2C bus | Limited to however many hardware PWM-capable pins the MCU exposes (often just a handful) |
| Timing stability | Dedicated hardware keeps waveforms steady regardless of what the main program is doing | Software PWM can jitter under interrupts/blocking code; hardware PWM channels are often tied to shared timers, so changing one channel's frequency can affect others on the same timer |
| Wiring complexity | Extra chip + 2 wires (I2C) covers all channels | Direct wire per channel, no extra chip, but consumes scarce dedicated pins |
| CPU overhead | Near zero after initial setup — just occasional short I2C writes | Software PWM costs ongoing CPU/interrupt time, especially scaled across many channels |
| Best for | Many servos/LEDs, projects that want to add more channels later, projects also short on usable GPIOs | One or two servos/LEDs, very simple projects, or when avoiding extra parts/I2C wiring matters most |
| Feedback/current limiting | None (see Section 8) | None either, but simpler to reason about since there's one fewer component in the signal path |

**Recommendation:** use the PCA9685 whenever a project needs more than a couple of servos or PWM-driven outputs, or when the microcontroller's limited PWM pins/timers are already committed elsewhere. Stick with direct MCU PWM pins for the simplest one- or two-servo projects where adding another component isn't worth the wiring — I.R.O.N. itself is exactly this second case: with only two neck servos to drive, it uses the ESP32-S3's own GPIO8/GPIO9 hardware PWM directly (see the Micro Servo Motor section) rather than adding a PCA9685 and an I2C bus it doesn't otherwise need.

### 🔟 Demo Project Ideas

1. **Multi-servo pan/tilt camera or sensor mount** — a common use of channels 0 and 1 on a PCA9685-driven pan/tilt head, similar in spirit to I.R.O.N.'s neck (though I.R.O.N.'s own neck servos run off direct GPIO PWM, not a PCA9685).
2. **8+ servo hexapod or quadruped leg test rig** — a natural next step once you're comfortable commanding many channels from one I2C bus.
3. **LED brightness/color-fade bank** — since the chip's original purpose was LED dimming, drive several LEDs' brightness (or an RGB strip's individual channels) instead of servos, using the same PWM concepts.
4. **Multi-joint robotic arm** — several servo joints, all controlled from one microcontroller and one I2C bus, with each joint calibrated to its own SERVOMIN/SERVOMAX range.
5. **Animatronic prop (moving eyes, jaw, or hatch doors)** — a popular category of PCA9685 project; expand it to blinking eyes or a moving jaw for a more expressive robot face.
6. **Servo-driven analog gauge/dial display bank** — repurpose several channels to sweep needle-style gauges for a fun retro-dashboard effect.

**Summary:** the PCA9685 is best used any time a project needs to control several servos or PWM-driven devices (LEDs, etc.) from a microcontroller that has few spare PWM pins or little spare CPU time for software PWM. It's a great next step for beginners moving beyond one or two direct-pin servos, but go in understanding it provides zero position feedback or current protection: budget a properly-sized, separate power supply for V+ (and actually verify stall-current headroom) rather than assuming any USB or logic supply will do. I.R.O.N. itself does not use a PCA9685 — with only two neck servos, it drives them directly from the ESP32-S3's own GPIO8/GPIO9 hardware PWM instead — but the chip remains a solid choice the moment a project's servo/PWM-channel count grows past what the host microcontroller's own pins can comfortably cover.


---

# Component Deep Dive: LEDs (White & RGB) and the TTP223 Capacitive Touch Sensor

This section covers two of the simplest but most important parts of the I.R.O.N. (Interactive Road Obstacle Navigator) build: the LEDs that give the robot its expressive "eyes," and the TTP223 touch sensor that lets a human wake the voice assistant with a fingertip instead of a wake word. Both are beginner-friendly components, but each hides enough real electrical-engineering substance to be worth understanding properly rather than just copy-pasting wiring diagrams.

---

## LEDs — Single-Color White LED and RGB LED

### 1️⃣ Overview

A **light-emitting diode (LED)** is a semiconductor device that emits light when current flows through it in the correct direction. At its core, an LED is just a diode — a one-way valve for electric current — built from a p-n junction (a boundary between "p-type" and "n-type" doped semiconductor material) chosen specifically for a material that releases energy as visible (or infrared/ultraviolet) light rather than just heat when current crosses that junction. This light-producing effect is called **electroluminescence**.

In the I.R.O.N. robot, LEDs serve as the robot's "face": a single **white accent LED** (wired to GPIO39) provides brightness/fade effects for general accenting, while an **RGB LED** (Red on GPIO18, Green on GPIO21, Blue on GPIO38) acts as the expressive "eye," shifting color and intensity to communicate mood states — idle (soft blue breathing), listening (steady green/white), thinking (pulsing amber/yellow blend), alert (sharp red flash), and so on. This is a classic and very approachable way to give a robot personality without needing a screen or actuator.

An **RGB LED** is best understood as **three LEDs in one package** — a tiny red die, a tiny green die, and a tiny blue die, each with its own p-n junction, mounted together under one shared lens or in one small module, sharing either a common cathode or common anode lead. Because each of the three colors can be driven (and dimmed) independently, an RGB LED lets you mix red, green, and blue light **additively** — the same principle behind computer monitors and TV pixels — to produce a huge range of apparent colors from just three physical emitters. There is no fourth "color-mixing" die inside; the mixing happens optically, in the eye of the viewer, when the three colors of light blend together (helped along by a diffusing lens).

**Brief history:** Electroluminescence in semiconductors was first observed by Russian inventor Oleg Losev in the 1920s, but it wasn't turned into a practical device for decades. The first practical **visible-light LED** (red) is generally credited to Nick Holonyak Jr. at General Electric in 1962 — he is often called "the father of the light-emitting diode." Infrared LEDs were developed around the same time at Texas Instruments. For the next three decades, LEDs were limited to red, orange, yellow, and (dim) green — there was no practical blue LED, which also meant no practical white LED, because white LEDs are made by combining a blue LED die with a yellow phosphor coating. That changed in the early 1990s when Shuji Nakamura (along with Isamu Akasaki and Hiroshi Amano) developed efficient blue LEDs using gallium nitride (GaN) semiconductor material — a breakthrough significant enough to earn the trio the 2014 Nobel Prize in Physics. Blue LEDs unlocked both white LED lighting (now dominant in general illumination) and full-color RGB displays.

**Typical use cases:** status indicators, mood/expression lighting (as in this project), backlighting, decorative "ambient" lighting, simple visual feedback in electronics projects, traffic-light and signal simulators, and (for RGB specifically) any project needing a wide color gamut from a single small component.

### 2️⃣ Key Specifications

| Parameter | White LED (single color) | RGB LED (3-in-1 package) |
|---|---|---|
| Typical forward voltage (Vf) | ~3.0–3.4 V (white dies use a blue die + phosphor, so Vf tracks blue) | Red ≈ 1.8–2.2 V; Green ≈ 2.0–3.2 V; Blue ≈ 2.8–3.4 V (each color die is a different semiconductor material with a different junction voltage) |
| Typical forward current (If) | ~15–20 mA rated (many indicator LEDs are usable well below this, e.g. 2–10 mA) | ~15–20 mA per color rated; each color die is driven independently and can differ in perceived brightness at the same current |
| Reverse voltage tolerance | Very low (a few volts) — LEDs are **not** designed to be reverse-biased | Same, per die |
| Current consumption (typical circuit) | A few mA to ~20 mA depending on resistor/PWM duty | Up to ~20 mA × 3 if all channels are at full brightness simultaneously |
| Supported "modes"/features | On/off, or PWM-dimmed for brightness control | On/off or PWM per channel; combined PWM across 3 channels = full color mixing |
| Communication interface | **None** — it is a simple analog/voltage-driven component, not a digital bus device. You control it with a voltage/current (directly, or via PWM duty cycle), never with data packets like I²C or SPI. | Same — three independent analog/PWM lines, still not a bus protocol |
| Package types | Through-hole (3mm/5mm dome), SMD, or small panel-mount modules | Through-hole 4-lead package (1 common lead + R/G/B), or small breakout modules with 4 pins broken out |
| Lifespan | Tens of thousands of hours if run within rated current and temperature | Same per die; die-to-die aging can differ slightly over very long lifetimes |

### 3️⃣ Pinout

**Single-color (white) LED — 2 leads:**

| Pin | Function | Electrical notes |
|---|---|---|
| Anode (+) | Current enters here | On new through-hole LEDs, this is the **longer leg**. Connects toward the positive supply / GPIO, always through a current-limiting resistor. |
| Cathode (−) | Current exits here | This is the **shorter leg**, and the LED body usually has a **flat edge** on the cathode side of the plastic dome (both cues agree — check both if a leg has been trimmed). Connects toward GND. |

**RGB LED — 4 leads (through-hole "common" style):**

| Pin | Function | Electrical notes |
|---|---|---|
| Common lead | Shared cathode (most common) or shared anode, depending on part | This is almost always the **longest** of the four legs, making it easy to identify even though it's not "pin 1." |
| Red anode/cathode | Controls the red die | Needs its own current-limiting resistor sized for red's lower Vf |
| Green anode/cathode | Controls the green die | Needs its own resistor, often a different value than red |
| Blue anode/cathode | Controls the blue die | Needs its own resistor, sized for blue's higher Vf |

**Common-cathode vs. common-anode — this matters for wiring:**
- **Common-cathode RGB LED:** the shared leg goes to **GND**. Each color pin is driven **HIGH** (or PWM'd HIGH) to turn that color on. This is the more common style for hobbyist through-hole RGB LEDs and is what's assumed in this project's wiring (GPIOs drive each color pin high, PWM duty = brightness).
- **Common-anode RGB LED:** the shared leg goes to the **positive supply** (e.g., 3.3V or 5V). Each color pin is then driven **LOW** to turn that color on, and PWM logic is *inverted* (0% duty = full brightness, 100% duty = off). Mixing up common-anode and common-cathode wiring is a classic beginner mistake — the LED may appear to be "always on, dimming backwards," or simply never light because you're trying to sink current through a pin already tied high.

Always check the datasheet or test with a coin-cell/resistor+battery before assuming which type you have, especially on unlabeled modules pulled from a mixed parts bin.

### 4️⃣ How It Works

**The physics, simply put:** Inside an LED's p-n junction, "p-type" material has an abundance of positive charge carriers (holes) and "n-type" material has an abundance of free electrons. When you forward-bias the junction (push current the "allowed" direction), electrons and holes are pushed toward each other and **recombine** at the junction. Recombination releases energy, and in an LED's semiconductor material that energy is released as a **photon of light** rather than just heat. The exact color of light depends on the semiconductor material's "bandgap" — this is why red, green, and blue LEDs are literally different chemistries (e.g., aluminum gallium indium phosphide for red, gallium nitride variants for green/blue), not just different-colored plastic over the same part.

**Why current-limiting matters (the single most important beginner lesson here):** LEDs are **current-driven devices**, not voltage-driven devices. Their voltage-vs-current curve is extremely steep (nearly vertical) once you cross the forward voltage — meaning a *tiny* increase in voltage across the LED causes a *huge* increase in current. Unlike a resistor, which self-limits its own current as voltage rises, an LED has almost no natural self-limiting behavior. Connect an LED directly across a battery or GPIO pin with no resistor, and the current is limited only by the LED's own tiny internal resistance and the source's ability to supply current — which usually means the LED (or the GPIO pin driving it) is destroyed in a fraction of a second from thermal runaway. This is why **every LED circuit needs a series current-limiting resistor** (or, in more advanced designs, a constant-current driver chip) — the resistor is what actually sets the current, using the simple relationship: current = (available voltage) ÷ resistance.

**Worked example — sizing the resistor (the calculation every beginner should be able to do by hand):**

Say you want to drive a red LED (Vf ≈ 2.0 V) at a comfortable ~20 mA from a 3.3V ESP32 GPIO pin.

1. Find the "leftover" voltage the resistor needs to absorb: `V_resistor = V_supply − V_f = 3.3 V − 2.0 V = 1.3 V`
2. Apply Ohm's Law to find the resistor value for your target current: `R = V_resistor ÷ I = 1.3 V ÷ 0.02 A = 65 Ω`
3. **Round up** to the nearest common standard resistor value — never round down, since rounding down would *increase* current above your target. A 65 Ω calculated value comfortably rounds up to a standard **100 Ω** or even **220 Ω** resistor. Rounding up is deliberately conservative: it accounts for real-world Vf tolerance (LEDs vary batch to batch), for GPIO pins that can't always hold a perfect 3.3V under load, and for GPIO absolute maximum current ratings (many microcontroller pins, including the ESP32-S3's, are rated for roughly 40 mA absolute max per pin, with reliable long-term operation recommended well under that — often single-digit to low-teens mA when many pins are active at once). A 220 Ω resistor at the same 3.3V/2.0Vf numbers gives `I = 1.3 V ÷ 220 Ω ≈ 5.9 mA` — plenty bright for an indicator LED, and much safer margin for the GPIO pin, the LED, and the power budget.

This exact walkthrough is revisited with the full four-color set (red, green, blue, white) and both 3.3V and 5V logic families in Section 5.

**How PWM dimming works:** Microcontrollers don't have a simple analog "dimmer knob" output — GPIO pins are fundamentally digital, only fully HIGH or fully LOW. **Pulse-Width Modulation (PWM)** fakes an analog brightness level by switching the pin on and off very fast (typically hundreds to thousands of times per second — well above what the human eye can perceive as flicker) and varying the **duty cycle**: the percentage of each cycle the pin spends HIGH versus LOW. A 25% duty cycle looks like roughly 25% brightness because the human eye's persistence of vision averages the rapid on/off flashes into a single, seemingly-continuous, dimmer light. The LED itself is always fully on or fully off at any given instant — the *dimming* is an averaging illusion created by the switching speed.

**How RGB color mixing works:** With each of the red, green, and blue dies independently PWM-dimmed, you're performing **additive color mixing** — the same technique used by pixels on every digital screen. Full red + full green + no blue looks yellow. Equal parts red, green, and blue at full brightness looks white (or close to it, depending on the LED's actual die balance). Dim red + no green + full blue looks purple/magenta. Because each channel has its own PWM duty cycle (0–255 in an 8-bit scheme, or higher resolution if configured), you effectively have a full RGB color wheel available from three GPIO pins — exactly what the I.R.O.N. project uses to signal different "moods" through color.

**Analogy:** think of each color channel like a garden hose with a rapidly-flickering nozzle. You can't make the hose deliver "half pressure" directly, but if you flick the nozzle open and shut fast enough, the plants only ever perceive the average wetness — that's PWM. Now imagine three colored hoses (red, blue, green) all spraying into the same bucket — the combined puddle color is a blend of however much of each color sprayed in — that's additive RGB mixing.

### 5️⃣ Wiring with Microcontrollers

The core resistor-sizing formula is always the same: `R = (V_supply − V_f) ÷ I_target`. What changes between platforms is `V_supply` (the logic voltage of the GPIO pin), which is why the *same* LED needs a *different* resistor on a 5V Arduino than on a 3.3V ESP32/Pico.

**Arduino Uno/Nano (5V logic)**

| LED pin | Arduino pin | Resistor (calculated → practical) |
|---|---|---|
| White LED anode | D9 (PWM `~`) | Vf≈3.2V: (5−3.2)/0.02=90Ω → use **100–150 Ω** |
| RGB Red anode | D9 (PWM `~`) | Vf≈2.0V: (5−2.0)/0.02=150Ω → use **150–220 Ω** |
| RGB Green anode | D10 (PWM `~`) | Vf≈2.1V: (5−2.1)/0.02=145Ω → use **150–220 Ω** |
| RGB Blue anode | D11 (PWM `~`) | Vf≈3.2V: (5−3.2)/0.02=90Ω → use **100–150 Ω** |
| Cathode(s) / common | GND | Direct to GND (common-cathode assumed) |

Note the Arduino's ATmega328P GPIO pins are typically rated for ~20 mA recommended, ~40 mA absolute max per pin, similar order of magnitude to the ESP32 — but with 5V instead of 3.3V to work with, there's more voltage headroom, so resistor values end up a bit higher than the 3.3V case for the same target current.

**ESP32-S3 (3.3V logic) — exact project wiring**

| LED pin | ESP32-S3 GPIO | Resistor (calculated → practical) |
|---|---|---|
| RGB Red anode | GPIO18 | Vf≈2.0V: (3.3−2.0)/0.02=65Ω → use **100–220 Ω** |
| RGB Green anode | GPIO21 | Vf≈2.1V: (3.3−2.1)/0.02=60Ω → use **100–220 Ω** |
| RGB Blue anode | GPIO38 | Vf≈3.0V: (3.3−3.0)/0.02=15Ω → very little headroom! Use **100 Ω** and accept a lower, safer actual current (see note below) |
| White LED anode | GPIO39 | Vf≈3.2V: (3.3−3.2)/0.02=5Ω → almost no headroom. Use **100 Ω** and accept reduced current |
| Cathode(s) / common | GND | Direct to GND (common-cathode assumed) |

**Important 3.3V nuance worth teaching explicitly:** blue and white LEDs have a forward voltage (~2.8–3.4V) that sits *very close to* the ESP32's 3.3V supply rail. The textbook calculation for these two colors gives a tiny or even near-zero resistor value, which is impractical and leaves almost no safety margin against Vf variation between individual LEDs. In practice, builders use a "safe floor" resistor (commonly 100 Ω) on blue/white channels and simply accept a lower resulting current — often just a few milliamps — rather than chasing the theoretical value. For an indicator/mood LED (not a flashlight), a few mA is usually still clearly visible, especially behind a diffusing lens, and it keeps both the LED and the GPIO pin comfortably inside their safe operating range. This is a good practical lesson: the "ideal" resistor calculation is a starting point, not a hard rule — real-world margin and component tolerance matter.

Also note: on the ESP32-S3-WROOM-1 **N16R8** module specifically (16MB flash / 8MB octal PSRAM), GPIOs in the 26–37 range are generally reserved for the internal octal SPI flash/PSRAM bus and should not be repurposed for general I/O. The project's chosen pins (18, 21, 38, 39, 40) deliberately sit outside that reserved block — worth knowing if you ever need to move a pin assignment on this specific module variant.

**Raspberry Pi Pico (RP2040, 3.3V logic)**

| LED pin | Pico GPIO (example) | Resistor (calculated → practical) |
|---|---|---|
| RGB Red anode | GP2 | Same 3.3V math as ESP32 Red: **100–220 Ω** |
| RGB Green anode | GP3 | Same 3.3V math as ESP32 Green: **100–220 Ω** |
| RGB Blue anode | GP4 | Same 3.3V math as ESP32 Blue: **100 Ω**, expect lower current |
| White LED anode | GP5 | Same 3.3V math as ESP32 White: **100 Ω**, expect lower current |
| Cathode(s) / common | GND | Direct to GND (common-cathode assumed) |

The Pico's RP2040 GPIOs are also 3.3V logic with a comparable per-pin current rating, so all of the ESP32 resistor guidance above applies identically here — the only real difference between "ESP32 wiring" and "Pico wiring" for LEDs is which physical pins you use, not the electrical math.

### 6️⃣ Example Code

**Arduino Uno/Nano — C++ (white LED fade + RGB color cycle)**
```cpp
/*
 * I.R.O.N. reference demo -- LED PWM fade & RGB color cycle (Arduino Uno/Nano)
 * Wiring:
 *   White LED : anode -> 150ohm resistor -> D9  ; cathode -> GND
 *   RGB LED (common-cathode): common -> GND
 *     Red   anode -> 220ohm resistor -> D9   (shares D9 in this simplified demo;
 *                                              use a separate pin in a real build)
 *     Green anode -> 220ohm resistor -> D10
 *     Blue  anode -> 150ohm resistor -> D11
 * Resistors (5V logic): Red/Green ~150-220ohm, Blue/White ~100-150ohm (see Section 5)
 * Required library: none -- built-in analogWrite()
 */
#include <Arduino.h>

const int WHITE_LED_PIN = 9;   // any PWM-capable ("~") pin
const int RED_PIN   = 9;
const int GREEN_PIN = 10;
const int BLUE_PIN  = 11;

void setup() {
  pinMode(WHITE_LED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
}

void fadeWhite() {
  for (int b = 0; b <= 255; b++) { analogWrite(WHITE_LED_PIN, b); delay(5); } // ramp up
  for (int b = 255; b >= 0; b--) { analogWrite(WHITE_LED_PIN, b); delay(5); } // ramp down
}

void colorCycle() {
  // Sweep hue by inversely varying red/green/blue duty cycles
  for (int i = 0; i < 256; i++) {
    analogWrite(RED_PIN,   255 - i);
    analogWrite(GREEN_PIN, i);
    analogWrite(BLUE_PIN,  (i < 128) ? i * 2 : (255 - i) * 2);
    delay(10);
  }
}

void loop() {
  fadeWhite();
  colorCycle();
}
```

**ESP32-S3 — C++ (Arduino core, exact project GPIOs, LEDC PWM)**
```cpp
/*
 * I.R.O.N. -- ESP32-S3 RGB "eye" + white accent LED PWM demo (Arduino core, C++)
 * Wiring: Red->GPIO18 (100-220ohm), Green->GPIO21 (100-220ohm),
 *         Blue->GPIO38 (100ohm), White->GPIO39 (100ohm); all cathodes -> GND
 * Library: none extra -- uses the ESP32 Arduino core's built-in "ledc" PWM driver.
 * NOTE: ESP32 Arduino core 3.x simplified the LEDC API to ledcAttach()/ledcWrite()
 *       taking a GPIO number directly. Older core versions (2.x and earlier)
 *       instead require ledcSetup(channel,...) + ledcAttachPin(pin, channel), and
 *       ledcWrite() takes a CHANNEL number, not a pin number -- see the comment
 *       at the bottom if you're on an older core.
 */
#include <Arduino.h>

const int RED_PIN   = 18;
const int GREEN_PIN = 21;
const int BLUE_PIN  = 38;
const int WHITE_PIN = 39;

const int PWM_FREQ = 5000;   // 5 kHz -- well above visible flicker threshold
const int PWM_RES  = 8;      // 8-bit resolution -> duty range 0-255

void setup() {
  ledcAttach(RED_PIN,   PWM_FREQ, PWM_RES);   // core 3.x: attach pin directly
  ledcAttach(GREEN_PIN, PWM_FREQ, PWM_RES);
  ledcAttach(BLUE_PIN,  PWM_FREQ, PWM_RES);
  ledcAttach(WHITE_PIN, PWM_FREQ, PWM_RES);
}

void setColor(uint8_t r, uint8_t g, uint8_t b) {
  ledcWrite(RED_PIN,   r);
  ledcWrite(GREEN_PIN, g);
  ledcWrite(BLUE_PIN,  b);
}

void loop() {
  // "idle" mood -- soft blue breathing, white accent tracks along dimly
  for (int i = 0; i <= 255; i++) { setColor(0, 0, i); ledcWrite(WHITE_PIN, i / 3); delay(6); }
  for (int i = 255; i >= 0; i--) { setColor(0, 0, i); ledcWrite(WHITE_PIN, i / 3); delay(6); }

  // "alert" mood -- quick red flash
  setColor(255, 0, 0); delay(150);
  setColor(0, 0, 0);   delay(150);
}

/* Legacy core (2.x) equivalent for ONE channel:
 *   ledcSetup(0, PWM_FREQ, PWM_RES);   // configure PWM channel 0
 *   ledcAttachPin(RED_PIN, 0);         // attach GPIO18 to channel 0
 *   ledcWrite(0, dutyValue);           // write duty by CHANNEL number, not pin
 */
```

**ESP32-S3 — MicroPython**
```python
"""
I.R.O.N. -- ESP32-S3 RGB eye + white LED PWM demo (MicroPython)
Wiring: same as the C++ example -- Red=GPIO18, Green=GPIO21, Blue=GPIO38, White=GPIO39
Resistors: 100-220ohm on Red/Green, 100ohm on Blue/White (see Section 5)
Requires: MicroPython firmware flashed onto the ESP32-S3 (the 'machine' module is
          built in -- no extra library to install). Flash via esptool.py or Thonny.
"""
from machine import Pin, PWM
from time import sleep

red   = PWM(Pin(18), freq=5000)
green = PWM(Pin(21), freq=5000)
blue  = PWM(Pin(38), freq=5000)
white = PWM(Pin(39), freq=5000)

def set_color(r, g, b):
    # duty_u16() always takes 0-65535 regardless of PWM hardware resolution
    red.duty_u16(r * 257)
    green.duty_u16(g * 257)
    blue.duty_u16(b * 257)

while True:
    for i in range(256):                 # breathing-blue "idle" animation, ramp up
        set_color(0, 0, i)
        white.duty_u16((i * 257) // 3)
        sleep(0.006)
    for i in range(255, -1, -1):         # ramp down
        set_color(0, 0, i)
        white.duty_u16((i * 257) // 3)
        sleep(0.006)
```

**Raspberry Pi Pico — C++ (Arduino-Pico core)**
```cpp
/*
 * I.R.O.N. reference demo -- Pico RGB + white LED fade (C++, Arduino-Pico core)
 * Wiring (example GPIOs -- adjust to your build):
 *   Red->GP2 (100-220ohm), Green->GP3 (100-220ohm),
 *   Blue->GP4 (100ohm), White->GP5 (100ohm)
 * Library: none extra -- the Arduino-Pico core's analogWrite() transparently
 *          maps to the RP2040's hardware PWM slices.
 */
#include <Arduino.h>

const int RED_PIN = 2, GREEN_PIN = 3, BLUE_PIN = 4, WHITE_PIN = 5;

void setup() {
  analogWriteFreq(1000);      // Arduino-Pico extension: set PWM freq for all pins
  analogWriteRange(255);      // Arduino-Pico extension: 0-255 duty range
  pinMode(RED_PIN, OUTPUT); pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT); pinMode(WHITE_PIN, OUTPUT);
}

void loop() {
  for (int i = 0; i <= 255; i++) {          // fade blue + dim white together
    analogWrite(BLUE_PIN, i);
    analogWrite(WHITE_PIN, i / 3);
    delay(6);
  }
  for (int i = 255; i >= 0; i--) {
    analogWrite(BLUE_PIN, i);
    analogWrite(WHITE_PIN, i / 3);
    delay(6);
  }
}
```

**Raspberry Pi Pico — MicroPython**
```python
"""
I.R.O.N. reference demo -- Pico RGB + white LED fade (MicroPython)
Wiring: same example GPIOs as the C++ Pico demo (GP2/GP3/GP4/GP5)
Requires: RP2040 MicroPython firmware (the 'machine' module is built in)
"""
from machine import Pin, PWM
from time import sleep

red, green, blue, white = (PWM(Pin(p)) for p in (2, 3, 4, 5))
for p in (red, green, blue, white):
    p.freq(1000)

while True:
    for i in range(256):
        blue.duty_u16(i * 257)
        white.duty_u16((i * 257) // 3)
        sleep(0.006)
    for i in range(255, -1, -1):
        blue.duty_u16(i * 257)
        white.duty_u16((i * 257) // 3)
        sleep(0.006)
```

### 7️⃣ Notes & Practical Tips

**Do:**
- Always use a series current-limiting resistor on every single LED channel, every time, no exceptions.
- Double-check anode/cathode orientation before powering on (long leg / flat edge, or check the datasheet for modules).
- Verify whether an RGB module is common-cathode or common-anode *before* wiring — it changes both the wiring and the PWM logic (inverted duty for common-anode).
- Use PWM frequencies high enough to avoid visible flicker — generally 500Hz+ is safe, and most microcontroller default PWM frequencies (often in the kHz range) are already well above the flicker-fusion threshold. Very low PWM frequencies (tens of Hz) can produce visible flicker or, worse, a strobing effect that's noticeable in phone camera video even if not to the naked eye.
- Add a diffusing element (frosted lens, translucent tape, 3D-printed diffuser) if you want smoother-looking "eye" color blends rather than three visibly separate colored dots.

**Don't:**
- Never wire an LED directly across a supply rail or GPIO pin with no resistor — this is the single most common way to destroy an LED (or a GPIO pin) in a hobby project.
- Don't assume a random RGB module from a parts drawer is common-cathode just because that's more common — test it first.
- Don't drive blue/white LEDs at "textbook" 20mA current directly from a 3.3V GPIO without accounting for the very small headroom — this is a good way to end up right at the edge of a GPIO's safe current rating with almost no margin for LED-to-LED Vf variation.
- Don't forget that all LEDs sharing one microcontroller draw from the same overall power budget — many LEDs at once, even each individually current-limited, can add up to more current than a 3.3V regulator or a specific power rail can comfortably supply.

**Common beginner mistakes:**
- Reversed polarity (LED simply doesn't light — it's not damaged, just backwards; flip it).
- Forgetting the resistor entirely on a breadboard prototype, then wondering why the "spare" LED from the same batch suddenly stopped working.
- Wrong PWM frequency causing visible flicker, especially noticeable when the LED is viewed through a camera/phone (rolling shutter effect) even if the naked eye doesn't perceive it.
- Assuming all LEDs need identical resistor values — mixing up which color needs which value (red/green typically need larger resistors than blue/white on the same supply, because red/green have lower Vf and thus more voltage the resistor must absorb).

### 8️⃣ Flaws, Limitations, and What's Missing

| Known flaw / limitation | Why it happens | When NOT to use an LED (bare, discrete) |
|---|---|---|
| No built-in current limiting | LEDs are current-driven devices with a near-vertical I-V curve; the die itself provides no self-protection | If you cannot guarantee a resistor (or constant-current driver) will always be present in the circuit — e.g., a design that might get rewired incorrectly by someone else |
| Brightness/color consistency varies unit to unit | Manufacturing tolerance in semiconductor die output; two "identical" LEDs from the same reel can differ visibly in brightness or exact hue | Applications needing precise, calibrated, unit-to-unit-matched color or brightness (e.g., color-critical displays) — use a calibrated/binned LED part or an addressable LED with feedback instead |
| Output drifts with temperature | Semiconductor forward voltage and light output both shift with junction temperature; a hot LED is typically dimmer and has a slightly different Vf | High ambient temperature environments or applications needing stable brightness over long continuous run times without active thermal management |
| No individual addressability in a discrete design | Each LED (or each RGB channel) needs its own dedicated GPIO/PWM channel and its own resistor — this doesn't scale to dozens of independent pixels | Projects needing many independently-controlled light points (e.g., a matrix, a strip of dozens of pixels) — use addressable LEDs instead (see Section 9) |
| Fixed color gamut for single-color LEDs | A white or single-color LED can only ever be that one color at various brightness | Any application requiring color changes — use RGB (or RGBW) instead |

### 9️⃣ Comparison: Discrete LED + Resistor vs. Addressable LED (WS2812/NeoPixel)

This project (I.R.O.N.'s eye and accent LEDs) deliberately uses **discrete, individually-wired LEDs**, not addressable ones. Here's the trade-off made explicit:

| Aspect | Discrete LED + resistor (this project) | Addressable LED (WS2812/NeoPixel-style) |
|---|---|---|
| Pins required | 1 GPIO per color channel (3 for RGB, +1 for white = 4 total here) | Just 1 data pin can control a whole chain of many pixels |
| Extra parts needed | 1 resistor per channel | None per pixel (driver chip is built into each LED package), but the data line typically wants a small series resistor and the strip wants a bulk decoupling capacitor |
| Control complexity | Trivial — plain PWM (`analogWrite`/`ledcWrite`), no special library required | Requires precise微-second-level timing protocol; needs a library (e.g., Adafruit NeoPixel or FastLED) to generate it reliably |
| Scaling to many LEDs | Poor — each new LED needs its own GPIO + resistor; runs out of pins fast | Excellent — dozens to hundreds of individually addressable pixels on one data pin |
| Logic-level quirks | None — plain analog voltage drive at native logic level | 3.3V microcontrollers driving 5V-rail WS2812 strips can be electrically marginal on the data line; some builds need a level shifter for reliability |
| Failure behavior | Each LED fails independently; one bad LED doesn't affect others | Chained data-in/data-out design means a dead chip early in the chain can take out everything downstream of it |
| Cost per light point | Very cheap per LED, but doesn't include easy dimming coordination across many points | Slightly more per pixel, but includes the driver, and per-pixel color control is "free" once the data protocol is running |
| Good fit for this project? | **Yes** — only 4 channels total are needed (RGB eye + one white accent), so the simplicity of plain PWM clearly outweighs any addressable-LED benefit | Would be overkill here — the added complexity (timing-sensitive library, potential level-shifting) buys nothing when you only ever need 4 independent channels |

**Recommendation:** for a small, fixed number of independent light points (like this robot's single RGB eye + accent LED), discrete LEDs with plain PWM are simpler, cheaper, and more robust. Reach for addressable LEDs only when you need many independently-colored points (light bars, matrices, ambient strips) where wiring a dedicated GPIO to each one would be impractical.

### 🔟 Demo Project Ideas

1. **Mood-light color mixer** — use a potentiometer (or three) to manually dial in RGB values and explore additive color mixing hands-on.
2. **Breathing/fade nightlight** — a slow sine-wave-shaped PWM fade on a white LED, mimicking a calming "breathing" light for a bedside nightlight.
3. **PWM-based battery-level indicator** — read a battery voltage via ADC and map it to LED brightness (dim = low battery) or to an RGB color gradient (green = full, red = critical).
4. **Traffic-light simulator** — sequence red, yellow (red+green mixed), and green on a timer to mimic a real traffic signal, a classic first "state machine" project.
5. **Reaction-time game** — light an LED after a random delay, measure how fast the user presses a button in response, and display the reaction time.
6. **Ambient ("companion") mood indicator** — reuse the exact mood-state color logic from this project (idle/listening/thinking/alert) as a standalone desk gadget that reflects a computer's build status, chat notifications, or calendar state.

**Section summary — LEDs:** Best used any time you need a small number of simple, cheap, immediately-understandable light indicators or expressive color points. Ideal for beginners because the electrical model (current-limited diode, PWM for brightness, additive mixing for color) is simple, visual, and immediately testable on a breadboard. Before choosing discrete LEDs over an addressable option, consider how many independently-controlled points you actually need — a handful favors discrete LEDs with resistors and PWM; dozens or more favors an addressable strip instead.

---

## TTP223 Capacitive Touch Sensor Module

### 1️⃣ Overview

The **TTP223** is a small breakout board built around a dedicated capacitive-touch-sensing integrated circuit that outputs a simple digital HIGH or LOW signal depending on whether a conductive object (like a fingertip) is touching its sensing pad. In the I.R.O.N. robot, the TTP223's digital output is wired to **GPIO40** and used as a manual trigger to wake and activate the onboard voice assistant — a physical, tactile alternative to relying solely on the wake-word engine. Touch it, and the robot knows to start listening, without needing to say a keyword out loud.

**Origin/manufacturer:** The TTP223 touch-sensor IC is commonly attributed to **Tontek Design Technology Co., Ltd.**, a Taiwanese semiconductor company known for a line of low-cost capacitive touch and human-interface ICs. That said, the TTP223 name has become somewhat generic in the hobbyist marketplace — the tiny black-blob "COB" (chip-on-board) modules sold under this label on sites like AliExpress and Amazon are widely cloned and manufactured by many different (often unbranded) fabs, so the exact silicon inside a specific board you buy may or may not be genuine Tontek silicon. Treat "TTP223 module" as describing a *functional category* of cheap single-zone capacitive touch breakout, more reliably than it describes one specific verified manufacturer for any given board you happen to receive.

**Why capacitive touch replaced mechanical buttons in many designs:** Capacitive touch sensing detects the presence of a nearby conductive object (a finger) by measuring a change in electrical capacitance, with no moving parts and no physical switch contacts required. This offers several advantages that pushed touch sensing into mainstream consumer product design over the last ~20 years: it can be sealed behind a solid, flat, non-conductive panel (glass, acrylic, plastic) for a sleek, water- and dust-resistant appearance; it has no mechanical wear-out mechanism (no switch contacts to fatigue or corrode); it enables flush, minimalist industrial design (think touch-sensitive appliance control panels, capacitive elevator buttons, and phone touchscreens); and it is cheap to mass-produce as a tiny IC plus a copper pad. The trade-off, as covered in Section 9, is the loss of tactile "click" feedback and greater susceptibility to certain kinds of electrical noise and environmental interference — which is why mechanical buttons never fully disappeared, especially where reliability and tactile confirmation matter most.

**Typical use cases:** manual "wake"/activation buttons (as in this project), touch-sensitive lamp or appliance controls, capacitive door-bell buttons, simple single-zone touch interfaces behind sealed enclosures, and any beginner project wanting a "no moving parts" alternative to a pushbutton.

### 2️⃣ Key Specifications

| Parameter | Typical value / behavior |
|---|---|
| Operating voltage | Commonly quoted as ~2.0–5.5V depending on the specific board/IC revision; most breakout modules are happy on either 3.3V or 5V logic rails |
| Current consumption | Very low at the bare IC level (µA-class quiescent current in datasheets for the raw chip); breakout boards with an onboard voltage regulator/LED may draw a bit more, typically still well under a few mA |
| Sensitivity | Adjustable on many (but not all) boards — often via a small trimmer/solder-selectable option, or fixed by pad size/PCB stack-up if no adjustment is exposed; always check the specific board you bought rather than assuming |
| Output modes | Most boards default to **momentary (direct)** output: HIGH only while touched, LOW otherwise. Many boards also expose a **solder-jumper option for toggle (latching) mode**: one touch flips the output HIGH and it stays HIGH until touched again. **Check your specific board's silkscreen/documentation** — this is a real, easy-to-miss feature difference between otherwise-identical-looking modules. |
| Output logic polarity | Default is usually active-HIGH (output goes HIGH on touch); some boards expose a jumper to invert this to active-LOW |
| Communication interface | **Digital GPIO only** — a single wire carrying a clean HIGH/LOW level. This is **not** a bus protocol like I²C, SPI, or UART; there's no addressing, no data packets, just one logic line to read. |
| Response time | Fast — typically well under 100ms from touch to output change, fast enough for direct polling in a normal microcontroller loop |
| Debounce | Handled **on-board** by the IC's own internal filtering/comparator logic — no external hardware debounce circuit or extra software debounce delay is generally needed, per this project's own bring-up notes |

### 3️⃣ Pinout

| Pin | Function | Electrical notes |
|---|---|---|
| VCC | Power input | Connect to 3.3V (as in this project's ESP32-S3 wiring) or 5V, depending on board rating — check your specific module |
| GND | Ground reference | Common ground with the microcontroller |
| SIG / OUT (sometimes labeled "I/O") | Digital touch output | Clean digital HIGH when touched (active-HIGH default), LOW when not touched; read directly with a plain `digitalRead()`/`Pin.value()` — no pull resistor needed, the module drives this pin actively in both states |
| Solder-jumper pads (often unlabeled or labeled with tiny letters on the back of the board) | Optional mode-select pads | Many of these tiny boards expose solder-bridge pads that map onto the bare TTP223 IC's internal mode-select pins — commonly one pad selects **momentary vs. toggle (latching) output**, and another selects **active-high vs. active-low (direct vs. inverted) output logic**. Bridging (or cutting) these tiny copper pads with a blob of solder reconfigures the chip's behavior in hardware, with no code changes needed. Not every board exposes both options — inspect the back of your specific board and consult its listing/datasheet before assuming a given jumper does what a similar-looking board's jumper does. |

### 4️⃣ How It Works

**The core idea, with an analogy:** Imagine a capacitor as two metal plates facing each other, storing a tiny electric charge between them — the closer together the plates (or the bigger/more conductive they are), the more charge they can store for a given voltage. The TTP223's copper sensing pad acts as one "plate." Your fingertip — being mostly salty conductive water — acts as a second "plate" the moment it gets close to or touches the pad, with your body (loosely coupled to ground) completing the circuit. This forms a small capacitor that didn't exist a moment ago, right there in the circuit.

Internally, the TTP223 constantly runs a small oscillator circuit whose frequency (or, equivalently, an internal RC time constant) depends on the total capacitance connected to the sensing pad. When your finger's capacitance is added to the pad, that oscillator's frequency shifts by a small, measurable amount. The chip continuously compares this measurement to a reference/threshold, and when the shift crosses that threshold, an internal comparator flips — driving the SIG/OUT pin from LOW to HIGH (or vice-versa, for inverted-logic boards). Lift your finger away, the added capacitance disappears, the oscillator's frequency shifts back, and the comparator flips the output back. All of this filtering, thresholding, and comparator-based cleanup happens **on-chip**, which is exactly why the output arrives already "debounced" — you don't need external RC debounce circuitry or a `delay()`-based software debounce routine the way you typically do for a noisy mechanical switch.

**Analogy in one line:** it's like a tiny hidden scale that's always weighing "how much extra capacitance is sitting on this pad right now," and it rings a bell (flips its output) the instant that weight crosses a set threshold — your finger is the extra "weight" it's detecting.

### 5️⃣ Wiring with Microcontrollers

**Arduino Uno/Nano (5V logic)**

| TTP223 pin | Arduino pin | Notes |
|---|---|---|
| VCC | 5V | Most TTP223 boards accept 5V happily (check your board's rated range, commonly ~2–5.5V) |
| GND | GND | Common ground |
| SIG/OUT | D2 (any digital pin) | Plain `digitalRead()`, no pull resistor needed |

**ESP32-S3 (3.3V logic) — exact project wiring**

| TTP223 pin | ESP32-S3 GPIO | Notes |
|---|---|---|
| VCC | 3V3 | Runs natively on 3.3V, matching ESP32-S3 logic levels directly |
| GND | GND | Common ground |
| SIG/OUT | GPIO40 | Clean digital HIGH/LOW on touch; used in this project to manually trigger the voice assistant as an alternative to the wake-word engine |

**Raspberry Pi Pico (3.3V logic)**

| TTP223 pin | Pico pin (example) | Notes |
|---|---|---|
| VCC | 3V3(OUT) | Use the Pico's regulated 3.3V output rail |
| GND | GND | Common ground |
| SIG/OUT | GP15 (any GPIO) | Same plain digital read as the other platforms |

Because the TTP223's output is already a clean digital level actively driven by the module itself (not an open-drain or high-impedance signal), no external resistor of any kind — pull-up, pull-down, or current-limiting — is needed on the SIG/OUT line on any of these platforms. This is one of the simplest possible sensor wiring jobs in this entire project.

### 6️⃣ Example Code

**Arduino Uno/Nano — C++**
```cpp
/*
 * I.R.O.N. reference demo -- TTP223 touch sensor digital read (Arduino Uno/Nano, C++)
 * Wiring: TTP223 VCC->5V, GND->GND, SIG/OUT->D2
 * Resistor: none needed -- module outputs a clean, actively-driven digital level
 * Library: none -- plain digitalRead()
 */
#include <Arduino.h>

const int TOUCH_PIN = 2;
const int LED_PIN = 13; // onboard LED stands in for "activate something"

void setup() {
  pinMode(TOUCH_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  bool touched = (digitalRead(TOUCH_PIN) == HIGH); // default active-HIGH, momentary mode
  digitalWrite(LED_PIN, touched ? HIGH : LOW);
  if (touched) {
    Serial.println("Touched!");
  }
  delay(20); // light polling delay -- the sensor's output is already clean/debounced
}
```

**ESP32-S3 — C++ (manual voice-assistant wake trigger, exact project GPIO)**
```cpp
/*
 * I.R.O.N. -- TTP223 touch sensor as a manual voice-assistant wake trigger (ESP32-S3, C++)
 * Wiring: TTP223 VCC->3V3, GND->GND, SIG/OUT->GPIO40
 * Library: none -- plain digitalRead()
 */
#include <Arduino.h>

const int TOUCH_PIN = 40;
bool lastState = LOW;

void setup() {
  pinMode(TOUCH_PIN, INPUT);
  Serial.begin(115200);
}

void loop() {
  bool state = digitalRead(TOUCH_PIN);
  if (state == HIGH && lastState == LOW) {           // detect the LOW->HIGH edge (touch start)
    Serial.println("Touch detected -> waking voice assistant manually");
    // wakeVoiceAssistant();  // hook this into the project's actual assistant-activation routine
  }
  lastState = state;
  delay(10);
}
```

**ESP32-S3 — MicroPython**
```python
"""
I.R.O.N. -- TTP223 touch input demo (ESP32-S3, MicroPython)
Wiring: VCC->3V3, GND->GND, SIG->GPIO40
Requires: MicroPython firmware on the ESP32-S3 (machine module built in)
"""
from machine import Pin
from time import sleep

touch = Pin(40, Pin.IN)
last = 0

while True:
    state = touch.value()
    if state == 1 and last == 0:                     # LOW->HIGH edge = touch start
        print("Touch detected -> waking voice assistant manually")
    last = state
    sleep(0.01)
```

**Raspberry Pi Pico — C++**
```cpp
/*
 * I.R.O.N. reference demo -- TTP223 touch input (Raspberry Pi Pico, C++)
 * Wiring: VCC->3V3(OUT), GND->GND, SIG->GP15 (example)
 */
#include <Arduino.h>

const int TOUCH_PIN = 15;

void setup() {
  pinMode(TOUCH_PIN, INPUT);
  Serial.begin(115200);
}

void loop() {
  if (digitalRead(TOUCH_PIN) == HIGH) {
    Serial.println("Touched!");
    delay(200); // crude delay just to avoid spamming the serial monitor in this demo
  }
}
```

**Raspberry Pi Pico — MicroPython**
```python
"""
I.R.O.N. reference demo -- TTP223 touch input (Raspberry Pi Pico, MicroPython)
Wiring: VCC->3V3(OUT), GND->GND, SIG->GP15 (example)
"""
from machine import Pin
from time import sleep

touch = Pin(15, Pin.IN)

while True:
    if touch.value():
        print("Touched!")
        sleep(0.2)   # crude delay just to avoid spamming the console in this demo
    sleep(0.01)
```

### 7️⃣ Notes & Practical Tips

**Do:**
- Verify your specific board's default output mode (momentary vs. toggle) and logic polarity (active-high vs. active-low) before wiring it into a larger project — solder-jumper defaults vary between otherwise-identical-looking boards.
- Keep the wire from the sensing pad to the microcontroller reasonably short, and route it away from motor wiring, motor driver ICs, and other switching-noise sources.
- Test touch reliability with the robot's motors actually running before finalizing placement — EMI behavior under load can differ noticeably from a quiet bench test.
- Mount the sensing pad behind a thin, non-conductive panel (plastic, thin acrylic) if you want a sealed, flush "touch here" surface — that's exactly the kind of application capacitive sensing is good at.

**Don't:**
- Don't assume every TTP223 board behaves identically — cheap clone boards vary in sensitivity, default mode, and even pinout silkscreen labeling.
- Don't mount the sensor pad directly adjacent to motor driver ICs, motor leads, or unshielded high-current switching wiring without testing — capacitive sensing can be genuinely sensitive to nearby electromagnetic noise, and this project's own bring-up notes specifically flag this as a real risk given the proximity to motor drivers.
- Don't expect pressure sensitivity or multi-touch — a single TTP223 module gives you exactly one touch zone with a binary touched/not-touched result, nothing more nuanced.
- Don't rely on it in a genuinely wet or highly humid operating environment without testing first — moisture on or near the sensing pad can cause false triggers or reduced sensitivity, since water itself has some conductivity/capacitance effect on the sensor.

**Common beginner mistakes:**
- Wiring SIG to a pin already configured with `INPUT_PULLUP` and being confused when behavior seems "off" — it's unnecessary (the module drives the line actively) and can occasionally interact oddly depending on the specific board's output drive strength.
- Not noticing a board is in toggle mode and writing polling code that assumes momentary behavior (or vice-versa) — always confirm empirically with a simple test sketch before integrating into larger logic.
- Placing the sensor pad too close to the robot's motor drivers and blaming "bad code" for what is actually an EMI-induced false trigger — a classic real-world debugging trap directly relevant to this project's own layout.

### 8️⃣ Flaws, Limitations, and What's Missing

| Known flaw / limitation | Why it happens | When NOT to use the TTP223 |
|---|---|---|
| Single touch zone only | Each module has exactly one sensing pad and one digital output — there's no multi-touch or positional information | Any application needing multiple independent touch points, a slider, or touch position/coordinates — you'd need multiple modules (or a different, multi-channel touch controller) |
| No pressure sensing | Capacitive sensing detects presence/proximity of a conductive object, not force — there's no way to distinguish a light brush from a firm press | Applications needing variable-pressure input (e.g., a "harder press = louder" control) — use a force-sensitive resistor or analog pressure sensor instead |
| Susceptible to EMI / motor noise | The sensing mechanism relies on detecting small capacitance/oscillator shifts, which can be perturbed by nearby switching noise from motor drivers, PWM motor control lines, or other high-frequency switching sources | Directly adjacent to unshielded motor drivers or high-current switching without testing and, if needed, added shielding/grounding/distance — exactly the scenario this project must watch for given its motor drivers |
| Susceptible to humidity/moisture false triggers | Water has enough conductivity/dielectric effect to influence the sensor's capacitance reading | Outdoor, high-humidity, or splash-prone environments without a validated waterproof enclosure design |
| Clone-board quality variance | Because "TTP223 module" covers many different manufacturers' boards, sensitivity, jumper behavior, and even pinout can vary between nominally identical-looking parts | Situations where you need guaranteed, datasheet-verified, consistent behavior across multiple purchased units — consider buying a single verified batch, or a name-brand touch sensor part, and testing every unit before deployment |

### 9️⃣ Comparison: TTP223 Capacitive Touch vs. Mechanical Tactile Push-Button

| Aspect | TTP223 capacitive touch | Mechanical tactile push-button |
|---|---|---|
| Moving parts | None — fully solid-state | Yes — a physical spring-loaded contact that wears with use |
| Tactile feedback | None — no physical "click," purely visual/audible feedback (if any) needs to come from elsewhere in the design | Clear physical click confirms the press instantly, even without looking |
| Sealing / water resistance | Can be mounted behind a solid, sealed non-conductive panel for a clean, water-resistant surface | Harder to seal well without a specifically water-resistant switch part; contacts can corrode if exposed |
| Debounce needed | No — handled on-chip, output arrives already clean | Yes — mechanical contacts "bounce" on press/release; needs either a hardware debounce (capacitor/Schmitt trigger) or a short software debounce delay |
| Susceptibility to noise/EMI | Can false-trigger near strong EMI sources (motor drivers, switching supplies) or in humid/wet conditions | Essentially immune to EMI — it's a physical short-circuit-or-not; not affected by nearby motor noise |
| Aesthetic / industrial design | Sleek, minimal, flush-mountable behind decorative panels | Visibly a "button," with a physical bump/travel, less flush |
| Cost | Very cheap breakout board | Also very cheap, often even cheaper as a bare component |
| Reliability under harsh conditions | Can be less predictable in electrically noisy or wet environments | More predictable and robust in noisy electrical environments; simpler failure mode (fully open or fully closed) |
| Good fit for this project's role? | **Yes**, for the touch-to-wake-assistant interaction — it matches the sleek "interactive companion" feel and sits in a location it can be kept away from the worst EMI | Would also work reliably here, and could be a reasonable fallback/backup input, particularly for a critical function like a manual stop button |

**Recommendation:** use the TTP223 (or capacitive touch generally) when the interaction is meant to feel sleek, modern, sealed, or "magical" — like this robot's manual voice-assistant wake gesture — and when you've confirmed acceptable behavior in your actual electrical environment (i.e., away from strong EMI, and not in a wet environment). Use a mechanical tactile push-button instead whenever absolute reliability, tactile confirmation, or immunity to electrical noise matters more than aesthetics — for example, a physical emergency-stop button on a mobile robot is a strong candidate for a mechanical switch rather than a capacitive pad, precisely because you want guaranteed behavior even in a noisy, motor-driven environment.

### 🔟 Demo Project Ideas

1. **Touch-activated relay/lamp switch** — touch the TTP223 to toggle a relay module controlling a lamp or fan, using the board's toggle-mode jumper (or software toggle logic) for a latching on/off behavior.
2. **Touch-to-record voice memo button** — hold or tap the sensor to start/stop recording audio to an SD card or send it to a speech-to-text service, directly analogous to this project's touch-to-wake-assistant use case.
3. **Capacitive doorbell** — mount the sensing pad behind a sealed decorative panel by a door, and trigger a buzzer, chime, or notification when touched.
4. **Touch-based combination lock** — use several TTP223 modules (one per "digit" or zone) and require touching them in a specific sequence to unlock a servo-driven latch.
5. **Wake-a-project-from-sleep trigger** — use the touch output to bring a microcontroller out of deep sleep (checking that your chosen GPIO supports wake-from-sleep on your specific chip/board), directly mirroring this project's manual voice-assistant activation role but for power-saving wake-up instead.
6. **Touch-triggered camera/selfie-timer shutter** — a simple hands-free photo trigger for a hobby camera project, avoiding the vibration a physical button press can introduce.

**Section summary — TTP223:** Best used for a single, sleek, no-moving-parts touch interaction point — exactly the "tap to wake the assistant" role it fills in this project. Ideal for beginners because wiring is trivial (three wires, no resistor, no debounce code) and the behavior is easy to reason about. Before choosing it over a plain mechanical button, consider your electrical environment (motor noise, humidity) and whether you need tactile confirmation or multi-touch/pressure sensing — if any of those matter more than aesthetics, a mechanical push-button remains the more dependable choice.


---

# I2S Digital Audio Peripherals: INMP441 Microphone & MAX98357A Amplifier

Both parts covered here are **I2S digital audio** peripherals used in the I.R.O.N. (Interactive Road Obstacle Navigator) robot's voice-assistant pipeline: the INMP441 captures the wake-word / speech audio that gets sent to cloud STT, and the MAX98357A plays back the cloud TTS response through a small speaker. On I.R.O.N.'s ESP32-S3-WROOM-1 N16R8, they run on the chip's two independent I2S peripherals at the same time — mic on I2S0, amp on I2S1 — which is why they never fight over the bus. Each part gets its own full write-up below.

---

## INMP441 (I2S MEMS Microphone)

### 1️⃣ Overview

The INMP441 is a small, omnidirectional **MEMS (Micro-Electro-Mechanical System) digital microphone** that outputs audio as a serial **I2S** digital stream instead of an analog voltage. In plain terms: sound goes in one side (a tiny hole in the package), and clean, already-digitized 24-bit audio numbers come out the other side over three wires (clock, word-select, data) — no external ADC, no analog front end, no op-amp gain stage required on your part.

**Typical use cases:** voice assistants and wake-word detection (exactly I.R.O.N.'s use case), voice recorders, sound-level/noise monitors, conferencing/speakerphone hardware, and small multi-mic arrays for basic direction sensing in more advanced designs.

**Manufacturer & history:** The INMP441 was originally released by **InvenSense**, a company founded in 2003 that built its early reputation on MEMS motion sensors (accelerometers and gyroscopes — the well-known MPU-6050/9250 IMU family is also theirs) before expanding into MEMS microphones for the smartphone and consumer-electronics market. InvenSense was acquired by **TDK** in 2017 for roughly $1.3 billion, and TDK/InvenSense continues to list the INMP441 in its product line today. MEMS microphones as a category emerged in the 1990s–2000s as an alternative to traditional **electret condenser microphones (ECMs)**. The driving problem: ECMs use a permanently-charged foil diaphragm that is damaged by the high heat of automated SMT reflow soldering, historically forcing manufacturers to hand-solder or wave-solder microphones onto boards — a poor fit for high-volume smartphone assembly lines. MEMS mics are built on silicon using semiconductor fabrication techniques, so they survive reflow ovens just like any other SMD part, are far more consistent unit-to-unit, and shrink easily. Pairing a MEMS capsule with an **on-chip digital output (I2S)** rather than a raw analog signal removes another pain point: analog mic signals are tiny and easily corrupted by noise picked up over PCB traces or wires, especially troublesome inside a phone (or a robot!) crammed with switching regulators and motors. Digitizing right at the microphone means the noise-sensitive part of the signal path is only a few millimeters long.

On naming: InvenSense never published a definitive public explanation of the "INMP441" part-numbering scheme that we're aware of. A reasonable guess is that "INMP" stands for something like "InvenSense Microphone," but treat that as an educated guess, not a documented fact — we'd rather say "we're not sure" than invent a backstory.

### 2️⃣ Key Specifications

| Parameter | Value |
|---|---|
| Operating voltage | 1.8 V – 3.3 V (commonly run at 3.3V) |
| Supply current | ~1.4 mA typical during operation (no dedicated ultra-low-power sleep mode documented) |
| Signal-to-noise ratio (SNR) | 61 dBA — high for a MEMS capsule this size |
| Sensitivity | -26 dBFS |
| Output data format | 24-bit words, I2S serial digital (no analog output pin at all) |
| Oversampling / frame ratio | 64 SCK (bit clock) cycles per WS (word select) cycle — standard stereo I2S frame |
| Directionality | Omnidirectional |
| Communication interface | I2S (3-wire: WS/LRCLK, SCK/BCLK, SD) |
| Channel selection | Hardware strap (L/R pin) — selects which stereo slot the mic's data appears in |

**What makes it stand out:** most cheap hobbyist microphones (electret capsules) hand you a noisy analog voltage and leave the ADC, gain staging, and noise immunity entirely up to you. The INMP441 does all of that inside the package and hands you a ready-to-use 24-bit digital number, with a genuinely good SNR for its size and price point. Because it's fully digital from the moment sound hits the diaphragm, it's also comparatively immune to electrical noise on the wires between the mic and your microcontroller — useful on a robot full of motor and servo noise.

### 3️⃣ Pinout

| Pin | Function | Electrical Notes |
|---|---|---|
| VDD | Power input | 1.8V–3.3V. Draws very little current; fine to power straight from an MCU's 3.3V regulator. |
| GND | Ground | Common ground with the MCU. |
| L/R | Channel-select strap | Digital input. Tie to **GND** → mic's data appears in the *left* slot. Tie to **VDD** → *right* slot. Must not be left floating — an unconnected L/R pin gives undefined/inconsistent channel behavior. |
| WS | Word Select (a.k.a. LRCLK) | Digital input from the host MCU. A slow square wave at the sample rate that marks left-vs-right frame timing. |
| SCK | Serial (Bit) Clock | Digital input from the host MCU. Toggles once per data bit; typically a few MHz. |
| SD | Serial Data output | Digital **output** from the mic to the MCU. High-impedance (tri-stated) during the time slot it wasn't assigned via L/R, so multiple mics can share a bus without colliding. |

In this build: VDD → 3.3V, GND → GND, L/R → GND (left channel), WS → GPIO1, SCK → GPIO2, SD → GPIO4 (all on the ESP32-S3's I2S0 peripheral).

### 4️⃣ How It Works

**The physical sensing part.** Inside the INMP441's package sits a tiny silicon diaphragm suspended a few microns above a fixed, perforated backplate — together they form a capacitor. Sound waves push and pull on the diaphragm, changing the gap and therefore the capacitance. An analogy: imagine a drum skin stretched a hair's-width above a metal grid; every time the skin flexes inward from a sound wave, the electrical "distance" between skin and grid changes measurably. An on-chip ASIC continuously measures that tiny capacitance change and turns it into a proportional voltage, then a **sigma-delta ADC** — an oversampling converter that trades very high sampling speed for excellent resolution — converts that voltage into a high-rate bitstream, which is decimated and filtered down into clean 24-bit PCM (Pulse-Code Modulation) audio words.

**I2S protocol basics (introduced here; the MAX98357A section below builds on this).** I2S ("Inter-IC Sound") is a serial bus standard, originally defined by Philips (now NXP) in the 1980s, purpose-built for moving digital audio between chips. It uses three signals:

- **SCK / BCLK (bit clock):** a fast clock that ticks once per audio *bit*. Think of it as the metronome keeping the beat.
- **WS / LRCLK (word select):** a slower square wave at the *sample rate* — one full low-high cycle per audio sample. Its level tells everyone on the bus which channel's word is currently being transmitted: for the duration WS is low, it's the left channel's turn; while WS is high, it's the right channel's turn (or vice versa, depending on the exact I2S sub-format).
- **SD / DATA:** the actual serialized audio data, sent one bit at a time (most-significant-bit first), synchronized to SCK.

A useful analogy: WS is a conductor pointing left, then right, telling the orchestra which section plays next; SCK is the beat that paces every single note within that section's passage; SD is the music itself, one note (bit) at a time.

**Why the L/R pin matters for I2S timing.** I2S frames are built around *stereo* slots even when only one microphone exists. The INMP441 is a single, mono capsule, so the L/R pin tells it which of the two time slots (left or right) to place its 24-bit word into. During the *other* slot, the mic deliberately drives its SD line to high-impedance (tri-state) rather than driving 0V or 3.3V — this is what allows two INMP441s (one strapped left, one strapped right) to share the exact same WS/SCK/SD wires and produce a genuine stereo pair without any bus arbitration logic. In this project, with only one mic, L/R is tied to GND and the ESP32 is configured to read only the left slot.

**Putting it together for GPIO4 (SD).** On every SCK pulse, the INMP441 shifts one more bit of its current 24-bit word onto SD. The ESP32's I2S0 peripheral watches WS to know which slot is active, counts SCK edges to know bit position, and assembles the incoming bits into a 32-bit-aligned sample (the datasheet's 24 significant bits arrive padded inside a 32-bit slot in most driver configurations) — all done automatically by the hardware I2S peripheral, not by your application code.

### 5️⃣ Wiring with Microcontrollers

**Arduino Uno / Nano (ATmega328P) — important limitation.** Classic AVR-based Uno/Nano boards have **no hardware I2S peripheral at all**. I2S requires precisely-timed, continuously-clocked multi-wire serial transfer, which the ATmega328P's hardware (SPI, I2C, UART) simply cannot generate in the required format. Libraries like `I2S.h` exist for **SAMD-based** Arduinos (e.g., Zero, MKR family) which do have a hardware I2S-capable peripheral, but there is no equivalent for classic AVR Uno/Nano. The only way to get *anything* I2S-like out of an Uno/Nano is manual "bit-banging" (toggling pins in software), which is too slow and jittery for real audio capture at usable sample rates. **Recommendation: don't use the INMP441 with a plain Uno/Nano for real audio work** — use it as a learning exercise only, and reach for an ESP32 or RP2040 (Pico) for anything real.

| Uno/Nano Pin (reference only) | INMP441 Pin | Notes |
|---|---|---|
| 3.3V (Uno's onboard 3.3V regulator) | VDD | Low current draw, safe for the small onboard regulator |
| GND | GND | |
| GND | L/R | Left channel |
| D8 (bit-banged) | WS | Software-toggled, far slower than real I2S timing |
| D9 (bit-banged) | SCK | Software-toggled |
| D10 (digitalRead) | SD | Data read manually, bit by bit |

**ESP32 (this project's exact wiring — I2S peripheral #0):**

| ESP32-S3 Pin | INMP441 Pin | Notes |
|---|---|---|
| 3.3V | VDD | |
| GND | GND | |
| GND | L/R | Selects left channel |
| GPIO1 | WS | Word select / LRCLK |
| GPIO2 | SCK | Bit clock |
| GPIO4 | SD | Data output from mic into ESP32 |

**Raspberry Pi Pico (RP2040):** the RP2040 has no dedicated I2S hardware block either, but it has **PIO (Programmable I/O)** — small, flexible state machines that can be programmed to implement custom serial protocols, including I2S, in hardware-timed fashion (not bit-banged in the slow software sense). Community and core-bundled libraries (see Section 6) use PIO to give genuinely usable I2S on the Pico. Because PIO can route to nearly any GPIO, the pin numbers below are just a sensible example, not a hard requirement.

| Pico Pin (example) | INMP441 Pin | Notes |
|---|---|---|
| 3V3(OUT) | VDD | |
| GND | GND | |
| GND | L/R | Left channel |
| GPIO16 | SCK | Bit clock |
| GPIO17 | WS | Word select (some libraries fix WS = BCLK pin + 1; see Section 6) |
| GPIO18 | SD | Data output from mic into Pico |

### 6️⃣ Example Code

**Arduino Uno/Nano — honest limited/bit-banged demo (educational only, not real audio):**

```cpp
/*
  INMP441 on Arduino Uno/Nano — EDUCATIONAL BIT-BANG DEMO ONLY
  ---------------------------------------------------------------
  Purpose: Demonstrate I2S *timing* by manually toggling the bit
  clock and reading data, since the ATmega328P (Uno/Nano) has NO
  hardware I2S peripheral. This sketch is NOT capable of capturing
  real usable audio -- it is far too slow and jittery. Treat it as
  a way to see the I2S waveform relationship, not as a mic recorder.
  For actual audio work, use an ESP32 or RP2040 (Pico) instead.

  Wiring (reference only):
    INMP441 VDD -> Arduino 3.3V   (Uno/Nano's onboard 3.3V regulator, low current OK)
    INMP441 GND -> Arduino GND
    INMP441 L/R -> GND            (selects left channel slot)
    INMP441 WS  -> D8             (bit-banged word select)
    INMP441 SCK -> D9             (bit-banged bit clock)
    INMP441 SD  -> D10            (data read with digitalRead)

  No library required -- everything here is manual digitalWrite/digitalRead.
*/

const int PIN_WS  = 8;
const int PIN_SCK = 9;
const int PIN_SD  = 10;

void setup() {
  pinMode(PIN_WS, OUTPUT);
  pinMode(PIN_SCK, OUTPUT);
  pinMode(PIN_SD, INPUT);
  Serial.begin(115200);
  digitalWrite(PIN_WS, LOW);   // start on the "left" half of the frame
  digitalWrite(PIN_SCK, LOW);
}

// Bit-bang exactly one 32-bit slot (INMP441 sends 24 significant bits
// inside a 32-bit slot) and return the raw value. This is far too
// slow to be a real sample rate -- it only shows the *shape* of the
// protocol.
long readOneSlotBitBanged(bool leftSlot) {
  long value = 0;
  digitalWrite(PIN_WS, leftSlot ? LOW : HIGH); // WS level picks the channel slot
  for (int bit = 0; bit < 32; bit++) {
    digitalWrite(PIN_SCK, HIGH);   // rising edge: mic shifts next bit onto SD
    delayMicroseconds(2);
    int bitVal = digitalRead(PIN_SD);
    value = (value << 1) | bitVal;
    digitalWrite(PIN_SCK, LOW);    // falling edge: prepare for next bit
    delayMicroseconds(2);
  }
  return value;
}

void loop() {
  long sample = readOneSlotBitBanged(true); // read the left slot the mic is assigned to
  Serial.println(sample);
  delay(50); // this whole loop runs at only a few Hz -- nowhere near audio rate
}
```

**ESP32 — C++ (Arduino ESP32 core, `driver/i2s.h`):**

```cpp
/*
  INMP441 I2S MEMS microphone -- ESP32 (Arduino core), C++
  ----------------------------------------------------------
  Purpose: Capture 16/24-bit-ish PCM audio samples from the INMP441 over
  I2S0 and print a rough amplitude reading to Serial (basic level-meter demo).

  Wiring (I.R.O.N. project, I2S peripheral #0):
    INMP441 VDD -> ESP32-S3 3.3V
    INMP441 GND -> ESP32-S3 GND
    INMP441 L/R -> GND            (selects LEFT channel slot)
    INMP441 WS  -> GPIO1          (word select / LRCLK)
    INMP441 SCK -> GPIO2          (bit clock)
    INMP441 SD  -> GPIO4          (serial data OUT of the mic, INTO the ESP32)

  Library: "driver/i2s.h" -- part of the ESP-IDF, bundled automatically
  with the "esp32" board package in Arduino IDE Boards Manager
  (Espressif Systems). No separate install needed once the esp32
  board package is installed.
*/

#include <Arduino.h>
#include "driver/i2s.h"

#define I2S_PORT      I2S_NUM_0   // mic uses the FIRST I2S peripheral
#define PIN_WS        1
#define PIN_SCK       2
#define PIN_SD        4
#define SAMPLE_RATE   16000       // 16 kHz is plenty for voice
#define BUF_SAMPLES   256

int32_t sampleBuffer[BUF_SAMPLES];

void setup() {
  Serial.begin(115200);

  i2s_config_t i2sConfig = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),  // ESP32 is I2S master, receiving
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,  // INMP441 sends 24 bits inside a 32-bit slot
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,   // we wired L/R to GND = left channel only
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = BUF_SAMPLES,
    .use_apll = false
  };

  i2s_pin_config_t pinConfig = {
    .bck_io_num = PIN_SCK,
    .ws_io_num = PIN_WS,
    .data_out_num = I2S_PIN_NO_CHANGE, // not used in RX mode
    .data_in_num = PIN_SD
  };

  i2s_driver_install(I2S_PORT, &i2sConfig, 0, NULL);
  i2s_set_pin(I2S_PORT, &pinConfig);
}

void loop() {
  size_t bytesRead = 0;
  i2s_read(I2S_PORT, sampleBuffer, sizeof(sampleBuffer), &bytesRead, portMAX_DELAY);

  int samplesRead = bytesRead / sizeof(int32_t);
  long sumAbs = 0;
  for (int i = 0; i < samplesRead; i++) {
    int32_t raw = sampleBuffer[i] >> 14; // shift down: keeps the meaningful upper bits
    sumAbs += abs(raw);
  }
  long avgLevel = (samplesRead > 0) ? (sumAbs / samplesRead) : 0;

  Serial.println(avgLevel); // crude mic level meter output
}
```

**ESP32 — MicroPython (`machine.I2S`):**

```python
"""
INMP441 I2S MEMS microphone -- ESP32, MicroPython
---------------------------------------------------
Purpose: Capture audio frames from the INMP441 using the built-in
machine.I2S class and print a rough amplitude level.

Wiring (I.R.O.N. project, I2S peripheral #0):
  INMP441 VDD -> 3.3V
  INMP441 GND -> GND
  INMP441 L/R -> GND      (left channel)
  INMP441 WS  -> GPIO1    (word select)
  INMP441 SCK -> GPIO2    (bit clock)
  INMP441 SD  -> GPIO4    (data out of mic, into ESP32)

Module: machine.I2S is built into MicroPython's ESP32 port firmware
(no pip install -- just flash a MicroPython build for ESP32 that
includes I2S support, from micropython.org/download).
"""

from machine import I2S, Pin
import struct

SAMPLE_RATE = 16000

audio_in = I2S(
    0,                      # I2S peripheral 0 -- matches the mic's dedicated bus
    sck=Pin(2),             # bit clock
    ws=Pin(1),              # word select
    sd=Pin(4),              # serial data (mic -> ESP32)
    mode=I2S.RX,            # ESP32 receives audio from the mic
    bits=32,                # INMP441 delivers 24 significant bits inside a 32-bit slot
    format=I2S.MONO,        # only one channel is populated (L/R tied to GND)
    rate=SAMPLE_RATE,
    ibuf=4000,              # internal DMA buffer size in bytes
)

buf = bytearray(1024)

while True:
    num_bytes = audio_in.readinto(buf)  # blocks until buffer fills
    if num_bytes:
        # Unpack as 32-bit signed samples and compute a crude average level
        count = num_bytes // 4
        samples = struct.unpack("<%di" % count, buf[:num_bytes])
        avg = sum(abs(s >> 14) for s in samples) // count  # drop the mostly-empty low bits
        print(avg)
```

**Raspberry Pi Pico — C++ (Arduino-Pico core, bundled `I2S.h`):**

```cpp
/*
  INMP441 I2S MEMS microphone -- Raspberry Pi Pico (RP2040), C++
  --------------------------------------------------------------
  Purpose: Capture audio using the I2S library bundled with the
  Arduino-Pico core (earlephilhower/arduino-pico), which implements
  I2S over the RP2040's PIO (Programmable I/O) peripheral.

  Install: In Arduino IDE, add the board package URL for
  earlephilhower's arduino-pico core via Boards Manager, then
  install "Raspberry Pi Pico/RP2040" boards. The I2S library ships
  with the core -- no separate library install needed.

  Wiring (example pins -- PIO I2S can be remapped to nearly any GPIO;
  note this library fixes WS/LRCLK = BCLK pin + 1):
    INMP441 VDD -> Pico 3V3(OUT)
    INMP441 GND -> GND
    INMP441 L/R -> GND      (left channel)
    INMP441 SCK -> GPIO16   (bit clock)
    INMP441 WS  -> GPIO17   (word select -- automatically BCLK + 1)
    INMP441 SD  -> GPIO18   (data out of mic, into Pico)
*/

#include <I2S.h>

#define PIN_SCK  16
#define PIN_SD   18

I2S i2s(INPUT);  // create an I2S object configured as an audio INPUT (mic capture)

void setup() {
  Serial.begin(115200);
  i2s.setBCLK(PIN_SCK);      // bit clock pin; WS is implicitly GPIO17 (BCLK + 1)
  i2s.setDATA(PIN_SD);       // data pin
  i2s.setBitsPerSample(32);  // INMP441's 24 bits arrive inside a 32-bit slot
  i2s.begin(16000);          // 16 kHz sample rate
}

void loop() {
  int32_t left, right;
  if (i2s.read32(&left, &right)) {   // blocking read of one stereo frame
    int32_t level = abs(left >> 14); // left channel only, since L/R is tied to GND
    Serial.println(level);
  }
}
```

**Raspberry Pi Pico — MicroPython (native `machine.I2S` on rp2, PIO-based):**

```python
"""
INMP441 I2S MEMS microphone -- Raspberry Pi Pico (RP2040), MicroPython
------------------------------------------------------------------------
Purpose: Capture audio using machine.I2S, implemented on the rp2 (Pico)
port using the RP2040's PIO peripheral. This native rp2 I2S support was
largely contributed by Mike Teachman; see the companion example
repository "micropython-i2s-examples" (GitHub: miketeachman/
micropython-i2s-examples) for many more worked examples and notes on
which firmware builds include it.

Install: flash a recent official Raspberry Pi Pico MicroPython UF2
(from micropython.org/download, rp2 port) that includes I2S support.
machine.I2S is then available with no extra install.

Wiring (example pins):
  INMP441 VDD -> 3V3
  INMP441 GND -> GND
  INMP441 L/R -> GND
  INMP441 SCK -> GPIO16
  INMP441 WS  -> GPIO17
  INMP441 SD  -> GPIO18
"""

from machine import I2S, Pin
import struct

SAMPLE_RATE = 16000

audio_in = I2S(
    0,
    sck=Pin(16),
    ws=Pin(17),
    sd=Pin(18),
    mode=I2S.RX,
    bits=32,
    format=I2S.MONO,
    rate=SAMPLE_RATE,
    ibuf=4000,
)

buf = bytearray(1024)

while True:
    n = audio_in.readinto(buf)
    if n:
        count = n // 4
        samples = struct.unpack("<%di" % count, buf[:n])
        avg = sum(abs(s >> 14) for s in samples) // count
        print(avg)
```

### 7️⃣ Notes & Practical Tips

- **Never leave L/R floating.** An unstrapped L/R pin gives unpredictable channel assignment. Always tie it firmly to GND or VDD.
- **Watch for I2S peripheral/pin conflicts.** The ESP32 has two independent I2S peripherals (I2S0 and I2S1). If you're also driving a MAX98357A amp, put the mic and amp on *different* peripherral numbers (as this project does: mic on I2S0, amp on I2S1) so neither steals the other's DMA/clock resources.
- **Bit-alignment gotchas are the #1 beginner headache.** I2S has multiple sub-formats (standard Philips I2S vs. left-justified, etc.), and mismatched formats between the mic and your driver configuration commonly show up as audio that's present but distorted, at half volume, or shifted by one bit. If your captured audio sounds "there but wrong," suspect format/alignment before suspecting hardware.
- **Remember the bit-shift.** Many INMP441+ESP32 tutorials configure the I2S peripheral for 32-bit slots (because that's what the hardware moves), but only the upper portion of each word is meaningful audio data. Forgetting to right-shift the raw value produces samples that look like near-silent noise or wildly clipped garbage depending on how your code interprets the raw 32-bit integer.
- **Don't block the mic's sound port.** Most breakout boards have a small acoustic port on the bottom or top of the package. Solder mask overspray, foam padding, or a sealed 3D-printed enclosure without a vent hole will muffle or kill the audio.
- **Keep SCK wiring short.** The bit clock runs at a few MHz; long, unshielded breadboard jumpers can pick up noise or ring badly at that frequency, corrupting bits.
- **Power draw is trivial** (~1.4 mA) — you can power it straight off an MCU's onboard 3.3V regulator without a second thought, unlike higher-current peripherals.

### 8️⃣ Flaws, Limitations, and What's Missing

| Limitation | Detail |
|---|---|
| Fixed gain | No hardware AGC (automatic gain control) or gain-adjust pin — all gain/normalization must be done digitally in software. |
| Digital-only output | No analog output option whatsoever; a microcontroller without an I2S-capable peripheral (or PIO-based equivalent) cannot use this part at all. |
| Single mic, no spatial sensing | One capsule = no phase/time-of-arrival information, so no beamforming or direction-of-arrival estimation. That needs a synchronized multi-mic array. |
| No onboard voice intelligence | No built-in voice-activity detection or wake-word DSP — the mic just hands you raw PCM; all "listening" logic runs on the host MCU or in the cloud. |
| Noise sensitivity to supply | With no AGC, any noise riding on VDD shows up in the digitized signal since there's no adaptive compensation. |

**When not to use it:** skip the INMP441 if your microcontroller has no I2S (or I2S-capable PIO) peripheral and you're not willing to add one; if you need a plug-and-play analog signal you can feed straight into a basic ADC pin; or if your project needs multi-mic direction sensing or on-chip wake-word detection built into the sensor itself (look at dedicated smart-mic/voice-processor modules for that).

### 9️⃣ Comparison

**INMP441 (I2S digital MEMS mic) vs. analog electret breakout (e.g., MAX9814 / MAX4466):**

| Aspect | INMP441 (I2S MEMS) | MAX9814 / MAX4466 (analog electret + amp) |
|---|---|---|
| Signal type | Digital (I2S PCM) | Analog voltage, needs host ADC |
| Noise immunity over wiring | High — digitized right at the sensor | Lower — analog signal vulnerable to EMI/noise pickup on the wire, especially near motors |
| MCU requirement | Needs I2S (or PIO-based I2S) peripheral | Works with any MCU that has a basic analog input pin (great for Uno/Nano) |
| Gain control | Fixed, digital-only adjustment | MAX9814 has onboard AGC; MAX4466 has a manual trim-pot gain |
| Beginner friendliness | Slightly more setup (protocol, driver config) | Simpler for absolute beginners — read an analog pin and go |
| Typical SNR/fidelity | Generally better and more consistent | Decent, but more variable and lower headroom |
| Multi-mic arrays | Straightforward via shared bus + L/R strapping | Each mic needs its own ADC channel |

**Recommendation:** for a plain Arduino Uno/Nano project or an absolute beginner who just wants "clap detector" style analog sensing, MAX4466/MAX9814 is the easier and more immediate choice. For an ESP32/Pico-based project like I.R.O.N. — especially one living inside an electrically noisy robot chassis with motors and servos — the INMP441's digital output and better noise immunity make it the clearly better pick, which is exactly why the project uses it.

### 🔟 Demo Project Ideas

1. **Audio level meter** — stream mic amplitude to an OLED display or the Arduino Serial Plotter as a live VU-style bar.
2. **Voice recorder to SD/flash** — capture button-triggered WAV clips for later playback.
3. **Clap/threshold "wake" detector** — trigger a robot action when amplitude crosses a threshold, a simplified stand-in for wake-word detection.
4. **ESP32-to-ESP32 walkie-talkie** — stream this mic's audio over Wi-Fi/ESP-NOW from one board into another board's MAX98357A + speaker (pairs naturally with demo #3 in the MAX98357A section below).
5. **Voice-assistant capture front end** — exactly I.R.O.N.'s use case: continuously buffer mic audio, detect a wake word or push-to-talk trigger, then ship the clip off to a cloud STT/LLM pipeline.
6. *(bonus)* **Simple spectrum/FFT visualizer** — run a lightweight FFT on captured samples and show a crude frequency bar graph on a small display.

**Summary — INMP441:** best used whenever you need clean, digitally-transmitted microphone audio on a microcontroller that already has (or can add via PIO) an I2S peripheral — voice assistants, recorders, and noise-prone robotic platforms are the sweet spot. Best suited to intermediate makers comfortable configuring a serial audio peripheral; absolute beginners on plain Uno/Nano boards will have a much smoother time with a simple analog electret breakout instead. Before choosing it, confirm your MCU has real I2S (or PIO-I2S) support, and accept that gain/AGC and any "smart listening" logic (wake-word, VAD) will be entirely your software's responsibility.

---

## MAX98357A (I2S Class-D Audio Amplifier)

### 1️⃣ Overview

The MAX98357A is a small **Class-D audio power amplifier** with a twist that matters a lot for hobbyist projects: it accepts **digital I2S audio directly** and drives a speaker itself — no external DAC chip, no analog input stage, no separate power-amp IC. In plain terms: you hand it a serial digital audio stream over three wires (clock, word-select, data), and a small speaker connected to its output pins makes sound. It is a full "digital audio in, sound out" solution on one small chip.

**Typical use cases:** text-to-speech playback (I.R.O.N.'s use case), notification/alert tones, simple Bluetooth or Wi-Fi speaker projects, voice-assistant response playback, and any compact embedded project that needs audio output without the board space or complexity of a separate DAC + analog amplifier chain.

**Manufacturer & history:** The MAX98357A was released by **Maxim Integrated**, a chip company founded in 1983 known for analog and mixed-signal parts. Maxim Integrated was acquired by **Analog Devices (ADI)** in an all-stock deal that closed in August 2021 (reported around $21 billion), so the part is now sold under the Analog Devices umbrella, though "Maxim" branding still appears throughout its datasheet and part history. **Class-D amplification** itself predates digital audio by decades — it's simply the next letter in amplifier classification after Class A, B, and AB (and C), *not* an acronym for "digital," a common misconception. The core idea (rapidly switching output transistors fully on or fully off, rather than running them in a continuously-conducting linear mode) was originally implemented with purely analog PWM generation, and only later became a natural fit for chips that could decode digital audio directly into switching timing. Maxim's specific innovation with the MAX98357A family was combining that Class-D output stage with an **on-chip digital-audio decoder**, so a single small IC could take I2S in and push a speaker directly — eliminating what used to be at least two separate chips (a DAC and a linear or Class-D amp) from a design. This chip became extremely popular in the maker/IoT scene in large part because of accessible breakout boards (Adafruit's "I2S 3W Class D Amplifier Breakout" being a widely used example), which made it a go-to part for ESP32/Raspberry-Pi-based smart speakers, voice assistants, and robotics projects — including this one.

### 2️⃣ Key Specifications

| Parameter | Value |
|---|---|
| Operating voltage (VIN) | 2.5 V – 5.5 V |
| Supply current | ~2.4 mA typical while playing at no load; well under 1 mA (µA-level) in shutdown — exact shutdown figure varies slightly by datasheet revision |
| Output power | Up to roughly 3.2 W into a 4Ω speaker at 5V supply (rated at the datasheet's specified distortion threshold) |
| Minimum rated speaker impedance | ~3 Ω (this project's 3Ω speaker sits right at that minimum — keep volume moderate) |
| Communication interface | I2S digital audio input (no analog audio input exists on this chip at all) |
| Gain options | Selectable via GAIN pin: roughly 3 / 6 / 9 / 12 / 15 dB depending on how GAIN is strapped (direct tie or resistor divider — see datasheet for exact resistor values); **floating GAIN defaults to 9 dB** |
| Channel handling | Mono Class-D bridge output only; SD pin (via direct tie or resistor divider) can select left-only, right-only, or left+right-averaged mono output |
| Efficiency | Roughly 85–92% typical for a Class-D stage — dramatically better than a linear Class-A/AB amp of similar output power |

**What makes it stand out:** it needs *nothing else* to turn digital audio into sound — no DAC, no separate analog amplifier, no external LC output filter for most small-speaker use cases (it's filterless-output capable, relying on the speaker/wiring's own inductance). That collapses what used to be a multi-chip audio output chain into one tiny QFN package.

### 3️⃣ Pinout

| Pin | Function | Electrical Notes |
|---|---|---|
| VIN | Power input | 2.5V–5.5V. In this build, powered from the project's 5V rail. |
| GND | Ground | Common ground with the MCU and speaker return. |
| BCLK | Bit clock | Digital input from host MCU, I2S-logic-level compatible (works fine with 3.3V logic even when VIN=5V). |
| LRC | Word select / LRCLK | Digital input from host MCU. |
| DIN | Serial audio data input | Digital input from host MCU — carries the I2S PCM stream. |
| GAIN | Gain-select strap | Analog/strap pin. Tie to GND/VDD directly or via resistor divider to set fixed gain. **Left floating in this build → defaults to 9 dB** — a detail easy to miss since many tutorials never mention it. |
| SD | Shutdown / channel-select strap | Dual-purpose digital input. Tied to GND = shutdown (chip off). Tied directly to VIN = enabled, mono (left+right averaged) output — **this build's wiring**. An intermediate voltage via resistor divider instead selects left-only or right-only channel output (see datasheet for exact divider values). |
| Speaker + / − | Class-D differential output | Output pins, not I2S — connect directly to a speaker. Do not connect either output pin to ground; this is a bridge (differential) output. |

In this build: VIN → 5V rail, GND → GND, BCLK → GPIO5, LRC → GPIO6, DIN → GPIO7, SD → 3.3V (direct tie), GAIN → floating (unconnected, defaults to 9 dB), speaker outputs → a 3Ω speaker (all on the ESP32-S3's I2S1 peripheral, kept separate from the mic's I2S0).

### 4️⃣ How It Works

**Class-D switching, explained simply.** Traditional linear amplifiers (Class A or Class AB) keep their output transistors partially "on" all the time, continuously dropping voltage across them to produce the desired output level — but any voltage dropped across a partially-on transistor is wasted as heat. That's why old-school amplifiers need big heatsinks and burn noticeable power even at modest volume. A **Class-D** amplifier instead drives its output transistors fully ON or fully OFF, switching between the two states at a high frequency (hundreds of kHz), producing a rapid train of full-amplitude pulses whose *duty cycle* (proportion of time spent "on" vs. "off") represents the instantaneous audio amplitude — essentially a PWM-like output stage. Because the transistors spend almost no time in the lossy in-between state, efficiency jumps dramatically (commonly 85–92%+, versus roughly 25–50% for Class AB). The speaker's own coil inductance (plus the wiring) naturally smooths that fast switching train into the audible waveform your ear actually hears — which is why many small Class-D designs, including this chip in typical use, don't need a bulky external LC output filter.

**No separate DAC needed — how.** In a conventional audio chain, a DAC chip first converts digital PCM samples into an analog voltage, and *then* a separate amplifier chip boosts that analog voltage to speaker-driving levels. The MAX98357A skips the middle step: its internal digital modulator reads the incoming I2S PCM words directly and calculates the switching timing needed to represent each sample's amplitude, driving the output transistor bridge straight from the digital domain. There's no analog voltage ever produced internally that a separate stage has to then amplify — the digital-to-sound conversion and the amplification happen as one combined operation. This is exactly why the datasheet calls it a mono Class-D amplifier "with I2S", rather than "DAC + amplifier": practically, it removes a chip, removes the analog signal path between DAC-output and amp-input (a classic place for noise to sneak in), and shrinks board space and BOM cost versus the traditional DAC-plus-linear-amp approach.

**Decoding the I2S frame (building on the INMP441 section above).** The same WS/BCLK/DATA relationship described in the INMP441 write-up applies here in reverse: the MCU is the master driving BCLK and LRC, and DIN carries outgoing PCM data that the MAX98357A reads bit-by-bit, reconstructing left and right sample words each frame. Because this build ties SD directly to VIN (rather than through a resistor divider to bias it to an intermediate voltage), the chip is configured to average the left and right channels together into one mono output — which is why, in the example code below, sending identical values on both the left and right slots produces the cleanest result (there's nothing for the averaging step to "cancel out" or distort).

### 5️⃣ Wiring with Microcontrollers

**Arduino Uno / Nano (ATmega328P) — same fundamental limitation as the INMP441.** The ATmega328P has no hardware I2S peripheral, and generating a stable, jitter-free, continuously-clocked I2S stream in software is extremely difficult at real audio sample rates. Feeding a Class-D amplifier a jittery bit-banged clock is a particularly bad combination — timing glitches on BCLK/LRC tend to show up as audible clicks, buzzing, or a garbled tone rather than clean audio. As with the mic, `I2S.h`-style libraries exist for SAMD-based Arduinos, not classic AVR Uno/Nano. **Recommendation: don't use the MAX98357A with a plain Uno/Nano for anything beyond a rough educational demo** — use an ESP32 or RP2040 (Pico) for real playback quality.

| Uno/Nano Pin (reference only) | MAX98357A Pin | Notes |
|---|---|---|
| 5V | VIN | |
| GND | GND | |
| 5V | SD | Always-enabled, mono output (same wiring philosophy as the ESP32/Pico builds below) |
| D5 (bit-banged) | BCLK | Software-toggled, far too slow/jittery for clean audio |
| D6 (bit-banged) | LRC | Software-toggled |
| D7 (bit-banged) | DIN | Software-toggled |

**ESP32 (this project's exact wiring — I2S peripheral #1, separate from the mic's I2S0):**

| ESP32-S3 Pin | MAX98357A Pin | Notes |
|---|---|---|
| 5V rail | VIN | |
| GND | GND | |
| 3.3V | SD | Direct tie = always enabled, mono (L+R averaged) output |
| — (floating) | GAIN | Unconnected = defaults to 9 dB gain |
| GPIO5 | BCLK | Bit clock |
| GPIO6 | LRC | Word select / LRCLK |
| GPIO7 | DIN | Data input into the amp |

**Raspberry Pi Pico (RP2040):** as with the INMP441, the Pico has no dedicated I2S hardware but does have **PIO**, which community and core-bundled libraries use to implement genuinely usable, hardware-timed I2S output. Pin numbers below are a sensible example; PIO-based I2S can be remapped to nearly any GPIO.

| Pico Pin (example) | MAX98357A Pin | Notes |
|---|---|---|
| 5V (VBUS or external 5V) | VIN | |
| GND | GND | |
| 3V3 | SD | Always enabled, mono output |
| — (floating) | GAIN | Defaults to 9 dB |
| GPIO20 | BCLK | Bit clock |
| GPIO21 | LRC | Word select (some libraries fix LRC = BCLK pin + 1; see Section 6) |
| GPIO22 | DIN | Data input into the amp |

### 6️⃣ Example Code

**Arduino Uno/Nano — honest limited/bit-banged demo (educational only, not real audio):**

```cpp
/*
  MAX98357A on Arduino Uno/Nano — EDUCATIONAL BIT-BANG DEMO ONLY
  ------------------------------------------------------------------
  Purpose: Show the I2S *waveform relationship* (BCLK/LRC/DIN) using
  manual digitalWrite() toggling. The ATmega328P has no hardware I2S,
  and bit-banging fast enough for clean audio is impractical on a
  16 MHz AVR. This demo produces a crude, low, buzzy tone at best --
  it is a protocol demonstration, NOT a usable audio player.
  For real playback quality, use an ESP32 or RP2040 (Pico).

  Wiring (reference only):
    MAX98357A VIN -> Arduino 5V
    MAX98357A GND -> Arduino GND
    MAX98357A SD  -> Arduino 5V   (always-enabled, mono L+R average)
    MAX98357A BCLK -> D5          (bit-banged bit clock)
    MAX98357A LRC  -> D6          (bit-banged word select)
    MAX98357A DIN  -> D7          (bit-banged data out)

  No library required.
*/

const int PIN_BCLK = 5;
const int PIN_LRC  = 6;
const int PIN_DIN  = 7;

void setup() {
  pinMode(PIN_BCLK, OUTPUT);
  pinMode(PIN_LRC, OUTPUT);
  pinMode(PIN_DIN, OUTPUT);
}

// Sends one 32-bit slot containing a fixed 16-bit "sample" value,
// left-justified the way the MAX98357A expects I2S data.
void sendSlot(int16_t sampleValue, bool leftSlot) {
  digitalWrite(PIN_LRC, leftSlot ? LOW : HIGH); // LRC picks left/right half of the frame
  for (int bit = 31; bit >= 0; bit--) {
    // Only the top 16 bits carry our sample; the rest are padding zeros
    bool bitVal = (bit >= 16) ? bitRead(sampleValue, bit - 16) : 0;
    digitalWrite(PIN_DIN, bitVal);
    digitalWrite(PIN_BCLK, HIGH);  // amp samples DIN on this edge
    delayMicroseconds(3);
    digitalWrite(PIN_BCLK, LOW);
    delayMicroseconds(3);
  }
}

void loop() {
  // Crude square-wave "tone": alternate a positive and negative sample
  // value every frame to buzz the speaker. Pitch is set by how fast this
  // loop can run, which on a bit-banged AVR is slow and unstable.
  sendSlot(12000, true);
  sendSlot(12000, false);
  sendSlot(-12000, true);
  sendSlot(-12000, false);
}
```

**ESP32 — C++ (Arduino ESP32 core, `driver/i2s.h`):**

```cpp
/*
  MAX98357A I2S Class-D amplifier -- ESP32 (Arduino core), C++
  ----------------------------------------------------------------
  Purpose: Generate a simple sine-wave tone in software and stream it
  out over I2S1 to the MAX98357A, which decodes it directly into a
  speaker signal (no separate DAC needed).

  Wiring (I.R.O.N. project, I2S peripheral #1 -- separate from the mic's I2S0):
    MAX98357A VIN -> 5V rail
    MAX98357A GND -> GND
    MAX98357A SD  -> 3.3V          (always enabled, mono L+R averaged output)
    MAX98357A BCLK -> GPIO5        (bit clock)
    MAX98357A LRC  -> GPIO6        (word select / LRCLK)
    MAX98357A DIN  -> GPIO7        (serial data INTO the amp)
    Speaker (3 ohm) -> amp +/- output terminals

  Library: "driver/i2s.h" -- bundled with the "esp32" Arduino board
  package (Espressif Systems), no separate install needed.
*/

#include <Arduino.h>
#include "driver/i2s.h"
#include <math.h>

#define I2S_PORT      I2S_NUM_1   // amp uses the SECOND I2S peripheral; mic keeps I2S_NUM_0
#define PIN_BCLK      5
#define PIN_LRC       6
#define PIN_DIN       7
#define SAMPLE_RATE   44100
#define TONE_HZ       440         // A4 concert pitch, just as a demo tone

void setup() {
  i2s_config_t i2sConfig = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),  // ESP32 is I2S master, transmitting
    .sample_rate = SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT, // full stereo frame; amp averages L+R since SD is tied high
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 256,
    .use_apll = false
  };

  i2s_pin_config_t pinConfig = {
    .bck_io_num = PIN_BCLK,
    .ws_io_num = PIN_LRC,
    .data_out_num = PIN_DIN,
    .data_in_num = I2S_PIN_NO_CHANGE // not used in TX mode
  };

  i2s_driver_install(I2S_PORT, &i2sConfig, 0, NULL);
  i2s_set_pin(I2S_PORT, &pinConfig);
}

void loop() {
  static float phase = 0.0f;
  int16_t stereoBuf[512]; // interleaved L,R,L,R... 256 frames

  for (int i = 0; i < 256; i++) {
    int16_t sample = (int16_t)(sin(phase) * 8000); // modest amplitude, avoid clipping
    stereoBuf[i * 2]     = sample; // left slot
    stereoBuf[i * 2 + 1] = sample; // right slot -- identical value keeps the mono average clean
    phase += 2.0f * PI * TONE_HZ / SAMPLE_RATE;
    if (phase > 2.0f * PI) phase -= 2.0f * PI;
  }

  size_t bytesWritten = 0;
  i2s_write(I2S_PORT, stereoBuf, sizeof(stereoBuf), &bytesWritten, portMAX_DELAY);
}
```

**ESP32 — MicroPython (`machine.I2S`):**

```python
"""
MAX98357A I2S Class-D amplifier -- ESP32, MicroPython
---------------------------------------------------------
Purpose: Generate a sine tone in software and stream it to the
MAX98357A over I2S peripheral #1 (separate from the mic's I2S0).

Wiring (I.R.O.N. project):
  MAX98357A VIN -> 5V
  MAX98357A GND -> GND
  MAX98357A SD  -> 3.3V     (always enabled, mono L+R averaged output)
  MAX98357A BCLK -> GPIO5
  MAX98357A LRC  -> GPIO6
  MAX98357A DIN  -> GPIO7

Module: machine.I2S, built into MicroPython's ESP32 port firmware.
"""

from machine import I2S, Pin
import math, struct

SAMPLE_RATE = 44100
TONE_HZ = 440

audio_out = I2S(
    1,                    # I2S peripheral 1 -- keeps the amp off the mic's bus
    sck=Pin(5),           # bit clock
    ws=Pin(6),            # word select / LRCLK
    sd=Pin(7),            # serial data (ESP32 -> amp)
    mode=I2S.TX,
    bits=16,
    format=I2S.STEREO,    # MAX98357A expects a full stereo frame even though it outputs mono
    rate=SAMPLE_RATE,
    ibuf=4000,
)

# Pre-compute one full cycle of a sine wave as interleaved L/R 16-bit samples
samples_per_cycle = SAMPLE_RATE // TONE_HZ
tone = bytearray()
for n in range(samples_per_cycle):
    val = int(8000 * math.sin(2 * math.pi * n / samples_per_cycle))
    tone += struct.pack("<hh", val, val)  # identical L and R -> clean mono average in the amp

while True:
    audio_out.write(tone)  # loop the tone buffer continuously
```

**Raspberry Pi Pico — C++ (Arduino-Pico core, bundled `I2S.h`):**

```cpp
/*
  MAX98357A I2S Class-D amplifier -- Raspberry Pi Pico (RP2040), C++
  --------------------------------------------------------------------
  Purpose: Generate a sine tone and play it out over I2S using the
  Arduino-Pico core's bundled I2S library (PIO-based).

  Install: same arduino-pico core as the INMP441 Pico example above
  (earlephilhower/arduino-pico via Boards Manager); I2S.h ships with
  the core, no separate library install needed.

  Wiring (example pins; note this library fixes LRC = BCLK pin + 1):
    MAX98357A VIN -> 5V (e.g. Pico VBUS or external 5V rail)
    MAX98357A GND -> GND
    MAX98357A SD  -> 3V3        (always enabled, mono L+R averaged output)
    MAX98357A BCLK -> GPIO20
    MAX98357A LRC  -> GPIO21    (automatically BCLK + 1 in this library)
    MAX98357A DIN  -> GPIO22
*/

#include <I2S.h>
#include <math.h>

#define PIN_BCLK 20
#define PIN_DIN  22

I2S i2s(OUTPUT); // I2S object configured as an audio OUTPUT (playback)

const int sampleRate = 44100;
const float toneHz = 440.0;
float phase = 0.0;

void setup() {
  i2s.setBCLK(PIN_BCLK);     // LRC is implicitly GPIO21 (BCLK + 1) on this core
  i2s.setDATA(PIN_DIN);
  i2s.setBitsPerSample(16);
  i2s.begin(sampleRate);
}

void loop() {
  int16_t sample = (int16_t)(sinf(phase) * 8000);
  i2s.write16(sample, sample); // identical L/R values -> clean mono average in the amp
  phase += 2.0f * PI * toneHz / sampleRate;
  if (phase > 2.0f * PI) phase -= 2.0f * PI;
}
```

**Raspberry Pi Pico — MicroPython (native `machine.I2S` on rp2, PIO-based):**

```python
"""
MAX98357A I2S Class-D amplifier -- Raspberry Pi Pico (RP2040), MicroPython
-----------------------------------------------------------------------------
Purpose: Generate and play a sine tone using machine.I2S in TX mode on
the rp2 port (PIO-based). See "micropython-i2s-examples" by Mike
Teachman (GitHub: miketeachman/micropython-i2s-examples) for further
worked examples, including WAV file playback from SD card.

Wiring (example pins):
  MAX98357A VIN -> 5V
  MAX98357A GND -> GND
  MAX98357A SD  -> 3V3     (always enabled, mono L+R averaged output)
  MAX98357A BCLK -> GPIO20
  MAX98357A LRC  -> GPIO21
  MAX98357A DIN  -> GPIO22
"""

from machine import I2S, Pin
import math, struct

SAMPLE_RATE = 44100
TONE_HZ = 440

audio_out = I2S(
    1,
    sck=Pin(20),
    ws=Pin(21),
    sd=Pin(22),
    mode=I2S.TX,
    bits=16,
    format=I2S.STEREO,
    rate=SAMPLE_RATE,
    ibuf=4000,
)

samples_per_cycle = SAMPLE_RATE // TONE_HZ
tone = bytearray()
for n in range(samples_per_cycle):
    val = int(8000 * math.sin(2 * math.pi * n / samples_per_cycle))
    tone += struct.pack("<hh", val, val)

while True:
    audio_out.write(tone)
```

### 7️⃣ Notes & Practical Tips

- **Understand what "SD tied to VIN" actually does.** SD is not a simple enable/disable pin — it's dual-purpose shutdown *and* channel-select. Tying it directly to VIN (as this build does) enables the chip **and** selects mono (left+right averaged) output. A resistor-divider on SD instead selects left-only or right-only output. Many quick tutorials gloss over this and just say "tie SD high to turn it on," which is technically true here but hides the channel-selection side effect.
- **Expect an occasional pop/click at power-up.** Hard-wiring SD straight to an always-on rail (rather than to a GPIO you can sequence in firmware) is the simplest possible wiring, but it means the amplifier can come out of shutdown before your I2S clock/data lines are stable, which commonly produces an audible pop or click. This build accepts that trade-off for simplicity; if it bothers you, wire SD to a GPIO and enable it in software only after I2S is running.
- **Don't underrun the amp's minimum load impedance.** The MAX98357A is rated for speaker impedances down to roughly 3Ω. This build's 3Ω speaker is right at that floor — keep volume moderate and watch for thermal shutdown if you push loud, sustained output, since a lower-impedance load draws more current for the same output swing.
- **The GAIN pin matters even when you don't touch it.** Leaving GAIN floating defaults to 9 dB — a real, documented behavior, but one that's easy to miss if you only glance at a breakout board's silkscreen or a quick wiring diagram rather than the datasheet. If you want a specific, deliberate gain, tie GAIN explicitly (a floating pin is also marginally more susceptible to noise pickup than a firmly strapped one).
- **There's no hardware volume knob.** Gain is fixed at boot via the GAIN pin's strap. To change loudness dynamically, scale your PCM sample values in software before sending them over I2S — that's the only real "volume control" available.
- **It's mono only** — don't expect a genuine stereo image; both "channels" collapse into a single speaker feed.
- **VIN should be a clean, adequately-sized 5V supply.** Even though the logic pins tolerate 3.3V signaling from an ESP32/Pico just fine, a thin or noisy 5V trace/wire can brownout or distort audio during loud passages, since Class-D amps draw current in bursts synced to the switching waveform.

### 8️⃣ Flaws, Limitations, and What's Missing

| Limitation | Detail |
|---|---|
| Mono only | No stereo output; both channels are averaged (or one is discarded, depending on SD strapping) into a single speaker feed. |
| No dynamic volume control | Gain is a fixed hardware strap (GAIN pin) set once at power-up; any further volume adjustment must happen in your digital audio data itself. |
| Fixed, modest output power | Roughly 3.2W maximum — not intended for driving large or high-power speakers, and no path to more power without a different chip. |
| No line-level/analog output mode | This is a speaker driver only; you cannot cleanly feed its output into another analog amplifier or line input (Class-D switching noise is present on the raw output). |
| No onboard DSP | No EQ, limiter, or compressor — clipping and distortion depend entirely on the digital signal levels you send it. |
| SD pin's dual role limits quick GPIO muting | Because SD also controls channel selection, using it purely as a "mute/enable" GPIO requires care not to accidentally shift into an unwanted channel-select state. |

**When not to use it:** skip the MAX98357A if you need genuine stereo output, need a clean analog line-out signal for further processing (e.g., feeding a mixer or another amplifier), need more than a few watts of audio power, or want software-independent analog volume/tone control.

### 9️⃣ Comparison

**MAX98357A (I2S Class-D amp) vs. PAM8403 analog Class-D amp module:**

| Aspect | MAX98357A (I2S digital in) | PAM8403 (analog line-level in) |
|---|---|---|
| Input signal | Digital I2S — no DAC needed | Analog line-level audio — requires an upstream DAC or filtered PWM/analog source |
| Channel count | Mono only | True stereo (2× ~3W) |
| MCU requirement | Needs an I2S (or PIO-I2S) peripheral | Works with any MCU that can produce an actual analog audio signal (e.g., a filtered PWM output) |
| Signal path noise | Shorter/cleaner — audio stays digital until the final output stage | Analog signal between source and amp can pick up noise before amplification |
| Simplicity on non-I2S boards | Not usable without I2S/PIO capability | Easier to use on boards with no I2S at all, given a suitable analog source |
| Cost | Slightly higher, but saves a separate DAC chip | Very cheap, but assumes you already have (or will add) an analog audio source |

**Recommendation:** if your MCU has no I2S peripheral and you already have (or can cheaply generate) an analog or filtered-PWM audio signal, a PAM8403 module can be the simpler path despite its extra analog signal-path noise exposure. If you have a genuine I2S peripheral (ESP32, Pico) and want clean mono voice/audio output with minimal extra parts and board space, the MAX98357A wins clearly — which is why I.R.O.N. uses it for TTS voice-response playback.

### 🔟 Demo Project Ideas

1. **Text-to-speech playback assistant** — I.R.O.N.'s actual use case: stream cloud-generated TTS PCM audio out to the amp/speaker so the robot can "talk."
2. **Status tone/alert player** — simple beep codes for startup, error conditions, or low-battery warnings, synthesized in software and played through the amp.
3. **ESP32-to-ESP32 walkie-talkie (receiver side)** — pairs with the INMP441's walkie-talkie demo above: this board receives streamed mic audio and plays it live.
4. **SD-card sound-effect jukebox** — play back WAV clips for a robot's "personality" (movie-style beeps, canned reaction lines, etc.).
5. **Audio-reactive "talking" LED indicator** — drive an LED or NeoPixel's brightness from the outgoing audio amplitude so the robot visually indicates when it's "speaking."
6. *(bonus)* **Tone-synthesized musical note player** — generate simple waveforms in software as a more expressive replacement for a basic piezo buzzer.

**Summary — MAX98357A:** best used whenever you need compact, efficient, mono digital audio playback on a microcontroller with a real I2S (or PIO-I2S) peripheral — voice-assistant responses, alert tones, and simple sound-effect playback are the sweet spot. Best suited to intermediate makers who already have (or are building) an I2S-capable board; it's a poor fit bolted onto a plain Uno/Nano. Before choosing it, confirm you don't need stereo or an analog line-out, confirm your speaker's impedance meets the ~3Ω minimum, and decide up front whether you're comfortable with the fixed-gain, no-hardware-volume-knob design and the small pop-on-power-up trade-off of hard-wiring SD.
