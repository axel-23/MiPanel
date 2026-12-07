#pragma once

static const char WEB_CSS[] PROGMEM = R"CSS(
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
.btn:disabled{opacity:.55;cursor:not-allowed;transform:none;box-shadow:none}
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
.file .fname{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.file .fsize{flex:0 0 88px;text-align:right;color:var(--muted);font-variant-numeric:tabular-nums;white-space:nowrap}
.file button{height:28px;min-width:56px;padding:0 8px;font-size:10px}
.file-picker{display:flex;align-items:center;gap:10px;flex-wrap:wrap;padding:10px;border:1px dashed var(--line);border-radius:12px;background:rgba(148,163,184,.035)}
.file-input{position:absolute;width:1px;height:1px;opacity:0;overflow:hidden;pointer-events:none}
.file-btn{display:inline-flex;align-items:center;justify-content:center;gap:6px;height:34px;padding:0 12px;border-radius:9px;border:1px solid var(--line);background:rgba(148,163,184,.06);color:var(--text);font-size:11.5px;font-weight:650;cursor:pointer;transition:.18s}
.file-btn:hover{border-color:var(--line2);transform:translateY(-1px)}
.file-btn .ic{color:var(--accent)}
.file-info{color:var(--muted);font-size:11px;flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.range-row{display:flex;align-items:center;gap:10px;margin-top:8px}
.range-row input[type=range]{flex:1}
#brightnessVal{width:44px;text-align:right;font-size:11px;color:var(--muted);font-variant-numeric:tabular-nums;white-space:nowrap}
input[type=range]{height:28px;padding:0;border:0;border-radius:99px;background:transparent;accent-color:var(--accent);cursor:pointer}
input[type=range]:focus{box-shadow:none}
html{scrollbar-width:thin;scrollbar-color:rgba(148,163,184,.42) transparent}
::-webkit-scrollbar{width:10px;height:10px}
::-webkit-scrollbar-track{background:transparent}
::-webkit-scrollbar-thumb{background:rgba(148,163,184,.38);border:2px solid transparent;border-radius:99px;background-clip:padding-box}
::-webkit-scrollbar-thumb:hover{background:rgba(148,163,184,.6);background-clip:padding-box}
::-webkit-scrollbar-thumb:active{background:rgba(34,211,238,.55);background-clip:padding-box}
::-webkit-scrollbar-corner{background:transparent}
.coin-picker{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
.coin-chip{display:inline-flex;align-items:center;gap:7px;height:34px;padding:0 12px;border-radius:999px;border:1px solid var(--line);background:rgba(148,163,184,.05);color:var(--muted);font-size:11px;cursor:pointer;transition:.18s}
.coin-chip:hover{border-color:var(--line2);color:var(--text)}
.coin-chip .sym{font-weight:800;color:var(--text)}
.coin-chip.sel{border-color:rgba(34,211,238,.55);background:rgba(34,211,238,.12);color:var(--text);box-shadow:0 0 0 3px rgba(34,211,238,.08)}
.coin-chip.sel::after{content:'✓';font-weight:800;color:var(--accent)}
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
)CSS";
