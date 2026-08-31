# I.R.O.N. — Build Process & Stages

Companion build plan to the I.R.O.N. (Interactive Road Obstacle Navigator) PRD. Stages are sequenced so each one is independently testable on the bench before the next subsystem is layered on — electrical/power first, then compute, then drive, then sensing, then actuation/expression, then voice, then integration, then mechanical, then field validation.

---

## Stage 0 — Planning & Procurement

**Goal:** Have every BOM item in hand and verified before any soldering/wiring.

- Order all components from Section 3 (BOM), including spares for the RGB/white LEDs and one spare BO motor (common failure point).
- Confirm the ESP32-S3-WROOM-1 N16R8 module specifically (16MB flash / 8MB PSRAM) — not a generic S3 dev board, since GPIO33–37 are reserved for PSRAM per the pinout table.
- Print or laminate the pinout table (Section 4) for bench reference; wire mislabeling here is the most common cause of early rework.
- Bench tools needed: multimeter, USB-C cable for flashing, bench power supply (to avoid draining the Li-ion pack during early bring-up), logic-level I2C scanner sketch.

**Exit criteria:** All parts on hand and visually inspected (no DOA modules); pinout reference printed.

---

## Stage 1 — Power System Bring-Up

**Goal:** Validate the power tree in isolation, with no other subsystem attached, before any board is powered from it.

1. Assemble the 3P Li-ion pack (3× 3.7V cells in parallel) and confirm the pack's built-in protection circuit trips correctly on a simulated over-discharge/over-current bench test.
2. Wire the 2× TP4056 modules in parallel to the pack and verify each module's charge current independently (should split roughly evenly across the two modules — check with multimeter in series on each module's output).
3. Wire and test the 5V boost converter (logic/servo rail) under a resistive dummy load; confirm stable 5V under load swings.
4. Wire and test the 6V boost converter (motor rail) under a resistive dummy load.
5. Confirm the two rails are electrically separate downstream (5V logic/servo rail must not share a return path that lets 6V motor current spikes sag it) — this is the open item flagged in Section 8.

**Exit criteria:** Both rails hold voltage within spec under load; charging works from both TP4056 modules; no shared brownout path between rails.

---

## Stage 2 — Core Controller Bring-Up

**Goal:** Get the ESP32-S3 flashing, booting, and talking over I2C before adding any peripheral that depends on it.

1. Flash a minimal "hello world" sketch over USB (GPIO43/44 reserved for UART0 — don't repurpose).
2. Verify boot strapping pins (GPIO0, GPIO3, GPIO45, GPIO46) are left untouched by any wiring — confirm board still enters flash mode via BOOT button after full harness is connected in later stages.
3. Bring up the shared I2C bus (SDA GPIO8 / SCL GPIO9) with a bus scanner sketch — at this stage, nothing is on the bus yet, so this just confirms the pins are usable and not shorted.
4. Power the ESP32-S3 from the 5V rail (not USB) and confirm clean boot — this is the first real integration point with Stage 1.

**Exit criteria:** Board boots reliably from the 5V rail, re-enters flash mode on demand, I2C bus scanner runs without bus lockup.

---

## Stage 3 — Drive System (Skid-Steering)

**Goal:** Validate all 4 BO motors and both motor drivers independently, then together, before any sensor is in the loop.

1. Wire Motor Driver 1 (front L/R) to GPIO10–13 and Motor Driver 2 (rear L/R) to GPIO14–17, per the pin map.
2. Bench-test each of the 4 BO motors individually (forward/reverse/stop) off the 6V rail — confirm no driver channel is DOA.
3. Write a basic differential-drive test routine: same-speed forward, same-speed reverse, and skid-steer turns (left side vs. right side at differing/opposite speeds).
4. Load-test on an actual rolling chassis (even a temporary mockup) to confirm the 6V rail doesn't sag enough under stall current to reset the ESP32-S3 — ties back to the Stage 1 rail-isolation check.

**Exit criteria:** Robot can drive forward, reverse, and pivot-turn on command from a hardcoded test sequence; no brownouts under motor stall.

---

## Stage 4 — Obstacle Sensing (HC-SR04)

**Goal:** Get reliable distance readings on dedicated GPIO before wiring them into any control loop.

1. Wire the HC-SR04 to dedicated GPIO (TRIG=GPIO41, ECHO=GPIO42), with a voltage divider or level shifter on ECHO since the sensor's echo output is 5V and the ESP32-S3's GPIO is 3.3V-logic.
2. Confirm the trig/echo timing loop returns stable readings (10µs trigger pulse, then measure the echo pulse width with `pulseIn`).
3. Characterize sensor behavior: effective range, update rate, and behavior against different surface materials/angles (ultrasonic sensors can misread on soft, angled, or sound-absorbing surfaces) — this matters more here since it's the *only* obstacle sensor.
4. Mount the sensor at its final head/chassis position (per the "head pan/tilt bracket" note) and re-characterize, since head angle changes the effective forward-looking cone.

**Exit criteria:** Consistent, low-noise distance readings logged over serial at the final sensor mounting position.

---

## Stage 5 — Self-Driving Firmware (Offline Obstacle Avoidance)

**Goal:** Close the loop between Stage 3 (drive) and Stage 4 (sensing) with no cloud dependency — this is a fully offline feature per Section 6.

1. Implement a simple reactive avoidance state machine (e.g., drive forward; if distance < threshold, stop, reverse briefly, pivot away from the obstacle, resume).
2. Tune thresholds against real-world clutter, not just the bench characterization from Stage 4.
3. Verify the feature works with Wi-Fi fully disabled, confirming the "No internet → self-driving still works" row in the Section 6 summary table.

**Exit criteria:** Robot autonomously navigates a cluttered test area without collisions for a sustained run (recommend ≥10 minutes continuous), with Wi-Fi off.

---

## Stage 6 — Animatronics (PCA9685 + Servos)

**Goal:** Bring up neck pan/tilt and the hatch door mechanism independently of drive and sensing.

1. Wire the PCA9685 onto the shared I2C bus (addr 0x40) with V+ fed from the 5V rail.
2. Attach and individually sweep-test each servo: channel 0 (neck pan), channel 1 (neck tilt), channel 2 (hatch door).
3. Measure each servo's stall current draw with a multimeter while holding it against a light mechanical stop — this directly informs the open item in Section 8 (confirming the 5V rail can carry servo stall current *plus* ESP32/mic/amp/PCA9685 logic load simultaneously).
4. Define soft end-stops in firmware for pan/tilt (to protect the neck mechanism) and for the hatch (open/closed positions).

**Exit criteria:** All 3 servos move smoothly to commanded positions; measured worst-case combined stall current is within the 5V boost converter's rated headroom (close out the Section 8 open item here, not deferred further).

---

## Stage 7 — Expression LEDs

**Goal:** Bring up the "eye" indicators independently before wiring them into any mood/state logic.

1. Wire the RGB LED (R: GPIO18, G: GPIO21, B: GPIO38) and white accent LED (GPIO39).
2. Verify each color channel individually, then PWM-fade each channel to confirm no flicker/interference from nearby I2C or motor-driver switching noise.
3. Draft the initial mood palette referenced in Section 2 (idle, listening, thinking, alert, etc.) as simple color/pattern definitions — implementation only, no state-machine wiring yet.

**Exit criteria:** All discrete mood colors/patterns render correctly and repeatably on command.

---

## Stage 8 — Audio Hardware (Mic + Speaker)

**Goal:** Validate raw I2S audio capture and playback paths before any wake-word or cloud logic touches them.

1. Wire the INMP441 mic on I2S0 (WS: GPIO1, SCK: GPIO2, SD: GPIO4, L/R tied to GND).
2. Wire the MAX98357A amp on I2S1 (BCLK: GPIO5, LRC: GPIO6, DIN: GPIO7, SD enable tied to 3.3V/always-on) driving the 3-ohm speaker.
3. Record a short raw audio buffer from the mic and play it back through the amp as a loopback test — confirms both I2S peripherals work concurrently without bus conflicts.
4. Check for audio-quality regressions once the motor drivers are powered simultaneously (electrical noise coupling is common in these builds) — if present, revisit rail separation from Stage 1.

**Exit criteria:** Clean loopback recording/playback with motors running; no audible switching noise in the speaker output.

---

## Stage 9 — Touch Activation

**Goal:** Simple digital input bring-up for manual assistant activation.

1. Wire the TTP223 touch sensor to GPIO40.
2. Confirm clean digital high/low transitions on touch with no debounce issues.

**Exit criteria:** Reliable single-touch trigger events logged over serial.

---

## Stage 10 — Local Wake-Word Engine ("Iron")

**Goal:** Get the offline wake-word pipeline (Section 7.2) running standalone, using the audio hardware from Stage 8.

1. Implement the acoustic spectrogram front-end: 16 kHz capture, 30 ms slices / 20 ms stride, FFT into 40 frequency bins × 49 time slices (1,960-element image).
2. Load the quantized 19 KB CNN wake-word model and confirm it runs inference on-device.
3. Deploy the dual-model tensor arena split described in Section 7.4 (16 KB pre-processor / 30 KB main model) and confirm no PSRAM allocation failures — this is why the N16R8's 8MB PSRAM matters versus a standard ESP32.
4. Tune detection threshold against false positives/negatives in a normal-noise room environment.

**Exit criteria:** Reliable "Iron" wake-word detection with acceptable false-accept/false-reject rate, fully offline (Wi-Fi disabled during this test).

---

## Stage 11 — Cloud Voice Assistant Pipeline

**Goal:** Wire up the online portion of the assistant (Section 7.3) — this is the one feature that requires internet per Section 6.

1. On wake (from Stage 10) or touch (from Stage 9), record the query and confirm the "listening" LED state from Stage 7 triggers correctly.
2. Implement STT: send the recorded query as multipart/form-data to the Groq Whisper API.
3. Implement the LLM call: send transcribed text as JSON to the Groq Chat Completion API (Llama 3.3 70B or GPT-OSS 120B, configurable).
4. Implement TTS: send the LLM's text response to ElevenLabs (JSON payload, `XI-API-KEY` header) and stream the returned audio directly to the MAX98357A from Stage 8.
5. Measure end-to-end latency against the Section 7.5 baseline (14–15 s average, 9–18 s range) — flag early if your build is significantly outside that range, since it points to a network or buffering issue rather than a hardware fault.
6. Confirm graceful degradation with Wi-Fi off: the assistant should silently fail or announce unavailability rather than hang, per the Section 6 summary table ("No internet → Voice assistant ❌ Disabled").

**Exit criteria:** Full ask → cloud round-trip → spoken response cycle works end-to-end; latency within expected range; clean offline degradation.

---

## Stage 12 — Phone Control (Local Web App)

**Goal:** Bring up the manual drive override independently of the voice/sensing stack.

1. Stand up the local web app served from the ESP32-S3 over Wi-Fi.
2. Wire the web app's directional controls to the same drive primitives validated in Stage 3.
3. Implement an arbitration rule for when manual control should override or yield to the self-driving loop from Stage 5 (e.g., manual input always takes priority while actively commanded, reverting to autonomous mode after an idle timeout).

**Exit criteria:** Phone-based manual driving works over local Wi-Fi and correctly hands control back to autonomous mode.

---

## Stage 13 — Behavior Integration (State Machine)

**Goal:** This is where every previously independent subsystem gets tied together into the actual product behavior described in Section 2 — no new hardware bring-up happens in this stage.

1. Build a central state machine with at least: idle, driving, obstacle-avoiding, listening, thinking, speaking, alert.
2. Map each state to: an LED expression (Stage 7), a head pan/tilt gesture (Stage 6), and permitted drive behavior (Stages 3/5/12).
3. Wire the hatch door (Stage 6, channel 2) to whatever trigger the product design calls for (e.g., a specific voice command or touch pattern) to reveal the hidden compartment.
4. Confirm state transitions are non-blocking — e.g., the robot shouldn't freeze mid-drive while waiting on a cloud LLM response; this is the main integration risk given the Stage 11 latency budget.

**Exit criteria:** All states transition correctly in response to real triggers (voice, touch, obstacle, phone command), with no subsystem blocking another.

---

## Stage 14 — Mechanical Assembly & Enclosure

**Goal:** Move electronics from bench harness into the final chassis.

1. Mount drive motors, wheels, and both motor drivers into the chassis; re-run the Stage 3 drive test post-assembly (wiring often shifts during mounting).
2. Mount the neck pan/tilt assembly and hatch mechanism; re-run Stage 6 sweep tests for mechanical binding.
3. Mount the ultrasonic sensor at final head position and re-run Stage 4 characterization if the head geometry changed since the bench test.
4. Route wiring to keep motor-driver leads away from the mic/I2S lines (noise mitigation, revisit if Stage 8 flagged issues).
5. Final-mount the battery pack with the protection circuit accessible for inspection.

**Exit criteria:** Fully assembled chassis passes a repeat of Stages 3, 4, and 6 in their final mechanical positions.

---

## Stage 15 — Full System Integration Test

**Goal:** Exercise the complete product end-to-end as a single unit, on battery, with Wi-Fi on.

1. Run a combined test script: autonomous driving with live obstacle avoidance, interrupted by a touch-activated voice query, followed by a phone-control override, followed by hatch trigger.
2. Confirm power draw across simultaneous worst-case load (motors stalling + servos moving + audio playing) doesn't brown out either rail — final check against the Stage 1/6 rail-isolation work and the Section 8 open item.
3. Run on battery only (no bench supply) for a full charge-to-depletion cycle to validate real-world runtime and confirm the TP4056 dual-module charging (Stage 1) recharges correctly afterward.

**Exit criteria:** Product operates through a realistic combined-use scenario on battery power without resets, brownouts, or subsystem lockups.

---

## Stage 16 — Field Validation

**Goal:** Test outside the bench/lab environment where lighting, floor surfaces, and ambient noise are uncontrolled.

1. Re-run obstacle avoidance (Stage 5) across varied real flooring/surfaces — ultrasonic sensors are sensitive to soft or angled surfaces that absorb or deflect sound.
2. Re-run wake-word detection (Stage 10) in a noisier ambient environment than the bench.
3. Confirm Wi-Fi range/reliability for both the cloud voice pipeline (Stage 11) and phone control (Stage 12) at realistic operating distances.

**Exit criteria:** Product performs acceptably in the intended real-world use environment, not just controlled bench conditions.

---

## Stage 17 — Polish & Documentation

**Goal:** Close out remaining rough edges and leave the build reproducible.

1. Revisit any open items carried over from Section 8 not already closed in Stage 6/15.
2. Document final as-built pinout if it deviated from Section 4 during assembly.
3. Record firmware version/config used for the Section 7.3 API pipeline (model choice: Llama 3.3 vs. GPT-OSS; any prompt/persona tuning).
4. Capture a demo video/log of a full Stage 15 run for reference.

**Exit criteria:** Build is documented well enough that it could be repeated or handed off.

---

## Stage Dependency Summary

| Stage | Depends on |
|---|---|
| 0 Planning | — |
| 1 Power | 0 |
| 2 Controller | 1 |
| 3 Drive | 1, 2 |
| 4 Ultrasonic Sensing | 2 |
| 5 Self-Driving | 3, 4 |
| 6 Animatronics | 1, 2 |
| 7 LEDs | 2 |
| 8 Audio HW | 1, 2 |
| 9 Touch | 2 |
| 10 Wake-Word | 8 |
| 11 Cloud Voice | 8, 9, 10 |
| 12 Phone Control | 3 |
| 13 Behavior Integration | 5, 6, 7, 9, 10, 11, 12 |
| 14 Mechanical Assembly | 1, 3, 4, 6 |
| 15 Full Integration | 13, 14 |
| 16 Field Validation | 15 |
| 17 Polish & Docs | 16 |