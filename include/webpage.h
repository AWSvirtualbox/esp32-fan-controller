#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ESP32 Fan Controller</title>
<style>
  :root {
    --bg: #f4f6f9;
    --card: #ffffff;
    --text: #18202c;
    --muted: #5d6b82;
    --border: #e2e8f0;
    --accent: #2563eb;
    --accent-soft: #dbeafe;
    --danger: #dc2626;
    --ok: #16a34a;
  }
  [data-theme="dark"] {
    --bg: #0f172a;
    --card: #1e293b;
    --text: #f1f5f9;
    --muted: #94a3b8;
    --border: #334155;
    --accent: #3b82f6;
    --accent-soft: #1e3a5f;
    --danger: #ef4444;
    --ok: #22c55e;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: system-ui, -apple-system, sans-serif; }
  body { background: var(--bg); color: var(--text); min-height: 100vh; padding: 18px; display: flex; justify-content: center; }
  .wrap { width: 100%; max-width: 460px; display: flex; flex-direction: column; gap: 14px; }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 16px; padding: 18px; box-shadow: 0 2px 10px rgba(0,0,0,0.04); }
  .header { display: flex; justify-content: space-between; align-items: center; }
  .title { font-size: 1.15rem; font-weight: 700; }
  .sub { font-size: 0.8rem; color: var(--muted); margin-top: 2px; }
  .icon-btn { background: var(--bg); border: 1px solid var(--border); color: var(--text); border-radius: 10px; padding: 8px 12px; cursor: pointer; font-size: 0.85rem; font-weight: 600; }
  .hero { display: flex; align-items: center; justify-content: space-between; gap: 16px; }
  .fan-box { width: 88px; height: 88px; display: flex; align-items: center; justify-content: center; border-radius: 50%; background: var(--bg); border: 1px solid var(--border); flex-shrink: 0; }
  .fan-svg { width: 64px; height: 64px; fill: var(--accent); transform-origin: center; }
  @keyframes spin { from { transform: rotate(0deg); } to { transform: rotate(360deg); } }
  .readout { flex: 1; }
  .pct { font-size: 2.3rem; font-weight: 800; line-height: 1; }
  .badge { display: inline-block; margin-top: 6px; padding: 3px 9px; border-radius: 999px; font-size: 0.75rem; font-weight: 600; background: var(--accent-soft); color: var(--accent); }
  .pwr-btn { padding: 12px 18px; border: none; border-radius: 12px; font-weight: 700; font-size: 0.95rem; cursor: pointer; color: #fff; background: var(--ok); min-width: 82px; }
  .pwr-btn.off { background: var(--danger); }
  .slider-row { margin-top: 16px; }
  input[type=range] { width: 100%; accent-color: var(--accent); height: 8px; cursor: pointer; }
  .presets { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; margin-top: 12px; }
  .pill { padding: 9px 6px; border-radius: 10px; border: 1px solid var(--border); background: var(--bg); color: var(--text); font-weight: 600; font-size: 0.82rem; cursor: pointer; }
  .pill.active { background: var(--accent); color: #fff; border-color: var(--accent); }
  .sec-title { font-size: 0.82rem; font-weight: 700; color: var(--muted); text-transform: uppercase; letter-spacing: 0.04em; margin-bottom: 10px; }
  .row { display: flex; justify-content: space-between; align-items: center; padding: 8px 0; border-bottom: 1px solid var(--border); }
  .row:last-child { border-bottom: none; padding-bottom: 0; }
  .row-label { font-size: 0.92rem; font-weight: 600; }
  .row-desc { font-size: 0.76rem; color: var(--muted); }
  .switch { position: relative; width: 46px; height: 26px; flex-shrink: 0; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .track { position: absolute; inset: 0; background: var(--border); border-radius: 26px; cursor: pointer; transition: 0.2s; }
  .track:before { content: ""; position: absolute; width: 20px; height: 20px; left: 3px; top: 3px; background: #fff; border-radius: 50%; transition: 0.2s; }
  input:checked + .track { background: var(--accent); }
  input:checked + .track:before { transform: translateX(20px); }
  .stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; text-align: center; }
  .stat { background: var(--bg); border: 1px solid var(--border); border-radius: 12px; padding: 10px 6px; }
  .stat-val { font-size: 1rem; font-weight: 700; }
  .stat-lbl { font-size: 0.72rem; color: var(--muted); margin-top: 2px; }
  .footer { text-align: center; font-size: 0.75rem; color: var(--muted); }
</style>
</head>
<body>
<div class="wrap">
  <div class="card header">
    <div>
      <div class="title">ESP32 Smart Fan</div>
      <div class="sub">12V PD + LR7843 Opto-MOSFET</div>
    </div>
    <button class="icon-btn" id="themeBtn">Dark</button>
  </div>

  <div class="card">
    <div class="hero">
      <div class="fan-box">
        <svg class="fan-svg" id="fanSvg" viewBox="0 0 100 100">
          <circle cx="50" cy="50" r="11"/>
          <path d="M50 38 C42 20, 58 6, 70 16 C78 24, 66 40, 56 44 Z"/>
          <path d="M62 50 C80 42, 94 58, 84 70 C76 78, 60 66, 56 56 Z"/>
          <path d="M50 62 C58 80, 42 94, 30 84 C22 76, 34 60, 44 56 Z"/>
          <path d="M38 50 C20 58, 6 42, 16 30 C24 22, 40 34, 44 44 Z"/>
        </svg>
      </div>
      <div class="readout">
        <div class="pct"><span id="speedVal">0</span>%</div>
        <div class="badge" id="statusBadge">OFF</div>
      </div>
      <button class="pwr-btn" id="pwrBtn">ON</button>
    </div>

    <div class="slider-row">
      <input type="range" id="speedSlider" min="0" max="100" value="50">
    </div>
    <div class="presets">
      <button class="pill" data-spd="0">Stop</button>
      <button class="pill" data-spd="40">Quiet</button>
      <button class="pill" data-spd="70">Medium</button>
      <button class="pill" data-spd="100">Turbo</button>
    </div>
  </div>

  <div class="card">
    <div class="sec-title">Smart Controls</div>
    <div class="row">
      <div>
        <div class="row-label">Kickstart Boost</div>
        <div class="row-desc">350ms 100% pulse to prevent low-speed stall</div>
      </div>
      <label class="switch"><input type="checkbox" id="kickToggle" checked><span class="track"></span></label>
    </div>
    <div class="row">
      <div>
        <div class="row-label">Natural Breeze Mode</div>
        <div class="row-desc">Smoothly oscillates fan speed around target</div>
      </div>
      <label class="switch"><input type="checkbox" id="breezeToggle"><span class="track"></span></label>
    </div>
  </div>

  <div class="card">
    <div class="sec-title">PWM Frequency (Tune Out Motor Buzz)</div>
    <div class="presets" id="freqGroup">
      <button class="pill" data-freq="100">100 Hz</button>
      <button class="pill" data-freq="200">200 Hz</button>
      <button class="pill" data-freq="500">500 Hz</button>
      <button class="pill" data-freq="1000">1 kHz</button>
    </div>
  </div>

  <div class="card">
    <div class="sec-title">Auto-Off Timer <span id="timerText" style="color:var(--accent)"></span></div>
    <div class="presets" id="timerGroup">
      <button class="pill" data-min="0">Off</button>
      <button class="pill" data-min="5">5 min</button>
      <button class="pill" data-min="15">15 min</button>
      <button class="pill" data-min="30">30 min</button>
    </div>
  </div>

  <div class="card stats">
    <div class="stat">
      <div class="stat-val" id="estVolts">0.0 V</div>
      <div class="stat-lbl">Avg Voltage</div>
    </div>
    <div class="stat">
      <div class="stat-val" id="freqVal">200 Hz</div>
      <div class="stat-lbl">PWM Freq</div>
    </div>
    <div class="stat">
      <div class="stat-val" id="uptimeVal">0m 0s</div>
      <div class="stat-lbl">Uptime</div>
    </div>
  </div>

  <div class="footer" id="connNote">Connected locally to ESP32</div>
</div>

<script>
const $ = id => document.getElementById(id);
let dragging = false;
let state = { power: false, speed: 50, actualSpeed: 0, freq: 200, kickstart: true, breeze: false, timerRemSec: 0 };

const savedTheme = localStorage.getItem('theme') || 'light';
document.documentElement.setAttribute('data-theme', savedTheme);
$('themeBtn').textContent = savedTheme === 'dark' ? 'Light' : 'Dark';

$('themeBtn').onclick = () => {
  const next = document.documentElement.getAttribute('data-theme') === 'dark' ? 'light' : 'dark';
  document.documentElement.setAttribute('data-theme', next);
  localStorage.setItem('theme', next);
  $('themeBtn').textContent = next === 'dark' ? 'Light' : 'Dark';
};

async function sendUpdate(params) {
  const qs = new URLSearchParams(params).toString();
  try {
    const res = await fetch('/api/set?' + qs);
    const data = await res.json();
    render(data);
    $('connNote').textContent = 'Connected locally to ESP32';
  } catch (e) {
    $('connNote').textContent = 'Reconnecting to ESP32...';
  }
}

async function poll() {
  if (dragging) return;
  try {
    const res = await fetch('/api/status');
    render(await res.json());
    $('connNote').textContent = 'Connected locally to ESP32';
  } catch (e) {
    $('connNote').textContent = 'Disconnected — check ESP32 Wi-Fi';
  }
}

function render(d) {
  state = d;
  const shownSpeed = d.power ? d.actualSpeed : 0;
  $('speedVal').textContent = shownSpeed;
  if (!dragging) $('speedSlider').value = d.speed;

  const btn = $('pwrBtn');
  btn.textContent = d.power ? 'OFF' : 'ON';
  btn.className = 'pwr-btn' + (d.power ? ' off' : '');

  let badge = 'OFF';
  if (d.power) {
    if (d.kickstartActive) badge = 'KICKSTART';
    else if (d.breeze) badge = 'BREEZE';
    else badge = shownSpeed === 0 ? 'IDLE' : 'RUNNING';
  }
  $('statusBadge').textContent = badge;

  const svg = $('fanSvg');
  if (d.power && shownSpeed > 0) {
    const dur = Math.max(0.18, 1.4 - (shownSpeed / 100) * 1.2);
    svg.style.animation = `spin ${dur.toFixed(2)}s linear infinite`;
  } else {
    svg.style.animation = 'none';
  }

  $('kickToggle').checked = d.kickstart;
  $('breezeToggle').checked = d.breeze;
  $('estVolts').textContent = d.estVolts.toFixed(1) + ' V';
  $('freqVal').textContent = d.freq + ' Hz';

  const m = Math.floor(d.uptimeSec / 60), s = d.uptimeSec % 60;
  $('uptimeVal').textContent = `${m}m ${s}s`;

  if (d.timerRemSec > 0) {
    const tm = Math.floor(d.timerRemSec / 60), ts = d.timerRemSec % 60;
    $('timerText').textContent = `• ${tm}:${String(ts).padStart(2,'0')} left`;
  } else {
    $('timerText').textContent = '';
  }

  document.querySelectorAll('#freqGroup .pill').forEach(b => {
    b.classList.toggle('active', Number(b.dataset.freq) === d.freq);
  });
}

$('pwrBtn').onclick = () => sendUpdate({ power: state.power ? 0 : 1 });

let slideTimer;
$('speedSlider').oninput = e => {
  dragging = true;
  const v = Number(e.target.value);
  $('speedVal').textContent = v;
  clearTimeout(slideTimer);
  slideTimer = setTimeout(() => sendUpdate({ speed: v, power: v > 0 ? 1 : 0 }), 80);
};
$('speedSlider').onchange = e => {
  dragging = false;
  const v = Number(e.target.value);
  sendUpdate({ speed: v, power: v > 0 ? 1 : 0 });
};

document.querySelectorAll('[data-spd]').forEach(b => {
  b.onclick = () => {
    const v = Number(b.dataset.spd);
    sendUpdate({ speed: v, power: v > 0 ? 1 : 0 });
  };
});

$('kickToggle').onchange = e => sendUpdate({ kickstart: e.target.checked ? 1 : 0 });
$('breezeToggle').onchange = e => sendUpdate({ breeze: e.target.checked ? 1 : 0 });

document.querySelectorAll('[data-freq]').forEach(b => {
  b.onclick = () => sendUpdate({ freq: Number(b.dataset.freq) });
});

document.querySelectorAll('[data-min]').forEach(b => {
  b.onclick = () => sendUpdate({ timer: Number(b.dataset.min) });
});

poll();
setInterval(poll, 1500);
</script>
</body>
</html>
)rawliteral";