/**
 * Веб-интерфейс CO2 Monitor
 * Две вкладки: мониторинг CO2 и настройки
 */

#ifndef WEBPAGE_H
#define WEBPAGE_H

const char WEBPAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0,maximum-scale=1.0,user-scalable=no">
<title>CO2 Monitor</title>
<style>
  :root {
    --bg: #0f1923;
    --card: #1a2a3a;
    --card2: #1e3142;
    --border: #2a3f54;
    --accent: #00bcd4;
    --text: #e0e8f0;
    --text2: #8a9bb0;
    --green: #4caf50;
    --yellow: #ff9800;
    --orange: #ff5722;
    --red: #f44336;
    --font: 'Segoe UI', system-ui, -apple-system, sans-serif;
  }
  * { margin: 0; padding: 0; box-sizing: border-box; }
  body {
    background: var(--bg);
    color: var(--text);
    font-family: var(--font);
    min-height: 100vh;
    padding-bottom: 80px;
  }

  /* Header */
  .header {
    background: linear-gradient(135deg, #0d2137 0%, #1a3a5c 100%);
    padding: 16px 20px;
    text-align: center;
    border-bottom: 1px solid var(--border);
    position: sticky;
    top: 0;
    z-index: 100;
  }
  .header h1 {
    font-size: 20px;
    font-weight: 600;
    letter-spacing: 0.5px;
  }
  .header .subtitle {
    font-size: 12px;
    color: var(--text2);
    margin-top: 4px;
  }

  /* Tabs */
  .tabs {
    display: flex;
    background: var(--card);
    border-bottom: 1px solid var(--border);
    position: sticky;
    top: 62px;
    z-index: 99;
  }
  .tab-btn {
    flex: 1;
    padding: 12px 8px;
    background: none;
    border: none;
    color: var(--text2);
    font-size: 14px;
    font-weight: 500;
    cursor: pointer;
    transition: all 0.3s;
    position: relative;
  }
  .tab-btn.active {
    color: var(--accent);
  }
  .tab-btn.active::after {
    content: '';
    position: absolute;
    bottom: 0;
    left: 20%;
    width: 60%;
    height: 2px;
    background: var(--accent);
    border-radius: 1px;
  }
  .tab-btn:hover { color: var(--text); }

  /* Tab Content */
  .tab-content { display: none; padding: 16px; max-width: 600px; margin: 0 auto; }
  .tab-content.active { display: block; }

  /* Cards */
  .card {
    background: var(--card);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 20px;
    margin-bottom: 16px;
  }
  .card-title {
    font-size: 13px;
    color: var(--text2);
    text-transform: uppercase;
    letter-spacing: 1px;
    margin-bottom: 12px;
    font-weight: 600;
  }
  .card-row {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 8px 0;
    border-bottom: 1px solid rgba(255,255,255,0.05);
  }
  .card-row:last-child { border-bottom: none; }
  .card-label { color: var(--text2); font-size: 14px; }
  .card-value { font-size: 14px; font-weight: 500; }

  /* CO2 Gauge */
  .gauge-container {
    text-align: center;
    padding: 30px 20px 20px;
  }
  .gauge-value {
    font-size: 72px;
    font-weight: 700;
    line-height: 1;
    transition: color 0.5s;
    letter-spacing: -1px;
  }
  .gauge-unit {
    font-size: 18px;
    color: var(--text2);
    margin-top: 8px;
  }
  .gauge-label {
    font-size: 13px;
    margin-top: 12px;
    padding: 4px 16px;
    border-radius: 12px;
    display: inline-block;
    font-weight: 500;
  }
  .gauge-bar {
    width: 100%;
    max-width: 300px;
    height: 6px;
    background: var(--card2);
    border-radius: 3px;
    margin: 20px auto 0;
    overflow: hidden;
  }
  .gauge-bar-fill {
    height: 100%;
    border-radius: 3px;
    transition: width 0.5s, background 0.5s;
  }

  /* Status indicators */
  .status-ok { color: var(--green); }
  .status-warn { color: var(--yellow); }
  .status-bad { color: var(--orange); }
  .status-danger { color: var(--red); }

  .bg-ok { background: rgba(76,175,80,0.15); color: var(--green); }
  .bg-warn { background: rgba(255,152,0,0.15); color: var(--yellow); }
  .bg-bad { background: rgba(255,87,34,0.15); color: var(--orange); }
  .bg-danger { background: rgba(244,67,54,0.15); color: var(--red); }

  /* Mini info row */
  .info-row {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 12px;
  }
  .info-item {
    background: var(--card2);
    border-radius: 8px;
    padding: 12px;
    text-align: center;
  }
  .info-item .num {
    font-size: 24px;
    font-weight: 600;
    display: block;
  }
  .info-item .lbl {
    font-size: 11px;
    color: var(--text2);
    margin-top: 4px;
  }

  /* Form */
  .form-group { margin-bottom: 14px; }
  .form-group label {
    display: block;
    font-size: 13px;
    color: var(--text2);
    margin-bottom: 6px;
    font-weight: 500;
  }
  .form-group input, .form-group select {
    width: 100%;
    padding: 10px 12px;
    background: var(--card2);
    border: 1px solid var(--border);
    border-radius: 8px;
    color: var(--text);
    font-size: 14px;
    font-family: var(--font);
    transition: border 0.3s;
    outline: none;
  }
  .form-group input:focus, .form-group select:focus {
    border-color: var(--accent);
  }
  .form-group input::placeholder {
    color: #4a5a6a;
  }
  .form-group select option {
    background: var(--card);
  }
  .radio-group {
    display: flex;
    gap: 8px;
    margin-top: 4px;
  }
  .radio-group label {
    flex: 1;
    padding: 8px 12px;
    background: var(--card2);
    border: 1px solid var(--border);
    border-radius: 8px;
    text-align: center;
    cursor: pointer;
    transition: all 0.3s;
    font-size: 13px;
    color: var(--text);
    margin-bottom: 0;
  }
  .radio-group input { display: none; }
  .radio-group input:checked + label {
    border-color: var(--accent);
    background: rgba(0,188,212,0.1);
    color: var(--accent);
  }
  .static-fields { display: none; margin-top: 10px; }
  .static-fields.show { display: block; }

  /* Buttons */
  .btn {
    display: inline-block;
    padding: 10px 24px;
    background: var(--accent);
    color: #000;
    border: none;
    border-radius: 8px;
    font-size: 14px;
    font-weight: 600;
    cursor: pointer;
    transition: all 0.3s;
    font-family: var(--font);
    text-align: center;
    width: 100%;
  }
  .btn:hover { opacity: 0.9; transform: translateY(-1px); }
  .btn:active { transform: translateY(0); }

  .btn-secondary {
    background: var(--card2);
    color: var(--text);
    border: 1px solid var(--border);
  }
  .btn-secondary:hover { border-color: var(--accent); color: var(--accent); }

  .btn-danger {
    background: var(--red);
    color: #fff;
  }

  .btn-warning {
    background: var(--orange);
    color: #fff;
  }

  .btn-success {
    background: var(--green);
    color: #fff;
  }

  .btn-sm {
    padding: 6px 16px;
    font-size: 12px;
    width: auto;
  }

  .btn-row {
    display: flex;
    gap: 8px;
    margin-top: 8px;
  }
  .btn-row .btn { flex: 1; }

  /* Messages */
  .msg {
    padding: 10px 14px;
    border-radius: 8px;
    margin-top: 10px;
    font-size: 13px;
    display: none;
    animation: fadeIn 0.3s;
  }
  .msg.show { display: block; }
  .msg-ok { background: rgba(76,175,80,0.15); color: var(--green); border: 1px solid rgba(76,175,80,0.3); }
  .msg-error { background: rgba(244,67,54,0.15); color: var(--red); border: 1px solid rgba(244,67,54,0.3); }
  .msg-info { background: rgba(0,188,212,0.15); color: var(--accent); border: 1px solid rgba(0,188,212,0.3); }

  /* WiFi scan */
  .scan-result {
    max-height: 200px;
    overflow-y: auto;
    margin-top: 8px;
    background: var(--card2);
    border-radius: 8px;
    border: 1px solid var(--border);
  }
  .scan-result table { width: 100%; border-collapse: collapse; }
  .scan-result th, .scan-result td {
    padding: 6px 10px;
    font-size: 12px;
    text-align: left;
    border-bottom: 1px solid rgba(255,255,255,0.05);
  }
  .scan-result th {
    color: var(--text2);
    font-weight: 500;
    position: sticky;
    top: 0;
    background: var(--card2);
  }
  .scan-result tr { cursor: pointer; transition: background 0.2s; }
  .scan-result tr:hover { background: rgba(0,188,212,0.1); }

  /* Spinner */
  .spinner {
    display: inline-block;
    width: 16px;
    height: 16px;
    border: 2px solid var(--text2);
    border-top-color: var(--accent);
    border-radius: 50%;
    animation: spin 0.8s linear infinite;
  }
  @keyframes spin { to { transform: rotate(360deg); } }
  @keyframes fadeIn { from { opacity: 0; transform: translateY(-5px); } to { opacity: 1; transform: translateY(0); } }
  @keyframes pulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.5; }
  }
  .pulse { animation: pulse 1.5s ease-in-out infinite; }

  /* Responsive */
  @media (max-width: 480px) {
    .gauge-value { font-size: 56px; }
    .info-row { grid-template-columns: 1fr 1fr; }
    .header h1 { font-size: 17px; }
    .card { padding: 14px; }
    .tab-content { padding: 12px; }
  }

  /* Scrollbar */
  ::-webkit-scrollbar { width: 4px; }
  ::-webkit-scrollbar-track { background: var(--bg); }
  ::-webkit-scrollbar-thumb { background: var(--border); border-radius: 2px; }
</style>
</head>
<body>

<!-- Header -->
<div class="header">
  <h1>CO2 Monitor</h1>
  <div class="subtitle" id="headerSubtitle">Подключение...</div>
</div>

<!-- Tabs -->
<div class="tabs">
  <button class="tab-btn active" onclick="switchTab('monitor')" id="tabMonitor">Монитор</button>
  <button class="tab-btn" onclick="switchTab('settings')" id="tabSettings">Настройки</button>
</div>

<!-- ==================== TAB 1: MONITOR ==================== -->
<div class="tab-content active" id="tabMonitorContent">
  <div class="card">
    <div class="gauge-container">
      <div class="gauge-value" id="co2Value">---</div>
      <div class="gauge-unit">ppm CO2</div>
      <div class="gauge-label" id="co2Label">Ожидание данных...</div>
      <div class="gauge-bar">
        <div class="gauge-bar-fill" id="co2Bar" style="width:0%"></div>
      </div>
    </div>
    <div class="card-row">
      <span class="card-label">Температура</span>
      <span class="card-value" id="tempValue">---</span>
    </div>
  </div>

  <!-- Chart / Trend -->
  <div class="card">
    <div class="card-title">Тренд CO2</div>
    <div style="position:relative">
      <canvas id="trendChart" width="560" height="160" style="width:100%;height:160px;display:block"></canvas>
    </div>
  </div>

  <div class="card">
    <div class="card-title">Статус подключения</div>
    <div class="card-row">
      <span class="card-label">WiFi</span>
      <span class="card-value" id="wifiStatus">--</span>
    </div>
    <div class="card-row">
      <span class="card-label">Blynk</span>
      <span class="card-value" id="blynkStatus">--</span>
    </div>
    <div class="card-row">
      <span class="card-label">Датчик</span>
      <span class="card-value" id="sensorStatus">--</span>
    </div>
    <div class="card-row">
      <span class="card-label">Температура</span>
      <span class="card-value" id="tempStatus">---</span>
    </div>
    <div class="card-row">
      <span class="card-label">Прогрев</span>
      <span class="card-value" id="monitorPreheatStatus">--</span>
    </div>
    <div class="card-row">
      <span class="card-label">IP адрес</span>
      <span class="card-value" id="ipStatus">--</span>
    </div>
    <div class="card-row">
      <span class="card-label">Время</span>
      <span class="card-value" id="timeStatus">--:--:--</span>
    </div>
  </div>
</div>

<!-- ==================== TAB 2: SETTINGS ==================== -->
<div class="tab-content" id="tabSettingsContent">

  <!-- WiFi -->
  <div class="card">
    <div class="card-title">Подключение к WiFi</div>

    <div class="form-group">
      <label>Сеть (SSID)</label>
      <div style="display:flex;gap:8px">
        <input type="text" id="ssid" placeholder="Имя WiFi сети" style="flex:1">
        <button class="btn btn-sm btn-secondary" onclick="scanWiFi()" id="scanBtn" style="width:auto;white-space:nowrap">Сканировать</button>
      </div>
    </div>

    <div class="form-group">
      <label>Пароль</label>
      <input type="password" id="password" placeholder="Пароль WiFi (оставьте пустым, если без пароля)">
    </div>

    <div class="form-group">
      <label>Настройка IP</label>
      <div class="radio-group">
        <input type="radio" name="ipMode" id="dhcp" value="dhcp" checked>
        <label for="dhcp">DHCP (авто)</label>
        <input type="radio" name="ipMode" id="static" value="static">
        <label for="static">Статический</label>
      </div>
    </div>

    <div class="static-fields" id="staticFields">
      <div class="form-group">
        <label>IP адрес</label>
        <input type="text" id="ip" placeholder="192.168.1.100">
      </div>
      <div class="form-group">
        <label>Шлюз (Gateway)</label>
        <input type="text" id="gateway" placeholder="192.168.1.1">
      </div>
      <div class="form-group">
        <label>Маска (Subnet)</label>
        <input type="text" id="subnet" placeholder="255.255.255.0">
      </div>
      <div class="form-group">
        <label>DNS (опционально)</label>
        <input type="text" id="dns" placeholder="8.8.8.8">
      </div>
    </div>
  </div>

  <!-- Blynk -->
  <div class="card">
    <div class="card-title">Blynk</div>
    <div class="form-group">
      <label>Template Name</label>
      <input type="text" id="blynkTemplate" readonly style="opacity:0.6">
    </div>
    <div class="form-group">
      <label>Auth Token</label>
      <input type="text" id="blynkToken" readonly style="opacity:0.6">
    </div>
    <div style="font-size:12px;color:var(--text2)">
      Blynk-конфигурация читается из файла blynk.txt в корне LittleFS.
      CO2 отправляется на виртуальный пин V0.
    </div>
  </div>

  <!-- Sensor -->
  <div class="card">
    <div class="card-title">Датчик ACD10</div>
    <div style="font-size:13px;color:var(--text2);margin-bottom:12px">
      Протокол: <b>I2C</b> (адрес 0x2A)<br>
      SDA = GPIO21, SCL = GPIO22<br>
      После подачи питания ~2 минуты прогрева
    </div>
    <div class="card-row">
      <span class="card-label">Прогрев</span>
      <span class="card-value" id="preheatStatus">--</span>
    </div>
  </div>

  <!-- Calibration -->
  <div class="card">
    <div class="card-title">Калибровка датчика</div>
    <div style="font-size:13px;color:var(--text2);margin-bottom:12px">
      Введите известное значение CO2 (400-5000 ppm):<br>
      На свежем воздухе ~400-420 ppm<br>
      В помещении с людьми ~800-1500 ppm
    </div>
    <div class="form-group">
      <label>Значение CO2 для калибровки (ppm)</label>
      <input type="number" id="calValue" value="400" min="400" max="5000">
    </div>
    <button class="btn btn-warning" onclick="calibrate()">Выполнить калибровку</button>
    <div id="calMsg" class="msg"></div>
  </div>

  <!-- Actions -->
  <div class="card">
    <div class="card-title">Действия</div>
    <button class="btn btn-secondary" onclick="loadConfig()" style="margin-bottom:8px">Обновить настройки</button>
    <button class="btn" onclick="saveConfig()">Сохранить и перезагрузить</button>
    <div id="saveMsg" class="msg"></div>
  </div>

  <!-- Info -->
  <div class="card">
    <div class="card-title">Система</div>
    <div class="card-row">
      <span class="card-label">Прошивка</span>
      <span class="card-value" id="firmwareVer">--</span>
    </div>
    <div class="card-row">
      <span class="card-label">Свободно RAM</span>
      <span class="card-value" id="freeHeap">--</span>
    </div>
  </div>
</div>

<script>
// ===================== Состояние =====================
let currentConfig = {};
let updateInterval = null;

// ===================== Переключение вкладок =====================
function switchTab(tab) {
  document.querySelectorAll('.tab-content').forEach(el => el.classList.remove('active'));
  document.querySelectorAll('.tab-btn').forEach(el => el.classList.remove('active'));

  if (tab === 'monitor') {
    document.getElementById('tabMonitorContent').classList.add('active');
    document.getElementById('tabMonitor').classList.add('active');
    startMonitorUpdates();
  } else {
    document.getElementById('tabSettingsContent').classList.add('active');
    document.getElementById('tabSettings').classList.add('active');
    stopMonitorUpdates();
    loadConfig();
  }
}

function startMonitorUpdates() {
  if (!updateInterval) {
    updateData();
    updateInterval = setInterval(updateData, 2000);
  }
}

function stopMonitorUpdates() {
  if (updateInterval) {
    clearInterval(updateInterval);
    updateInterval = null;
  }
}

// ===================== Обновление данных монитора =====================
async function updateData() {
  try {
    // CO2 данные
    let resp = await fetch('/api/co2');
    let data = await resp.json();

    let value = data.co2;
    let el = document.getElementById('co2Value');

    if (data.valid && value >= 0) {
      el.textContent = value;
      updateGauge(value);

      // Температура
      if (data.temperature !== undefined) {
        document.getElementById('tempValue').textContent = data.temperature + ' °C';
	      let ts = document.getElementById('tempStatus');
	      if (ts) ts.textContent = data.temperature + ' °C';
      }

document.getElementById('sensorStatus').innerHTML = '<span class="status-ok">OK</span>';
    } else {
      el.textContent = '---';
      document.getElementById('co2Label').textContent = 'Нет данных';
      document.getElementById('co2Bar').style.width = '0%';
      document.getElementById('tempValue').textContent = '---';
      let ts_ = document.getElementById('tempStatus');
      if (ts_) ts_.textContent = '---';
      document.getElementById('sensorStatus').innerHTML = '<span class="status-danger">Нет связи</span>';
    }

    // Статус прогрева (все элементы preheatStatus)
    let ph = document.getElementById('monitorPreheatStatus');
    let ph2 = document.getElementById('preheatStatus');
    let html;
    if (data.preheatDone) {
      html = '<span class="status-ok">OK</span>';
    } else if (data.preheatLeft > 0) {
      html = '<span class="status-warn">' + data.preheatLeft + ' сек</span>';
    } else {
      html = '--';
    }
    if (ph) ph.innerHTML = html;
    if (ph2) ph2.innerHTML = html;

    // Добавляем точку в тренд
    if (data.valid && value >= 0) addTrendPoint(value);

  } catch(e) {
    console.error('Update error:', e);
  }

  // WiFi статус
  try {
    let wr = await fetch('/api/wifi/status');
    let wd = await wr.json();
    if (wd.connected) {
      document.getElementById('wifiStatus').innerHTML = '<span class="status-ok">' + wd.ssid + ' (' + wd.rssi + ' dBm)</span>';
      document.getElementById('ipStatus').textContent = wd.ip;
    } else if (wd.apMode) {
      document.getElementById('wifiStatus').innerHTML = '<span class="status-warn">Режим AP: ' + wd.ip + '</span>';
      document.getElementById('ipStatus').textContent = wd.ip;
    }
  } catch(e) {}

  // Blynk и заголовок
  try {
    let ci = await fetch('/api/config');
    let cid = await ci.json();
    if (cid.blynkToken && cid.blynkToken.length > 5) {
      document.getElementById('blynkStatus').innerHTML = '<span class="status-ok">Настроен</span>';
    } else {
      document.getElementById('blynkStatus').innerHTML = '<span class="status-warn">Не настроен</span>';
    }
    currentConfig = cid;
    document.getElementById('headerSubtitle').textContent = cid.wifiIP ? cid.wifiIP : '---';
  } catch(e) {}

  // Время
  try {
    let tr = await fetch('/api/time');
    let td = await tr.json();
          window._tzOffset = td.tzOffset || 0;
    if (td.epoch > 0) {
      let tzMs = (td.tzOffset || 0) * 1000;
          let d = new Date(td.epoch * 1000 + tzMs);
      let h = d.getUTCHours().toString().padStart(2, '0');
      let m = d.getUTCMinutes().toString().padStart(2, '0');
      let s = d.getUTCSeconds().toString().padStart(2, '0');
      document.getElementById('timeStatus').textContent = h + ':' + m + ':' + s;
    }
  } catch(e) {}

  // Сенсор
  let cv = document.getElementById('co2Value').textContent;
  if (cv === '---') {
    document.getElementById('sensorStatus').innerHTML = '<span class="status-danger">Нет данных</span>';
    let tsEl = document.getElementById('tempStatus');
    if (tsEl) tsEl.textContent = '---';
  }
}

// ===================== Gauge =====================
function getCO2Level(ppm) {
  if (ppm < 0) return { label: 'Ожидание...', color: '#8a9bb0', barColor: '#8a9bb0', barPct: 0 };
  if (ppm < 800) return { label: 'Отличное качество воздуха', color: '#4caf50', barColor: '#4caf50', barPct: ppm / 50 };
  if (ppm < 1200) return { label: 'Нормальное, проветрите', color: '#ff9800', barColor: '#ff9800', barPct: ppm / 40 };
  if (ppm < 2000) return { label: 'Плохое, откройте окна!', color: '#ff5722', barColor: '#ff5722', barPct: ppm / 30 };
  return { label: 'ОПАСНО! Покиньте помещение!', color: '#f44336', barColor: '#f44336', barPct: Math.min(100, ppm / 20) };
}

function updateGauge(ppm) {
  let level = getCO2Level(ppm);
  let el = document.getElementById('co2Value');
  el.style.color = level.color;
  document.getElementById('co2Label').textContent = level.label;
  document.getElementById('co2Label').className = 'gauge-label bg-' + ['ok','warn','bad','danger'][
    ppm < 800 ? 0 : ppm < 1200 ? 1 : ppm < 2000 ? 2 : 3
  ];

  let bar = document.getElementById('co2Bar');
  bar.style.width = Math.min(100, level.barPct) + '%';
  bar.style.background = level.color;
}

// ===================== Настройки =====================
async function loadConfig() {
  try {
    let resp = await fetch('/api/config');
    let cfg = await resp.json();
    currentConfig = cfg;

    // WiFi
    document.getElementById('ssid').value = cfg.ssid || '';
    document.getElementById('password').value = '';

    if (cfg.dhcp) {
      document.getElementById('dhcp').checked = true;
      document.getElementById('staticFields').classList.remove('show');
    } else {
      document.getElementById('static').checked = true;
      document.getElementById('staticFields').classList.add('show');
    }
    document.getElementById('ip').value = cfg.ip || '';
    document.getElementById('gateway').value = cfg.gateway || '';
    document.getElementById('subnet').value = cfg.subnet || '';
    document.getElementById('dns').value = cfg.dns || '';

    // Blynk
    document.getElementById('blynkTemplate').value = cfg.blynkTemplate || '';
    document.getElementById('blynkToken').value = cfg.blynkToken ? cfg.blynkToken.substring(0, 8) + '****************' : '';

    // System
    try {
      let ir = await fetch('/api/info');
      let id = await ir.json();
      document.getElementById('firmwareVer').textContent = id.firmware || '--';
      document.getElementById('freeHeap').textContent = id.freeHeap ? (id.freeHeap / 1024).toFixed(0) + ' KB' : '--';
    } catch(e) {}

  } catch(e) {
    console.error('Load config error:', e);
    showMsg('saveMsg', 'Ошибка загрузки конфигурации', 'error');
  }
}

// ===================== Сохранение =====================
async function saveConfig() {
  let ssid = document.getElementById('ssid').value.trim();
  if (!ssid) {
    showMsg('saveMsg', 'Введите имя WiFi сети', 'error');
    return;
  }

  let password = document.getElementById('password').value;
  let isDHCP = document.getElementById('dhcp').checked;

  let config = {
    ssid: ssid,
    password: password,
    dhcp: isDHCP,
    ip: isDHCP ? '' : document.getElementById('ip').value.trim(),
    gateway: isDHCP ? '' : document.getElementById('gateway').value.trim(),
    subnet: isDHCP ? '' : document.getElementById('subnet').value.trim(),
    dns: isDHCP ? '' : document.getElementById('dns').value.trim()
  };

  showMsg('saveMsg', 'Сохранение...', 'info');

  try {
    let resp = await fetch('/api/config', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(config)
    });
    let data = await resp.json();
    if (data.status === 'ok') {
      showMsg('saveMsg', 'Сохранено! Перезагрузка через 3 секунды...', 'ok');
      setTimeout(() => { window.location.reload(); }, 4000);
    } else {
      showMsg('saveMsg', 'Ошибка: ' + (data.error || 'Ошибка сохранения'), 'error');
    }
  } catch(e) {
    showMsg('saveMsg', 'Ошибка сети', 'error');
  }
}

// ===================== Калибровка =====================
async function calibrate() {
  let el = document.getElementById('calMsg');
  el.classList.remove('show', 'msg-ok', 'msg-error', 'msg-info');
  el.textContent = 'Выполняется калибровка...';
  el.className = 'msg msg-info show';

  let value = parseInt(document.getElementById('calValue').value) || 400;
  if (value < 400 || value > 5000) {
    el.className = 'msg msg-error show';
    el.textContent = 'Значение должно быть 400-5000 ppm';
    return;
  }

  let data = { value: value };

  try {
    let resp = await fetch('/api/calibrate', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(data)
    });
    let result = await resp.json();

    if (result.status === 'ok') {
      el.className = 'msg msg-ok show';
      el.textContent = result.message;
    } else {
      el.className = 'msg msg-error show';
      el.textContent = result.message || 'Ошибка';
    }
  } catch(e) {
    el.className = 'msg msg-error show';
    el.textContent = 'Ошибка сети: ' + e.message;
  }
}

// ===================== WiFi Scan =====================
async function scanWiFi() {
  let btn = document.getElementById('scanBtn');
  btn.disabled = true;
  btn.innerHTML = '<span class="spinner"></span>';

  let container = document.getElementById('scanResults');
  if (!container) {
    container = document.createElement('div');
    container.id = 'scanResults';
    container.className = 'scan-result';
    document.getElementById('ssid').parentElement.appendChild(container);
  }

  let attempts = 0;
  let scanInterval = setInterval(async () => {
    attempts++;
    try {
      let resp = await fetch('/api/wifi/scan');
      let scanData = await resp.json();

      if (scanData.status !== 'scanning') {
        clearInterval(scanInterval);
        renderScanResults(scanData.networks || []);
        btn.disabled = false;
        btn.textContent = 'Сканировать';
      }
    } catch(e) {
      clearInterval(scanInterval);
      container.innerHTML = '<div style="padding:12px;color:var(--red)">Ошибка сканирования</div>';
      btn.disabled = false;
      btn.textContent = 'Сканировать';
    }

    if (attempts > 15) {
      clearInterval(scanInterval);
      container.innerHTML = '<div style="padding:12px;color:var(--red)">Таймаут</div>';
      btn.disabled = false;
      btn.textContent = 'Сканировать';
    }
  }, 1000);
}

function renderScanResults(networks) {
  let container = document.getElementById('scanResults');
  if (!container) return;

  if (networks.length === 0) {
    container.innerHTML = '<div style="padding:12px;color:var(--text2)">Сети не найдены</div>';
    return;
  }

  networks.sort((a, b) => b.rssi - a.rssi);

  let html = '<table><thead><tr><th>Сеть</th><th>Сигнал</th></tr></thead><tbody>';
  let seen = new Set();
  for (let net of networks) {
    if (!net.ssid || net.ssid === '' || seen.has(net.ssid)) continue;
    seen.add(net.ssid);
    html += `<tr onclick="selectSSID('${net.ssid.replace(/'/g, "\\'")}')">
      <td>${net.ssid.replace(/</g,'&lt;').replace(/>/g,'&gt;')}</td>
      <td>${net.rssi} dBm</td>
    </tr>`;
  }
  html += '</tbody></table>';
  container.innerHTML = html;
}

function selectSSID(ssid) {
  document.getElementById('ssid').value = ssid;
  document.getElementById('scanResults').innerHTML = '';
}

// ===================== Radio toggle static fields =====================
document.addEventListener('DOMContentLoaded', () => {
  document.querySelectorAll('input[name="ipMode"]').forEach(el => {
    el.addEventListener('change', function() {
      document.getElementById('staticFields').classList.toggle('show', this.value === 'static');
    });
  });
});

// ===================== Message helper =====================
function showMsg(id, text, type) {
  let el = document.getElementById(id);
  if (!el) return;
  el.textContent = text;
  el.className = 'msg show msg-' + type;
  setTimeout(() => { el.classList.remove('show'); }, type === 'ok' ? 5000 : 8000);
}

// ===================== Тренд CO2 =====================
const TREND_POINTS = 120;    // 120 точек = 2 часа при добавлении раз в минуту
const TREND_INTERVAL_MS = 60000;
let trendData = [];      // массив {t: epoch_ms, v: ppm}
let lastTrendTime = 0;

function addTrendPoint(ppm) {
  let now = Date.now();
  if (now - lastTrendTime < TREND_INTERVAL_MS) return;
  lastTrendTime = now;
  trendData.push({t: now, v: ppm});
  if (trendData.length > TREND_POINTS) {
    trendData.shift();
  }
  drawTrend();
}

// Загрузка исторических данных с ESP32
async function loadTrendHistory() {
  try {
    let resp = await fetch('/api/trend');
    let data = await resp.json();
    if (data.points && data.points.length > 0) {
      trendData = data.points
        .filter(p => p.t > 0)
        .map(p => ({
        t: p.t * 1000,
        v: p.v
      }));
      // Если пришло больше чем TREND_POINTS — берём хвост
      if (trendData.length > TREND_POINTS) {
        trendData = trendData.slice(-TREND_POINTS);
      }
      // Обнуляем таймер — первое живое показание добавится сразу
      lastTrendTime = 0;
      drawTrend();
    }
  } catch(e) {
    console.error('Trend history load error:', e);
  }
}

function drawTrend() {
  let canvas = document.getElementById('trendChart');
  if (!canvas) return;

  // Размер под контейнер с учётом Retina
  let rect = canvas.parentElement.getBoundingClientRect();
  let dpr = window.devicePixelRatio || 1;
  let displayW = rect.width;
  let displayH = 160;
  canvas.width = displayW * dpr;
  canvas.height = displayH * dpr;
  canvas.style.width = displayW + 'px';
  canvas.style.height = displayH + 'px';

  let ctx = canvas.getContext('2d');
  ctx.scale(dpr, dpr);
  let w = displayW;
  let h = displayH;
  let pad = { top: 8, bottom: 20, left: 44, right: 8 };
  let plotW = w - pad.left - pad.right;
  let plotH = h - pad.top - pad.bottom;

  ctx.clearRect(0, 0, w, h);
  ctx.fillStyle = '#1a2a3a';
  ctx.fillRect(0, 0, w, h);

  if (trendData.length < 2) {
    ctx.fillStyle = '#4a5a6a';
    ctx.font = '12px sans-serif';
    ctx.textAlign = 'center';
    ctx.fillText('Ожидание данных...', w / 2, h / 2 + 4);
    return;
  }

  let n = trendData.length;
  let tzMs = (window._tzOffset || 0) * 1000;

  // Временной диапазон
  let firstT = trendData[0].t;
  let lastT = trendData[n - 1].t;
  let span = lastT - firstT;
  if (span <= 0) span = 60000 * (n - 1); // fallback

  // Масштаб CO2
  let values = trendData.map(p => p.v);
  let min = Math.min(...values);
  let max = Math.max(...values);
  let range = max - min;
  if (range < 50) { let mid = (max + min) / 2; min = mid - 50; max = mid + 50; range = 100; }
  min = Math.max(0, min - range * 0.1);
  max = max + range * 0.1;
  range = max - min;

  // Форматирование HH:MM
  let fmt = (ms) => {
    let d = new Date(ms + tzMs);
    return d.getUTCHours().toString().padStart(2, "0") + ":" +
           d.getUTCMinutes().toString().padStart(2, "0");
  };

  // X-позиция по времени
  let xPos = (ms) => pad.left + ((ms - firstT) / span) * plotW;

  // Сетка
  ctx.strokeStyle = '#1e3142';
  ctx.lineWidth = 1;
  for (let y = 0; y <= 4; y++) {
    let yy = pad.top + (y / 4) * plotH;
    ctx.beginPath();
    ctx.moveTo(pad.left, yy);
    ctx.lineTo(w - pad.right, yy);
    ctx.stroke();
    let val = Math.round(max - (y / 4) * range);
    ctx.fillStyle = '#4a5a6a';
    ctx.font = '10px sans-serif';
    ctx.textAlign = 'right';
    ctx.fillText(val, pad.left - 4, yy + 3);
  }

  // Линия тренда
  let gradient = ctx.createLinearGradient(0, pad.top, 0, h - pad.bottom);
  gradient.addColorStop(0, 'rgba(0,188,212,0.2)');
  gradient.addColorStop(1, 'rgba(0,188,212,0)');

  ctx.beginPath();
  for (let i = 0; i < n; i++) {
    let x = xPos(trendData[i].t);
    let y = pad.top + (1 - (trendData[i].v - min) / range) * plotH;
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.strokeStyle = '#00bcd4';
  ctx.lineWidth = 2;
  ctx.stroke();

  // Заливка под линией
  let lastX = xPos(lastT);
  ctx.lineTo(lastX, h - pad.bottom);
  ctx.lineTo(pad.left, h - pad.bottom);
  ctx.closePath();
  ctx.fillStyle = gradient;
  ctx.fill();

  // Текущее значение — точка на конце линии
  let lastV = trendData[n - 1].v;
  let lastY = pad.top + (1 - (lastV - min) / range) * plotH;
  let color = lastV < 800 ? '#4caf50' : lastV < 1200 ? '#ff9800' : lastV < 2000 ? '#ff5722' : '#f44336';
  ctx.beginPath();
  ctx.arc(lastX, lastY, 4, 0, Math.PI * 2);
  ctx.fillStyle = color;
  ctx.fill();

  // Ось X — реальное время точек
  ctx.fillStyle = "#4a5a6a";
  ctx.font = "10px sans-serif";
  ctx.textAlign = "center";

  // 1) Первая метка — время первой точки (слева)
  ctx.fillText(fmt(firstT), pad.left, h - 4);

  // 2) Промежуточные метки — каждые 15 мин
  if (span > 0) {
    let d0 = new Date(firstT + tzMs);
    let nq = Math.ceil(d0.getUTCMinutes() / 15) * 15;
    let nd = new Date(firstT + tzMs);
    nd.setUTCMinutes(nq);
    nd.setUTCSeconds(0);
    nd.setUTCMilliseconds(0);
    let nextLbl = nd.getTime() - tzMs;

    while (nextLbl < lastT - 60000) {
      ctx.fillText(fmt(nextLbl), xPos(nextLbl), h - 4);
      nextLbl += 15 * 60 * 1000;
    }
  }

  // 3) Последняя метка — реальное время последней точки (справа)
  ctx.textAlign = "right";
  ctx.fillText(fmt(lastT), pad.left + plotW, h - 4);
}

// ===================== Запуск =====================
document.addEventListener('DOMContentLoaded', () => {
  loadTrendHistory();       // подгружаем историю с ESP32
  startMonitorUpdates();
});
</script>
</body>
</html>
)rawliteral";

#endif // WEBPAGE_H
