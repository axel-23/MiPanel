#pragma once

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="es" data-theme="dark">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MiPanel 4.0</title>
<style>
:root{--bg:#070b12;--bg2:#0b1220;--panel:rgba(16,24,38,.78);--panel2:#101826;--line:rgba(148,163,184,.14);--line2:rgba(148,163,184,.26);--text:#e8eef7;--muted:#94a3b8;--muted2:#64748b;--accent:#22d3ee;--accent2:#38bdf8;--green:#34d399;--red:#fb7185;--amber:#fbbf24;--font:ui-sans-serif,system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
[data-theme="light"]{--bg:#eef4fb;--bg2:#e3edf8;--panel:rgba(255,255,255,.86);--panel2:#fff;--line:rgba(15,23,42,.09);--line2:rgba(15,23,42,.18);--text:#0f172a;--muted:#5b6b82;--muted2:#7c8ca3;--accent:#0891b2;--accent2:#0284c7;--green:#059669;--red:#e11d48;--amber:#d97706}
*{box-sizing:border-box}
body{margin:0;min-height:100vh;background:var(--bg);color:var(--text);font-family:var(--font);font-size:14px}
.aurora{position:fixed;inset:0;z-index:-1;background:radial-gradient(40% 45% at 8% 0%,rgba(34,211,238,.14),transparent 70%),radial-gradient(35% 45% at 92% 4%,rgba(251,191,36,.08),transparent 70%),linear-gradient(180deg,var(--bg),var(--bg2))}
a{color:inherit;text-decoration:none}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer}
.ic{width:18px;height:18px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round;flex:0 0 auto}
.sprite{position:absolute;width:0;height:0;overflow:hidden}
.app{display:grid;grid-template-columns:240px minmax(0,1fr);min-height:100vh}
.sidebar{position:sticky;top:0;height:100vh;padding:20px 14px;border-right:1px solid var(--line);background:rgba(7,11,18,.45);backdrop-filter:blur(18px);display:flex;flex-direction:column;gap:18px}
[data-theme="light"] .sidebar{background:rgba(255,255,255,.55)}
.brand{display:flex;align-items:center;gap:10px;padding:2px 6px}
.brand-mark{width:38px;height:38px;border-radius:12px;display:grid;place-items:center;background:linear-gradient(135deg,var(--accent),var(--accent2));color:#04222a;font-weight:800;font-size:19px;box-shadow:0 10px 24px rgba(34,211,238,.28)}
.brand strong{display:block;font-size:15px}.brand small{display:block;color:var(--muted);font-size:10px;margin-top:1px}
.nav{display:flex;flex-direction:column;gap:5px}
.nav-item{display:flex;align-items:center;gap:10px;width:100%;padding:11px 12px;border:1px solid transparent;border-radius:11px;background:transparent;color:var(--muted);font-size:13px;font-weight:600;text-align:left;transition:.18s}
.nav-item:hover{color:var(--text);background:rgba(148,163,184,.07)}
.nav-item.active{color:var(--text);background:linear-gradient(90deg,rgba(34,211,238,.14),rgba(34,211,238,.03));border-color:rgba(34,211,238,.22);box-shadow:inset 3px 0 0 var(--accent)}
.nav-item.active .ic{color:var(--accent)}
.sidebar-foot{margin-top:auto}
.device-card{padding:13px;border-radius:15px;border:1px solid var(--line);background:var(--panel);box-shadow:0 14px 34px rgba(0,0,0,.12)}
.device-card .dot{display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--green);box-shadow:0 0 0 3px rgba(52,211,153,.13);margin-right:6px}
.device-card b{font-size:11px}.device-card small{display:block;color:var(--muted);font-size:9.5px;margin-top:3px}
.device-card .meter{margin-top:8px}
.main{min-width:0;padding:22px clamp(16px,3vw,34px) 38px}
.topbar{display:flex;align-items:flex-start;justify-content:space-between;gap:16px;margin-bottom:20px}
.eyebrow{display:block;margin:0;color:var(--accent);font-size:9px;font-weight:800;letter-spacing:.16em;text-transform:uppercase}
h1{margin:3px 0 0;font-size:26px;letter-spacing:-.04em}
.top-actions{display:flex;align-items:center;gap:7px;flex-wrap:wrap;justify-content:flex-end}
.pill{display:inline-flex;align-items:center;gap:6px;padding:6px 9px;border-radius:99px;border:1px solid var(--line);background:rgba(148,163,184,.06);color:var(--muted);font-size:10px;font-weight:600;white-space:nowrap}
.pill.on{color:var(--green);border-color:rgba(52,211,153,.25)}
.pill .dot{width:6px;height:6px;border-radius:50%;background:currentColor}
.icon-btn{width:34px;height:34px;border-radius:9px;border:1px solid var(--line);background:rgba(148,163,184,.05);color:var(--muted);display:grid;place-items:center}
.icon-btn:hover{color:var(--text);border-color:var(--line2)}
.page{display:none}.page.active{display:block;animation:pageIn .25s ease both}
@keyframes pageIn{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:none}}
.card{border:1px solid var(--line);border-radius:17px;background:var(--panel);box-shadow:0 18px 50px rgba(0,0,0,.10);backdrop-filter:blur(14px);padding:16px;margin-bottom:14px}
[data-theme="light"] .card{box-shadow:0 16px 40px rgba(15,23,42,.06)}
.card-head{display:flex;align-items:flex-start;justify-content:space-between;gap:12px;margin-bottom:12px}
.card h2{margin:2px 0 0;font-size:15px;letter-spacing:-.02em}
.tag{display:block;color:var(--accent);font-size:9px;font-weight:800;letter-spacing:.13em;text-transform:uppercase}
.badge{display:inline-flex;padding:4px 8px;border-radius:99px;border:1px solid var(--line);color:var(--muted);font-size:9.5px;font-weight:700;white-space:nowrap}
.badge.ok{color:var(--green);border-color:rgba(52,211,153,.25)}
.badge.warn{color:var(--amber);border-color:rgba(251,191,36,.28)}
.hero{display:flex;align-items:stretch;justify-content:space-between;gap:18px;padding:22px;border-radius:20px;border:1px solid var(--line);background:radial-gradient(70% 120% at 0% 0%,rgba(34,211,238,.16),transparent 60%),radial-gradient(60% 100% at 100% 100%,rgba(251,191,36,.10),transparent 65%),var(--panel);margin-bottom:14px;overflow:hidden}
.hero h2{margin:6px 0 8px;font-size:31px;line-height:1.05;letter-spacing:-.05em}
.grad{background:linear-gradient(90deg,var(--accent),var(--amber));-webkit-background-clip:text;background-clip:text;color:transparent}
.hero p{margin:0;max-width:620px;color:var(--muted);font-size:12.5px;line-height:1.55}
.hero-actions{display:flex;gap:8px;flex-wrap:wrap;margin-top:14px}
.hero-meta{display:flex;gap:16px;flex-wrap:wrap;margin-top:16px;color:var(--muted);font-size:10.5px}
.hero-meta b{color:var(--text);font-size:15px;font-variant-numeric:tabular-nums;margin-right:3px}
.hero-online{align-self:flex-start;display:flex;flex-direction:column;align-items:flex-end;gap:4px;color:var(--green);font-size:10px;white-space:nowrap}
.hero-online small{color:var(--muted);font-size:9.5px}
.quick-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.quick{display:flex;flex-direction:column;align-items:flex-start;gap:5px;padding:12px;border-radius:12px;border:1px solid var(--line);background:rgba(148,163,184,.035);color:var(--muted);font-size:10.5px;text-align:left}
.quick:hover{border-color:var(--line2);color:var(--text)}
.quick .ic{color:var(--accent)}
.dash-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px;margin-bottom:14px}
.dash-card{margin-bottom:0;min-width:0}
.wx-now{display:flex;align-items:center;gap:14px}
.wx-temp{font-size:46px;font-weight:800;line-height:1;letter-spacing:-.06em;font-variant-numeric:tabular-nums}
.wx-desc{font-size:14px;font-weight:700}
.wx-sub{color:var(--muted);font-size:10.5px;line-height:1.5;margin-top:3px}
.wx-forecast{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:14px}
.wx-day{padding:9px 8px;border-radius:12px;border:1px solid var(--line);background:rgba(148,163,184,.035);text-align:center;min-width:0}
.wx-day .d{color:var(--muted);font-size:9px;font-weight:700;text-transform:uppercase;letter-spacing:.08em;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.wx-day .i{font-size:22px;line-height:1.5}
.wx-day b{display:block;font-size:11.5px;font-variant-numeric:tabular-nums}
.wx-day small{display:block;color:var(--muted);font-size:9px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.dash-list{display:flex;flex-direction:column;gap:7px}
.dash-row{display:flex;align-items:center;gap:9px;padding:8px 9px;border-radius:10px;border:1px solid var(--line);background:rgba(148,163,184,.035)}
.dash-row .sym{width:34px;height:34px;border-radius:10px;display:grid;place-items:center;background:rgba(34,211,238,.10);color:var(--accent);font-size:10px;font-weight:800;flex:0 0 auto}
.dash-row .nm{flex:1;min-width:0}.dash-row .nm b{display:block;font-size:11.5px}.dash-row .nm span{display:block;color:var(--muted);font-size:9.5px}
.dash-row .price{text-align:right;font-size:12px;font-weight:700;font-variant-numeric:tabular-nums}
.dash-row .chg{width:62px;text-align:right;font-size:10.5px;font-weight:700}
.gallery-preview{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;min-height:98px}
.thumb{position:relative;display:block;aspect-ratio:1;border-radius:10px;overflow:hidden;border:1px solid var(--line);background:rgba(148,163,184,.06)}
.thumb img{width:100%;height:100%;object-fit:cover;display:block}
.thumb span{position:absolute;left:0;right:0;bottom:0;padding:4px 5px;font-size:8.5px;color:#fff;background:linear-gradient(transparent,rgba(0,0,0,.75));white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.gallery-empty{grid-column:1/-1;display:grid;place-items:center;min-height:98px;color:var(--muted);font-size:11px;border:1px dashed var(--line);border-radius:10px}
.sys-mini{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
.sys-mini div{padding:8px 9px;border-radius:10px;border:1px solid var(--line);background:rgba(148,163,184,.035);min-width:0}
.sys-mini span{display:block;color:var(--muted);font-size:9px;font-weight:700;text-transform:uppercase;letter-spacing:.08em}
.sys-mini b{display:block;font-size:11.5px;margin-top:2px;font-variant-numeric:tabular-nums;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.two-col{display:grid;grid-template-columns:1.1fr .9fr;gap:14px;align-items:start}
.field{display:flex;flex-direction:column;gap:5px;flex:1;min-width:110px}
label{color:var(--muted);font-size:10.5px;font-weight:600}
input,select,textarea{width:100%;height:36px;padding:0 10px;border:1px solid var(--line);border-radius:9px;background:var(--panel2);color:var(--text);font-size:12px;outline:none}
input:focus,select:focus{border-color:rgba(34,211,238,.55);box-shadow:0 0 0 3px rgba(34,211,238,.10)}
select{padding-right:26px}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:flex-end}
.row>*{flex:1;min-width:120px}
.row .btn{flex:0 0 auto;min-width:0}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:6px;height:36px;padding:0 12px;border-radius:9px;border:1px solid var(--line);background:rgba(148,163,184,.06);color:var(--text);font-size:11.5px;font-weight:650;transition:.18s}
.btn:hover{border-color:var(--line2);transform:translateY(-1px)}
.btn.primary{background:linear-gradient(135deg,var(--accent),var(--accent2));border-color:transparent;color:#04222a;box-shadow:0 10px 24px rgba(34,211,238,.20)}
.btn.danger{color:var(--red);border-color:rgba(251,113,133,.24);background:rgba(251,113,133,.06)}
.status{display:grid;grid-template-columns:1fr 1fr;gap:6px;font-size:12px}
.status b{color:var(--muted);font-weight:500}
.status span{color:var(--text);text-align:right;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.muted{color:var(--muted);font-size:11px;line-height:1.55}
.msg{min-height:15px;margin-top:7px;font-size:11px;color:var(--muted)}
.msg.ok{color:var(--green)}.msg.err{color:var(--red)}
.bar{height:7px;border-radius:99px;background:rgba(148,163,184,.14);overflow:hidden;margin-top:9px}
.bar i{display:block;width:0;height:100%;border-radius:inherit;background:linear-gradient(90deg,var(--accent),var(--accent2));transition:width .2s}
.files{margin-top:9px;max-height:260px;overflow:auto;border-top:1px solid var(--line)}
.coin-now{display:flex;flex-direction:column;gap:6px}
.coin-now-row{display:flex;align-items:center;gap:9px;padding:9px 10px;border-radius:10px;border:1px solid var(--line);background:rgba(148,163,184,.035)}
.coin-now-row .sym{width:36px;height:36px;border-radius:10px;display:grid;place-items:center;background:rgba(34,211,238,.10);color:var(--accent);font-size:10px;font-weight:800}
.coin-now-row .nm{flex:1;min-width:0}.coin-now-row .nm b{display:block;font-size:11.5px}.coin-now-row .nm span{display:block;color:var(--muted);font-size:9.5px}
.coin-now-row .price{text-align:right;font-size:12px;font-weight:700;font-variant-numeric:tabular-nums}
.coin-now-row .chg{width:64px;text-align:right;font-size:10.5px;font-weight:700}
.chart-tools{display:flex;align-items:center;gap:8px}
.chart-tools select{height:30px;padding:0 9px;border-radius:9px;border:1px solid var(--line);background:rgba(148,163,184,.06);font-size:11px;max-width:150px}
.chart-ranges{display:flex;gap:6px;flex-wrap:wrap;margin-top:4px}
.range-chip{height:28px;padding:0 14px;border-radius:99px;border:1px solid var(--line);background:rgba(148,163,184,.05);color:var(--muted);font-size:10.5px;font-weight:700}
.range-chip.active{background:var(--accent);border-color:transparent;color:#04222a}
.chart-wrap{position:relative;height:250px;margin-top:10px;border-radius:12px;overflow:hidden}
.chart-wrap canvas{display:block;width:100%;height:100%}
.chart-empty{position:absolute;inset:0;display:grid;place-items:center;color:var(--muted);font-size:11.5px;text-align:center;padding:16px}
.chart-empty.hide{display:none}
.chart-foot{display:flex;justify-content:space-between;gap:10px;margin-top:7px;color:var(--muted);font-size:9.5px}
@media(max-width:640px){.chart-wrap{height:220px}.chart-tools select{max-width:110px}}
.file{display:flex;align-items:center;gap:8px;padding:8px 0;border-bottom:1px solid var(--line);font-size:12px}
.file span{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.file button{height:28px;padding:0 8px;font-size:10px}
.hint{color:var(--muted);font-size:10.5px;line-height:1.5;margin-top:9px}
.fw-grid{display:grid;grid-template-columns:1.15fr .85fr;gap:14px;align-items:start}
.fw-side{display:flex;flex-direction:column;gap:14px}
.steps{display:flex;flex-direction:column;gap:7px;margin:10px 0}
.steps div{display:flex;align-items:flex-start;gap:8px}
.steps b{width:18px;height:18px;border-radius:50%;display:grid;place-items:center;background:rgba(34,211,238,.1);color:var(--accent);font-size:9px;flex:0 0 auto;margin-top:1px}
.steps span{color:var(--muted);font-size:10.5px;line-height:1.45}
code{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;font-size:10px;background:rgba(148,163,184,.1);padding:1px 5px;border-radius:5px}
.mini{font-size:9.5px;color:var(--muted)}
@media(max-width:1000px){.hero{flex-direction:column}.quick-grid{grid-template-columns:repeat(2,1fr)}.fw-grid,.two-col{grid-template-columns:1fr}}
@media(max-width:760px){.dash-grid{grid-template-columns:1fr}}
@media(max-width:900px){.app{grid-template-columns:1fr}.sidebar{position:static;height:auto;padding:13px 16px;border-right:0;border-bottom:1px solid var(--line);flex-direction:row;align-items:center;gap:12px;overflow-x:auto}.brand{flex:0 0 auto}.nav{flex-direction:row;flex:1;gap:2px;overflow-x:auto;padding-bottom:2px}.nav-item{width:auto;padding:8px 8px;gap:6px;font-size:11.5px;white-space:nowrap}.nav-item.active{box-shadow:inset 0 -2px 0 var(--accent)}.sidebar-foot{display:none}.main{padding:18px 16px 34px}.topbar{flex-direction:column;align-items:flex-start}.top-actions{width:100%;justify-content:flex-start}}
@media(max-width:640px){.top-actions .pill{display:none}.quick-grid,.status{grid-template-columns:1fr}.row{flex-direction:column;align-items:stretch}.row .btn{width:100%}.hero h2{font-size:26px}.nav-item span{display:none}.nav-item{padding:9px}}
</style>
</head>
<body>
<div class="aurora"></div>
<div class="app">
<aside class="sidebar">
  <a class="brand" href="/"><span class="brand-mark">M</span><span><strong>MiPanel</strong><small>Aurora UI &middot; 1.1</small></span></a>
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

    <section class="card">
      <div class="card-head"><div><span class="tag">Accesos</span><h2>Ir a</h2></div></div>
      <div class="quick-grid">
        <button class="quick" data-goto="clima"><svg class="ic"><use href="#i-cloud"></use></svg><b>Clima</b><span>Ciudad y prevision</span></button>
        <button class="quick" data-goto="cripto"><svg class="ic"><use href="#i-coin"></use></svg><b>Cripto</b><span>Monedas y divisa</span></button>
        <button class="quick" data-goto="imagenes"><svg class="ic"><use href="#i-image"></use></svg><b>Imagenes</b><span>Galeria LittleFS</span></button>
        <button class="quick" data-goto="firmware"><svg class="ic"><use href="#i-chip"></use></svg><b>Firmware</b><span>OTA y rescate USB</span></button>
        <button class="quick" data-goto="ajustes"><svg class="ic"><use href="#i-settings"></use></svg><b>Ajustes</b><span>WiFi y sistema</span></button>
      </div>
    </section>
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
      <label>Ciudad</label><input id="cCity" placeholder="Madrid">
      <div class="row" style="margin-top:10px"><div class="field"><label>Latitud</label><input id="cLat" type="number" step="0.0001"></div><div class="field"><label>Longitud</label><input id="cLon" type="number" step="0.0001"></div></div>
      <div class="row" style="margin-top:10px"><div class="field"><label>Actualizar cada (min)</label><input id="cMin" type="number" min="2" max="60"></div><button class="btn" onclick="geocode()"><svg class="ic"><use href="#i-search"></use></svg> Buscar</button><button class="btn primary" onclick="saveWeather()"><svg class="ic"><use href="#i-check"></use></svg> Guardar clima</button></div>
      <div class="msg" id="cMsg"></div>
      <div class="hint">Fuente: Open-Meteo. Zona horaria automatica.</div>
    </section>
  </section>

  <section class="page" id="page-cripto">
    <section class="card">
      <div class="card-head"><div><span class="tag">CoinGecko</span><h2>Criptomonedas</h2></div><span class="badge ok">Mercado</span></div>
      <label>IDs de CoinGecko (separados por coma)</label><input id="xCoins" placeholder="bitcoin,ethereum,solana">
      <datalist id="coinList"><option value="bitcoin"><option value="ethereum"><option value="solana"><option value="binancecoin"><option value="ripple"><option value="dogecoin"><option value="cardano"><option value="polkadot"><option value="litecoin"><option value="tron"><option value="chainlink"><option value="avalanche-2"><option value="toncoin"><option value="shiba-inu"></datalist>
      <div class="row" style="margin-top:10px">
        <div class="field"><label>Divisa</label><select id="xCur"><option value="eur">EUR (euro)</option><option value="usd">USD (dolar)</option><option value="gbp">GBP (libra)</option></select></div>
        <div class="field"><label>Cada (segundos)</label><input id="xSec" type="number" min="30" max="600"></div>
      </div>
      <div class="row" style="margin-top:10px"><button class="btn primary" onclick="saveCrypto()"><svg class="ic"><use href="#i-check"></use></svg> Guardar cripto</button></div>
      <div class="msg" id="xMsg"></div>
      <div class="hint">Fuente: CoinGecko. Ejemplos: bitcoin, ethereum, solana, dogecoin, ripple.</div>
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
      <input id="files" type="file" accept=".jpg,.jpeg,.png,.gif" multiple>
      <div class="row" style="margin-top:10px">
        <button class="btn primary" onclick="uploadFiles()"><svg class="ic"><use href="#i-upload"></use></svg> Subir imagenes</button>
        <button class="btn" onclick="loadFiles()"><svg class="ic"><use href="#i-refresh"></use></svg> Actualizar lista</button>
      </div>
      <div class="bar"><i id="upBar"></i></div>
      <div class="msg" id="upMsg"></div>
      <div class="files" id="fileList"></div>
      <div class="hint">Recomendado 480x480. Las animaciones GIF se reproducen en el visor del panel.</div>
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
        <input id="fwFile" type="file" accept=".bin">
        <div class="row" style="margin-top:10px">
          <button class="btn primary" onclick="uploadFirmware()"><svg class="ic"><use href="#i-upload"></use></svg> Instalar firmware</button>
          <button class="btn" onclick="loadFirmware()"><svg class="ic"><use href="#i-refresh"></use></svg> Actualizar estado</button>
        </div>
        <div class="bar"><i id="fwBar"></i></div>
        <div class="msg" id="fwMsg"></div>
        <div class="hint">OTA dual app0/app1. No cortes la alimentacion. Si falla, recupera por USB-C con BOOT + RST. No hay recovery WiFi.</div>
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
        <div class="card-head"><div><span class="tag">Red</span><h2>WiFi</h2></div><span class="badge ok">Conectado</span></div>
        <label>Red (SSID)</label><input id="wSsid" placeholder="Nombre de la red">
        <label>Contrasena</label><input id="wPass" type="password" placeholder="Contrasena">
        <div class="row" style="margin-top:12px">
          <button class="btn primary" onclick="connectWifi()"><svg class="ic"><use href="#i-wifi"></use></svg> Conectar y guardar</button>
          <button class="btn" onclick="forgetWifi()">Olvidar red</button>
        </div>
        <div class="msg" id="wMsg"></div>
        <div class="hint">Tambien puedes usar el teclado tactil del panel. <button class="btn" style="height:26px;padding:0 8px;font-size:10px;margin-left:4px" onclick="openWifiScreen()">Abrir teclado</button></div>
      </section>
      <section class="card">
        <div class="card-head"><div><span class="tag">Sistema</span><h2>Panel</h2></div><span class="badge">v1.1.0</span></div>
        <div class="status">
          <b>IP</b><span id="stIp2">--</span>
          <b>AP</b><span id="stAp2">--</span>
          <b>Web</b><span id="stWeb">--</span>
          <b>Firmware</b><span id="stVer">--</span>
          <b>Hardware</b><span>ESP32-S3 16 MB</span>
          <b>Pantalla</b><span>ST7701 480x480</span>
        </div>
        <div class="row" style="margin-top:12px"><button class="btn" onclick="loadStatus()">Actualizar</button><button class="btn danger" onclick="reboot()">Reiniciar</button></div>
        <div class="hint">La web no tiene autenticacion. Usala solo en tu red local.</div>
      </section>
    </div>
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

<script>
const $ = id => document.getElementById(id);
const setMsg = (id,txt,ok) => { const e=$(id); if(!e) return; e.textContent=txt; e.className='msg '+(ok?'ok':'err'); };
let cfg = {};
let cryptoSavePending=false, cryptoSaveAt=0, cryptoSaveSeq=0, lastCryptoSeq=0;
let chartRange=0, chartData=null, chartToken=0, chartDataAt=0;
const chartCache={};
const CHART_LABELS=['24H','7D','30D','1A'];
function fmtPrice(v){ const d=v>=10000?0:2; return new Intl.NumberFormat('en-US',{maximumFractionDigits:d,minimumFractionDigits:d}).format(v); }
async function api(url, opts){ const r=await fetch(url,opts); if(!r.ok) throw new Error('HTTP '+r.status); return r.json(); }
const pageMeta={dashboard:['Panel de control','Dashboard'],clima:['Datos meteorologicos','Clima'],cripto:['Mercado en vivo','Cripto'],imagenes:['Contenido en flash','Imagenes'],firmware:['Mantenimiento','Firmware'],ajustes:['Configuracion','Ajustes']};
function showPage(page){
  document.querySelectorAll('.nav-item').forEach(b=>b.classList.toggle('active',b.dataset.page===page));
  document.querySelectorAll('.page').forEach(p=>p.classList.toggle('active',p.id==='page-'+page));
  const m=pageMeta[page]||pageMeta.dashboard; $('pageEyebrow').textContent=m[0]; $('pageTitle').textContent=m[1];
  if(page==='firmware') loadFirmware();
  if(page==='dashboard') loadFiles();
  if(page==='cripto'){
    initChartCoins();
    if(chartData && Date.now()-chartDataAt<120000) renderChart(chartData);
    else loadChart(false);
  }
}
document.querySelectorAll('.nav-item').forEach(b=>b.addEventListener('click',()=>showPage(b.dataset.page)));
document.querySelectorAll('[data-goto]').forEach(b=>b.addEventListener('click',()=>showPage(b.dataset.goto)));
const root=document.documentElement;
try{ const t=localStorage.getItem('mipanel-theme'); if(t) root.dataset.theme=t; }catch(e){}
function syncTheme(){ const dark=root.dataset.theme!=='light'; const b=$('themeBtn'); if(b) b.innerHTML='<svg class="ic"><use href="#'+(dark?'i-sun':'i-moon')+'"></use></svg>'; }
function toggleTheme(){ root.dataset.theme=root.dataset.theme==='light'?'dark':'light'; try{localStorage.setItem('mipanel-theme',root.dataset.theme);}catch(e){} syncTheme(); if(chartData) renderChart(chartData); }
$('themeBtn').addEventListener('click',toggleTheme); syncTheme();

function fmtCompact(v){
  const n=Math.abs(v);
  if(n>=1e9) return (v/1e9).toFixed(2)+'B';
  if(n>=1e6) return (v/1e6).toFixed(2)+'M';
  if(n>=1e3) return (v/1e3).toFixed(2)+'K';
  return v.toFixed(0);
}
function fmtChartMoney(v,cur){
  const d=v>=1000?0:2;
  try{ return new Intl.NumberFormat('en-US',{style:'currency',currency:cur,maximumFractionDigits:d,minimumFractionDigits:d}).format(v); }
  catch(e){ return fmtPrice(v); }
}
function hexA(hex,a){
  let h=String(hex||'#22c55e').replace('#','');
  if(h.length===3) h=h.split('').map(x=>x+x).join('');
  const n=parseInt(h,16);
  return 'rgba('+((n>>16)&255)+','+((n>>8)&255)+','+(n&255)+','+a+')';
}
function roundRect(ctx,x,y,w,h,r){
  r=Math.min(r,w/2,h/2);
  ctx.beginPath();
  ctx.moveTo(x+r,y); ctx.lineTo(x+w-r,y); ctx.quadraticCurveTo(x+w,y,x+w,y+r);
  ctx.lineTo(x+w,y+h-r); ctx.quadraticCurveTo(x+w,y+h,x+w-r,y+h);
  ctx.lineTo(x+r,y+h); ctx.quadraticCurveTo(x,y+h,x,y+h-r);
  ctx.lineTo(x,y+r); ctx.quadraticCurveTo(x,y,x+r,y); ctx.closePath();
}
function chartIds(){ return (cfg.coins||'').split(',').map(s=>s.trim()).filter(Boolean); }
function initChartCoins(){
  const sel=$('chartCoin'); if(!sel) return;
  const ids=chartIds(), prev=sel.value;
  sel.innerHTML=ids.map(id=>'<option value="'+id+'">'+id.toUpperCase()+'</option>').join('');
  if(ids.includes(prev)) sel.value=prev;
  sel.style.display=ids.length>1?'':'none';
}
function showChartEmpty(txt,retry){
  const e=$('chartEmpty'), cv=$('priceChart');
  if(e){ e.textContent=txt; e.classList.remove('hide'); e.dataset.retry=retry?'1':''; e.style.cursor=retry?'pointer':'default'; }
  if(cv) cv.style.visibility='hidden';
}
function chartErrorText(err){
  if(!err) return 'Sin historico. Toca para reintentar.';
  if(err==='HTTP -1') return 'Sin conexion con CoinGecko. Toca para reintentar.';
  if(String(err).indexOf('429')>=0) return 'CoinGecko limito las peticiones. Toca para reintentar.';
  return 'Sin historico ('+err+'). Toca para reintentar.';
}
function fmtChartTime(ts,range){
  const d=new Date(ts*1000);
  if(range===0) return d.toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'});
  return d.toLocaleDateString([], {day:'numeric',month:'short'});
}
async function loadChart(force){
  const sel=$('chartCoin'), ids=chartIds();
  const id=(sel&&sel.value)||ids[0]||'';
  if(!id){ showChartEmpty('Configura una moneda en la seccion Cripto.'); return; }
  const key=id+':'+chartRange;
  if(!force && chartCache[key] && Date.now()-chartCache[key].at<120000){
    chartData=chartCache[key].data; chartDataAt=chartCache[key].at; renderChart(chartData); return;
  }
  const token=++chartToken;
  if(force) chartData=null;
  showChartEmpty('Cargando historico...');
  try{
    const d=await api('/api/history?id='+encodeURIComponent(id)+'&r='+chartRange);
    if(token!==chartToken) return;
    if(d.valid && d.points && d.points.length>1){ chartCache[key]={data:d,at:Date.now()}; chartData=d; chartDataAt=Date.now(); renderChart(d); return; }
    if(d.loading){ setTimeout(()=>{ if(token===chartToken) loadChart(false); },900); return; }
    if(d.error){ showChartEmpty(chartErrorText(d.error_text),true); return; }
    setTimeout(()=>{ if(token===chartToken) loadChart(false); },1200);
  }catch(e){ if(token===chartToken) showChartEmpty('Error de red al cargar el historico. Toca para reintentar.',true); }
}
function renderChart(d){
  const cv=$('priceChart'); if(!cv) return;
  const wrap=cv.parentElement; const W=wrap.clientWidth, H=wrap.clientHeight;
  if(!W||!H) return;
  const dpr=Math.min(2,window.devicePixelRatio||1);
  cv.width=Math.round(W*dpr); cv.height=Math.round(H*dpr);
  cv.style.width=W+'px'; cv.style.height=H+'px';
  const ctx=cv.getContext('2d'); ctx.setTransform(dpr,0,0,dpr,0,0); ctx.clearRect(0,0,W,H);

  const cs=getComputedStyle(root);
  const green=cs.getPropertyValue('--green').trim()||'#34d399';
  const red=cs.getPropertyValue('--red').trim()||'#fb7185';
  const muted=cs.getPropertyValue('--muted').trim()||'#94a3b8';
  const grid=cs.getPropertyValue('--line').trim()||'rgba(148,163,184,.14)';
  const panel=cs.getPropertyValue('--panel2').trim()||'#101826';
  const line=d.change>=0?green:red;

  const pts=(d.points||[]).map(Number), vols=(d.volumes||[]).map(Number), n=pts.length;
  if(n<2) return;
  let lo=Number(d.min), hi=Number(d.max);
  if(!isFinite(lo)||!isFinite(hi)||hi<=lo){ lo=Math.min(...pts); hi=Math.max(...pts); }
  if(hi<=lo) hi=lo+1;
  const pad=(hi-lo)*0.08; lo-=pad; hi+=pad;

  const padL=6, padR=64, padT=14, padB=22;
  const plotW=Math.max(40,W-padL-padR);
  const volH=Math.max(24,Math.min(40,H*0.16));
  const priceTop=padT, priceBottom=H-padB-volH-8;
  const volTop=priceBottom+8, volBottom=H-padB;
  const X=i=>padL+(i*(plotW)/(n-1));
  const Y=v=>priceBottom-((v-lo)/(hi-lo))*(priceBottom-priceTop);
  const last=Number(d.last!=null?d.last:pts[n-1]);

  ctx.font='10px ui-monospace,SFMono-Regular,Menlo,Consolas,monospace';
  ctx.textBaseline='middle';
  for(let k=0;k<=3;k++){
    const v=lo+(hi-lo)*k/3, y=Y(v);
    ctx.strokeStyle=grid; ctx.lineWidth=1; ctx.setLineDash([2,5]);
    ctx.beginPath(); ctx.moveTo(padL,y); ctx.lineTo(padL+plotW,y); ctx.stroke();
    if(k===0||k===3||Math.abs(y-Y(last))>20){
      ctx.fillStyle=muted; ctx.textAlign='right'; ctx.fillText(fmtCompact(v),W-2,y);
    }
  }
  ctx.setLineDash([]);

  const vmax=Number(d.vol_max)||0;
  if(vmax>0 && vols.length===n){
    const bw=Math.max(1,plotW/n*0.55);
    ctx.globalAlpha=0.32; ctx.fillStyle=muted;
    for(let i=0;i<n;i++){
      const vh=Math.max(1,vols[i]/vmax*volH);
      const x=Math.max(padL,Math.min(padL+plotW-bw,X(i)-bw/2));
      ctx.fillRect(x,volBottom-vh,bw,vh);
    }
    ctx.globalAlpha=1;
  }

  const x0=X(0), x1=X(n-1);
  ctx.beginPath(); ctx.moveTo(x0,Y(pts[0]));
  for(let i=1;i<n;i++) ctx.lineTo(X(i),Y(pts[i]));
  ctx.lineTo(x1,priceBottom); ctx.lineTo(x0,priceBottom); ctx.closePath();
  const grad=ctx.createLinearGradient(0,priceTop,0,priceBottom);
  grad.addColorStop(0,hexA(line,.34)); grad.addColorStop(1,hexA(line,0));
  ctx.fillStyle=grad; ctx.fill();

  const sy=Y(pts[0]);
  ctx.strokeStyle=muted; ctx.globalAlpha=.55; ctx.setLineDash([3,4]);
  ctx.beginPath(); ctx.moveTo(padL,sy); ctx.lineTo(padL+plotW,sy); ctx.stroke();
  ctx.setLineDash([]); ctx.globalAlpha=1;

  ctx.beginPath(); ctx.moveTo(x0,Y(pts[0]));
  for(let i=1;i<n;i++) ctx.lineTo(X(i),Y(pts[i]));
  ctx.strokeStyle=line; ctx.lineWidth=2; ctx.lineJoin='round'; ctx.lineCap='round'; ctx.stroke();

  const st=fmtCompact(pts[0]), sw=ctx.measureText(st).width;
  ctx.fillStyle=panel; ctx.globalAlpha=.92; ctx.fillRect(padL+2,sy-16,sw+8,13); ctx.globalAlpha=1;
  ctx.fillStyle=muted; ctx.textAlign='left'; ctx.textBaseline='bottom'; ctx.fillText(st,padL+6,sy-5);

  const ly=Y(last), label=fmtCompact(last);
  ctx.font='700 10px ui-monospace,SFMono-Regular,Menlo,Consolas,monospace';
  const bw2=ctx.measureText(label).width+14, bh=19;
  const bx=W-bw2-2, by=Math.max(1,Math.min(H-bh-1,ly-bh/2));
  roundRect(ctx,bx,by,bw2,bh,6); ctx.fillStyle=line; ctx.fill();
  ctx.fillStyle='#04222a'; ctx.textAlign='center'; ctx.textBaseline='middle';
  ctx.fillText(label,bx+bw2/2,by+bh/2+0.5);

  ctx.font='10px ui-monospace,SFMono-Regular,Menlo,Consolas,monospace';
  ctx.fillStyle=muted; ctx.textBaseline='alphabetic';
  const t0=Number(d.first_ts)||0, t1=Number(d.last_ts)||0;
  if(t0&&t1){
    for(let k=0;k<=2;k++){
      const t=t0+(t1-t0)*k/2, x=padL+plotW*k/2;
      ctx.textAlign=k===0?'left':(k===2?'right':'center');
      ctx.fillText(fmtChartTime(t,chartRange),x,H-6);
    }
  }
  cv.style.visibility='visible'; $('chartEmpty').classList.add('hide');
  const cur=(d.currency||'usd').toUpperCase();
  $('chartStart').textContent='Inicio '+fmtChartMoney(pts[0],cur);
  $('chartEnd').textContent='Ahora '+fmtChartMoney(last,cur);
  $('chartBadge').textContent=CHART_LABELS[chartRange];
}

function escHtml(s){
  return String(s==null?'':s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}
function wxIcon(code,day){
  const c=Number(code)||0;
  if(c===0) return day?'☀️':'🌙';
  if(c===1||c===2) return '🌤️';
  if(c===3) return '☁️';
  if(c===45||c===48) return '🌫️';
  if(c===51||c===53||c===55) return '🌦️';
  if(c===61||c===63||c===65) return '🌧️';
  if(c===71||c===73||c===75||c===77) return '🌨️';
  if(c===80||c===81||c===82) return '🌦️';
  if(c===85||c===86) return '🌨️';
  if(c===95||c===96||c===99) return '⛈️';
  return '🌡️';
}
function wxDayLabel(date){
  if(!date) return '--';
  const d=new Date(date+'T12:00:00');
  if(isNaN(d.getTime())) return date;
  return d.toLocaleDateString('es-ES',{weekday:'short',day:'numeric'});
}
function fmtWxTime(sec){
  if(!sec) return '--';
  return new Date(sec*1000).toLocaleTimeString([],{hour:'2-digit',minute:'2-digit'});
}
function wxForecastHtml(days){
  if(!days||!days.length) return '<div class="muted" style="grid-column:1/-1;padding:10px 0">Sin prevision.</div>';
  return days.slice(0,3).map(d=>`<div class="wx-day"><div class="d">${escHtml(wxDayLabel(d.date))}</div><div class="i">${wxIcon(d.code,true)}</div><b>${Math.round(d.tmax)}° / ${Math.round(d.tmin)}°</b><small>${escHtml(d.desc||'')}</small></div>`).join('');
}
function renderWeatherCards(s){
  const w=s.weather_now;
  const has=!!w;
  const city=has?(w.city||'Clima'):'Clima';
  const temp=has&&w.temp!=null?Math.round(w.temp)+'°':'--';
  const desc=has?(w.desc||'--'):'Sin datos';
  const feels=(has&&w.feels!=null)?Math.round(w.feels):'--';
  const hum=(has&&w.humidity!=null)?w.humidity:'--';
  const wind=(has&&w.wind!=null)?Math.round(w.wind):'--';
  const meta=has?`Sensacion ${feels}° · Humedad ${hum}% · Viento ${wind} km/h`:'--';
  const days=s.weather_days||[];
  const updated=has&&w.updated?'Actualizado '+fmtWxTime(w.updated):'Sin actualizacion';
  const badge=s.weather?'Actualizado':(s.weather_error?'Error':'--');
  const badgeCls='badge '+(s.weather?'ok':(s.weather_error?'warn':''));
  $('dwCity').textContent=city; $('dwTemp').textContent=temp; $('dwDesc').textContent=desc;
  $('dwMeta').textContent=meta; $('dwForecast').innerHTML=wxForecastHtml(days);
  $('dwBadge').textContent=badge; $('dwBadge').className=badgeCls;
  $('wxNowCity').textContent=city; $('wxNowTemp').textContent=temp; $('wxNowDesc').textContent=desc;
  $('wxNowMeta').textContent=meta; $('wxNowForecast').innerHTML=wxForecastHtml(days);
  $('wxNowBadge').textContent=badge; $('wxNowBadge').className=badgeCls;
  $('wxNowUpdated').textContent=updated;
}
function renderCoinCard(s){
  const list=s.coins_now||[], cur=(cfg.currency||'usd').toUpperCase();
  const badge=$('dwCoinBadge');
  badge.textContent=s.crypto_error?'Reintentando':(s.crypto?'En vivo':'--');
  badge.className='badge '+(s.crypto_error?'warn':(s.crypto?'ok':''));
  $('dwCoins').innerHTML=list.length?list.map(c=>{
    const ch=Number(c.change||0);
    return `<div class="dash-row"><span class="sym">${escHtml(c.symbol||'?')}</span><span class="nm"><b>${escHtml(c.symbol||'')}</b><span>${cur}</span></span><span class="price">${cur} ${fmtPrice(c.price||0)}</span><span class="chg ${ch>=0?'ok':'err'}">${ch>=0?'+':''}${ch.toFixed(2)}%</span></div>`;
  }).join(''):'<div class="muted">Sin datos de mercado.</div>';
}
function renderDashboardImages(files){
  const list=files||[];
  $('dwImgCount').textContent=list.length+' imagenes';
  if(!list.length){ $('dwGallery').innerHTML='<div class="gallery-empty">Sin imagenes</div>'; return; }
  $('dwGallery').innerHTML=list.slice(0,3).map(f=>{
    const u='/api/image?name='+encodeURIComponent(f.name);
    return `<a class="thumb" href="${u}" target="_blank" rel="noopener"><img src="${u}" alt="${escHtml(f.name)}"><span>${escHtml(f.name)}</span></a>`;
  }).join('');
}

async function loadStatus(){
  try{
    const s=await api('/api/status');
    const ip=s.wifi&&s.wifi.connected?s.wifi.ip:(s.ap||'--');
    $('stIp').textContent=ip; $('stAp').textContent=s.ap||'--';
    $('stWifi').textContent=s.wifi&&s.wifi.connected?(s.wifi.ssid+' ('+s.wifi.rssi+' dBm)'):'sin conectar';
    $('stHeap').textContent=((s.heap||0)/1024).toFixed(0)+' KB';
    $('stPsram').textContent=((s.psram||0)/1024).toFixed(0)+' KB';
    const store=((s.storage.used||0)/1048576).toFixed(1)+' / '+((s.storage.total||0)/1048576).toFixed(1)+' MB';
    $('stStore').textContent=store; $('stImgs').textContent=s.images||0; $('stUp').textContent=s.uptime||'--';
    $('bIp').textContent=ip; $('bWifi').innerHTML='<span class="dot"></span> WiFi: '+(s.wifi&&s.wifi.connected?'OK':'AP');
    $('bWifi').className='pill '+(s.wifi&&s.wifi.connected?'on':'');
    $('bWx').textContent='Clima: '+(s.weather?'OK':(s.weather_error?'error':'--')); $('bWx').className='pill '+(s.weather?'on':'');
    $('bCoin').textContent='Cripto: '+(s.crypto?'OK':(s.crypto_error?'error':'--')); $('bCoin').className='pill '+(s.crypto?'on':'');
    const list=s.coins_now||[]; const cur=(cfg.currency||'eur').toUpperCase();
    $('coinLive').textContent=s.crypto_error?'Reintentando':(s.crypto?'En vivo':'--');
    $('coinLive').className='badge '+(s.crypto_error?'warn':(s.crypto?'ok':''));
    $('cryptoNow').innerHTML=list.length?list.map(c=>`<div class="coin-now-row"><span class="sym">${c.symbol}</span><span class="nm"><b>${c.symbol}</b><span>${cur}</span></span><span class="price">${cur} ${fmtPrice(c.price)}</span><span class="chg ${c.change>=0?'ok':'err'}">${c.change>=0?'+':''}${c.change.toFixed(2)}%</span></div>`).join(''):'<div class="muted">Sin datos de mercado.</div>';
    if(s.crypto_seq!==undefined) lastCryptoSeq=s.crypto_seq;
    if(cryptoSavePending){
      if(s.crypto_error){ setMsg('xMsg','Guardado, pero CoinGecko no responde. Se reintentara.',false); cryptoSavePending=false; }
      else if(s.crypto_seq!==undefined && s.crypto_seq!==cryptoSaveSeq){ setMsg('xMsg','Cripto actualizado: '+list.length+' moneda(s).',true); cryptoSavePending=false; }
      else if(Date.now()-cryptoSaveAt>15000){ setMsg('xMsg','Guardado. La placa reintentara la actualizacion.',false); cryptoSavePending=false; }
    }
    $('sideIp').textContent=ip; $('sideWifi').textContent=s.wifi&&s.wifi.connected?(s.wifi.ssid+' '+(s.wifi.rssi||0)+' dBm'):'AP '+ (s.ap||'');
    $('sideStorage').textContent=store;
    const pct=s.storage&&s.storage.total?Math.min(100,(s.storage.used*100/s.storage.total)):0; $('sideStorageBar').style.width=pct+'%';
    const w=s.weather_now; $('heroTemp').textContent=(w&&w.temp!=null?Math.round(w.temp):'--')+'°';
    const c=s.coins_now&&s.coins_now.length?s.coins_now[0]:null; $('heroBtc').textContent=c?Math.round(c.price).toLocaleString('es-ES'):'--';
    $('heroImgs').textContent=s.images||0; $('heroIp').textContent=ip;
    $('stIp2').textContent=ip; $('stAp2').textContent=s.ap||'--'; $('stWeb').textContent='http://'+ip; $('stVer').textContent=s.version||'--';
    const online=s.wifi&&s.wifi.connected;
    $('dwSysBadge').textContent=online?'En linea':'AP';
    $('dwSysBadge').className='badge '+(online?'ok':'warn');
    renderWeatherCards(s);
    renderCoinCard(s);
  }catch(e){ console.log(e); }
}
async function loadConfig(){
  try{
    const c=await api('/api/config');
    cfg=c;
    $('cCity').value=c.city||''; $('cLat').value=c.lat; $('cLon').value=c.lon; $('cMin').value=c.weatherMin;
    $('xCoins').value=c.coins||''; $('xCur').value=c.currency||'eur'; $('xSec').value=c.cryptoSec;
    $('screenRot').value=String(c.screenSec!=null?c.screenSec:30);
    $('imgRot').value=String(c.slideSec!=null?c.slideSec:10);
    if(c.wifiSsid) $('wSsid').value=c.wifiSsid;
    initChartCoins();
    if(document.querySelector('.page.active')?.id==='page-cripto' && !chartData) loadChart(false);
  }catch(e){ console.log(e); }
}
async function postConfig(){
  const body={city:$('cCity').value.trim(),lat:parseFloat($('cLat').value),lon:parseFloat($('cLon').value),coins:$('xCoins').value.trim(),currency:$('xCur').value,weatherMin:parseInt($('cMin').value||'10'),cryptoSec:parseInt($('xSec').value||'120'),slideSec:parseInt($('imgRot').value||'10'),screenSec:parseInt($('screenRot').value||'30')};
  const r=await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
  const j=await r.json(); if(!j.ok) throw new Error(j.error||'Error');
}
async function saveWeather(){ try{ await postConfig(); setMsg('cMsg','Clima guardado. Actualizando...',true); loadStatus(); setTimeout(loadStatus,3500); }catch(e){ setMsg('cMsg',String(e),false); } }
async function saveCrypto(){
  try{
    await postConfig();
    cryptoSavePending=true; cryptoSaveAt=Date.now(); cryptoSaveSeq=lastCryptoSeq;
    setMsg('xMsg','Guardado. Actualizando precios...',true);
    initChartCoins(); loadChart(true);
    loadStatus(); setTimeout(loadStatus,2500); setTimeout(loadStatus,6000);
  }catch(e){ setMsg('xMsg',String(e),false); }
}
async function saveRotation(){ try{ await postConfig(); setMsg('rotMsg','Rotacion guardada.',true); }catch(e){ setMsg('rotMsg',String(e),false); } }
async function geocode(){
  const city=$('cCity').value.trim(); if(!city) return; setMsg('cMsg','Buscando...',true);
  try{ const j=await api('/api/geocode?city='+encodeURIComponent(city)); if(!j.ok) throw new Error('Ciudad no encontrada');
    $('cCity').value=j.name; $('cLat').value=j.lat.toFixed(4); $('cLon').value=j.lon.toFixed(4);
    setMsg('cMsg',j.name+', '+(j.country||'')+'  ('+j.lat.toFixed(2)+', '+j.lon.toFixed(2)+')',true);
  }catch(e){ setMsg('cMsg',String(e),false); }
}
async function connectWifi(){
  const ssid=$('wSsid').value.trim(); const pass=$('wPass').value; if(!ssid) return; setMsg('wMsg','Conectando a '+ssid+'...',true);
  try{ const r=await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({ssid,pass})}); const j=await r.json(); if(!j.ok) throw new Error(j.error||'Error'); setMsg('wMsg','Guardado. Si no conecta, revisa la clave.',true); loadStatus(); }
  catch(e){ setMsg('wMsg',String(e),false); }
}
async function forgetWifi(){ await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({forget:true})}); setMsg('wMsg','Red olvidada.',true); }
function shot(){ window.open('/screenshot.bmp?_='+Date.now(),'_blank'); }
async function openWifiScreen(){ setMsg('wMsg','Abriendo teclado en el panel...',true); try{ await fetch('/api/wifiscreen'); setMsg('wMsg','Teclado abierto en el panel.',true); }catch(e){ setMsg('wMsg',String(e),false); } }
async function loadFiles(){
  try{ const j=await api('/api/files'); const box=$('fileList'); box.innerHTML='';
    renderDashboardImages(j.files);
    if(!j.files.length){ box.innerHTML='<div class="muted" style="padding:10px 0">Sin imagenes.</div>'; return; }
    for(const f of j.files){ const d=document.createElement('div'); d.className='file'; const s=document.createElement('span'); s.textContent=f.name+'  ('+(f.size/1024).toFixed(1)+' KB)';
      const v=document.createElement('button'); v.className='btn'; v.textContent='Ver'; v.onclick=()=>showFile(f.name);
      const b=document.createElement('button'); b.className='btn danger'; b.textContent='Borrar'; b.onclick=()=>deleteFile(f.name);
      d.appendChild(s); d.appendChild(v); d.appendChild(b); box.appendChild(d); }
  }catch(e){ console.log(e); }
}
async function showFile(name){ try{ const j=await api('/api/show?name='+encodeURIComponent(name)); if(!j.ok) setMsg('upMsg','Error al mostrar: '+(j.error||'desconocido'),false); else setMsg('upMsg','Mostrando '+j.name,true); loadStatus(); }catch(e){ setMsg('upMsg',String(e),false); } }
async function deleteFile(name){ if(!confirm('Borrar '+name+'?')) return; await fetch('/api/delete?name='+encodeURIComponent(name),{method:'POST'}); loadFiles(); loadStatus(); }
async function uploadFiles(){
  const input=$('files'); const files=Array.from(input.files||[]); if(!files.length){ setMsg('upMsg','Selecciona al menos una imagen.',false); return; }
  const bar=$('upBar'); bar.style.width='0'; setMsg('upMsg','Subiendo 0/'+files.length,true);
  for(let i=0;i<files.length;i++){ const fd=new FormData(); fd.append('file',files[i],files[i].name);
    try{ const r=await fetch('/upload',{method:'POST',body:fd}); const j=await r.json(); if(!j.ok) throw new Error(j.error||'Error subiendo '+files[i].name); }
    catch(e){ setMsg('upMsg',String(e),false); return; }
    bar.style.width=Math.round((i+1)*100/files.length)+'%'; setMsg('upMsg','Subiendo '+(i+1)+'/'+files.length,true); }
  input.value=''; setMsg('upMsg','Subida completada.',true); loadFiles(); loadStatus();
}
async function loadFirmware(){ try{ const f=await api('/api/firmware'); $('fwVer').textContent=f.version||'--'; $('fwPart').textContent=f.running||'--'; $('fwSlot').textContent=f.next||'--'; $('fwMax').textContent=f.ota_size?(f.ota_size/1048576).toFixed(1)+' MB':'--'; }catch(e){ console.log(e); } }
function uploadFirmware(){
  const input=$('fwFile'); const file=input.files&&input.files[0];
  if(!file){ setMsg('fwMsg','Selecciona un firmware .bin.',false); return; }
  if(!/\.bin$/i.test(file.name)){ setMsg('fwMsg','El archivo debe ser .bin.',false); return; }
  if(file.size>3*1024*1024){ setMsg('fwMsg','El firmware supera 3 MB.',false); return; }
  if(!confirm('Instalar '+file.name+'?\n\nLa placa se reiniciara. No cortes la alimentacion.')) return;
  const bar=$('fwBar'); bar.style.width='0'; setMsg('fwMsg','Subiendo firmware...',true);
  const xhr=new XMLHttpRequest(); xhr.open('POST','/firmware');
  xhr.upload.onprogress=e=>{ if(!e.lengthComputable) return; const p=Math.round(e.loaded*100/e.total); bar.style.width=p+'%'; setMsg('fwMsg','Subiendo '+p+'%',true); };
  xhr.onload=()=>{ try{ const j=JSON.parse(xhr.responseText||'{}'); if(j.ok){ bar.style.width='100%'; setMsg('fwMsg','Instalado. Reiniciando...',true); } else setMsg('fwMsg',j.error||('Error HTTP '+xhr.status),false); }catch(e){ setMsg('fwMsg','Respuesta invalida',false); } };
  xhr.onerror=()=>setMsg('fwMsg','Error de red durante la subida.',false);
  const fd=new FormData(); fd.append('firmware',file,file.name); xhr.send(fd);
}
async function reboot(){ if(!confirm('Reiniciar el panel?')) return; await fetch('/api/reboot',{method:'POST'}); }
$('chartRanges').addEventListener('click',e=>{
  const b=e.target.closest('.range-chip'); if(!b) return;
  chartRange=parseInt(b.dataset.range||'0',10);
  document.querySelectorAll('.range-chip').forEach(x=>x.classList.toggle('active',x===b));
  loadChart(false);
});
$('chartCoin').addEventListener('change',()=>loadChart(false));
$('chartEmpty').addEventListener('click',()=>{ if($('chartEmpty').dataset.retry==='1') loadChart(false); });
window.addEventListener('resize',()=>{ if(chartData) renderChart(chartData); });
async function boot(){
  await loadConfig();
  await loadStatus();
  await loadFiles();
  setInterval(loadStatus,5000);
}
boot();
</script>
</body>
</html>)HTML";
