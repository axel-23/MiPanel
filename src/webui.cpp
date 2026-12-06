#include "webui.h"
#include <Arduino.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <ESP.h>
#include <esp_heap_caps.h>
#include <time.h>
#include "config.h"
#include "app_config.h"
#include "net_weather.h"
#include "net_crypto.h"
#include "wifi_manager.h"
#include "images.h"
#include "ui.h"
#include "screenshot.h"
#include "display.h"
#include "util.h"

static WebServer server(80);
static String s_uploadName;
static bool s_uploadOk = false;
static String s_uploadError;
static String s_lastUploadName;
static size_t s_lastUploadSize = 0;
static String s_lastUploadError;
static uint8_t* s_upBuf = nullptr;
static size_t s_upLen = 0;
static size_t s_upCap = 0;
static uint8_t s_writeChunk[4096];

static bool s_fwOk = false;
static String s_fwName;
static String s_fwError;
static size_t s_fwSize = 0;
static size_t s_fwSent = 0;
static uint32_t s_fwRebootAt = 0;

#define MAX_UPLOAD_BYTES (6u * 1024u * 1024u)
#define MAX_FW_BYTES     (3u * 1024u * 1024u)

static void upFree() {
  if (s_upBuf) { free(s_upBuf); s_upBuf = nullptr; }
  s_upLen = 0;
  s_upCap = 0;
}

static bool upReserve(size_t need) {
  if (need <= s_upCap) return true;
  if (need > MAX_UPLOAD_BYTES) return false;
  size_t cap = (need + 262143) & ~((size_t)262143);
  uint8_t* p = (uint8_t*)heap_caps_realloc(s_upBuf, cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) return false;
  s_upBuf = p;
  s_upCap = cap;
  return true;
}

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MiPanel 4.0</title>
<style>
:root{--bg:#0b0f14;--card:#141b24;--card2:#1b2633;--text:#e5e7eb;--muted:#94a3b8;--accent:#22d3ee;--green:#22c55e;--red:#ef4444;--border:#263244}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font-family:system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif}
header{padding:18px 20px;border-bottom:1px solid var(--border);display:flex;align-items:center;gap:12px;flex-wrap:wrap}
header h1{font-size:20px;margin:0}
.badge{padding:3px 9px;border-radius:999px;background:var(--card2);color:var(--muted);font-size:12px}
.badge.on{color:var(--green);border:1px solid #14532d}
.badge.off{color:var(--red);border:1px solid #7f1d1d}
main{max-width:1060px;margin:0 auto;padding:18px;display:grid;grid-template-columns:repeat(auto-fit,minmax(320px,1fr));gap:16px}
.card{background:var(--card);border:1px solid var(--border);border-radius:14px;padding:16px}
.card h2{font-size:15px;margin:0 0 12px;color:var(--accent);letter-spacing:.3px}
.row{display:flex;gap:10px;flex-wrap:wrap}
.row>*{flex:1;min-width:120px}
label{display:block;font-size:12px;color:var(--muted);margin:8px 0 4px}
input,select,textarea{width:100%;background:var(--card2);border:1px solid var(--border);color:var(--text);border-radius:8px;padding:9px 10px;font-size:14px}
input:focus,select:focus,textarea:focus{outline:none;border-color:var(--accent)}
button{cursor:pointer;border:0;border-radius:8px;padding:9px 14px;font-size:13px;font-weight:600;background:var(--card2);color:var(--text);border:1px solid var(--border)}
button.primary{background:var(--accent);color:#06222a}
button.danger{color:#fecaca;border-color:#7f1d1d;background:#2a1215}
button:active{transform:translateY(1px)}
.muted{color:var(--muted);font-size:12px;line-height:1.5}
.status{display:grid;grid-template-columns:1fr 1fr;gap:6px;font-size:13px}
.status b{color:var(--muted);font-weight:500}
.files{margin-top:10px;max-height:240px;overflow:auto;border-top:1px solid var(--border)}
.file{display:flex;align-items:center;gap:8px;padding:8px 0;border-bottom:1px solid var(--border);font-size:13px}
.file span{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.bar{height:8px;background:var(--card2);border-radius:99px;overflow:hidden;margin-top:10px}
.bar i{display:block;height:100%;width:0;background:var(--accent);transition:width .2s}
.msg{font-size:12px;margin-top:8px;color:var(--muted);min-height:16px}
.ok{color:var(--green)} .err{color:var(--red)}
footer{text-align:center;color:var(--muted);font-size:12px;padding:12px 0 30px}
</style>
</head>
<body>
<header>
  <h1>MiPanel 4.0</h1>
  <span class="badge" id="bWifi">WiFi: --</span>
  <span class="badge" id="bWx">Clima: --</span>
  <span class="badge" id="bCoin">Cripto: --</span>
  <span class="badge" id="bIp">--</span>
</header>
<main>
  <section class="card">
    <h2>Estado</h2>
    <div class="status">
      <b>IP</b><span id="stIp">--</span>
      <b>AP</b><span id="stAp">--</span>
      <b>WiFi</b><span id="stWifi">--</span>
      <b>Heap</b><span id="stHeap">--</span>
      <b>PSRAM</b><span id="stPsram">--</span>
      <b>Almacenamiento</b><span id="stStore">--</span>
      <b>Imagenes</b><span id="stImgs">--</span>
      <b>Uptime</b><span id="stUp">--</span>
    </div>
    <div class="row" style="margin-top:14px">
      <button onclick="loadStatus()">Actualizar</button>
      <button onclick="shot()">Captura del panel</button>
      <button class="danger" onclick="reboot()">Reiniciar</button>
    </div>
  </section>

  <section class="card">
    <h2>WiFi</h2>
    <label>Red (SSID)</label>
    <input id="wSsid" placeholder="Nombre de la red">
    <label>Contrasena</label>
    <input id="wPass" type="password" placeholder="Contrasena">
    <div class="row" style="margin-top:12px">
      <button class="primary" onclick="connectWifi()">Conectar y guardar</button>
      <button onclick="forgetWifi()">Olvidar red</button>
      <button onclick="openWifiScreen()">Abrir teclado en el panel</button>
    </div>
    <div class="msg" id="wMsg"></div>
    <div class="muted" style="margin-top:8px">Tambien puedes configurar la WiFi con el teclado tactil del panel: engranaje &gt; Configurar WiFi.</div>
  </section>

  <section class="card">
    <h2>Clima</h2>
    <label>Ciudad</label>
    <input id="cCity" placeholder="Madrid">
    <div class="row">
      <div><label>Latitud</label><input id="cLat" type="number" step="0.0001"></div>
      <div><label>Longitud</label><input id="cLon" type="number" step="0.0001"></div>
    </div>
    <div class="row" style="margin-top:12px">
      <button onclick="geocode()">Buscar ciudad</button>
      <button class="primary" onclick="saveWeather()">Guardar clima</button>
    </div>
    <div class="msg" id="cMsg"></div>
    <div class="muted" style="margin-top:8px">Fuente: Open-Meteo (sin API key). Zona horaria automatica.</div>
  </section>

  <section class="card">
    <h2>Criptomonedas</h2>
    <label>IDs de CoinGecko (separados por coma)</label>
    <input id="xCoins" placeholder="bitcoin,ethereum,solana">
    <datalist id="coinList">
      <option value="bitcoin"><option value="ethereum"><option value="solana">
      <option value="binancecoin"><option value="ripple"><option value="dogecoin">
      <option value="cardano"><option value="polkadot"><option value="litecoin">
      <option value="tron"><option value="chainlink"><option value="avalanche-2">
      <option value="toncoin"><option value="shiba-inu">
    </datalist>
    <label>Divisa</label>
    <select id="xCur">
      <option value="eur">EUR (euro)</option>
      <option value="usd">USD (dolar)</option>
      <option value="gbp">GBP (libra)</option>
    </select>
    <div class="row" style="margin-top:12px">
      <div><label>Cada (segundos)</label><input id="xSec" type="number" min="30" max="600"></div>
      <div><label>Clima cada (min)</label><input id="cMin" type="number" min="2" max="60"></div>
    </div>
    <div class="row" style="margin-top:12px">
      <button class="primary" onclick="saveCrypto()">Guardar cripto</button>
    </div>
    <div class="msg" id="xMsg"></div>
    <div class="muted" style="margin-top:8px">Fuente: CoinGecko. Ejemplos: bitcoin, ethereum, solana, dogecoin, ripple.</div>
  </section>

  <section class="card">
    <h2>Imagenes (LittleFS)</h2>
    <input id="files" type="file" accept=".jpg,.jpeg,.png,.gif" multiple>
    <div class="row" style="margin-top:12px">
      <button class="primary" onclick="uploadFiles()">Subir imagenes</button>
      <button onclick="loadFiles()">Actualizar lista</button>
    </div>
    <div class="bar"><i id="upBar"></i></div>
    <div class="msg" id="upMsg"></div>
    <div class="files" id="fileList"></div>
    <div class="muted" style="margin-top:8px">Formatos: JPG, JPEG, PNG y GIF. Maximo 6 MB. Recomendado 480x480 (se centra y recorta si es mayor). Animaciones GIF se reproducen en el visor.</div>
  </section>

  <section class="card">
    <h2>Firmware OTA</h2>
    <div class="status">
      <b>Version</b><span id="fwVer">--</span>
      <b>Particion</b><span id="fwPart">--</span>
      <b>Slot OTA</b><span id="fwSlot">--</span>
      <b>Tamano max</b><span id="fwMax">--</span>
    </div>
    <label>Archivo .bin</label>
    <input id="fwFile" type="file" accept=".bin">
    <div class="row" style="margin-top:12px">
      <button class="primary" onclick="uploadFirmware()">Instalar firmware</button>
      <button onclick="loadFirmware()">Actualizar estado</button>
    </div>
    <div class="bar"><i id="fwBar"></i></div>
    <div class="msg" id="fwMsg"></div>
    <div class="muted" style="margin-top:8px">OTA dual app0/app1. No cortes la alimentacion. Si falla, recupera por USB-C con BOOT + RST. No hay recovery WiFi.</div>
  </section>

  <section class="card">
    <h2>Consejos</h2>
    <div class="muted">
      <p>1. Conectate a la red <b>MiPanel-XXXX</b> (clave 12345678) y abre <b>http://192.168.4.1</b> si aun no hay WiFi.</p>
      <p>2. El clima se actualiza cada 10 min y las cripto cada 2 min por defecto.</p>
      <p>3. Las imagenes se guardan en la flash interna (LittleFS), no en la tarjeta SD.</p>
      <p>4. La app usa aproximadamente 10 MB de LittleFS para imagenes.</p>
    </div>
  </section>
</main>
<footer>MiPanel 4.0 &middot; ESP32-S3 480x480 &middot; LVGL 8.3</footer>

<script>
let cfg = {};
const $ = id => document.getElementById(id);
const setMsg = (id,txt,ok) => { const e=$(id); e.textContent=txt; e.className='msg '+(ok?'ok':'err'); };

async function api(url, opts){
  const r = await fetch(url, opts);
  if(!r.ok) throw new Error('HTTP '+r.status);
  return r.json();
}

async function loadStatus(){
  try{
    const s = await api('/api/status');
    $('stIp').textContent = s.wifi.ip || '--';
    $('stAp').textContent = s.ap || '--';
    $('stWifi').textContent = s.wifi.connected ? (s.wifi.ssid+' ('+s.wifi.rssi+' dBm)') : 'sin conectar';
    $('stHeap').textContent = (s.heap/1024).toFixed(0)+' KB';
    $('stPsram').textContent = (s.psram/1024).toFixed(0)+' KB';
    $('stStore').textContent = (s.storage.used/1048576).toFixed(1)+' / '+(s.storage.total/1048576).toFixed(1)+' MB';
    $('stImgs').textContent = s.images;
    $('stUp').textContent = s.uptime;
    $('bIp').textContent = s.wifi.connected ? s.wifi.ip : ('AP '+s.ap);
    $('bWifi').textContent = 'WiFi: '+(s.wifi.connected?'OK':'AP');
    $('bWifi').className = 'badge '+(s.wifi.connected?'on':'off');
    $('bWx').textContent = 'Clima: '+(s.weather?'OK':(s.weather_error?'error':'--'));
    $('bWx').className = 'badge '+(s.weather?'on':'off');
    $('bCoin').textContent = 'Cripto: '+(s.crypto?'OK':(s.crypto_error?'error':'--'));
    $('bCoin').className = 'badge '+(s.crypto?'on':'off');
  }catch(e){ console.log(e); }
}

async function loadConfig(){
  try{
    cfg = await api('/api/config');
    $('cCity').value = cfg.city || '';
    $('cLat').value = cfg.lat;
    $('cLon').value = cfg.lon;
    $('cMin').value = cfg.weatherMin;
    $('xCoins').value = cfg.coins || '';
    $('xCur').value = cfg.currency || 'eur';
    $('xSec').value = cfg.cryptoSec;
    if(cfg.wifiSsid) $('wSsid').value = cfg.wifiSsid;
  }catch(e){ console.log(e); }
}

async function postConfig(){
  const body = {
    city: $('cCity').value.trim(),
    lat: parseFloat($('cLat').value),
    lon: parseFloat($('cLon').value),
    coins: $('xCoins').value.trim(),
    currency: $('xCur').value,
    weatherMin: parseInt($('cMin').value||'10'),
    cryptoSec: parseInt($('xSec').value||'120'),
    slideSec: cfg.slideSec||6
  };
  const r = await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
  const j = await r.json();
  if(!j.ok) throw new Error(j.error||'Error');
  cfg = {...cfg,...body};
}

async function saveWeather(){
  try{ await postConfig(); setMsg('cMsg','Clima guardado. Actualizando...',true); loadStatus(); }
  catch(e){ setMsg('cMsg',String(e),false); }
}

async function saveCrypto(){
  try{ await postConfig(); setMsg('xMsg','Cripto guardado. Actualizando...',true); loadStatus(); }
  catch(e){ setMsg('xMsg',String(e),false); }
}

async function geocode(){
  const city = $('cCity').value.trim();
  if(!city) return;
  setMsg('cMsg','Buscando...',true);
  try{
    const j = await api('/api/geocode?city='+encodeURIComponent(city));
    if(!j.ok) throw new Error('Ciudad no encontrada');
    $('cCity').value = j.name;
    $('cLat').value = j.lat.toFixed(4);
    $('cLon').value = j.lon.toFixed(4);
    setMsg('cMsg', j.name+', '+(j.country||'')+'  ('+j.lat.toFixed(2)+', '+j.lon.toFixed(2)+')', true);
  }catch(e){ setMsg('cMsg',String(e),false); }
}

async function connectWifi(){
  const ssid = $('wSsid').value.trim();
  const pass = $('wPass').value;
  if(!ssid) return;
  setMsg('wMsg','Conectando a '+ssid+'...',true);
  try{
    const r = await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid,pass})});
    const j = await r.json();
    if(!j.ok) throw new Error(j.error||'Error');
    setMsg('wMsg','Guardado. Si no conecta, revisa la clave.',true);
    loadStatus();
  }catch(e){ setMsg('wMsg',String(e),false); }
}

async function forgetWifi(){
  await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({forget:true})});
  setMsg('wMsg','Red olvidada.',true);
}

function shot(){ window.open('/screenshot.bmp?_='+Date.now(),'_blank'); }

async function openWifiScreen(){
  setMsg('wMsg','Abriendo teclado en el panel...',true);
  try{ await fetch('/api/wifiscreen'); setMsg('wMsg','Teclado abierto en el panel.',true); }
  catch(e){ setMsg('wMsg',String(e),false); }
}

async function loadFiles(){
  try{
    const j = await api('/api/files');
    const box = $('fileList'); box.innerHTML='';
    if(!j.files.length){ box.innerHTML='<div class="muted" style="padding:10px 0">Sin imagenes.</div>'; return; }
    for(const f of j.files){
      const d = document.createElement('div'); d.className='file';
      const s = document.createElement('span'); s.textContent = f.name+'  ('+(f.size/1024).toFixed(1)+' KB)';
      const v = document.createElement('button'); v.textContent='Ver'; v.onclick = ()=>showFile(f.name);
      const b = document.createElement('button'); b.className='danger'; b.textContent='Borrar';
      b.onclick = ()=>deleteFile(f.name);
      d.appendChild(s); d.appendChild(v); d.appendChild(b); box.appendChild(d);
    }
  }catch(e){ console.log(e); }
}

async function showFile(name){
  try{
    const j = await api('/api/show?name='+encodeURIComponent(name));
    if(!j.ok) setMsg('upMsg','Error al mostrar: '+(j.error||'desconocido'),false);
    else setMsg('upMsg','Mostrando '+j.name,true);
    loadStatus();
  }catch(e){ setMsg('upMsg',String(e),false); }
}

async function deleteFile(name){
  if(!confirm('Borrar '+name+'?')) return;
  await fetch('/api/delete?name='+encodeURIComponent(name),{method:'POST'});
  loadFiles(); loadStatus();
}

async function uploadFiles(){
  const input = $('files');
  const files = Array.from(input.files||[]);
  if(!files.length){ setMsg('upMsg','Selecciona al menos una imagen.',false); return; }
  const bar = $('upBar'); bar.style.width='0';
  setMsg('upMsg','Subiendo 0/'+files.length,true);
  for(let i=0;i<files.length;i++){
    const fd = new FormData(); fd.append('file', files[i], files[i].name);
    try{
      const r = await fetch('/upload',{method:'POST',body:fd});
      const j = await r.json();
      if(!j.ok) throw new Error(j.error||'Error subiendo '+files[i].name);
    }catch(e){ setMsg('upMsg',String(e),false); return; }
    bar.style.width = Math.round((i+1)*100/files.length)+'%';
    setMsg('upMsg','Subiendo '+(i+1)+'/'+files.length,true);
  }
  input.value='';
  setMsg('upMsg','Subida completada.',true);
  loadFiles(); loadStatus();
}

async function loadFirmware(){
  try{
    const f = await api('/api/firmware');
    $('fwVer').textContent = f.version || '--';
    $('fwPart').textContent = f.running || '--';
    $('fwSlot').textContent = f.next || '--';
    $('fwMax').textContent = f.ota_size ? (f.ota_size/1048576).toFixed(1)+' MB' : '--';
  }catch(e){ console.log(e); }
}

function uploadFirmware(){
  const input = $('fwFile');
  const file = input.files && input.files[0];
  if(!file){ setMsg('fwMsg','Selecciona un firmware .bin.',false); return; }
  if(!/\.bin$/i.test(file.name)){ setMsg('fwMsg','El archivo debe ser .bin.',false); return; }
  if(file.size > 3*1024*1024){ setMsg('fwMsg','El firmware supera 3 MB.',false); return; }
  if(!confirm('Instalar '+file.name+'?\n\nLa placa se reiniciara. No cortes la alimentacion.')) return;
  const bar = $('fwBar');
  bar.style.width = '0';
  setMsg('fwMsg','Subiendo firmware...',true);
  const xhr = new XMLHttpRequest();
  xhr.open('POST','/firmware');
  xhr.upload.onprogress = (e) => {
    if(!e.lengthComputable) return;
    const p = Math.round(e.loaded*100/e.total);
    bar.style.width = p+'%';
    setMsg('fwMsg','Subiendo '+p+'%',true);
  };
  xhr.onload = () => {
    try{
      const j = JSON.parse(xhr.responseText || '{}');
      if(j.ok){ bar.style.width='100%'; setMsg('fwMsg','Instalado. Reiniciando...',true); }
      else setMsg('fwMsg', j.error || ('Error HTTP '+xhr.status), false);
    }catch(e){ setMsg('fwMsg','Respuesta invalida',false); }
  };
  xhr.onerror = () => setMsg('fwMsg','Error de red durante la subida.',false);
  const fd = new FormData();
  fd.append('firmware', file, file.name);
  xhr.send(fd);
}

async function reboot(){
  if(!confirm('Reiniciar el panel?')) return;
  await fetch('/api/reboot',{method:'POST'});
}

loadConfig(); loadStatus(); loadFiles(); loadFirmware();
setInterval(loadStatus, 5000);
</script>
</body>
</html>)HTML";

static void sendJson(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

static void handleRoot() {
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html", INDEX_HTML);
}

static void handleConfigGet() {
  String j = configJson();
  // add current WiFi SSID (no password)
  DynamicJsonDocument doc(2048);
  deserializeJson(doc, j);
  doc["wifiSsid"] = wifiSavedSsid();
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleConfigPost() {
  String body = server.arg("plain");
  if (body.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"body vacio\"}"); return; }
  if (!configApplyJson(body)) {
    sendJson(400, "{\"ok\":false,\"error\":\"JSON invalido\"}");
    return;
  }
  g_weatherForce = true;
  g_cryptoForce = true;
  sendJson(200, "{\"ok\":true}");
}

static void handleGeocode() {
  String city = server.arg("city");
  city.trim();
  if (city.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"ciudad vacia\"}"); return; }
  float lat = 0, lon = 0;
  String name, country;
  bool ok = geocodeCity(city, lat, lon, name, country);
  DynamicJsonDocument doc(512);
  doc["ok"] = ok;
  if (ok) {
    doc["name"] = mpRemoveAccents(name);
    doc["country"] = mpRemoveAccents(country);
    doc["lat"] = lat;
    doc["lon"] = lon;
  } else {
    doc["error"] = "Ciudad no encontrada";
  }
  String out;
  serializeJson(doc, out);
  sendJson(ok ? 200 : 404, out);
}

static void handleStatus() {
  DynamicJsonDocument doc(3072);
  doc["version"] = MP_VERSION;
  doc["uptime"] = mpUptime();
  doc["frame_count"] = displayFrameCount();
  doc["heap"] = ESP.getFreeHeap();
  doc["psram"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  JsonObject w = doc.createNestedObject("wifi");
  w["connected"] = g_wifi.connected;
  w["ip"] = g_wifi.ip;
  w["rssi"] = g_wifi.rssi;
  w["ssid"] = wifiSavedSsid();
  doc["ap"] = wifiApSsid();
  JsonObject st = doc.createNestedObject("storage");
  st["total"] = LittleFS.totalBytes();
  st["used"] = LittleFS.usedBytes();
  doc["images"] = imagesCount();
  doc["last_upload"] = s_lastUploadName;
  doc["last_upload_size"] = s_lastUploadSize;
  doc["last_upload_error"] = s_lastUploadError;
  doc["upload_psram"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  {
    File sf = LittleFS.open("/screenshot.bmp", "r");
    doc["shot_size"] = sf ? (uint32_t)sf.size() : 0;
    if (sf) sf.close();
  }
  doc["last_image"] = imagesLastName();
  doc["last_image_ok"] = imagesLastOk();
  doc["last_image_error"] = imagesLastError();
  doc["gif_has_t"] = g_gifDbgHasT;
  doc["gif_trans"] = g_gifDbgTrans;
  doc["gif_bg"] = g_gifDbgBg;
  doc["gif_disp"] = g_gifDbgDisp;
  doc["gif_pal0"] = g_gifDbgPal0;
  doc["gif_palbg"] = g_gifDbgPalBg;
  doc["weather"] = g_weather.valid;
  doc["weather_error"] = g_weather.error;
  {
    JsonObject wd = doc.createNestedObject("weather_now");
    weatherLock();
    wd["city"] = g_weather.city;
    wd["temp"] = g_weather.temp;
    wd["desc"] = weatherDesc(g_weather.code);
    wd["humidity"] = g_weather.humidity;
    wd["wind"] = g_weather.wind;
    weatherUnlock();
  }
  doc["crypto"] = g_cryptoValid;
  doc["crypto_error"] = g_cryptoError;
  {
    JsonArray ca = doc.createNestedArray("coins_now");
    cryptoLock();
    for (int i = 0; i < g_coinCount; i++) {
      JsonObject o = ca.createNestedObject();
      o["symbol"] = g_coins[i].symbol;
      o["price"] = g_coins[i].price;
      o["change"] = g_coins[i].change;
    }
    cryptoUnlock();
  }
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleFiles() {
  DynamicJsonDocument doc(8192);
  JsonArray arr = doc.createNestedArray("files");
  int n = imagesCount();
  for (int i = 0; i < n; i++) {
    ImageItem it = imagesGet(i);
    JsonObject o = arr.createNestedObject();
    o["name"] = it.name;
    o["size"] = it.size;
  }
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleUploadDone() {
  bool ok = s_uploadOk;
  s_uploadOk = false;
  if (!ok) {
    String err = s_uploadError.length() ? s_uploadError : "Archivo no valido o sin memoria";
    s_lastUploadError = err;
    upFree();
    sendJson(400, "{\"ok\":false,\"error\":\"" + err + "\"}");
    return;
  }
  s_lastUploadError = "";
  imagesRescan();
  uiImagesChanged();
  if (uiViewerActive() && imagesCount() > 0) {
    imagesShow(imagesCurrent() >= 0 ? imagesCurrent() : 0);
  }
  String out = "{\"ok\":true,\"name\":\"" + s_uploadName + "\"}";
  upFree();
  sendJson(200, out);
}

static void handleUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    upFree();
    s_uploadError = "";
    s_uploadName = mpSanitizeName(up.filename);
    s_lastUploadName = s_uploadName;
    s_lastUploadSize = 0;
    s_uploadOk = s_uploadName.length() > 0 && mpHasImageExt(s_uploadName);
    if (!s_uploadOk) {
      s_uploadError = "Nombre o extension no valida (usa JPG, PNG o GIF)";
      s_lastUploadError = s_uploadError;
      Serial.printf("[WEB] upload rechazado: '%s' ext no valida\n", up.filename.c_str());
      return;
    }
    imagesUnload();  // libera el GIF actual para tener PSRAM para el archivo

    int clen = server.clientContentLength();
    bool reserved = false;
    if (clen > 0) {
      if ((size_t)clen > MAX_UPLOAD_BYTES) {
        s_uploadError = "Imagen demasiado grande (max 6 MB)";
        s_lastUploadError = s_uploadError;
        s_uploadOk = false;
        Serial.printf("[WEB] upload demasiado grande: %d bytes\n", clen);
        return;
      }
      reserved = upReserve((size_t)clen);
    } else {
      reserved = upReserve(4096);
    }
    if (!reserved) {
      s_uploadError = "Sin memoria PSRAM para la imagen";
      s_lastUploadError = s_uploadError;
      s_uploadOk = false;
      Serial.printf("[WEB] sin PSRAM: clientLen=%d free=%u\n", clen,
                    (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
      return;
    }
    Serial.printf("[WEB] subiendo a PSRAM: %s clientLen=%d freePSRAM=%u\n",
                  s_uploadName.c_str(), clen,
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!s_uploadOk) return;
    size_t need = s_upLen + up.currentSize;
    if (need > MAX_UPLOAD_BYTES) {
      s_uploadError = "Imagen demasiado grande (max 6 MB)";
      s_lastUploadError = s_uploadError;
      s_uploadOk = false;
      upFree();
      return;
    }
    if (!upReserve(need)) {
      s_uploadError = "Sin memoria PSRAM para la imagen";
      s_lastUploadError = s_uploadError;
      s_uploadOk = false;
      upFree();
      return;
    }
    memcpy(s_upBuf + s_upLen, up.buf, up.currentSize);
    s_upLen = need;
  } else if (up.status == UPLOAD_FILE_END) {
    s_lastUploadName = s_uploadName;
    s_lastUploadSize = s_upLen;
    if (!s_uploadOk || s_upLen == 0) {
      if (!s_uploadOk) s_lastUploadError = s_uploadError.length() ? s_uploadError : "Error de subida";
      else { s_uploadError = "Archivo vacio"; s_lastUploadError = s_uploadError; }
      s_uploadOk = false;
      upFree();
      return;
    }
    uiToast("Guardando imagen...");
    lv_refr_now(NULL);
    delay(120);
    digitalWrite(GFX_BL, LOW);
    delay(20);
    LittleFS.mkdir(IMG_DIR);
    String path = String(IMG_DIR) + "/" + s_uploadName;
    bool ok = false;
    File f = LittleFS.open(path, "w");
    if (f) {
      ok = true;
      size_t off = 0;
      int chunks = 0;
      while (off < s_upLen) {
        size_t n = s_upLen - off;
        if (n > sizeof(s_writeChunk)) n = sizeof(s_writeChunk);
        // Copiar a RAM interna ANTES de tocar flash: durante el borrado/escritura
        // de flash la cache/PSRAM puede no estar disponible.
        memcpy(s_writeChunk, s_upBuf + off, n);
        size_t wr = f.write(s_writeChunk, n);
        if (wr != n) { ok = false; break; }
        off += n;
        if (++chunks % 16 == 0) delay(1);  // ceder CPU cada 64 KB
      }
      f.close();
    }
    digitalWrite(GFX_BL, HIGH);
    s_uploadOk = ok;
    if (ok) {
      s_lastUploadError = "";
    } else {
      s_uploadError = "Error guardando en LittleFS";
      s_lastUploadError = s_uploadError;
    }
    Serial.printf("[WEB] %s guardado en flash (%u bytes) %s\n",
                  s_uploadName.c_str(), (unsigned)s_upLen, ok ? "OK" : "ERROR");
    upFree();
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    s_uploadError = "Subida cancelada";
    s_lastUploadError = s_uploadError;
    upFree();
    s_uploadOk = false;
  }
}

static void handleFirmwareStatus() {
  const esp_partition_t* running = esp_ota_get_running_partition();
  const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
  DynamicJsonDocument doc(512);
  doc["version"] = MP_VERSION;
  doc["running"] = running ? running->label : "--";
  doc["next"] = next ? next->label : "--";
  doc["ota_size"] = next ? next->size : 0;
  doc["max"] = MAX_FW_BYTES;
  doc["ok"] = !Update.hasError();
  doc["error"] = s_fwError;
  doc["last_size"] = s_fwSize;
  doc["sent"] = s_fwSent;
  String out;
  serializeJson(doc, out);
  sendJson(200, out);
}

static void handleFirmwareDone() {
  if (s_fwOk) {
    s_fwRebootAt = millis() + 1200;
    sendJson(200, "{\"ok\":true}");
    return;
  }
  DynamicJsonDocument doc(256);
  doc["ok"] = false;
  doc["error"] = s_fwError.length() ? s_fwError : "Error instalando firmware";
  String out;
  serializeJson(doc, out);
  sendJson(400, out);
}

static void handleFirmwareUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    s_fwOk = false;
    s_fwError = "";
    s_fwName = mpSanitizeName(up.filename);
    s_fwSize = up.totalSize;
    s_fwSent = 0;
    s_fwRebootAt = 0;
    if (!up.filename.endsWith(".bin")) {
      s_fwError = "Selecciona un archivo .bin";
      return;
    }
    if (up.totalSize > MAX_FW_BYTES) {
      s_fwError = "Firmware demasiado grande (max 3 MB)";
      return;
    }
    size_t expected = up.totalSize ? up.totalSize : UPDATE_SIZE_UNKNOWN;
    if (!Update.begin(expected)) {
      s_fwError = String("No se pudo iniciar OTA: ") + Update.errorString();
      return;
    }
    Serial.printf("[OTA] inicio %s size=%u heap=%u\n", s_fwName.c_str(),
                  (unsigned)up.totalSize, (unsigned)ESP.getFreeHeap());
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (s_fwError.length()) return;
    size_t wr = Update.write(up.buf, up.currentSize);
    if (wr != up.currentSize) {
      s_fwError = String("Error escribiendo OTA: ") + Update.errorString();
      Update.abort();
      return;
    }
    s_fwSent += wr;
  } else if (up.status == UPLOAD_FILE_END) {
    if (s_fwError.length()) { Update.abort(); return; }
    if (!Update.end(true)) {
      s_fwError = String("Error finalizando OTA: ") + Update.errorString();
      return;
    }
    s_fwOk = true;
    Serial.printf("[OTA] OK %s %u bytes\n", s_fwName.c_str(), (unsigned)s_fwSent);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    s_fwError = "Subida cancelada";
  }
}

static void handleDebug() {
  sendJson(200, uiDebugInfo());
}

static void handleScreenshot() {
  bool ok = screenshotSave();
  DynamicJsonDocument doc(256);
  doc["ok"] = ok;
  doc["url"] = "/screenshot.bmp";
  String out;
  serializeJson(doc, out);
  sendJson(ok ? 200 : 500, out);
}

static void handleScreenshotFile() {
  File f = LittleFS.open("/screenshot.bmp", "r");
  if (!f) { server.send(404, "text/plain", "Sin captura"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.streamFile(f, "image/bmp");
  f.close();
}

static void handleWifiScreen() {
  uiShowWifi();
  sendJson(200, "{\"ok\":true}");
}

static void handleTab() {
  int n = server.arg("n").toInt();
  uiShowTab(n);
  sendJson(200, "{\"ok\":true}");
}

static void handleShow() {
  String name = server.arg("name");
  int n = imagesCount();
  for (int i = 0; i < n; i++) {
    if (imagesGet(i).name == name) {
      uiOpenViewer(i);
      DynamicJsonDocument doc(512);
      doc["ok"] = imagesLastOk();
      doc["name"] = imagesLastName();
      doc["error"] = imagesLastError();
      doc["index"] = i;
      String out;
      serializeJson(doc, out);
      sendJson(200, out);
      return;
    }
  }
  sendJson(404, "{\"ok\":false,\"error\":\"imagen no encontrada\"}");
}

static void handleNext() {
  imagesNext();
  sendJson(200, "{\"ok\":true}");
}

static void handlePrev() {
  imagesPrev();
  sendJson(200, "{\"ok\":true}");
}

static void handleCloseViewer() {
  uiCloseViewer();
  sendJson(200, "{\"ok\":true}");
}

static void handleDelete() {
  String name = server.arg("name");
  name = mpSanitizeName(name);
  if (name.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"nombre invalido\"}"); return; }
  bool ok = imagesDelete(name);
  uiImagesChanged();
  sendJson(ok ? 200 : 404, ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"no existe\"}");
}

static void handleWifiPost() {
  String body = server.arg("plain");
  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, body)) { sendJson(400, "{\"ok\":false,\"error\":\"JSON invalido\"}"); return; }
  if (doc["forget"] | false) {
    wifiForget();
    sendJson(200, "{\"ok\":true}");
    return;
  }
  String ssid = doc["ssid"] | "";
  String pass = doc["pass"] | "";
  if (ssid.length() == 0) { sendJson(400, "{\"ok\":false,\"error\":\"SSID vacio\"}"); return; }
  bool ok = wifiConnect(ssid, pass, true);
  sendJson(ok ? 200 : 400, ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"no se pudo iniciar\"}");
}

static void handleReboot() {
  sendJson(200, "{\"ok\":true}");
  delay(300);
  ESP.restart();
}

static void handleNotFound() {
  server.send(404, "text/plain", "No encontrado");
}

void webuiBegin() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/config", HTTP_GET, handleConfigGet);
  server.on("/api/config", HTTP_POST, handleConfigPost);
  server.on("/api/geocode", HTTP_GET, handleGeocode);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/firmware", HTTP_GET, handleFirmwareStatus);
  server.on("/firmware", HTTP_POST, handleFirmwareDone, handleFirmwareUpload);
  server.on("/api/files", HTTP_GET, handleFiles);
  server.on("/upload", HTTP_POST, handleUploadDone, handleUpload);
  server.on("/delete", HTTP_POST, handleDelete);
  server.on("/api/delete", HTTP_POST, handleDelete);
  server.on("/api/show", HTTP_GET, handleShow);
  server.on("/api/close", HTTP_GET, handleCloseViewer);
  server.on("/api/next", HTTP_GET, handleNext);
  server.on("/api/prev", HTTP_GET, handlePrev);
  server.on("/api/screenshot", HTTP_GET, handleScreenshot);
  server.on("/screenshot.bmp", HTTP_GET, handleScreenshotFile);
  server.on("/api/wifiscreen", HTTP_GET, handleWifiScreen);
  server.on("/api/tab", HTTP_GET, handleTab);
  server.on("/api/debug", HTTP_GET, handleDebug);
  server.on("/api/wifi", HTTP_POST, handleWifiPost);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("[WEB] servidor iniciado en puerto 80");
}

void webuiLoop() {
  server.handleClient();
  if (s_fwRebootAt && (int32_t)(millis() - s_fwRebootAt) >= 0) {
    s_fwRebootAt = 0;
    Serial.println("[OTA] reiniciando...");
    ESP.restart();
  }
}
