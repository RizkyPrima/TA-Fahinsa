#include "WebPages.h"
#include "Globals.h"
#include <LittleFS.h>

static const char DEFAULT_STYLE_CSS[] PROGMEM = R"rawliteral(
:root{--bg:#0f172a;--card:#1e293b;--txt:#e2e8f0;--muted:#94a3b8;--aman:#22c55e;--waspada:#f59e0b;--bahaya:#ef4444;--accent:#38bdf8;}
*{box-sizing:border-box;}
body{background:var(--bg);color:var(--txt);font-family:system-ui,Arial,sans-serif;margin:0;padding:16px;}
h1{font-size:18px;margin:0 0 4px 0;}
.sub{color:var(--muted);font-size:12px;margin-bottom:14px;line-height:1.5;}
nav{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:16px;}
nav a{color:var(--accent);text-decoration:none;font-size:13px;padding:6px 10px;border:1px solid #334155;border-radius:6px;}
.card{background:var(--card);border-radius:10px;padding:14px;margin-bottom:12px;}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;}
.metric{font-size:22px;font-weight:bold;}
.label{font-size:11px;color:var(--muted);text-transform:uppercase;letter-spacing:.5px;}
.status{display:inline-block;padding:4px 10px;border-radius:6px;font-weight:bold;font-size:13px;}
.status.AMAN{background:var(--aman);color:#052e12;}
.status.WASPADA{background:var(--waspada);color:#3a2400;}
.status.BAHAYA{background:var(--bahaya);color:#3a0505;}
.status.GANGGUAN{background:#475569;color:#e2e8f0;}
canvas{width:100%;height:120px;background:#0b1220;border-radius:6px;}
form label{display:block;font-size:12px;color:var(--muted);margin-top:10px;}
input,select{width:100%;padding:8px;border-radius:6px;border:1px solid #334155;background:#0b1220;color:var(--txt);margin-top:4px;}
button{margin-top:14px;padding:10px 16px;border:none;border-radius:6px;background:var(--accent);color:#0f172a;font-weight:bold;cursor:pointer;}
button.secondary{background:#334155;color:var(--txt);}
button.danger{background:var(--bahaya);color:#fff;}
.row{display:flex;gap:8px;flex-wrap:wrap;}
.row>*{flex:1;min-width:120px;}
small.hint{color:var(--muted);display:block;margin-top:4px;font-size:11px;}
)rawliteral";

static const char DEFAULT_DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>EMS Fuzzy Logic Sugeno</title><link rel="stylesheet" href="/style.css"></head><body>
<h1>EMS Fuzzy Logic Sugeno</h1>
<div class="sub" id="identity">Memuat identitas...</div>
<nav>
<a href="/">Dashboard</a><a href="/kalibrasi">Kalibrasi</a><a href="/setting">Setting</a>
<a href="/uji">Uji Sistem</a><a href="/api/export.csv">Ekspor CSV</a>
</nav>
<div class="card">
  <div class="grid">
    <div><div class="label">Tegangan</div><div class="metric" id="mV">-- V</div></div>
    <div><div class="label">Arus</div><div class="metric" id="mI">-- A</div></div>
    <div><div class="label">Daya Semu</div><div class="metric" id="mS">-- VA</div></div>
    <div><div class="label">Energi Semu</div><div class="metric" id="mE">-- VAh</div></div>
  </div>
  <div style="margin-top:12px;">
    <span class="label">Status Fuzzy</span><br>
    <span id="mStatus" class="status GANGGUAN">--</span>
    <span id="mRelay" style="margin-left:10px;font-size:12px;color:var(--muted);"></span>
  </div>
  <div id="mLeak" style="margin-top:8px;font-size:12px;color:var(--bahaya);"></div>
</div>
<div class="card"><div class="label">Grafik Tegangan (V)</div><canvas id="chartV"></canvas></div>
<div class="card"><div class="label">Grafik Arus (A)</div><canvas id="chartI"></canvas></div>
<div class="card"><div class="label">Sistem</div>
  <div id="sysInfo" style="font-size:12px;color:var(--muted);"></div>
</div>
<script>
function drawChart(id, data, color) {
  const c = document.getElementById(id); const ctx = c.getContext('2d');
  c.width = c.clientWidth; c.height = 120;
  ctx.clearRect(0,0,c.width,c.height);
  if (data.length < 2) return;
  let min = Math.min(...data), max = Math.max(...data);
  if (min === max) { min -= 1; max += 1; }
  ctx.beginPath();
  data.forEach((v,i) => {
    const x = i/(data.length-1)*c.width;
    const y = c.height - ((v-min)/(max-min))*(c.height-10) - 5;
    if (i===0) ctx.moveTo(x,y); else ctx.lineTo(x,y);
  });
  ctx.strokeStyle = color; ctx.lineWidth = 2; ctx.stroke();
}
async function refreshData() {
  try {
    const r = await fetch('/api/data'); const d = await r.json();
    mV.innerText = d.v.toFixed(2) + ' V';
    mI.innerText = d.i.toFixed(3) + ' A';
    mS.innerText = d.s.toFixed(2) + ' VA';
    mE.innerText = d.e.toFixed(4) + ' VAh';
    mStatus.innerText = d.status + ' (' + d.fuzzy.toFixed(1) + ')';
    mStatus.className = 'status ' + d.status;
    mRelay.innerText = 'Relay: ' + (d.relay ? 'ON' : 'OFF') + (d.sim ? '  [MODE SIMULASI]' : '');
    mLeak.innerText = d.leak ? '[!] Terdeteksi kebocoran arus' : '';
  } catch(e) {}
}
async function refreshChart() {
  try {
    const r = await fetch('/api/history?n=60'); const d = await r.json();
    drawChart('chartV', d.v, '#38bdf8'); drawChart('chartI', d.i, '#f59e0b');
  } catch(e) {}
}
async function loadIdentity() {
  try {
    const r = await fetch('/api/config'); const d = await r.json();
    identity.innerHTML = d.author + '<br>' + d.prodi + ' &middot; ' + d.univ +
      '<br><small>Core: dual-core FreeRTOS | WDT aktif | LittleFS: ' + d.fs_used + '/' + d.fs_total + ' KB | Buffer histori: ' + d.hist_backend + '</small>';
    sysInfo.innerText = 'AP SSID: ' + d.ap_ssid + '   |   Free heap: ' + d.free_heap + ' KB   |   PSRAM: ' + (d.psram ? 'ada' : 'tidak ada');
  } catch(e) {}
}
loadIdentity(); refreshData(); refreshChart();
setInterval(refreshData, 1000); setInterval(refreshChart, 4000);
</script>
</body></html>
)rawliteral";

static const char DEFAULT_KALIBRASI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Kalibrasi - EMS Fuzzy Sugeno</title><link rel="stylesheet" href="/style.css"></head><body>
<h1>Kalibrasi Sensor</h1>
<nav><a href="/">Dashboard</a><a href="/kalibrasi">Kalibrasi</a><a href="/setting">Setting</a>
<a href="/uji">Uji Sistem</a><a href="/api/export.csv">Ekspor CSV</a></nav>
<div class="card"><div class="label">Nilai Mentah Sensor (live, acuan kalibrasi)</div>
<div id="raw" style="margin-top:6px;font-size:13px;">-- </div></div>
<div class="card"><form id="f">
<div class="row">
<div><label>CAL_V_SLOPE</label><input type="number" step="any" name="cvs" id="cvs"></div>
<div><label>CAL_V_OFFSET</label><input type="number" step="any" name="cvo" id="cvo"></div>
</div>
<div class="row">
<div><label>Sensitivitas ACS712 (mV/A)</label><input type="number" step="any" name="csens" id="csens"></div>
<div><label>CAL_I_SLOPE</label><input type="number" step="any" name="cis" id="cis"></div>
</div>
<label>CAL_I_OFFSET</label><input type="number" step="any" name="cio" id="cio">
<small class="hint">Vaktual = CAL_V_SLOPE * Vadc_rms(mV) + CAL_V_OFFSET | Iaktual = (Iadc_rms(mV)/sensitivitas)*CAL_I_SLOPE + CAL_I_OFFSET</small>
<div class="row"><button type="submit">Simpan Kalibrasi</button>
<button type="button" class="secondary" onclick="resetKal()">Reset ke Default</button></div>
</form></div>
<script>
async function loadConfig(){
  const r = await fetch('/api/config'); const d = await r.json();
  cvs.value=d.cvs; cvo.value=d.cvo; csens.value=d.csens; cis.value=d.cis; cio.value=d.cio;
}
async function refreshRaw() {
  try { const r = await fetch('/api/data'); const d = await r.json();
    raw.innerText = 'Vadc_rms: '+d.vadc.toFixed(2)+' mV | Iadc_rms: '+d.iadc.toFixed(2)+' mV | V='+d.v.toFixed(2)+'V I='+d.i.toFixed(3)+'A';
  } catch(e) {}
}
f.addEventListener('submit', async (ev) => {
  ev.preventDefault();
  await fetch('/api/kalibrasi', {method:'POST', body:new URLSearchParams(new FormData(ev.target))});
  alert('Kalibrasi disimpan ke NVS.');
});
async function resetKal(){ await fetch('/api/kalibrasi/reset', {method:'POST'}); loadConfig(); }
loadConfig(); refreshRaw(); setInterval(refreshRaw, 1000);
</script>
</body></html>
)rawliteral";

static const char DEFAULT_SETTING_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Setting - EMS Fuzzy Sugeno</title><link rel="stylesheet" href="/style.css"></head><body>
<h1>Setting</h1>
<nav><a href="/">Dashboard</a><a href="/kalibrasi">Kalibrasi</a><a href="/setting">Setting</a>
<a href="/uji">Uji Sistem</a><a href="/api/export.csv">Ekspor CSV</a></nav>
<div class="card"><form id="fp"><div class="label">Batas / Threshold Fuzzy</div>
<div id="paramFields"></div>
<div class="row"><button type="submit">Simpan Threshold</button>
<button type="button" class="secondary" onclick="resetP()">Reset ke Default</button></div>
</form></div>
<div class="card"><form id="fg"><div class="label">Pengaturan Umum</div>
<label>Relay Active-Low</label><select name="rly_lo" id="rly_lo">
<option value="1">Ya (LOW = ON)</option><option value="0">Tidak (HIGH = ON)</option></select>
<label>Interval Baca Sensor (ms)</label><input type="number" name="read_ms" id="read_ms">
<label>Interval Logging Histori (ms)</label><input type="number" name="log_ms" id="log_ms">
<button type="submit">Simpan Pengaturan</button></form></div>
<div class="card"><form id="fa"><div class="label">WiFi Access Point</div>
<label>SSID</label><input type="text" name="ap_ssid" id="ap_ssid">
<label>Password (min. 8 karakter)</label><input type="text" name="ap_pass" id="ap_pass">
<small class="hint">Perubahan AP baru berlaku setelah ESP32 di-restart.</small>
<button type="submit">Simpan &amp; Restart</button></form></div>
<div class="card"><div class="label">Penyimpanan LittleFS</div>
<div id="fsInfo" style="font-size:12px;color:var(--muted);"></div></div>
<script>
let paramNames = [];
async function loadConfig(){
  const r = await fetch('/api/config'); const d = await r.json();
  paramNames = Object.keys(d.params);
  let html = '';
  for (const n of paramNames) html += `<label>${n}</label><input type="number" step="any" name="${n}" id="p_${n}" value="${d.params[n]}">`;
  paramFields.innerHTML = html;
  rly_lo.value = d.rly_lo ? '1':'0'; read_ms.value = d.read_ms; log_ms.value = d.log_ms;
  ap_ssid.value = d.ap_ssid; ap_pass.value = d.ap_pass;
  fsInfo.innerText = 'Terpakai: ' + d.fs_used + ' KB dari ' + d.fs_total + ' KB';
}
async function submitForm(formId, url, extra) {
  document.getElementById(formId).addEventListener('submit', async (ev) => {
    ev.preventDefault();
    await fetch(url, {method:'POST', body:new URLSearchParams(new FormData(ev.target))});
    if (extra) extra(); else alert('Tersimpan.');
  });
}
submitForm('fp','/api/setting/param');
submitForm('fg','/api/setting/general');
submitForm('fa','/api/setting/ap', ()=>{ alert('AP disimpan. ESP32 akan restart...'); fetch('/api/restart',{method:'POST'}); });
async function resetP(){ await fetch('/api/setting/param/reset', {method:'POST'}); loadConfig(); }
loadConfig();
</script>
</body></html>
)rawliteral";

static const char DEFAULT_UJI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Uji Sistem - EMS Fuzzy Sugeno</title><link rel="stylesheet" href="/style.css"></head><body>
<h1>Uji Sistem / Demo Presentasi</h1>
<nav><a href="/">Dashboard</a><a href="/kalibrasi">Kalibrasi</a><a href="/setting">Setting</a>
<a href="/uji">Uji Sistem</a><a href="/api/export.csv">Ekspor CSV</a></nav>
<div class="card"><div class="label">Mode Simulasi</div>
<div class="row" style="margin-top:8px;"><button onclick="simToggle(true)">SIM ON</button>
<button class="secondary" onclick="simToggle(false)">SIM OFF</button></div></div>
<div class="card"><div class="label">Set Manual</div>
<div class="row"><div><label>Tegangan (V)</label><input type="number" id="setv" value="220"></div>
<div><label>Arus (A)</label><input type="number" id="seti" value="1.0" step="0.1"></div></div>
<div class="row"><button onclick="setV()">Terapkan V</button><button onclick="setI()">Terapkan I</button></div></div>
<div class="card"><div class="label">Ramp Otomatis Tegangan</div>
<div class="row"><div><label>Awal</label><input type="number" id="rv1" value="180"></div>
<div><label>Akhir</label><input type="number" id="rv2" value="250"></div>
<div><label>Step</label><input type="number" id="rv3" value="2"></div>
<div><label>Interval (ms)</label><input type="number" id="rv4" value="400"></div></div>
<button onclick="rampV()">Mulai Ramp Tegangan</button></div>
<div class="card"><div class="label">Ramp Otomatis Arus</div>
<div class="row"><div><label>Awal</label><input type="number" id="ri1" value="0.5"></div>
<div><label>Akhir</label><input type="number" id="ri2" value="4.0"></div>
<div><label>Step</label><input type="number" id="ri3" value="0.1"></div>
<div><label>Interval (ms)</label><input type="number" id="ri4" value="300"></div></div>
<button onclick="rampI()">Mulai Ramp Arus</button>
<button class="danger" onclick="rampStop()" style="margin-left:8px;">Stop Semua Ramp</button></div>
<div class="card"><div class="label">Status Saat Ini</div><div id="live" style="font-size:13px;"></div></div>
<script>
async function post(url, params) { await fetch(url, {method:'POST', body:new URLSearchParams(params)}); }
function simToggle(on){ post('/api/sim/toggle', {on: on?1:0}); }
function setV(){ post('/api/sim/setv', {v: document.getElementById('setv').value}); }
function setI(){ post('/api/sim/seti', {i: document.getElementById('seti').value}); }
function rampV(){ post('/api/sim/rampv', {a:rv1.value,b:rv2.value,step:rv3.value,ms:rv4.value}); }
function rampI(){ post('/api/sim/rampi', {a:ri1.value,b:ri2.value,step:ri3.value,ms:ri4.value}); }
function rampStop(){ post('/api/sim/rampstop', {}); }
async function refreshLive() {
  try { const r = await fetch('/api/data'); const d = await r.json();
    live.innerText = (d.sim ? '[SIMULASI] ':'[SENSOR] ')+'V='+d.v.toFixed(2)+'V I='+d.i.toFixed(3)+'A Fuzzy='+d.fuzzy.toFixed(1)+' '+d.status+' Relay='+(d.relay?'ON':'OFF');
  } catch(e) {}
}
refreshLive(); setInterval(refreshLive, 800);
</script>
</body></html>
)rawliteral";

static void writeDefaultFileIfMissing(const char* path, const char* content) {
  if (LittleFS.exists(path)) return;
  File f = LittleFS.open(path, "w");
  if (!f) { Serial.printf("Gagal membuat file %s\n", path); return; }
  f.print(content);
  f.close();
  Serial.printf("File default dibuat: %s\n", path);
}

void setupLittleFS() {
  if (!LittleFS.begin(true)) {
    Serial.println(F("LittleFS mount GAGAL."));
    return;
  }
  writeDefaultFileIfMissing("/style.css", DEFAULT_STYLE_CSS);
  writeDefaultFileIfMissing("/dashboard.html", DEFAULT_DASHBOARD_HTML);
  writeDefaultFileIfMissing("/kalibrasi.html", DEFAULT_KALIBRASI_HTML);
  writeDefaultFileIfMissing("/setting.html", DEFAULT_SETTING_HTML);
  writeDefaultFileIfMissing("/uji.html", DEFAULT_UJI_HTML);
  Serial.printf("LittleFS siap. Terpakai %u / %u byte.\n", LittleFS.usedBytes(), LittleFS.totalBytes());
}
