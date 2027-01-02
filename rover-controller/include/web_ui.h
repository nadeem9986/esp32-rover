#pragma once

#include <pgmspace.h>

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>ARES-1 // Mars Rover Mission Control</title>
<style>
  :root {
    --bg: #07090e;
    --panel: rgba(15, 21, 32, 0.9);
    --border: rgba(232, 93, 42, 0.28);
    --mars: #e85d2a;
    --mars-glow: rgba(232, 93, 42, 0.45);
    --cyan: #38bdf8;
    --ok: #22c55e;
    --amber: #f59e0b;
    --danger: #ef4444;
    --text: #e2e8f0;
    --muted: #94a3b8;
  }
  * { box-sizing: border-box; user-select: none; -webkit-user-select: none; -webkit-tap-highlight-color: transparent; }
  body {
    margin: 0; padding: 12px;
    font-family: 'Segoe UI', system-ui, -apple-system, sans-serif;
    background:
      radial-gradient(circle at 18% 8%, rgba(232,93,42,0.16) 0%, transparent 42%),
      radial-gradient(circle at 85% 90%, rgba(56,189,248,0.10) 0%, transparent 45%),
      var(--bg);
    color: var(--text);
    min-height: 100vh;
  }
  header {
    display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between;
    gap: 10px; padding: 12px 16px; margin-bottom: 12px;
    background: var(--panel); border: 1px solid var(--border); border-radius: 14px;
    backdrop-filter: blur(12px);
  }
  .brand { display: flex; align-items: center; gap: 10px; }
  .dot {
    width: 11px; height: 11px; border-radius: 50%;
    background: var(--danger); box-shadow: 0 0 10px var(--danger); transition: 0.2s;
  }
  .dot.online { background: var(--ok); box-shadow: 0 0 12px var(--ok); }
  h1 { margin: 0; font-size: 1.05rem; letter-spacing: 1.6px; text-transform: uppercase; }
  .sub { font-size: 0.7rem; color: var(--mars); letter-spacing: 2px; text-transform: uppercase; }

  .hud-pills { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
  .pill {
    padding: 5px 11px; border-radius: 999px; font-size: 0.75rem;
    background: rgba(255,255,255,0.05); border: 1px solid rgba(255,255,255,0.1);
    color: var(--muted); font-family: monospace;
  }
  .pill b { color: var(--cyan); }
  .pill.btn-pill { cursor: pointer; transition: 0.15s; }
  .pill.btn-pill:hover { border-color: var(--mars); }

  .grid {
    display: grid; grid-template-columns: 1.45fr 1fr; gap: 12px;
    max-width: 1320px; margin: 0 auto;
  }
  @media (max-width: 920px) { .grid { grid-template-columns: 1fr; } }

  .card {
    background: var(--panel); border: 1px solid var(--border);
    border-radius: 16px; padding: 14px; backdrop-filter: blur(12px);
  }
  .card-title {
    font-size: 0.76rem; text-transform: uppercase; letter-spacing: 1.4px;
    color: var(--muted); margin-bottom: 10px; display: flex; justify-content: space-between; align-items: center;
  }

  /* Camera Viewport */
  .cam-wrap {
    position: relative; width: 100%; aspect-ratio: 4 / 3;
    background: #030508; border-radius: 12px; overflow: hidden;
    border: 1px solid rgba(56, 189, 248, 0.22);
    display: flex; align-items: center; justify-content: center;
  }
  .cam-wrap img { width: 100%; height: 100%; object-fit: cover; display: block; }
  #aiCanvas { position: absolute; inset: 0; width: 100%; height: 100%; pointer-events: none; }
  .cam-actions { display: flex; gap: 6px; flex-wrap: wrap; }
  .btn-sm.on { background: var(--mars); color: #fff; box-shadow: 0 0 12px var(--mars-glow); }
  .btn-sm.ai-on { background: rgba(56,189,248,0.22); border: 1px solid var(--cyan); color: var(--cyan); }
  .cam-offline {
    position: absolute; inset: 0; display: flex; flex-direction: column;
    align-items: center; justify-content: center; gap: 8px;
    background: rgba(4, 6, 9, 0.88); color: var(--muted); text-align: center; padding: 16px;
  }
  .cam-offline.hidden { display: none; }
  .reticle {
    position: absolute; inset: 0; pointer-events: none;
    background:
      linear-gradient(to right, rgba(56,189,248,0.16) 1px, transparent 1px) center/42px 100% no-repeat,
      linear-gradient(to bottom, rgba(56,189,248,0.16) 1px, transparent 1px) center/100% 42px no-repeat;
  }
  .cam-hud {
    position: absolute; bottom: 10px; left: 10px; right: 10px;
    display: flex; justify-content: space-between; pointer-events: none;
    font-family: monospace; font-size: 0.76rem; color: var(--cyan);
    text-shadow: 0 1px 4px #000;
  }
  .cam-bar { display: flex; gap: 8px; margin-top: 10px; }
  input[type="text"] {
    flex: 1; min-width: 0; background: #0c121e; border: 1px solid rgba(255,255,255,0.12);
    color: var(--text); padding: 8px 10px; border-radius: 9px; font-family: monospace; font-size: 0.82rem;
  }
  button {
    cursor: pointer; border: none; border-radius: 10px; font-weight: 600;
    color: var(--text); background: rgba(255,255,255,0.08);
    padding: 9px 14px; transition: transform 0.08s, background 0.12s, box-shadow 0.12s;
    touch-action: manipulation;
  }
  button:hover { background: rgba(255,255,255,0.14); }
  button:active, button.active {
    transform: scale(0.95); background: var(--mars); box-shadow: 0 0 16px var(--mars-glow);
  }
  .btn-primary { background: var(--mars); }
  .btn-sm { padding: 4px 10px; font-size: 0.72rem; border-radius: 7px; }
  .btn-stop {
    width: 100%; margin-top: 12px; padding: 13px; font-size: 0.95rem;
    letter-spacing: 1.6px; background: rgba(239,68,68,0.18);
    border: 1px solid var(--danger); color: #fecaca;
  }
  .btn-stop:active { background: var(--danger); color: #fff; box-shadow: 0 0 20px rgba(239,68,68,0.5); }

  /* Tank Chassis Telemetry Visualizer */
  .chassis-card {
    display: flex; align-items: center; justify-content: space-between; gap: 12px;
    padding: 12px 14px; margin-bottom: 12px; border-radius: 12px;
    background: rgba(8, 12, 20, 0.75); border: 1px solid rgba(255,255,255,0.08);
  }
  .track-ind {
    display: flex; flex-direction: column; align-items: center; gap: 4px; width: 78px;
  }
  .track-box {
    width: 26px; height: 54px; border-radius: 6px;
    border: 2px solid rgba(255,255,255,0.18); background: rgba(255,255,255,0.03);
    display: flex; align-items: center; justify-content: center; font-size: 0.9rem;
    transition: 0.12s;
  }
  .track-box.fwd { border-color: var(--ok); background: rgba(34,197,94,0.2); color: var(--ok); box-shadow: 0 0 12px rgba(34,197,94,0.3); }
  .track-box.rev { border-color: var(--amber); background: rgba(245,158,11,0.2); color: var(--amber); box-shadow: 0 0 12px rgba(245,158,11,0.3); }
  .track-lbl { font-size: 0.7rem; font-family: monospace; color: var(--muted); }
  .mode-readout { text-align: center; flex: 1; }
  .mode-readout .mode-title { font-size: 0.68rem; color: var(--muted); letter-spacing: 1.5px; text-transform: uppercase; }
  .mode-readout .mode-val { font-size: 1.05rem; font-weight: 700; font-family: monospace; color: var(--cyan); margin-top: 2px; }

  /* Controls */
  .drive-zone {
    display: flex; justify-content: center; align-items: center;
  }

  .dpad {
    display: grid; grid-template-columns: repeat(3, 1fr); gap: 9px; max-width: 310px; margin: 0 auto; width: 100%;
  }
  .dpad button { height: 62px; font-size: 0.86rem; padding: 6px; letter-spacing: 0.5px; }
  .dpad .stop-cell { background: rgba(239,68,68,0.18); border: 1px solid rgba(239,68,68,0.45); color: #fca5a5; }

  .kbd-hint { font-size: 0.72rem; color: var(--muted); text-align: center; margin-top: 8px; }
</style>
</head>
<body>

<header>
  <div class="brand">
    <div id="wsDot" class="dot"></div>
    <div>
      <div class="sub">Mars Surface Operations</div>
      <h1>ARES-1 Rover Control</h1>
    </div>
  </div>
  <div class="hud-pills">
    <div class="pill">LINK: <b id="wsState">OFFLINE</b></div>
    <div class="pill">AP: <b id="rssi">--</b></div>
    <button id="hapticBtn" class="pill btn-pill" onclick="toggleHaptics()">HAPTICS: <b id="hapticState">ON</b></button>
  </div>
</header>

<div class="grid">
  <!-- Live Camera Panel -->
  <section class="card">
    <div class="card-title">
      <span>Live Optical Feed (ESP32-CAM)</span>
      <div class="cam-actions">
        <button id="flashBtn" class="btn-sm" onclick="toggleFlash()">FLASH: OFF</button>
        <button id="aiBtn" class="btn-sm" onclick="toggleAI()">AI DETECT: OFF</button>
        <button class="btn-sm" onclick="toggleFull()">Fullscreen</button>
      </div>
    </div>
    <div class="cam-wrap" id="camWrap">
      <img id="camImg" alt="ESP32-CAM Live Feed" />
      <canvas id="aiCanvas"></canvas>
      <div class="reticle"></div>
      <div class="cam-hud">
        <span id="hudL">L-TRK: IDLE</span>
        <span id="hudR">R-TRK: IDLE</span>
      </div>
      <div id="camOffline" class="cam-offline">
        <strong>Waiting for ESP32-CAM Stream</strong>
        <span style="font-size:0.8rem">Verify both ESP32s are on the same Wi-Fi, or paste the CAM IP below.</span>
      </div>
    </div>
    <div class="cam-bar">
      <input id="camUrl" type="text" placeholder="http://rovercam.local:81/stream" />
      <button class="btn-primary" onclick="applyCamUrl()">Connect</button>
    </div>
  </section>

  <!-- 4-Wire Tank Drive Controls -->
  <section class="card">
    <div class="card-title">
      <span>4-Wire Tank Drive</span>
      <span>Touch / WASD</span>
    </div>

    <div class="chassis-card">
      <div class="track-ind">
        <div id="boxL" class="track-box">●</div>
        <div class="track-lbl">LEFT: <span id="lblL">STOP</span></div>
      </div>
      <div class="mode-readout">
        <div class="mode-title">Drive Vector</div>
        <div id="modeVal" class="mode-val">HALTED</div>
      </div>
      <div class="track-ind">
        <div id="boxR" class="track-box">●</div>
        <div class="track-lbl">RIGHT: <span id="lblR">STOP</span></div>
      </div>
    </div>

    <div class="drive-zone">
      <div class="dpad">
        <button data-dir="0,1" onpointerdown="holdDir(0,1)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">↖ ARC L</button>
        <button data-dir="1,1" onpointerdown="holdDir(1,1)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">▲ FWD</button>
        <button data-dir="1,0" onpointerdown="holdDir(1,0)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">↗ ARC R</button>

        <button data-dir="-1,1" onpointerdown="holdDir(-1,1)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">⟲ SPIN L</button>
        <button class="stop-cell" onclick="eStop()">■ STOP</button>
        <button data-dir="1,-1" onpointerdown="holdDir(1,-1)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">SPIN R ⟳</button>

        <button data-dir="0,-1" onpointerdown="holdDir(0,-1)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">↙ REV L</button>
        <button data-dir="-1,-1" onpointerdown="holdDir(-1,-1)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">▼ REV</button>
        <button data-dir="-1,0" onpointerdown="holdDir(-1,0)" onpointerup="releaseDir()" onpointerleave="releaseDir()" onpointercancel="releaseDir()">↘ REV R</button>
      </div>
    </div>

    <button class="btn-stop" onclick="eStop()">EMERGENCY STOP (SPACE)</button>
    <div class="kbd-hint">W/S: Forward/Back • A/D: Tank Spin • Q/E: Arc Turn • Space: Stop</div>
  </section>
</div>

<script>
  const DEFAULT_CAM = "__DEFAULT_CAM_URL__";
  let ws = null;
  let activeCmd = null;
  let lastTrackKey = "0,0";
  let heartbeatTimer = null;
  let hapticsOn = localStorage.getItem('rover_haptics') !== '0';

  function updateHapticPill() {
    document.getElementById('hapticState').textContent = hapticsOn ? 'ON' : 'OFF';
    document.getElementById('hapticState').style.color = hapticsOn ? 'var(--ok)' : 'var(--muted)';
  }
  updateHapticPill();

  function toggleHaptics() {
    hapticsOn = !hapticsOn;
    localStorage.setItem('rover_haptics', hapticsOn ? '1' : '0');
    updateHapticPill();
    vibe(18);
  }

  function vibe(pattern) {
    if (hapticsOn && navigator.vibrate) navigator.vibrate(pattern);
  }

  // Camera setup
  const camImg = document.getElementById('camImg');
  const camOffline = document.getElementById('camOffline');
  const camInput = document.getElementById('camUrl');
  const savedCam = localStorage.getItem('rover_cam_url');
  camInput.value = (savedCam && savedCam.includes('192.168.4.')) ? savedCam : DEFAULT_CAM;

  camImg.onload = () => camOffline.classList.add('hidden');
  camImg.onerror = () => camOffline.classList.remove('hidden');

  function applyCamUrl() {
    vibe(15);
    const url = camInput.value.trim() || DEFAULT_CAM;
    localStorage.setItem('rover_cam_url', url);
    camOffline.classList.remove('hidden');
    camImg.src = url + (url.includes('?') ? '&' : '?') + 't=' + Date.now();
  }
  applyCamUrl();

  function toggleFull() {
    vibe(15);
    const wrap = document.getElementById('camWrap');
    if (!document.fullscreenElement) wrap.requestFullscreen?.();
    else document.exitFullscreen?.();
  }

  // ESP32-CAM Flash LED control (GPIO 4 on port 80)
  let flashOn = false;
  function getCamBaseUrl() {
    try {
      const u = new URL(camInput.value.trim() || DEFAULT_CAM);
      return `${u.protocol}//${u.hostname}`;
    } catch {
      return 'http://rovercam.local';
    }
  }
  async function toggleFlash() {
    vibe(16);
    const next = !flashOn;
    const btn = document.getElementById('flashBtn');
    try {
      const res = await fetch(`${getCamBaseUrl()}/led?state=${next ? 1 : 0}`);
      const data = await res.json();
      flashOn = !!data.flash;
    } catch {
      flashOn = next;
    }
    btn.textContent = flashOn ? 'FLASH: ON' : 'FLASH: OFF';
    btn.classList.toggle('on', flashOn);
  }

  // In-browser AI Object Detection (MediaPipe EfficientDet-Lite0 int8 ~4.4MB via WASM)
  let aiEnabled = false;
  let aiDetector = null;
  let aiBusy = false;
  const aiCanvas = document.getElementById('aiCanvas');
  const aiCtx = aiCanvas.getContext('2d');
  const offCanvas = document.createElement('canvas');
  offCanvas.width = 320;
  offCanvas.height = 240;
  const offCtx = offCanvas.getContext('2d');

  async function toggleAI() {
    vibe(16);
    const btn = document.getElementById('aiBtn');
    if (aiEnabled) {
      aiEnabled = false;
      btn.textContent = 'AI DETECT: OFF';
      btn.classList.remove('ai-on');
      aiCtx.clearRect(0, 0, aiCanvas.width, aiCanvas.height);
      return;
    }

    if (!aiDetector) {
      btn.textContent = 'AI: LOADING...';
      try {
        const mp = await import('https://cdn.jsdelivr.net/npm/@mediapipe/tasks-vision@0.10.14/vision_bundle.mjs');
        const vision = await mp.FilesetResolver.forVisionTasks('https://cdn.jsdelivr.net/npm/@mediapipe/tasks-vision@0.10.14/wasm');
        const modelUrl = 'https://storage.googleapis.com/mediapipe-models/object_detector/efficientdet_lite0/int8/1/efficientdet_lite0.tflite';
        aiDetector = await mp.ObjectDetector.createFromOptions(vision, {
          baseOptions: { modelAssetPath: modelUrl, delegate: 'CPU' },
          scoreThreshold: 0.30, maxResults: 10, runningMode: 'IMAGE'
        });
      } catch (err) {
        console.error('AI load error:', err);
        btn.textContent = 'AI: LOAD ERR';
        setTimeout(() => { btn.textContent = 'AI DETECT: OFF'; }, 2500);
        return;
      }
    }

    aiEnabled = true;
    btn.textContent = 'AI DETECT: ON';
    btn.classList.add('ai-on');
    runAIDetectLoop();
  }

  async function runAIDetectLoop() {
    if (!aiEnabled) return;
    const btn = document.getElementById('aiBtn');
    if (!camImg.complete || camImg.naturalWidth === 0) {
      btn.textContent = 'AI: NO CAM';
      setTimeout(runAIDetectLoop, 250);
      return;
    }

    if (!aiBusy) {
      aiBusy = true;
      try {
        const t0 = performance.now();
        const resp = await fetch(`${getCamBaseUrl()}/capture`, { mode: 'cors', cache: 'no-store' });
        const blob = await resp.blob();
        const bmp = await createImageBitmap(blob);
        offCtx.drawImage(bmp, 0, 0, 320, 240);
        bmp.close();

        const res = aiDetector.detect(offCanvas);
        const dt = Math.round(performance.now() - t0);

        const w = camImg.clientWidth;
        const h = camImg.clientHeight;
        if (aiCanvas.width !== w || aiCanvas.height !== h) {
          aiCanvas.width = w;
          aiCanvas.height = h;
        }
        aiCtx.clearRect(0, 0, w, h);
        const sx = w / 320;
        const sy = h / 240;
        aiCtx.font = '600 12px monospace';

        const dets = res.detections || [];
        for (const d of dets) {
          const b = d.boundingBox;
          const rx = b.originX * sx, ry = b.originY * sy;
          const rw = b.width * sx, rh = b.height * sy;
          aiCtx.strokeStyle = '#38bdf8';
          aiCtx.lineWidth = 2;
          aiCtx.strokeRect(rx, ry, rw, rh);

          const cat = d.categories && d.categories[0];
          const label = cat ? `${cat.categoryName.toUpperCase()} ${Math.round(cat.score * 100)}%` : 'OBJECT';
          const tw = aiCtx.measureText(label).width + 10;
          aiCtx.fillStyle = 'rgba(232, 93, 42, 0.9)';
          aiCtx.fillRect(rx, Math.max(0, ry - 20), tw, 20);
          aiCtx.fillStyle = '#ffffff';
          aiCtx.fillText(label, rx + 5, Math.max(14, ry - 6));
        }
        btn.textContent = `AI: ${dets.length} (${dt}ms)`;
      } catch (err) {
        console.error('AI detect error:', err);
        btn.textContent = 'AI: CORS/ERR';
      }
      aiBusy = false;
    }
    if (aiEnabled) setTimeout(runAIDetectLoop, 40);
  }

  // WebSocket setup with 1.5s telemetry link watchdog
  let lastTelemetryAt = 0;
  let reconnectTimer = null;

  function setLinkState(isOnline, label) {
    document.getElementById('wsDot').classList.toggle('online', isOnline);
    document.getElementById('wsState').textContent = label;
  }

  function connectWS() {
    clearTimeout(reconnectTimer);
    const host = location.hostname || 'marsrover.local';
    setLinkState(false, 'CONNECTING');
    ws = new WebSocket(`ws://${host}:81/`);
    ws.onopen = () => {
      lastTelemetryAt = Date.now();
      setLinkState(true, 'ONLINE');
      if (!camOffline.classList.contains('hidden')) applyCamUrl();
      vibe([15, 25, 15]);
    };
    ws.onerror = () => {
      setLinkState(false, 'OFFLINE');
    };
    ws.onclose = () => {
      setLinkState(false, 'OFFLINE');
      clearTimeout(reconnectTimer);
      reconnectTimer = setTimeout(connectWS, 1500);
    };
    ws.onmessage = (e) => {
      if (e.data.startsWith('T:')) {
        lastTelemetryAt = Date.now();
        setLinkState(true, 'ONLINE');
        const [l, r, clients] = e.data.slice(2).split(',');
        updateTrackViz(parseInt(l), parseInt(r));
        document.getElementById('rssi').textContent = clients + ' dev';
      }
    };
  }
  connectWS();

  setInterval(() => {
    if (ws && ws.readyState === WebSocket.OPEN && (Date.now() - lastTelemetryAt > 1500)) {
      setLinkState(false, 'OFFLINE');
      try { ws.close(); } catch {}
    }
  }, 500);

  function sendWS(msg) {
    if (ws && ws.readyState === WebSocket.OPEN) ws.send(msg);
  }

  const MODE_NAMES = {
    '1,1': 'FORWARD', '-1,-1': 'REVERSE',
    '-1,1': 'SPIN LEFT', '1,-1': 'SPIN RIGHT',
    '0,1': 'ARC LEFT', '1,0': 'ARC RIGHT',
    '0,-1': 'REV LEFT', '-1,0': 'REV RIGHT',
    '0,0': 'HALTED'
  };

  function updateTrackViz(l, r) {
    const setBox = (boxId, lblId, hudId, val, prefix) => {
      const box = document.getElementById(boxId);
      const lbl = document.getElementById(lblId);
      const hud = document.getElementById(hudId);
      box.className = 'track-box' + (val > 0 ? ' fwd' : val < 0 ? ' rev' : '');
      box.textContent = val > 0 ? '▲' : val < 0 ? '▼' : '●';
      const txt = val > 0 ? 'FWD' : val < 0 ? 'REV' : 'STOP';
      lbl.textContent = txt;
      hud.textContent = `${prefix}: ${txt}`;
    };
    setBox('boxL', 'lblL', 'hudL', l, 'L-TRK');
    setBox('boxR', 'lblR', 'hudR', r, 'R-TRK');
    document.getElementById('modeVal').textContent = MODE_NAMES[`${l},${r}`] || 'CUSTOM';
  }

  function sendDrive(l, r) {
    const key = `${l},${r}`;
    if (key !== lastTrackKey) {
      lastTrackKey = key;
      vibe(l === 0 && r === 0 ? 10 : 16);
    }
    activeCmd = `D:${l},${r}`;
    sendWS(activeCmd);
    updateTrackViz(l, r);
  }

  function eStop() {
    clearInterval(heartbeatTimer);
    activeCmd = null;
    lastTrackKey = '0,0';
    vibe([30, 35, 30]);
    sendWS('X');
    updateTrackViz(0, 0);
  }

  function holdDir(l, r) {
    sendDrive(l, r);
    clearInterval(heartbeatTimer);
    heartbeatTimer = setInterval(() => { if (activeCmd) sendWS(activeCmd); }, 200);
  }

  function releaseDir() {
    clearInterval(heartbeatTimer);
    if (activeCmd !== null) {
      activeCmd = null;
      lastTrackKey = '0,0';
      sendWS('D:0,0');
      updateTrackViz(0, 0);
    }
  }

  // Keyboard controls (WASD + Arrows + Space)
  const keys = new Set();
  function evalKeys() {
    let t = 0, turn = 0;
    if (keys.has('KeyW') || keys.has('ArrowUp')) t += 1;
    if (keys.has('KeyS') || keys.has('ArrowDown')) t -= 1;
    if (keys.has('KeyD') || keys.has('ArrowRight')) turn += 1;
    if (keys.has('KeyA') || keys.has('ArrowLeft')) turn -= 1;
    if (keys.has('KeyQ')) { holdDir(0, 1); return; }
    if (keys.has('KeyE')) { holdDir(1, 0); return; }

    if (t === 0 && turn === 0) { releaseDir(); return; }
    const l = Math.max(-1, Math.min(1, t + turn));
    const r = Math.max(-1, Math.min(1, t - turn));
    holdDir(l, r);
  }
  window.addEventListener('keydown', (e) => {
    if (document.activeElement === camInput) return;
    if (e.code === 'Space') { e.preventDefault(); keys.clear(); eStop(); return; }
    if (['KeyW','KeyA','KeyS','KeyD','KeyQ','KeyE','ArrowUp','ArrowDown','ArrowLeft','ArrowRight'].includes(e.code)) {
      e.preventDefault();
      if (!keys.has(e.code)) { keys.add(e.code); evalKeys(); }
    }
  });
  window.addEventListener('keyup', (e) => {
    if (keys.delete(e.code)) evalKeys();
  });

  // The dead-man switch is the heartbeat below, and it only helps while this page is running.
  // If the tab loses focus, the phone locks, or the page is hidden, keyup never fires, so the
  // held key stays in the set and the 200 ms heartbeat keeps feeding the firmware's 600 ms
  // watchdog: the rover keeps driving with nobody watching. Drop everything on the way out.
  function panicStop() {
    keys.clear();
    eStop();
  }
  window.addEventListener('blur', panicStop);
  window.addEventListener('pagehide', panicStop);
  document.addEventListener('visibilitychange', () => {
    if (document.visibilityState !== 'visible') panicStop();
  });
</script>
</body>
</html>
)rawliteral";
