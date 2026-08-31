#include "WebUI.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <AsyncJson.h>
#include <ESPAsyncWebServer.h>
#include <cstring>

#include "AutonomousDrive.h"
#include "Config.h"
#include "DriveController.h"
#include "EyeLights.h"
#include "Mic.h"
#include "RobotState.h"
#include "ServoRig.h"
#include "StaticShow.h"
#include "VoiceAssistant.h"

namespace {
  AsyncWebServer server(80);
  AsyncWebSocket ws("/ws");

  unsigned long lastDriveCmdMs = 0;
  bool driveActive = false;

  const char INDEX_HTML[] = R"RAWHTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
<title>I.R.O.N. Control</title>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link href="https://fonts.googleapis.com/css2?family=Anek+Latin:wght@400;500;600;700&display=swap" rel="stylesheet">
<style>
  :root {
    --bg: #efefef; --panel: #ffffff; --border: #d8d8d8;
    --text: #082139; --muted: #5b6b76;
    --accent: #2DA0D1;
    --on-accent: #082139;
  }
  :root[data-theme="dark"] {
    --bg: #082139; --panel: #0d2b47; --border: #14405f;
    --text: #efefef; --muted: #7d93a6;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; background: var(--bg); color: var(--text);
    font-family: "Anek Latin", -apple-system, "Segoe UI", Roboto, sans-serif;
    padding: 16px; max-width: 480px; margin-inline: auto;
    transition: background 0.2s, color 0.2s;
  }
  .topbar { display: flex; align-items: center; justify-content: center; position: relative; }
  h1 { font-size: 1.3rem; text-align: center; margin: 8px 0 4px; }
  #themeToggle {
    position: absolute; right: 0; width: 40px; height: 40px; border-radius: 10px;
    border: 1px solid var(--border); background: var(--panel); color: var(--text); font-size: 1.1rem;
  }
  .status { text-align: center; color: var(--muted); font-size: 0.85rem; margin-bottom: 16px; }
  .status b { color: var(--text); }
  .modes { display: flex; gap: 8px; margin-bottom: 16px; }
  .modes button {
    flex: 1; padding: 12px 4px; border-radius: 10px; border: 2px solid transparent;
    background: var(--panel); color: var(--muted); font-size: 0.95rem; font-weight: 600;
  }
  .modes button.active { border-color: var(--accent); color: var(--text); }
  .card { background: var(--panel); border: 1px solid var(--border); border-radius: 14px; padding: 16px; margin-bottom: 12px; }
  #manualControls { transition: opacity 0.2s; }
  #manualControls.disabled { opacity: 0.45; pointer-events: none; }
  .row { display: flex; align-items: center; gap: 10px; margin: 14px 0; }
  .row label { flex: 0 0 70px; color: var(--muted); font-size: 0.85rem; }
  input[type=range] { flex: 0 0 150px; accent-color: var(--accent); }
  input[type=color] { width: 44px; height: 34px; border: none; border-radius: 8px; background: none; }
  button.action {
    width: 100%; padding: 14px; border: 2px solid transparent; border-radius: 10px;
    background: var(--accent); color: var(--on-accent); font-weight: 700; font-size: 1rem; margin-top: 6px;
  }
  button.toggle.on { background: transparent; border-color: var(--accent); color: var(--accent); }
  .subtoggle { display: flex; gap: 6px; margin: 0 0 12px; }
  .subtoggle button {
    flex: 1; padding: 8px 4px; border-radius: 8px; border: 2px solid transparent;
    background: var(--panel); color: var(--muted); font-size: 0.8rem; font-weight: 600;
  }
  .subtoggle button.active { border-color: var(--accent); color: var(--text); }
  #headControlToggle { margin-top: 20px; }
  #joystick {
    width: 220px; height: 220px; margin: 8px auto 18px; border-radius: 50%;
    background: radial-gradient(circle, var(--panel) 0%, var(--bg) 100%);
    position: relative; touch-action: none; border: 1px solid var(--border);
  }
  #knob {
    width: 72px; height: 72px; border-radius: 50%; background: var(--accent);
    position: absolute; left: 50%; top: 50%; transform: translate(-50%, -50%);
  }
  #dpad { display: none; flex-direction: column; align-items: center; gap: 8px; margin: 8px auto 18px; touch-action: none; }
  .dpadRow { display: flex; gap: 8px; }
  .dpadBtn {
    width: 64px; height: 64px; border-radius: 12px; border: 1px solid var(--border);
    background: var(--panel); color: var(--accent); font-size: 1.3rem;
  }
  .dpadBtn:active { background: var(--accent); color: var(--on-accent); }
  #dpadStopBtn { color: var(--muted); font-size: 1rem; }
  #headPad {
    display: none; width: 220px; height: 220px; margin: 8px auto 6px; border-radius: 50%;
    background: radial-gradient(circle, var(--panel) 0%, var(--bg) 100%);
    position: relative; touch-action: none; border: 1px solid var(--border);
  }
  #headKnob {
    width: 72px; height: 72px; border-radius: 50%; background: var(--accent);
    position: absolute; left: 50%; top: 50%; transform: translate(-50%, -50%);
  }
  #headPadHint { display: none; }
  .voiceLine { display: none; text-align: left; margin: 8px 0 0; }
  #voiceStatus { margin: 10px 0 0; }
  #voiceStatus.active { color: var(--accent); }
  .colorPresets { display: flex; gap: 8px; margin: 2px 0 14px; flex-wrap: wrap; }
  .swatch { width: 30px; height: 30px; border-radius: 50%; border: 2px solid var(--border); background: var(--sw); padding: 0; }
  .swatch:active { border-color: var(--accent); }
  .hint { color: var(--muted); font-size: 0.8rem; text-align: center; margin-top: 4px; }
</style>
</head>
<body>
  <div class="topbar">
    <h1>I.R.O.N. Control</h1>
    <button id="themeToggle" onclick="toggleTheme()" title="Toggle light/dark theme">&#127769;</button>
  </div>
  <div class="status">Mode: <b id="statMode">-</b> &middot; Distance: <b id="statDist">-</b> mm</div>

  <div class="modes">
    <button id="modeBtnManual" onclick="setMode('manual')">Manual</button>
    <button id="modeBtnAutonomous" onclick="setMode('autonomous')">Autonomous</button>
    <button id="modeBtnStatic" onclick="setMode('static')">Static</button>
  </div>

  <p class="hint" id="modeHint" style="margin: 0 0 16px"></p>

  <div class="card" id="voiceCard">
    <button id="voiceBtn" class="action" onclick="askVoice()">Ask I.R.O.N.</button>
    <p class="hint" id="voiceStatus">Tap here, or touch the pad on the robot, then ask a question out loud.</p>
    <p class="hint voiceLine" id="voiceHeard"></p>
    <p class="hint voiceLine" id="voiceSaid"></p>
  </div>

  <div class="card" id="manualControls">
    <div class="subtoggle">
      <button id="driveModeJoystick" class="active" onclick="setDriveControl('joystick')">Joystick</button>
      <button id="driveModeButtons" onclick="setDriveControl('buttons')">Buttons</button>
    </div>

    <div id="joystick"><div id="knob"></div></div>
    <div class="hint" id="joystickHint">Drag to drive &middot; release to stop</div>

    <div id="dpad">
      <button class="dpadBtn" id="dpadFwd">&#9650;</button>
      <div class="dpadRow">
        <button class="dpadBtn" id="dpadLeft">&#9664;</button>
        <button class="dpadBtn" id="dpadStopBtn">&#9632;</button>
        <button class="dpadBtn" id="dpadRight">&#9654;</button>
      </div>
      <button class="dpadBtn" id="dpadBack">&#9660;</button>
    </div>

    <button id="hatchBtn" class="action toggle" onclick="toggleHatch()">Open Hatch</button>

    <div class="subtoggle" id="headControlToggle">
      <button id="headModeSliders" class="active" onclick="setHeadControl('sliders')">Sliders</button>
      <button id="headModeDrag" onclick="setHeadControl('drag')">Joystick</button>
    </div>

    <div id="headSliders">
      <div class="row">
        <label>Pan</label>
        <input id="panSlider" type="range" min="20" max="160" value="90" oninput="sendHead()">
      </div>
      <div class="row">
        <label>Tilt</label>
        <input id="tiltSlider" type="range" min="40" max="140" value="90" oninput="sendHead()">
      </div>
    </div>

    <div id="headPad"><div id="headKnob"></div></div>
    <div class="hint" id="headPadHint">Hold to pan/tilt &middot; release to stop</div>

    <div class="row">
      <label>Eye color</label>
      <input id="eyeColor" type="color" value="#0078ff" oninput="sendEye()">
    </div>
    <div class="colorPresets">
      <button class="swatch" style="--sw:#ff0000" onclick="presetEye('#ff0000')" title="Red"></button>
      <button class="swatch" style="--sw:#00ff00" onclick="presetEye('#00ff00')" title="Green"></button>
      <button class="swatch" style="--sw:#0000ff" onclick="presetEye('#0000ff')" title="Blue"></button>
      <button class="swatch" style="--sw:#ffff00" onclick="presetEye('#ffff00')" title="Yellow"></button>
      <button class="swatch" style="--sw:#ff00ff" onclick="presetEye('#ff00ff')" title="Magenta"></button>
      <button class="swatch" style="--sw:#00ffff" onclick="presetEye('#00ffff')" title="Cyan"></button>
      <button class="swatch" style="--sw:#ffffff" onclick="presetEye('#ffffff')" title="White"></button>
    </div>
    <div class="row">
      <label>White</label>
      <input id="eyeWhite" type="range" min="0" max="255" value="0" oninput="sendEye()">
    </div>
  </div>

  <div class="card">
    <button id="voiceHatchBtn" class="action" onclick="voiceHatch()" disabled>Open Hatch (voice-command test)</button>
    <p class="hint">Autonomous-only &mdash; stands in for the cloud voice pipeline until it's wired up; hatch auto-closes after a few seconds.</p>
  </div>

  <div class="card">
    <button id="micTestBtn" class="action" onclick="testMic()">Test Mic (Loopback)</button>
    <p class="hint">Records ~2s then plays it back through the speaker &mdash; listen for it on the robot itself. Works in any mode.</p>
  </div>

<script>
  function applyTheme(theme) {
    document.documentElement.setAttribute('data-theme', theme);
    localStorage.setItem('iron-theme', theme);
    document.getElementById('themeToggle').innerHTML = theme === 'dark' ? '&#9728;' : '&#127769;';
  }
  function toggleTheme() {
    const current = document.documentElement.getAttribute('data-theme') || 'light';
    applyTheme(current === 'dark' ? 'light' : 'dark');
  }
  applyTheme(localStorage.getItem('iron-theme') || 'light');

  let state = { mode: 'manual', hatchOpen: false };
  let ws;

  function connect() {
    ws = new WebSocket('ws://' + location.host + '/ws');
    ws.onmessage = (ev) => applyState(JSON.parse(ev.data));
    ws.onclose = () => setTimeout(connect, 1000);
  }

  const PAN_MIN = 20, PAN_MAX = 160, TILT_MIN = 40, TILT_MAX = 140;
  const HEAD_RATE_DEG_PER_TICK = 4, HEAD_TICK_MS = 120;
  const headPad = document.getElementById('headPad');
  const headKnob = document.getElementById('headKnob');
  let headDragging = false, headTickInterval = null;
  let headNx = 0, headNy = 0;
  let headPanLocal = 90, headTiltLocal = 90;

  function moveHeadKnob(x, y) {
    headKnob.style.transform = `translate(calc(-50% + ${x}px), calc(-50% + ${y}px))`;
  }

  function headPadGeometry() {
    const rect = headPad.getBoundingClientRect();
    return { cx: rect.left + rect.width / 2, cy: rect.top + rect.height / 2, r: rect.width / 2 - 36 };
  }

  function handleHeadMove(clientX, clientY) {
    const { cx, cy, r } = headPadGeometry();
    let dx = clientX - cx, dy = clientY - cy;
    const dist = Math.hypot(dx, dy);
    if (dist > r) { dx = dx / dist * r; dy = dy / dist * r; }
    moveHeadKnob(dx, dy);
    headNx = dx / r; headNy = -dy / r;
  }

  function headTick() {
    if (headNx === 0 && headNy === 0) return;
    headPanLocal = Math.min(PAN_MAX, Math.max(PAN_MIN, headPanLocal + headNx * HEAD_RATE_DEG_PER_TICK));
    headTiltLocal = Math.min(TILT_MAX, Math.max(TILT_MIN, headTiltLocal + headNy * HEAD_RATE_DEG_PER_TICK));
    fetch('/api/head', {
      method: 'POST', headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ pan: Math.round(headPanLocal), tilt: Math.round(headTiltLocal) })
    });
  }

  headPad.addEventListener('pointerdown', (e) => {
    headDragging = true;
    headPad.setPointerCapture(e.pointerId);
    headPanLocal = state.pan; headTiltLocal = state.tilt;
    handleHeadMove(e.clientX, e.clientY);
    clearInterval(headTickInterval);
    headTickInterval = setInterval(headTick, HEAD_TICK_MS);
  });
  headPad.addEventListener('pointermove', (e) => { if (headDragging) handleHeadMove(e.clientX, e.clientY); });
  ['pointerup', 'pointercancel'].forEach(evt => headPad.addEventListener(evt, () => {
    headDragging = false;
    headNx = 0; headNy = 0;
    moveHeadKnob(0, 0);
    clearInterval(headTickInterval);
    headTickInterval = null;
  }));

  const MODE_HINTS = {
    manual: 'Manual mode &mdash; drive and head controls below are live.',
    autonomous: 'Self-driving is active &mdash; obstacle avoidance is running from the onboard distance sensor. Manual controls are disabled below.',
    static: 'Playing the idle animation loop &mdash; head poses cycle automatically, the eye color breathes between moods, and it blinks with an occasional soft chirp. Manual controls are disabled below.'
  };

  function setManualControlsEnabled(enabled) {
    const container = document.getElementById('manualControls');
    container.classList.toggle('disabled', !enabled);
    container.querySelectorAll('button, input').forEach(el => { el.disabled = !enabled; });
  }

  const VOICE_LABELS = {
    idle: 'Tap here, or touch the pad on the robot, then ask a question out loud.',
    listening: 'Listening&hellip; ask your question, then pause.',
    thinking: 'Thinking&hellip; transcribing, then asking the language model.',
    speaking: 'Speaking the answer&hellip;',
    failed: 'Something went wrong.'
  };

  function askVoice() {
    fetch('/api/voice-ask', { method: 'POST' }).then(r => r.json()).then(applyState).catch(() => {});
  }

  function setVoiceLine(id, text) {
    const el = document.getElementById(id);
    el.textContent = text;
    el.style.display = text ? 'block' : 'none';
  }

  function applyVoiceState(s) {
    const btn = document.getElementById('voiceBtn');
    btn.disabled = s.voiceBusy;
    btn.textContent = s.voiceBusy ? 'Listening / thinking…' : 'Ask I.R.O.N.';

    const status = document.getElementById('voiceStatus');
    // Error text comes from the robot, so it goes in as text, never as markup.
    if (s.voicePhase === 'failed' && s.voiceError) status.textContent = s.voiceError;
    else status.innerHTML = VOICE_LABELS[s.voicePhase] || '';
    status.classList.toggle('active', s.voicePhase !== 'idle');

    setVoiceLine('voiceHeard', s.voiceHeard ? 'You: ' + s.voiceHeard : '');
    const latency = s.voicePhase === 'idle' && s.voiceLatencyMs > 0
      ? '  (' + (s.voiceLatencyMs / 1000).toFixed(1) + 's)' : '';
    setVoiceLine('voiceSaid', s.voiceSaid ? 'I.R.O.N.: ' + s.voiceSaid + latency : '');
  }

  function applyState(s) {
    state = s;
    applyVoiceState(s);
    document.getElementById('statMode').textContent = s.mode;
    document.getElementById('statDist').textContent = s.distanceMm >= 0 ? s.distanceMm : '--';
    ['Manual', 'Autonomous', 'Static'].forEach(m => {
      document.getElementById('modeBtn' + m).classList.toggle('active', s.mode === m.toLowerCase());
    });
    document.getElementById('modeHint').innerHTML = MODE_HINTS[s.mode] || '';
    setManualControlsEnabled(s.mode === 'manual');
    document.getElementById('voiceHatchBtn').disabled = s.mode !== 'autonomous';
    const hatchBtn = document.getElementById('hatchBtn');
    hatchBtn.textContent = s.hatchOpen ? 'Close Hatch' : 'Open Hatch';
    hatchBtn.classList.toggle('on', s.hatchOpen);
    if (document.activeElement.id !== 'panSlider') document.getElementById('panSlider').value = s.pan;
    if (document.activeElement.id !== 'tiltSlider') document.getElementById('tiltSlider').value = s.tilt;
  }

  function setMode(m) {
    fetch('/api/mode', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ mode: m }) })
      .then(r => r.json()).then(applyState);
  }

  function toggleHatch() {
    fetch('/api/hatch', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ open: !state.hatchOpen }) })
      .then(r => r.json()).then(applyState);
  }

  function voiceHatch() {
    fetch('/api/voice-hatch', { method: 'POST' }).then(r => r.json()).then(applyState);
  }

  let headTimer = null;
  function sendHead() {
    clearTimeout(headTimer);
    headTimer = setTimeout(() => {
      fetch('/api/head', {
        method: 'POST', headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ pan: +document.getElementById('panSlider').value, tilt: +document.getElementById('tiltSlider').value })
      });
    }, 80);
  }

  let eyeTimer = null;
  function sendEye() {
    clearTimeout(eyeTimer);
    eyeTimer = setTimeout(() => {
      const hex = document.getElementById('eyeColor').value;
      const r = parseInt(hex.substr(1, 2), 16);
      const g = parseInt(hex.substr(3, 2), 16);
      const b = parseInt(hex.substr(5, 2), 16);
      const w = +document.getElementById('eyeWhite').value;
      fetch('/api/eye', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ r, g, b, w }) });
    }, 80);
  }

  function presetEye(hex) {
    document.getElementById('eyeColor').value = hex;
    sendEye();
  }

  function testMic() {
    const btn = document.getElementById('micTestBtn');
    btn.disabled = true;
    btn.textContent = 'Recording...';
    fetch('/api/mic-test', { method: 'POST' }).finally(() => {
      btn.disabled = false;
      btn.textContent = 'Test Mic (Loopback)';
    });
  }

  const stick = document.getElementById('joystick');
  const knob = document.getElementById('knob');
  let dragging = false, sendTimer = null;

  function stickGeometry() {
    const rect = stick.getBoundingClientRect();
    return { cx: rect.left + rect.width / 2, cy: rect.top + rect.height / 2, r: rect.width / 2 - 36 };
  }

  function moveKnob(x, y) {
    knob.style.transform = `translate(calc(-50% + ${x}px), calc(-50% + ${y}px))`;
  }

  function handleMove(clientX, clientY) {
    const { cx, cy, r } = stickGeometry();
    let dx = clientX - cx, dy = clientY - cy;
    const dist = Math.hypot(dx, dy);
    if (dist > r) { dx = dx / dist * r; dy = dy / dist * r; }
    moveKnob(dx, dy);
    const nx = dx / r, ny = -dy / r;
    clearTimeout(sendTimer);
    sendTimer = setTimeout(() => { if (ws.readyState === 1) ws.send(JSON.stringify({ type: 'drive', x: nx, y: ny })); }, 60);
  }

  stick.addEventListener('pointerdown', (e) => { dragging = true; stick.setPointerCapture(e.pointerId); handleMove(e.clientX, e.clientY); });
  stick.addEventListener('pointermove', (e) => { if (dragging) handleMove(e.clientX, e.clientY); });
  ['pointerup', 'pointercancel'].forEach(evt => stick.addEventListener(evt, () => {
    dragging = false; moveKnob(0, 0);
    if (ws.readyState === 1) ws.send(JSON.stringify({ type: 'drive', x: 0, y: 0 }));
  }));

  let dpadInterval = null;
  function dpadStart(x, y) {
    const send = () => { if (ws && ws.readyState === 1) ws.send(JSON.stringify({ type: 'drive', x, y })); };
    send();
    clearInterval(dpadInterval);
    dpadInterval = setInterval(send, 200);
  }
  function dpadHalt() {
    clearInterval(dpadInterval);
    dpadInterval = null;
    if (ws && ws.readyState === 1) ws.send(JSON.stringify({ type: 'drive', x: 0, y: 0 }));
  }
  [['dpadFwd', 0, 1], ['dpadBack', 0, -1], ['dpadLeft', -1, 0], ['dpadRight', 1, 0]].forEach(([id, x, y]) => {
    const btn = document.getElementById(id);
    btn.addEventListener('pointerdown', (e) => { btn.setPointerCapture(e.pointerId); dpadStart(x, y); });
    ['pointerup', 'pointercancel', 'pointerleave'].forEach(evt => btn.addEventListener(evt, dpadHalt));
  });
  document.getElementById('dpadStopBtn').addEventListener('pointerdown', dpadHalt);

  function setDriveControl(mode) {
    localStorage.setItem('iron-drive-control', mode);
    document.getElementById('driveModeJoystick').classList.toggle('active', mode === 'joystick');
    document.getElementById('driveModeButtons').classList.toggle('active', mode === 'buttons');
    document.getElementById('joystick').style.display = mode === 'joystick' ? '' : 'none';
    document.getElementById('joystickHint').style.display = mode === 'joystick' ? '' : 'none';
    document.getElementById('dpad').style.display = mode === 'buttons' ? 'flex' : 'none';
    if (mode !== 'joystick' && dragging) { dragging = false; moveKnob(0, 0); }
  }

  function setHeadControl(mode) {
    localStorage.setItem('iron-head-control', mode);
    document.getElementById('headModeSliders').classList.toggle('active', mode === 'sliders');
    document.getElementById('headModeDrag').classList.toggle('active', mode === 'drag');
    document.getElementById('headSliders').style.display = mode === 'sliders' ? '' : 'none';
    document.getElementById('headPad').style.display = mode === 'drag' ? 'block' : 'none';
    document.getElementById('headPadHint').style.display = mode === 'drag' ? 'block' : 'none';
  }

  setDriveControl(localStorage.getItem('iron-drive-control') || 'joystick');
  setHeadControl(localStorage.getItem('iron-head-control') || 'sliders');

  connect();
</script>
</body>
</html>
)RAWHTML";

  String stateJson() {
    JsonDocument doc;
    doc["mode"] = modeToString(robotState.mode);
    doc["hatchOpen"] = robotState.hatchOpen;
    doc["pan"] = robotState.panDeg;
    doc["tilt"] = robotState.tiltDeg;
    doc["eyeR"] = robotState.eyeR;
    doc["eyeG"] = robotState.eyeG;
    doc["eyeB"] = robotState.eyeB;
    doc["eyeW"] = robotState.eyeW;
    doc["distanceMm"] = robotState.lastDistanceMm;
    doc["voicePhase"] = VoiceAssistant::phaseName();
    doc["voiceBusy"] = VoiceAssistant::busy();
    doc["voiceHeard"] = VoiceAssistant::transcript();
    doc["voiceSaid"] = VoiceAssistant::reply();
    doc["voiceError"] = VoiceAssistant::error();
    doc["voiceLatencyMs"] = VoiceAssistant::lastLatencyMs();
    String out;
    serializeJson(doc, out);
    return out;
  }

  void applyModeSwitch(RobotMode newMode) {
    Drive::stop();
    driveActive = false;
    robotState.mode = newMode;
    if (newMode == RobotMode::AUTONOMOUS) AutonomousDrive::begin();
    if (newMode == RobotMode::STATIC_SHOW) StaticShow::begin();
  }

  void onWsEvent(AsyncWebSocket* /*server*/, AsyncWebSocketClient* client,
                 AwsEventType type, void* /*arg*/, uint8_t* data, size_t len) {
    if (type == WS_EVT_CONNECT) {
      Serial.printf("WebUI: ws client #%u connected\n", client->id());
      client->text(stateJson());
    } else if (type == WS_EVT_DISCONNECT) {
      Serial.printf("WebUI: ws client #%u disconnected\n", client->id());
    } else if (type == WS_EVT_DATA) {
      JsonDocument doc;
      if (deserializeJson(doc, data, len) != DeserializationError::Ok) {
        Serial.println("WebUI: ws message failed to parse as JSON");
        return;
      }
      const char* msgType = doc["type"] | "";
      Serial.printf("WebUI: ws message type=%s\n", msgType);
      if (strcmp(msgType, "drive") == 0 && robotState.mode == RobotMode::MANUAL) {
        float x = doc["x"] | 0.0f;
        float y = doc["y"] | 0.0f;
        Serial.printf("WebUI: drive x=%.2f y=%.2f\n", x, y);
        Drive::setArcade(x, y);
        lastDriveCmdMs = millis();
        driveActive = true;
      }
    }
  }

  void handleMode(AsyncWebServerRequest* request, JsonVariant& json) {
    const char* m = json["mode"] | "manual";
    Serial.printf("WebUI: POST /api/mode mode=%s\n", m);
    applyModeSwitch(modeFromString(String(m)));
    request->send(200, "application/json", stateJson());
  }

  void handleHatch(AsyncWebServerRequest* request, JsonVariant& json) {
    bool open = json["open"] | false;
    Serial.printf("WebUI: POST /api/hatch open=%d (mode=%s)\n", open, modeToString(robotState.mode));
    if (robotState.mode != RobotMode::MANUAL) {
      Serial.println("WebUI: /api/hatch rejected - not in Manual mode");
      request->send(409, "text/plain", "hatch is manual-only while Manual mode is active");
      return;
    }
    ServoRig::setHatch(open);
    request->send(200, "application/json", stateJson());
  }

  void handleHead(AsyncWebServerRequest* request, JsonVariant& json) {
    Serial.printf("WebUI: POST /api/head pan=%s tilt=%s (mode=%s)\n",
                  json["pan"].is<int>() ? String(json["pan"].as<int>()).c_str() : "-",
                  json["tilt"].is<int>() ? String(json["tilt"].as<int>()).c_str() : "-",
                  modeToString(robotState.mode));
    if (robotState.mode != RobotMode::MANUAL) {
      Serial.println("WebUI: /api/head rejected - not in Manual mode");
      request->send(409, "text/plain", "head is manual-only while Manual mode is active");
      return;
    }
    if (json["pan"].is<int>()) ServoRig::setPan(json["pan"].as<int>());
    if (json["tilt"].is<int>()) ServoRig::setTilt(json["tilt"].as<int>());
    request->send(200, "application/json", stateJson());
  }

  void handleEye(AsyncWebServerRequest* request, JsonVariant& json) {
    Serial.printf("WebUI: POST /api/eye r=%d g=%d b=%d w=%d (mode=%s)\n",
                  json["r"] | robotState.eyeR, json["g"] | robotState.eyeG,
                  json["b"] | robotState.eyeB, json["w"] | robotState.eyeW,
                  modeToString(robotState.mode));
    if (robotState.mode != RobotMode::MANUAL) {
      Serial.println("WebUI: /api/eye rejected - not in Manual mode");
      request->send(409, "text/plain", "eye lights are manual-only while Manual mode is active");
      return;
    }
    EyeLights::setColor(json["r"] | robotState.eyeR, json["g"] | robotState.eyeG, json["b"] | robotState.eyeB);
    EyeLights::setWhite(json["w"] | robotState.eyeW);
    request->send(200, "application/json", stateJson());
  }

  void handleVoiceHatch(AsyncWebServerRequest* request) {
    Serial.printf("WebUI: POST /api/voice-hatch (mode=%s)\n", modeToString(robotState.mode));
    if (robotState.mode != RobotMode::AUTONOMOUS) {
      Serial.println("WebUI: /api/voice-hatch rejected - not in Autonomous mode");
      request->send(409, "text/plain", "voice hatch trigger is only active in Autonomous mode");
      return;
    }
    AutonomousDrive::triggerVoiceHatch();
    request->send(200, "application/json", stateJson());
  }

  void handleVoiceAsk(AsyncWebServerRequest* request) {
    Serial.println("WebUI: POST /api/voice-ask");
    // Available in every mode - the assistant owns the mic, speaker and eye LEDs for the
    // session, none of which belong to a mode's drive behavior.
    if (!VoiceAssistant::ask("web")) {
      request->send(409, "text/plain", "a voice session is already running");
      return;
    }
    request->send(200, "application/json", stateJson());
  }

  void handleMicTest(AsyncWebServerRequest* request) {
    Serial.println("WebUI: POST /api/mic-test");
    Mic::loopbackTest(Config::MIC_LOOPBACK_MS);
    request->send(200, "text/plain", "ok");
  }
}

namespace WebUI {
  void begin() {
    ws.onEvent(onWsEvent);
    server.addHandler(&ws);

    server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
      request->send(200, "text/html", INDEX_HTML);
    });

    server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest* request) {
      request->send(200, "application/json", stateJson());
    });

    server.addHandler(new AsyncCallbackJsonWebHandler("/api/mode", handleMode));
    server.addHandler(new AsyncCallbackJsonWebHandler("/api/hatch", handleHatch));
    server.addHandler(new AsyncCallbackJsonWebHandler("/api/head", handleHead));
    server.addHandler(new AsyncCallbackJsonWebHandler("/api/eye", handleEye));
    server.on("/api/voice-hatch", HTTP_POST, handleVoiceHatch);
    server.on("/api/voice-ask", HTTP_POST, handleVoiceAsk);
    server.on("/api/mic-test", HTTP_POST, handleMicTest);

    server.begin();
  }

  void broadcastState() {
    ws.cleanupClients();
    if (ws.count() > 0) ws.textAll(stateJson());

    if (robotState.mode == RobotMode::MANUAL && driveActive &&
        millis() - lastDriveCmdMs > Config::DRIVE_CMD_TIMEOUT_MS) {
      Drive::stop();
      driveActive = false;
    }
  }
}
