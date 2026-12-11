#pragma once

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="es" data-theme="dark">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MiPanel 4.0</title>
<link rel="stylesheet" href="/style.css">
</head>
<body>
<div class="aurora"></div>
<div class="app">
<aside class="sidebar">
  <a class="brand" href="/"><span class="brand-mark">M</span><span><strong>MiPanel</strong><small>Aurora UI &middot; 1.2</small></span></a>
  <nav class="nav" aria-label="Secciones">
    <button class="nav-item active" data-page="dashboard"><svg class="ic"><use href="#i-grid"></use></svg><span>Dashboard</span></button>
    <button class="nav-item" data-page="clima"><svg class="ic"><use href="#i-cloud"></use></svg><span>Clima</span></button>
    <button class="nav-item" data-page="cripto"><svg class="ic"><use href="#i-coin"></use></svg><span>Cripto</span></button>
    <button class="nav-item" data-page="imagenes"><svg class="ic"><use href="#i-image"></use></svg><span>Imagenes</span></button>
    <button class="nav-item" data-page="firmware"><svg class="ic"><use href="#i-chip"></use></svg><span>Firmware</span></button>
    <button class="nav-item" data-page="ajustes"><svg class="ic"><use href="#i-settings"></use></svg><span>Ajustes</span></button>
  </nav>
  <div class="sidebar-foot">
    <div class="device-card">
      <span class="dot"></span><b>Panel en linea</b>
      <small id="sideIp">--</small>
      <small id="sideWifi">WiFi: --</small>
      <div class="bar"><i id="sideStorageBar" style="width:0"></i></div>
      <small id="sideStorage">--</small>
    </div>
  </div>
</aside>
<main class="main">
  <header class="topbar">
    <div><p class="eyebrow" id="pageEyebrow">Panel de control</p><h1 id="pageTitle">Dashboard</h1></div>
    <div class="top-actions">
      <span class="pill" id="bWifi"><span class="dot"></span> WiFi: --</span>
      <span class="pill" id="bWx">Clima: --</span>
      <span class="pill" id="bCoin">Cripto: --</span>
      <span class="pill" id="bIp">--</span>
      <button class="icon-btn" id="themeBtn" aria-label="Cambiar tema" title="Cambiar tema"><svg class="ic"><use href="#i-moon"></use></svg></button>
      <button class="btn danger" onclick="reboot()"><svg class="ic"><use href="#i-power"></use></svg> Reiniciar</button>
    </div>
  </header>

  <section class="page active" id="page-dashboard">
    <div class="hero">
      <div>
        <span class="tag">Vista general</span>
        <h2>Todo lo importante,<br><span class="grad">en una sola mirada.</span></h2>
        <p>Clima, mercado y galeria sincronizados con el panel. La placa sigue accesible desde la red local.</p>
        <div class="hero-actions">
          <button class="btn primary" data-goto="clima"><svg class="ic"><use href="#i-cloud"></use></svg> Revisar clima</button>
          <button class="btn" data-goto="imagenes"><svg class="ic"><use href="#i-upload"></use></svg> Subir imagen</button>
        </div>
        <div class="hero-meta"><span><b id="heroTemp">--</b> Clima</span><span><b id="heroBtc">--</b> BTC</span><span><b id="heroImgs">0</b> imagenes</span></div>
      </div>
      <div class="hero-online"><span class="pill on"><span class="dot"></span> En linea</span><small id="heroIp">--</small></div>
    </div>
    <div class="dash-grid">
      <section class="card dash-card">
        <div class="card-head"><div><span class="tag">Open-Meteo</span><h2 id="dwCity">Clima</h2></div><span class="badge" id="dwBadge">--</span></div>
        <div class="wx-now">
          <div class="wx-temp" id="dwTemp">--</div>
          <div><div class="wx-desc" id="dwDesc">Esperando datos</div><div class="wx-sub" id="dwMeta">--</div></div>
        </div>
        <div class="wx-forecast" id="dwForecast"></div>
        <div class="row" style="margin-top:12px">
          <button class="btn" data-goto="clima"><svg class="ic"><use href="#i-cloud"></use></svg> Ver clima</button>
        </div>
      </section>

      <section class="card dash-card">
        <div class="card-head"><div><span class="tag">CoinGecko</span><h2>Mercado</h2></div><span class="badge" id="dwCoinBadge">--</span></div>
        <div class="dash-list" id="dwCoins"><div class="muted">Sin datos de mercado.</div></div>
        <div class="row" style="margin-top:12px">
          <button class="btn" data-goto="cripto"><svg class="ic"><use href="#i-coin"></use></svg> Ver cripto</button>
        </div>
      </section>

      <section class="card dash-card">
        <div class="card-head"><div><span class="tag">LittleFS</span><h2>Galeria</h2></div><span class="badge" id="dwImgCount">0</span></div>
        <div class="gallery-preview" id="dwGallery"><div class="gallery-empty">Sin imagenes</div></div>
        <div class="row" style="margin-top:12px">
          <button class="btn" data-goto="imagenes"><svg class="ic"><use href="#i-image"></use></svg> Ver galeria</button>
          <button class="btn" onclick="shot()"><svg class="ic"><use href="#i-camera"></use></svg> Captura</button>
        </div>
      </section>

      <section class="card dash-card">
        <div class="card-head"><div><span class="tag">ESP32-S3</span><h2>Sistema</h2></div><span class="badge ok" id="dwSysBadge">En linea</span></div>
        <div class="sys-mini">
          <div><span>WiFi</span><b id="stWifi">--</b></div>
          <div><span>IP</span><b id="stIp">--</b></div>
          <div><span>AP</span><b id="stAp">--</b></div>
          <div><span>Heap</span><b id="stHeap">--</b></div>
          <div><span>PSRAM</span><b id="stPsram">--</b></div>
          <div><span>Almacenamiento</span><b id="stStore">--</b></div>
          <div><span>Imagenes</span><b id="stImgs">--</b></div>
          <div><span>Uptime</span><b id="stUp">--</b></div>
        </div>
        <div class="row" style="margin-top:12px">
          <button class="btn" onclick="loadStatus()"><svg class="ic"><use href="#i-refresh"></use></svg> Actualizar</button>
        </div>
      </section>
    </div>

  </section>

  <section class="page" id="page-clima">
    <section class="card">
      <div class="card-head"><div><span class="tag">Ahora</span><h2 id="wxNowCity">Clima</h2></div><span class="badge" id="wxNowBadge">--</span></div>
      <div class="wx-now">
        <div class="wx-temp" id="wxNowTemp">--</div>
        <div><div class="wx-desc" id="wxNowDesc">Esperando datos</div><div class="wx-sub" id="wxNowMeta">--</div></div>
      </div>
      <div class="wx-forecast" id="wxNowForecast"></div>
      <div class="hint" id="wxNowUpdated">--</div>
    </section>
    <section class="card">
      <div class="card-head"><div><span class="tag">Open-Meteo</span><h2>Clima y prevision</h2></div><span class="badge ok">Sin API key</span></div>
      <label>Ciudad</label><input id="cCity" placeholder="San Salvador">
      <div class="row" style="margin-top:10px"><div class="field"><label>Latitud</label><input id="cLat" type="number" step="0.0001"></div><div class="field"><label>Longitud</label><input id="cLon" type="number" step="0.0001"></div></div>
      <div class="row" style="margin-top:10px"><div class="field"><label>Actualizar cada (min)</label><input id="cMin" type="number" min="2" max="60"></div><button class="btn" onclick="geocode()"><svg class="ic"><use href="#i-search"></use></svg> Buscar</button><button class="btn primary" onclick="saveWeather()"><svg class="ic"><use href="#i-check"></use></svg> Guardar clima</button></div>
      <div class="msg" id="cMsg"></div>
      <div class="hint">Fuente: Open-Meteo. Zona horaria automatica.</div>
    </section>
  </section>

  <section class="page" id="page-cripto">
    <section class="card">
      <div class="card-head"><div><span class="tag">CoinGecko</span><h2>Criptomonedas</h2></div><span class="badge ok">Mercado</span></div>
      <label>Monedas populares (max. 5)</label>
      <div class="coin-picker" id="coinPicker"></div>
      <div class="hint" id="coinHint">Toca para elegir. La primera sera la moneda principal.</div>
      <div class="row" style="margin-top:10px">
        <div class="field"><label>Divisa</label><select id="xCur"><option value="eur">EUR (euro)</option><option value="usd">USD (dolar)</option><option value="gbp">GBP (libra)</option></select></div>
        <div class="field"><label>Cada (segundos)</label><input id="xSec" type="number" min="30" max="600"></div>
      </div>
      <div class="row" style="margin-top:10px"><button class="btn primary" onclick="saveCrypto()"><svg class="ic"><use href="#i-check"></use></svg> Guardar cripto</button></div>
      <div class="msg" id="xMsg"></div>
      <div class="hint">Fuente: CoinGecko. Maximo 5 monedas; el orden marca la principal.</div>
    </section>
    <section class="card">
      <div class="card-head"><div><span class="tag">CoinGecko</span><h2>Mercado actual</h2></div><span class="badge" id="coinLive">--</span></div>
      <div class="coin-now" id="cryptoNow"></div>
    </section>
    <section class="card">
      <div class="card-head">
        <div><span class="tag">Historico</span><h2>Precio y volumen</h2></div>
        <div class="chart-tools"><select id="chartCoin" aria-label="Moneda"></select><span class="badge" id="chartBadge">24H</span></div>
      </div>
      <div class="chart-ranges" id="chartRanges">
        <button class="range-chip active" data-range="0">24H</button>
        <button class="range-chip" data-range="1">7D</button>
        <button class="range-chip" data-range="2">30D</button>
        <button class="range-chip" data-range="3">1A</button>
      </div>
      <div class="chart-wrap"><canvas id="priceChart"></canvas><div class="chart-empty" id="chartEmpty">Cargando historico...</div></div>
      <div class="chart-foot"><span id="chartStart">--</span><span id="chartVol">Volumen · CoinGecko</span><span id="chartEnd">--</span></div>
    </section>
  </section>

  <section class="page" id="page-imagenes">
    <section class="card">
      <div class="card-head"><div><span class="tag">LittleFS</span><h2>Imagenes</h2></div><span class="badge">JPG / PNG / GIF</span></div>
      <label>Archivos (max. 6 MB)</label>
      <div class="file-picker">
        <input id="files" class="file-input" type="file" accept=".jpg,.jpeg,.png,.gif" multiple onchange="filePicked(this,'filesInfo')">
        <label for="files" class="file-btn"><svg class="ic"><use href="#i-upload"></use></svg> Elegir imagenes</label>
        <span class="file-info" id="filesInfo">JPG, PNG o GIF · max. 6 MB</span>
      </div>
      <div class="row" style="margin-top:10px">
        <button class="btn primary" id="upBtn" onclick="uploadFiles()"><svg class="ic"><use href="#i-upload"></use></svg> Subir imagenes</button>
        <button class="btn" onclick="loadFiles()"><svg class="ic"><use href="#i-refresh"></use></svg> Actualizar lista</button>
      </div>
      <div class="bar"><i id="upBar"></i></div>
      <div class="msg" id="upMsg"></div>
      <div class="files" id="fileList"></div>
      <div class="hint">Recomendado 480x480. JPG/PNG se reducen a 480 px y se convierten a un formato compatible al subirlos; los GIF se mantienen animados. Si el panel se reinicia al subir archivos, usa una fuente de 5V/2A o un hub alimentado.</div>
    </section>
  </section>

  <section class="page" id="page-firmware">
    <div class="fw-grid">
      <section class="card">
        <div class="card-head"><div><span class="tag">Actualizacion OTA</span><h2>Subir firmware</h2></div><span class="badge">OTA &middot; app0/app1</span></div>
        <div class="status">
          <b>Version</b><span id="fwVer">--</span>
          <b>Particion</b><span id="fwPart">--</span>
          <b>Slot OTA</b><span id="fwSlot">--</span>
          <b>Tamano max</b><span id="fwMax">--</span>
        </div>
        <label style="margin-top:12px">Archivo .bin</label>
        <div class="file-picker">
          <input id="fwFile" class="file-input" type="file" accept=".bin" onchange="filePicked(this,'fwInfo')">
          <label for="fwFile" class="file-btn"><svg class="ic"><use href="#i-chip"></use></svg> Elegir .bin</label>
          <span class="file-info" id="fwInfo">Ningun archivo seleccionado</span>
        </div>
        <div class="row" style="margin-top:10px">
          <button class="btn primary" id="fwBtn" onclick="uploadFirmware()"><svg class="ic"><use href="#i-upload"></use></svg> Instalar firmware</button>
          <button class="btn" onclick="loadFirmware()"><svg class="ic"><use href="#i-refresh"></use></svg> Actualizar estado</button>
        </div>
        <div class="bar"><i id="fwBar"></i></div>
        <div class="msg" id="fwMsg"></div>
        <div class="hint">OTA dual app0/app1. No cortes la alimentacion. Usa una fuente de 5V/2A; con USB justo el panel puede reiniciarse. Si falla, recupera por USB-C con BOOT + RST. No hay recovery WiFi.</div>
      </section>
      <div class="fw-side">
        <section class="card">
          <div class="card-head"><div><span class="tag">Rescate</span><h2>Recuperacion por USB</h2></div><span class="badge">Sin recovery WiFi</span></div>
          <p class="muted">Si el OTA deja la placa sin arranque, se recupera por USB-C con el bootloader ROM.</p>
          <div class="steps">
            <div><b>1</b><span>Conecta USB-C y abre el puerto serie.</span></div>
            <div><b>2</b><span>Manten BOOT y pulsa RST para entrar en modo descarga.</span></div>
            <div><b>3</b><span>Flashea <code>firmware.bin</code> con PlatformIO o esptool.</span></div>
          </div>
          <p class="hint">Necesario si el OTA queda corrupto o la placa no arranca.</p>
        </section>
        <section class="card">
          <div class="card-head"><div><span class="tag">Decision</span><h2>Sin rollback</h2></div><span class="badge warn">Espacio</span></div>
          <p class="muted">Para reservar mas espacio a las imagenes no se guarda una version anterior. Si una actualizacion falla, la recuperacion es por USB.</p>
        </section>
      </div>
    </div>
  </section>

  <section class="page" id="page-ajustes">
    <div class="two-col">
      <section class="card">
        <div class="card-head"><div><span class="tag">Red</span><h2>WiFi</h2></div><span class="badge" id="wifiBadge">--</span></div>
        <label>Redes cercanas</label>
        <div class="row" style="margin-bottom:10px">
          <select id="wScan" onchange="pickWifi()"><option value="">Pulsa Buscar redes</option></select>
          <button class="btn" onclick="scanWifi()">Buscar</button>
        </div>
        <label>Red (SSID)</label><input id="wSsid" placeholder="Nombre de la red">
        <label>Contrasena</label><input id="wPass" type="password" placeholder="Contrasena">
        <div class="row" style="margin-top:12px">
          <button class="btn primary" onclick="connectWifi()"><svg class="ic"><use href="#i-wifi"></use></svg> Conectar y guardar</button>
          <button class="btn" onclick="forgetWifi()">Olvidar red</button>
        </div>
        <div class="msg" id="wMsg"></div>
        <div class="hint">La busqueda puede desconectar el panel unos segundos; la pagina reintenta sola. Tambien puedes usar el teclado tactil del panel. <button class="btn" style="height:26px;padding:0 8px;font-size:10px;margin-left:4px" onclick="openWifiScreen()">Abrir teclado</button></div>
      </section>
      <section class="card">
        <div class="card-head"><div><span class="tag">Sistema</span><h2>Panel</h2></div><span class="badge" id="verBadge">v1.2.0</span></div>
        <div class="status">
          <b>IP</b><span id="stIp2">--</span>
          <b>AP</b><span id="stAp2">--</span>
          <b>Web</b><span id="stWeb">--</span>
          <b>Firmware</b><span id="stVer">--</span>
          <b>Ultimo reset</b><span id="stReset">--</span>
          <b>Hardware</b><span>ESP32-S3 16 MB</span>
          <b>Pantalla</b><span>ST7701 480x480</span>
        </div>
        <label style="margin-top:12px">Brillo de pantalla</label>
        <div class="range-row">
          <input type="range" id="brightness" min="5" max="100" step="1" value="100" oninput="setBrightness(this.value,false)" onchange="setBrightness(this.value,true)">
          <span id="brightnessVal">100%</span>
        </div>
        <div class="row" style="margin-top:12px"><button class="btn" onclick="loadStatus()">Actualizar</button><button class="btn danger" onclick="reboot()">Reiniciar</button></div>
        <div class="hint">La web no tiene autenticacion. Usala solo en tu red local.</div>
      </section>
    </div>
    <section class="card">
      <div class="card-head"><div><span class="tag">Monitor IA</span><h2>Puente de OpenCode</h2></div><span class="badge" id="aiBadge">--</span></div>
      <div class="two-col">
        <div>
          <label>URL del puente</label><input id="aiUrl" placeholder="http://192.168.0.40:8787">
          <label>Token</label><input id="aiToken" type="password" placeholder="Dejar vacio para mantener el actual">
          <label>PIN de IA (4-8 digitos)</label><input id="aiPin" type="password" inputmode="numeric" maxlength="8" placeholder="Dejar vacio para mantener el actual">
        </div>
        <div>
          <label>Avisos</label>
          <label style="display:flex;gap:8px;align-items:center"><input type="checkbox" id="aiNotify" style="width:auto"> Badge en el dock</label>
          <div class="row" style="margin-top:12px">
            <button class="btn primary" onclick="saveAi()">Guardar IA</button>
            <button class="btn" onclick="openAiTab()">Abrir en el panel</button>
          </div>
          <div class="row" style="margin-top:8px"><button class="btn danger" onclick="clearAiToken()">Borrar token</button><button class="btn danger" onclick="clearAiPin()">Borrar PIN</button></div>
        </div>
      </div>
      <div class="msg" id="aiMsg"></div>
      <div class="hint">El monitor se ve solo en la pantalla del panel. El token no se devuelve en /api/config; dejalo vacio para conservar el actual.</div>
    </section>
    <section class="card">
      <div class="card-head"><div><span class="tag">Automatizacion</span><h2>Rotacion</h2></div></div>
      <div class="row">
        <div class="field"><label>Pantallas</label><select id="screenRot">
          <option value="0">Desactivado</option><option value="15">15 s</option><option value="30">30 s</option><option value="60">1 min</option><option value="300">5 min</option>
        </select></div>
        <div class="field"><label>Imagenes</label><select id="imgRot">
          <option value="0">Desactivado</option><option value="5">5 s</option><option value="10">10 s</option><option value="30">30 s</option><option value="60">1 min</option><option value="300">5 min</option>
        </select></div>
        <button class="btn primary" onclick="saveRotation()">Guardar rotacion</button>
      </div>
      <div class="msg" id="rotMsg"></div>
      <div class="hint">Pantallas: Clima &gt; Cripto &gt; Imagenes. En Imagenes se muestra una foto a pantalla completa.</div>
    </section>
  </section>
</main>
</div>

<svg class="sprite" aria-hidden="true">
<symbol id="i-grid" viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/></symbol>
<symbol id="i-cloud" viewBox="0 0 24 24"><path d="M12 3v2M5.6 5.6l1.4 1.4M3 12h2M18 12h2M17 5.6l-1.4 1.4"/><circle cx="12" cy="10" r="3.2"/><path d="M8.5 19a3.5 3.5 0 0 1-.4-7 5 5 0 0 1 9.6 1.2A3.5 3.5 0 0 1 17 19H8.5Z"/></symbol>
<symbol id="i-coin" viewBox="0 0 24 24"><circle cx="12" cy="12" r="8"/><path d="M9.5 9.5h3.2a2 2 0 1 1 0 4H9.5m0 0h3.8a2 2 0 1 1 0 4H9.5M12 6v2m0 9v2"/></symbol>
<symbol id="i-image" viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="2"/><circle cx="8.5" cy="9.5" r="1.5"/><path d="m21 15-5-5L5 21"/></symbol>
<symbol id="i-chip" viewBox="0 0 24 24"><rect x="6" y="6" width="12" height="12" rx="2"/><rect x="10" y="10" width="4" height="4" rx="1"/><path d="M9 3v3M15 3v3M9 18v3M15 18v3M3 9h3M3 15h3M18 9h3M18 15h3"/></symbol>
<symbol id="i-settings" viewBox="0 0 24 24"><path d="M4 6h16M4 12h16M4 18h16"/><circle cx="9" cy="6" r="2"/><circle cx="15" cy="12" r="2"/><circle cx="7" cy="18" r="2"/></symbol>
<symbol id="i-upload" viewBox="0 0 24 24"><path d="M12 16V4m0 0L7 9m5-5 5 5"/><path d="M4 16v3a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-3"/></symbol>
<symbol id="i-refresh" viewBox="0 0 24 24"><path d="M20 11a8 8 0 1 0-2.3 5.7M20 4v7h-7"/></symbol>
<symbol id="i-camera" viewBox="0 0 24 24"><path d="M4 8h3l1.5-2h7L17 8h3a1 1 0 0 1 1 1v9a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V9a1 1 0 0 1 1-1Z"/><circle cx="12" cy="13" r="4"/></symbol>
<symbol id="i-power" viewBox="0 0 24 24"><path d="M12 3v8M7.5 6.5a7 7 0 1 0 9 0"/></symbol>
<symbol id="i-search" viewBox="0 0 24 24"><circle cx="11" cy="11" r="6"/><path d="m16 16 4 4"/></symbol>
<symbol id="i-check" viewBox="0 0 24 24"><path d="m5 12 4 4L19 6"/></symbol>
<symbol id="i-wifi" viewBox="0 0 24 24"><path d="M2.5 8.5a15 15 0 0 1 19 0M5.5 12a10 10 0 0 1 13 0M8.5 15.5a5 5 0 0 1 7 0"/><circle cx="12" cy="19" r="1"/></symbol>
<symbol id="i-moon" viewBox="0 0 24 24"><path d="M20 14.5A8 8 0 0 1 9.5 4 8.5 8.5 0 1 0 20 14.5Z"/></symbol>
<symbol id="i-sun" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2M5 5l1.5 1.5M17.5 17.5 19 19M19 5l-1.5 1.5M6.5 17.5 5 19"/></symbol>
</svg>

<script src="/app.js"></script>
</body>
</html>)HTML";
