#include "VoiceAssistant.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <math.h>
#include <mbedtls/base64.h>

#include "Config.h"
#include "EyeLights.h"
#include "Mic.h"
#include "RobotState.h"
#include "ServoRig.h"
#include "Speaker.h"
#include "secrets.h"

namespace {
  // ---- Query buffer layout ---------------------------------------------------
  // The persistent PSRAM buffer holds a WAV header followed by captured PCM. A
  // temporary PSRAM request buffer holds Gemini's JSON plus base64 audio.
  constexpr int MAX_FRAMES = (Config::MIC_SAMPLE_RATE / 1000) * Config::VOICE_MAX_RECORD_MS;
  constexpr size_t MAX_PCM_BYTES = (size_t)MAX_FRAMES * sizeof(int16_t);
  constexpr size_t WAV_HEADER_BYTES = 44;
  constexpr size_t UPLOAD_CAPACITY = WAV_HEADER_BYTES + MAX_PCM_BYTES;
  constexpr size_t PCM_OFFSET = WAV_HEADER_BYTES;
  constexpr int MIN_USEFUL_FRAMES = (Config::MIC_SAMPLE_RATE / 1000) * Config::VOICE_MIN_USEFUL_MS;

  uint8_t* uploadBuf = nullptr;
  bool initialized = false;

  // ---- Session state ---------------------------------------------------------
  TaskHandle_t pipelineTaskHandle = nullptr;
  SemaphoreHandle_t askSignal = nullptr; // given by ask(), taken by the pipeline task
  SemaphoreHandle_t textLock = nullptr;  // guards the three Strings below
  String transcriptText, replyText, errorText;

  volatile VoiceAssistant::Phase currentPhase = VoiceAssistant::Phase::IDLE;
  volatile bool sessionRunning = false;
  volatile unsigned long latencyMs = 0;
  volatile bool openHatchIntent = false;
  volatile bool closeHatchIntent = false;

  // ask() can be called from the async web server task and from loop() (touch), so the
  // "is a session already running" test and the claim have to be one atomic step.
  portMUX_TYPE claimMux = portMUX_INITIALIZER_UNLOCKED;

  bool claimSession() {
    bool claimed = false;
    portENTER_CRITICAL(&claimMux);
    if (!sessionRunning) {
      sessionRunning = true;
      claimed = true;
    }
    portEXIT_CRITICAL(&claimMux);
    return claimed;
  }

  void setText(String& field, const String& value) {
    if (textLock == nullptr) return;
    xSemaphoreTake(textLock, portMAX_DELAY);
    field = value;
    xSemaphoreGive(textLock);
  }

  String getText(const String& field) {
    if (textLock == nullptr) return String();
    xSemaphoreTake(textLock, portMAX_DELAY);
    String copy = field;
    xSemaphoreGive(textLock);
    return copy;
  }

  // ---- Audio cues ------------------------------------------------------------
  // drain() after each cue matters: i2s_write() only queues, so without it the tone is
  // still being clocked out while the mic starts recording - and the mic would hear it.
  void cueListening() {
    Speaker::chirp(660, 70, Config::VOICE_CUE_VOLUME);
    Speaker::chirp(990, 70, Config::VOICE_CUE_VOLUME);
    Speaker::drain();
    delay(60);
  }

  void cueHeard() {
    Speaker::chirp(1320, 55, Config::VOICE_CUE_VOLUME * 0.7f);
    Speaker::drain();
  }

  void cueFailed() {
    Speaker::chirp(440, 120, Config::VOICE_CUE_VOLUME);
    Speaker::chirp(330, 160, Config::VOICE_CUE_VOLUME);
    Speaker::drain();
  }

  // ---- WAV container ---------------------------------------------------------
  void writeLE16(uint8_t* dst, uint16_t v) {
    dst[0] = (uint8_t)(v & 0xFF);
    dst[1] = (uint8_t)(v >> 8);
  }

  void writeLE32(uint8_t* dst, uint32_t v) {
    dst[0] = (uint8_t)(v & 0xFF);
    dst[1] = (uint8_t)((v >> 8) & 0xFF);
    dst[2] = (uint8_t)((v >> 16) & 0xFF);
    dst[3] = (uint8_t)((v >> 24) & 0xFF);
  }

  // Minimal 44-byte canonical WAV header. Whisper accepts raw PCM only when it is
  // wrapped like this - the header is what tells it the rate, width and channel count.
  void writeWavHeader(uint8_t* dst, uint32_t sampleRate, uint32_t pcmBytes) {
    memcpy(dst + 0, "RIFF", 4);
    writeLE32(dst + 4, 36 + pcmBytes); // everything after this field
    memcpy(dst + 8, "WAVEfmt ", 8);
    writeLE32(dst + 16, 16);           // fmt chunk payload size
    writeLE16(dst + 20, 1);            // PCM, uncompressed
    writeLE16(dst + 22, 1);            // mono
    writeLE32(dst + 24, sampleRate);
    writeLE32(dst + 28, sampleRate * 2); // byte rate = rate * channels * bytes per sample
    writeLE16(dst + 32, 2);            // block align
    writeLE16(dst + 34, 16);           // bits per sample
    memcpy(dst + 36, "data", 4);
    writeLE32(dst + 40, pcmBytes);
  }

  // ---- HTTPS plumbing --------------------------------------------------------
  // setInsecure(): the robot carries no CA store and has no clock to validate
  // certificate dates against at boot. The two API hosts are fixed and the payloads
  // are a voice clip and a chat reply, so host verification is traded for not having
  // to ship and rotate root certificates in firmware.
  void configureClient(WiFiClientSecure& client) {
    client.setInsecure();
    client.setHandshakeTimeout(12);
  }

  void configureHttp(HTTPClient& http) {
    http.setConnectTimeout(Config::VOICE_CONNECT_TIMEOUT_MS);
    http.setTimeout(Config::VOICE_HTTP_TIMEOUT_MS);
    http.setReuse(false);
  }

  // A read-only Stream view over a fixed buffer, so HTTPClient sends the body in
  // TCP-sized pieces. Handing it the whole buffer instead (POST(payload, size)) makes it
  // do one WiFiClientSecure::write() of the lot - and that returns after a single TLS
  // record, so the ~190KB voice upload would come back as a short write and fail.
  class MemoryStream : public Stream {
   public:
    MemoryStream(const uint8_t* data, size_t len) : data_(data), len_(len) {}

    int available() override { return (int)(len_ - pos_); }
    int read() override { return pos_ < len_ ? data_[pos_++] : -1; }
    int peek() override { return pos_ < len_ ? data_[pos_] : -1; }
    size_t readBytes(char* buffer, size_t length) override {
      const size_t n = min(length, len_ - pos_);
      memcpy(buffer, data_ + pos_, n);
      pos_ += n;
      return n;
    }
    size_t write(uint8_t) override { return 0; } // nothing writes back into the body
    void flush() override {}

   private:
    const uint8_t* data_;
    size_t len_;
    size_t pos_ = 0;
  };

  bool postForString(const char* url, const char* contentType,
                     const char* authHeader, const String& authValue,
                     const uint8_t* body, size_t bodyLen, String& out) {
    WiFiClientSecure client;
    configureClient(client);

    HTTPClient http;
    configureHttp(http);
    if (!http.begin(client, url)) {
      Serial.printf("Voice: http.begin failed for %s\n", url);
      return false;
    }
    http.addHeader("Content-Type", contentType);
    if (authHeader != nullptr && authHeader[0] != '\0') {
      http.addHeader(authHeader, authValue);
    }

    MemoryStream bodyStream(body, bodyLen);
    const int status = http.sendRequest("POST", &bodyStream, bodyLen);
    if (status <= 0) {
      Serial.printf("Voice: POST %s failed: %s\n", url, http.errorToString(status).c_str());
      http.end();
      return false;
    }
    out = http.getString();
    http.end();
    if (status != HTTP_CODE_OK) {
      Serial.printf("Voice: %s -> HTTP %d: %s\n", url, status, out.substring(0, 240).c_str());
      return false;
    }
    return true;
  }

  // ---- Stage 1: Gemini audio understanding + reply ---------------------------
  bool askGemini(int frames, String& outText, String& outReply) {
    const size_t pcmBytes = (size_t)frames * sizeof(int16_t);
    writeWavHeader(uploadBuf, Config::MIC_SAMPLE_RATE, pcmBytes);

    char prefix[1400];
    const int prefixLen = snprintf(
        prefix, sizeof(prefix),
        "{\"systemInstruction\":{\"parts\":[{\"text\":\"%s\"}]},"
        "\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":"
        "\"Transcribe the spoken request exactly, then answer it. Return only the requested JSON.\"},"
        "{\"inlineData\":{\"mimeType\":\"audio/wav\",\"data\":\"",
        Config::VOICE_PERSONA);
    if (prefixLen <= 0 || (size_t)prefixLen >= sizeof(prefix)) {
      Serial.println("Voice: Gemini JSON prefix is too large");
      return false;
    }

    char suffix[700];
    const int suffixLen = snprintf(
        suffix, sizeof(suffix),
        "\"}}]}],\"generationConfig\":{\"temperature\":%.2f,"
        "\"maxOutputTokens\":%d,\"responseMimeType\":\"application/json\","
        "\"responseJsonSchema\":{\"type\":\"object\",\"properties\":{"
        "\"transcript\":{\"type\":\"string\"},\"reply\":{\"type\":\"string\"}},"
        "\"required\":[\"transcript\",\"reply\"]}}}",
        Config::VOICE_TEMPERATURE, Config::VOICE_MAX_REPLY_TOKENS);
    if (suffixLen <= 0 || (size_t)suffixLen >= sizeof(suffix)) return false;

    const size_t wavBytes = WAV_HEADER_BYTES + pcmBytes;
    const size_t encodedCapacity = 4 * ((wavBytes + 2) / 3);
    const size_t bodyCapacity = (size_t)prefixLen + encodedCapacity + (size_t)suffixLen + 1;
    uint8_t* body = (uint8_t*)ps_malloc(bodyCapacity);
    if (body == nullptr) {
      Serial.printf("Voice: could not allocate %uKB Gemini request in PSRAM\n",
                    (unsigned)(bodyCapacity / 1024));
      return false;
    }

    memcpy(body, prefix, prefixLen);
    size_t encodedLen = 0;
    const int encodeResult = mbedtls_base64_encode(
        body + prefixLen, encodedCapacity, &encodedLen, uploadBuf, wavBytes);
    if (encodeResult != 0) {
      Serial.printf("Voice: base64 encoding failed (%d)\n", encodeResult);
      free(body);
      return false;
    }
    memcpy(body + prefixLen + encodedLen, suffix, suffixLen);
    const size_t bodyLen = (size_t)prefixLen + encodedLen + (size_t)suffixLen;
    body[bodyLen] = '\0';

    String payload;
    const String url = String(Config::GEMINI_API_BASE) + Config::GEMINI_MODEL +
                       ":generateContent?key=" + GEMINI_API_KEY;
    const bool posted = postForString(url.c_str(), "application/json", nullptr, String(),
                                      body, bodyLen, payload);
    free(body);
    if (!posted) return false;

    JsonDocument outerFilter;
    outerFilter["candidates"][0]["content"]["parts"][0]["text"] = true;
    JsonDocument doc;
    if (deserializeJson(doc, payload, DeserializationOption::Filter(outerFilter)) !=
        DeserializationError::Ok) {
      Serial.println("Voice: Gemini response was not valid JSON");
      return false;
    }
    const char* resultJson = doc["candidates"][0]["content"]["parts"][0]["text"] | "";
    JsonDocument result;
    if (deserializeJson(result, resultJson) != DeserializationError::Ok) {
      Serial.println("Voice: Gemini result did not contain the requested JSON");
      return false;
    }
    outText = String((const char*)(result["transcript"] | ""));
    outReply = String((const char*)(result["reply"] | ""));
    outText.trim();
    outReply.trim();
    return !outText.isEmpty() && !outReply.isEmpty();
  }

  // ---- Stage 2: text to speech (ElevenLabs, streamed) ------------------------
  // HTTPClient::writeToStream() pulls the response body and hands it to this sink in
  // ~1.4KB pieces, which go straight into the I2S DMA ring. Nothing buffers the whole
  // clip, so I.R.O.N. starts talking while the rest of the audio is still downloading.
  // Going through a Stream (rather than reading getStreamPtr() directly) is what makes
  // HTTPClient decode the chunked transfer-encoding ElevenLabs replies with.
  class SpeakerSink : public Stream {
   public:
    size_t write(uint8_t b) override {
      Speaker::streamWrite(&b, 1);
      bytes += 1;
      return 1;
    }
    size_t write(const uint8_t* data, size_t len) override {
      Speaker::streamWrite(data, len);
      bytes += len;
      return len;
    }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
    void flush() override {}

    size_t bytes = 0;
  };

  bool speak(const String& text, unsigned long& firstAudioMs) {
    JsonDocument req;
    req["text"] = text;
    req["model_id"] = Config::ELEVEN_TTS_MODEL;
    JsonObject settings = req["voice_settings"].to<JsonObject>();
    settings["stability"] = Config::ELEVEN_STABILITY;
    settings["similarity_boost"] = Config::ELEVEN_SIMILARITY;

    String body;
    serializeJson(req, body);

    const String url = String("https://api.elevenlabs.io/v1/text-to-speech/") + ELEVENLABS_VOICE_ID +
                       "/stream?output_format=" + Config::ELEVEN_OUTPUT_FORMAT;

    WiFiClientSecure client;
    configureClient(client);

    HTTPClient http;
    configureHttp(http);
    if (!http.begin(client, url)) {
      Serial.println("Voice: http.begin failed for ElevenLabs");
      return false;
    }
    http.addHeader("Content-Type", "application/json");
    http.addHeader("xi-api-key", ELEVENLABS_API_KEY);
    http.addHeader("Accept", "audio/*");

    MemoryStream bodyStream((const uint8_t*)body.c_str(), body.length());
    const int status = http.sendRequest("POST", &bodyStream, body.length());
    if (status != HTTP_CODE_OK) {
      if (status <= 0) Serial.printf("Voice: TTS POST failed: %s\n", http.errorToString(status).c_str());
      else Serial.printf("Voice: TTS -> HTTP %d: %s\n", status, http.getString().substring(0, 240).c_str());
      http.end();
      return false;
    }

    firstAudioMs = millis();
    if (!Speaker::streamBegin(Config::ELEVEN_SAMPLE_RATE)) {
      http.end();
      return false;
    }
    SpeakerSink sink;
    http.writeToStream(&sink);
    Speaker::streamEnd();
    http.end();

    Serial.printf("Voice: played %u bytes of PCM (%.1fs)\n", (unsigned)sink.bytes,
                  sink.bytes / (2.0f * Config::ELEVEN_SAMPLE_RATE));
    return sink.bytes > 0;
  }

  // ---- Intents ---------------------------------------------------------------
  // Keyword matching on the transcript, not a second LLM round-trip: docs/Iron.md
  // Section 9.2 only asks for the hatch trigger, and matching locally costs no extra
  // latency or tokens. The spoken answer is unaffected - I.R.O.N. still replies.
  void queueIntents(const String& text) {
    String t = text;
    t.toLowerCase();
    const bool aboutHatch = t.indexOf("hatch") >= 0 || t.indexOf("compartment") >= 0;
    if (!aboutHatch) return;
    if (t.indexOf("close") >= 0 || t.indexOf("shut") >= 0) closeHatchIntent = true;
    else if (t.indexOf("open") >= 0) openHatchIntent = true;
  }

  // ---- Session ---------------------------------------------------------------
  void setPhase(VoiceAssistant::Phase p) { currentPhase = p; }

  void failSession(const String& message) {
    Serial.printf("Voice: FAILED - %s\n", message.c_str());
    setText(errorText, message);
    setPhase(VoiceAssistant::Phase::FAILED);
    cueFailed();
    sessionRunning = false;
  }

  bool credentialsPresent() {
    return strlen(GEMINI_API_KEY) > 0 && strlen(ELEVENLABS_API_KEY) > 0;
  }

  void runSession() {
    setText(errorText, "");
    setText(transcriptText, "");
    setText(replyText, "");

    if (!credentialsPresent()) {
      failSession("no API keys - fill GEMINI_API_KEY and ELEVENLABS_API_KEY in include/secrets.h");
      return;
    }
    if (WiFi.status() != WL_CONNECTED) {
      // docs/Iron.md Section 6: offline means the assistant is disabled, and it has to
      // say so rather than block. Nothing below is even attempted.
      failSession("offline - the voice assistant needs Wi-Fi");
      return;
    }

    setPhase(VoiceAssistant::Phase::LISTENING);
    cueListening();
    const Mic::Capture capture = Mic::recordUtterance((int16_t*)(uploadBuf + PCM_OFFSET), MAX_FRAMES);
    const unsigned long queryEndedMs = millis();

    // Bail out before spending a round-trip on a clip with no speech in it. The
    // recorder always returns at least VOICE_MIN_RECORD_MS of audio, so length alone
    // cannot tell silence apart from a question - the peak-against-room-floor can.
    const int spokeThreshold = max((int)(capture.noiseFloor * Config::VOICE_VAD_OPEN_RATIO),
                                   Config::VOICE_VAD_MIN_LEVEL);
    if (capture.frames < MIN_USEFUL_FRAMES || capture.peak < spokeThreshold) {
      failSession("heard nothing - wait for the two beeps, then speak closer to the mic");
      return;
    }
    cueHeard();

    setPhase(VoiceAssistant::Phase::THINKING);
    const unsigned long geminiStartMs = millis();
    String question;
    String spoken;
    if (!askGemini(capture.frames, question, spoken)) {
      failSession("Gemini audio request failed");
      return;
    }
    const unsigned long geminiMs = millis() - geminiStartMs;
    if (question.isEmpty()) {
      failSession("could not make out the question");
      return;
    }
    Serial.printf("Voice: heard \"%s\" (Gemini %lums)\n", question.c_str(), geminiMs);
    setText(transcriptText, question);
    queueIntents(question);

    Serial.printf("Voice: reply \"%s\"\n", spoken.c_str());
    setText(replyText, spoken);

    setPhase(VoiceAssistant::Phase::SPEAKING);
    const unsigned long ttsStartMs = millis();
    unsigned long firstAudioMs = 0;
    if (!speak(spoken, firstAudioMs)) {
      failSession("text-to-speech call failed");
      return;
    }

    // Section 7.5's metric is query end -> I.R.O.N. speaking, which is where the
    // 9-18s baseline comes from. The per-stage numbers say which leg is slow.
    latencyMs = firstAudioMs - queryEndedMs;
    Serial.printf("Voice: done. Gemini %lums + TTS first audio %lums = %lums to speech "
                  "(Section 7.5 baseline 9-18s)\n",
                  geminiMs, firstAudioMs - ttsStartMs, latencyMs);

    setPhase(VoiceAssistant::Phase::IDLE);
    sessionRunning = false;
  }

  void pipelineTask(void*) {
    for (;;) {
      xSemaphoreTake(askSignal, portMAX_DELAY);
      runSession();
      // TLS handshakes are the deepest thing this task does. Printing the headroom that
      // survived turns a future stack overflow into a number that was visible first.
      Serial.printf("Voice: task stack headroom %u bytes\n",
                    (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    }
  }

  // ---- LED painting (main loop) ----------------------------------------------
  uint8_t breathe(uint8_t value, float level) { return (uint8_t)(value * level); }

  void paintPhase(VoiceAssistant::Phase p) {
    // loop() spins far faster than the LEDs need repainting; 20ms is smooth to the eye.
    static unsigned long lastPaintMs = 0;
    if (millis() - lastPaintMs < 20) return;
    lastPaintMs = millis();

    const float t = (millis() % Config::VOICE_BREATHE_PERIOD_MS) / (float)Config::VOICE_BREATHE_PERIOD_MS;
    const float pulse = 0.35f + 0.65f * (0.5f - 0.5f * cosf(2.0f * PI * t));
    const uint8_t* rgb = Config::VOICE_LED_LISTENING;
    float level = 1.0f;
    switch (p) {
      case VoiceAssistant::Phase::LISTENING: rgb = Config::VOICE_LED_LISTENING; level = pulse; break;
      case VoiceAssistant::Phase::THINKING: rgb = Config::VOICE_LED_THINKING; level = pulse; break;
      case VoiceAssistant::Phase::SPEAKING: rgb = Config::VOICE_LED_SPEAKING; level = 1.0f; break;
      case VoiceAssistant::Phase::FAILED: rgb = Config::VOICE_LED_FAILED; level = 1.0f; break;
      case VoiceAssistant::Phase::IDLE: return;
    }
    EyeLights::setColorLocked(breathe(rgb[0], level), breathe(rgb[1], level), breathe(rgb[2], level));
  }
}

namespace VoiceAssistant {
  void begin() {
    textLock = xSemaphoreCreateMutex();
    askSignal = xSemaphoreCreateBinary();

    // ~188KB for a 6s WAV query. This belongs in PSRAM: internal
    // DRAM is needed by Wi-Fi, TLS and the async web server, and losing that to an audio
    // buffer is exactly the limit the N16R8's 8MB PSRAM exists to lift (Section 7.4).
    if (psramFound()) uploadBuf = (uint8_t*)ps_malloc(UPLOAD_CAPACITY);
    if (uploadBuf == nullptr) {
      Serial.printf("VoiceAssistant: could not allocate %uKB %s - assistant disabled\n",
                    (unsigned)(UPLOAD_CAPACITY / 1024), psramFound() ? "in PSRAM" : "(no PSRAM detected)");
      return;
    }

    // 20KB of stack: the TLS handshake is the deep part (mbedTLS wants ~8KB on its own),
    // on top of HTTPClient, ArduinoJson and the audio locals.
    initialized = textLock != nullptr && askSignal != nullptr &&
                  xTaskCreatePinnedToCore(pipelineTask, "voice", 20480, nullptr, 1,
                                          &pipelineTaskHandle, 0) == pdPASS;
    if (!initialized) {
      Serial.println("VoiceAssistant: task/sync primitives failed - assistant disabled");
      return;
    }

    // Core 0 runs the Wi-Fi stack at a much higher priority than this task, so TLS
    // handshakes here cannot starve it - and the Arduino loop on core 1 keeps its own
    // core to itself for driving.
    Serial.printf("VoiceAssistant: ready (%uKB query buffer in PSRAM, up to %ums per query)%s\n",
                  (unsigned)(UPLOAD_CAPACITY / 1024), Config::VOICE_MAX_RECORD_MS,
                  credentialsPresent() ? "" : " - NO API KEYS SET, see include/secrets.h");
  }

  bool ask(const char* trigger) {
    if (!initialized) {
      Serial.println("VoiceAssistant: ask ignored - not initialized");
      return false;
    }
    if (!claimSession()) {
      Serial.println("VoiceAssistant: ask ignored - a session is already running");
      return false;
    }
    Serial.printf("VoiceAssistant: session start (trigger: %s)\n", trigger != nullptr ? trigger : "?");
    xSemaphoreGive(askSignal);
    return true;
  }

  void tick() {
    static Phase paintedPhase = Phase::IDLE;
    static unsigned long failedSinceMs = 0;
    static uint8_t savedR = 0, savedG = 0, savedB = 0, savedW = 0;

    const Phase p = currentPhase;

    if (p != Phase::IDLE && !EyeLights::isLocked()) {
      // Session starting: remember whatever the mode animation had on the eyes so it
      // can be handed back untouched afterwards.
      savedR = robotState.eyeR;
      savedG = robotState.eyeG;
      savedB = robotState.eyeB;
      savedW = robotState.eyeW;
      EyeLights::lock();
      EyeLights::setWhiteLocked(0);
    }

    if (p == Phase::FAILED) {
      if (paintedPhase != Phase::FAILED) failedSinceMs = millis();
      // The !busy() test keeps this from stamping IDLE over a session that started again
      // during the hold - the pipeline task owns the phase whenever one is running.
      if (!sessionRunning && millis() - failedSinceMs >= Config::VOICE_FAILED_HOLD_MS) {
        currentPhase = Phase::IDLE;
      }
    }

    if (currentPhase == Phase::IDLE && EyeLights::isLocked()) {
      EyeLights::unlock();
      EyeLights::setColor(savedR, savedG, savedB);
      EyeLights::setWhite(savedW);
    } else {
      paintPhase(currentPhase);
    }
    paintedPhase = currentPhase;

    // Servo work is queued by the pipeline task and executed here: the pipeline task
    // never touches the I2C bus, so only loop() ever talks to the PCA9685 on it.
    if (openHatchIntent) {
      openHatchIntent = false;
      if (robotState.mode == RobotMode::STATIC_SHOW) {
        Serial.println("VoiceAssistant: hatch intent ignored - Static mode holds the hatch closed");
      } else {
        Serial.println("VoiceAssistant: voice intent -> open hatch");
        ServoRig::openHatchTimed(Config::HATCH_AUTO_CLOSE_MS);
      }
    }
    if (closeHatchIntent) {
      closeHatchIntent = false;
      Serial.println("VoiceAssistant: voice intent -> close hatch");
      ServoRig::setHatch(false);
    }
  }

  bool busy() { return sessionRunning; }
  Phase phase() { return currentPhase; }

  const char* phaseName() {
    switch (currentPhase) {
      case Phase::LISTENING: return "listening";
      case Phase::THINKING: return "thinking";
      case Phase::SPEAKING: return "speaking";
      case Phase::FAILED: return "failed";
      case Phase::IDLE: return "idle";
    }
    return "idle";
  }

  String transcript() { return getText(transcriptText); }
  String reply() { return getText(replyText); }
  String error() { return getText(errorText); }
  unsigned long lastLatencyMs() { return latencyMs; }
}
