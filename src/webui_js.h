#pragma once

static const char WEB_JS[] PROGMEM = R"JS(
const $ = id => document.getElementById(id);
const setMsg = (id,txt,ok) => { const e=$(id); if(!e) return; e.textContent=txt; e.className='msg '+(ok?'ok':'err'); };
let cfg = {};
let statusBusy = false, filesBusy = false, uploadBusy = false, fwBusy = false;
let brTimer = 0, brValue = 100;
const POPULAR_COINS = [
  {id:'bitcoin',sym:'BTC',name:'Bitcoin'}, {id:'ethereum',sym:'ETH',name:'Ethereum'},
  {id:'solana',sym:'SOL',name:'Solana'}, {id:'binancecoin',sym:'BNB',name:'BNB'},
  {id:'ripple',sym:'XRP',name:'XRP'}, {id:'cardano',sym:'ADA',name:'Cardano'},
  {id:'dogecoin',sym:'DOGE',name:'Dogecoin'}, {id:'polkadot',sym:'DOT',name:'Polkadot'},
  {id:'chainlink',sym:'LINK',name:'Chainlink'}, {id:'avalanche-2',sym:'AVAX',name:'Avalanche'},
  {id:'tron',sym:'TRX',name:'TRON'}, {id:'litecoin',sym:'LTC',name:'Litecoin'},
  {id:'polygon-ecosystem-token',sym:'POL',name:'Polygon'}, {id:'shiba-inu',sym:'SHIB',name:'Shiba Inu'},
  {id:'uniswap',sym:'UNI',name:'Uniswap'}, {id:'bitcoin-cash',sym:'BCH',name:'Bitcoin Cash'},
  {id:'stellar',sym:'XLM',name:'Stellar'}, {id:'monero',sym:'XMR',name:'Monero'}
];
let coinSel = [];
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
  if(range===0){
    const t=d.toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'});
    const sameDay=d.toDateString()===new Date().toDateString();
    return sameDay?t:(d.toLocaleDateString([], {day:'numeric',month:'short'})+' '+t);
  }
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
  if(statusBusy) return;  // evita apilar peticiones si la placa tarda
  statusBusy = true;
  const ctl = new AbortController();
  const timeout = setTimeout(()=>ctl.abort(), 8000);
  try{
    const s=await api('/api/status',{signal:ctl.signal});
    const ip=s.wifi&&s.wifi.connected?s.wifi.ip:(s.ap||'--');
    $('stIp').textContent=ip; $('stAp').textContent=s.ap||'--';
    $('stWifi').textContent=s.wifi&&s.wifi.connected?(s.wifi.ssid+' ('+s.wifi.rssi+' dBm)'):'sin conectar';
    const wOn=s.wifi&&s.wifi.connected;
    const wb=$('wifiBadge'); if(wb){ wb.textContent=wOn?'Conectado':'Sin conectar'; wb.className='badge '+(wOn?'ok':'warn'); }
    const vb=$('verBadge'); if(vb) vb.textContent=s.version?'v'+s.version:'--';
    $('stHeap').textContent=((s.heap||0)/1024).toFixed(0)+' KB';
    $('stPsram').textContent=((s.psram||0)/1024).toFixed(0)+' KB';
    const store=((s.storage.used||0)/1048576).toFixed(1)+' / '+((s.storage.total||0)/1048576).toFixed(1)+' MB';
    $('stStore').textContent=store; $('stImgs').textContent=s.images||0; $('stUp').textContent=s.uptime||'--';
    const bEl=$('brightness');
    if(bEl && !bEl.matches(':active')){
      const bv=s.brightness!=null?s.brightness:100;
      bEl.value=bv;
      const bl=$('brightnessVal'); if(bl) bl.textContent=bv+'%';
    }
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
    const sr=$('stReset'); if(sr) sr.textContent=s.reset_reason_text||'--';
    const online=s.wifi&&s.wifi.connected;
    $('dwSysBadge').textContent=online?'En linea':'AP';
    $('dwSysBadge').className='badge '+(online?'ok':'warn');
    renderWeatherCards(s);
    renderCoinCard(s);
  }catch(e){ console.log(e); }
  finally{ clearTimeout(timeout); statusBusy = false; }
}
function fmtSize(b){
  if(b>=1048576) return (b/1048576).toFixed(1)+' MB';
  if(b>=1024) return (b/1024).toFixed(0)+' KB';
  return b+' B';
}
function setBrightness(v, save){
  v = parseInt(v, 10); if (isNaN(v)) return;
  brValue = v;
  const lab = $('brightnessVal'); if (lab) lab.textContent = v + '%';
  if (save) {
    if (brTimer) { clearTimeout(brTimer); brTimer = 0; }
    fetch('/api/brightness?v=' + v + '&save=1').catch(()=>{});
    return;
  }
  if (brTimer) return;
  brTimer = setTimeout(() => {
    brTimer = 0;
    fetch('/api/brightness?v=' + brValue).catch(()=>{});
  }, 120);
}
function filePicked(input, infoId){
  const el=$(infoId); if(!el) return;
  const n=input.files?input.files.length:0;
  if(!n){ el.textContent='Ningun archivo seleccionado'; return; }
  if(n===1){ const f=input.files[0]; el.textContent=f.name+' · '+fmtSize(f.size); return; }
  let total=0; for(const f of input.files) total+=f.size;
  el.textContent=n+' archivos · '+fmtSize(total);
}
function coinChip(id, label, sym){
  const b=document.createElement('button');
  b.type='button';
  b.className='coin-chip'+(coinSel.includes(id)?' sel':'');
  b.innerHTML='<span class="sym">'+(sym||label)+'</span><span>'+(label||id)+'</span>';
  b.onclick=()=>toggleCoin(id);
  return b;
}
function renderCoinPicker(){
  const box=$('coinPicker'); if(!box) return;
  box.innerHTML='';
  for(const c of POPULAR_COINS) box.appendChild(coinChip(c.id,c.name,c.sym));
  for(const id of coinSel){
    if(POPULAR_COINS.some(c=>c.id===id)) continue;
    box.appendChild(coinChip(id,id,id.slice(0,4).toUpperCase()));
  }
  const hint=$('coinHint');
  if(hint){
    const names=coinSel.map(id=>{ const c=POPULAR_COINS.find(x=>x.id===id); return c?c.sym:id; });
    hint.textContent=coinSel.length?(coinSel.length+'/5 · '+names.join(' > ')):'Elige al menos una moneda. La primera sera la principal.';
  }
}
function toggleCoin(id){
  const i=coinSel.indexOf(id);
  if(i>=0) coinSel.splice(i,1);
  else {
    if(coinSel.length>=5){ setMsg('xMsg','Maximo 5 monedas. Quita una primero.',false); return; }
    coinSel.push(id);
  }
  setMsg('xMsg','',true);
  renderCoinPicker();
}
async function loadConfig(){
  try{
    const c=await api('/api/config');
    cfg=c;
    $('cCity').value=c.city||''; $('cLat').value=c.lat; $('cLon').value=c.lon; $('cMin').value=c.weatherMin;
    $('xCur').value=c.currency||'eur'; $('xSec').value=c.cryptoSec;
    const bv=c.brightness!=null?c.brightness:100;
    const bEl=$('brightness'); if(bEl) bEl.value=bv;
    const bl=$('brightnessVal'); if(bl) bl.textContent=bv+'%';
    coinSel = String(c.coins||'').split(',').map(s=>s.trim()).filter(Boolean).slice(0,5);
    renderCoinPicker();
    $('screenRot').value=String(c.screenSec!=null?c.screenSec:30);
    $('imgRot').value=String(c.slideSec!=null?c.slideSec:10);
    if(c.wifiSsid) $('wSsid').value=c.wifiSsid;
    if($('aiUrl')) $('aiUrl').value=c.aiUrl||'';
    if($('aiNotify')) $('aiNotify').checked=c.aiNotify!==false;
    if($('aiToken')) $('aiToken').value='';
    if($('aiPin')) $('aiPin').value='';
    aiBadgeSet(!!c.aiConfigured);
    initChartCoins();
    if(document.querySelector('.page.active')?.id==='page-cripto' && !chartData) loadChart(false);
  }catch(e){ console.log(e); }
}
async function postConfig(extra={}){
  const body={city:$('cCity').value.trim(),lat:parseFloat($('cLat').value),lon:parseFloat($('cLon').value),coins:(coinSel.length?coinSel.join(','):(cfg.coins||'')),currency:$('xCur').value,weatherMin:parseInt($('cMin').value||'10'),cryptoSec:parseInt($('xSec').value||'120'),slideSec:parseInt($('imgRot').value||'10'),screenSec:parseInt($('screenRot').value||'30')};
  if($('aiUrl')) body.aiUrl=$('aiUrl').value.trim();
  if($('aiNotify')) body.aiNotify=$('aiNotify').checked;
  const aiToken=$('aiToken')?$('aiToken').value.trim():'';
  if(aiToken) body.aiToken=aiToken;
  const aiPin=$('aiPin')?$('aiPin').value.trim():'';
  if(aiPin) body.aiPin=aiPin;
  Object.assign(body, extra||{});
  if(body.aiTokenClear) delete body.aiToken;
  if(body.aiPinClear) delete body.aiPin;
  const r=await fetch('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
  const j=await r.json(); if(!j.ok) throw new Error(j.error||'Error');
}
function aiBadgeSet(configured){ const b=$('aiBadge'); if(!b) return; b.textContent=configured?'Token OK':'Sin token'; b.className='badge '+(configured?'ok':'warn'); }
async function saveAi(){
  try{
    const typed=$('aiToken')?$('aiToken').value.trim():'';
    const typedPin=$('aiPin')?$('aiPin').value.trim():'';
    await postConfig();
    if($('aiToken')) $('aiToken').value='';
    if($('aiPin')) $('aiPin').value='';
    if(cfg){ cfg.aiUrl=$('aiUrl')?$('aiUrl').value.trim():cfg.aiUrl; cfg.aiNotify=$('aiNotify')?$('aiNotify').checked:cfg.aiNotify; cfg.aiConfigured=!!typed||!!cfg.aiConfigured; cfg.aiPinConfigured=!!typedPin||!!cfg.aiPinConfigured; aiBadgeSet(cfg.aiConfigured); }
    setMsg('aiMsg','Monitor IA guardado.',true);
  }catch(e){ setMsg('aiMsg',String(e),false); }
}
async function openAiTab(){
  try{ await fetch('/api/tab?n=3'); setMsg('aiMsg','Monitor abierto en el panel.',true); }
  catch(e){ setMsg('aiMsg',String(e),false); }
}
async function clearAiToken(){
  if(!confirm('Borrar el token del puente?')) return;
  try{
    await postConfig({aiTokenClear:true});
    if($('aiToken')) $('aiToken').value='';
    if(cfg){ cfg.aiConfigured=false; aiBadgeSet(false); }
    setMsg('aiMsg','Token borrado.',true);
  }catch(e){ setMsg('aiMsg',String(e),false); }
}
async function clearAiPin(){
  if(!confirm('Borrar el PIN de la IA?')) return;
  try{
    await postConfig({aiPinClear:true});
    if($('aiPin')) $('aiPin').value='';
    if(cfg) cfg.aiPinConfigured=false;
    setMsg('aiMsg','PIN borrado.',true);
  }catch(e){ setMsg('aiMsg',String(e),false); }
}
async function saveWeather(){ try{ await postConfig(); setMsg('cMsg','Clima guardado. Actualizando...',true); loadStatus(); setTimeout(loadStatus,3500); }catch(e){ setMsg('cMsg',String(e),false); } }
async function saveCrypto(){
  if(!coinSel.length){ setMsg('xMsg','Elige al menos una moneda.',false); return; }
  try{
    await postConfig();
    cfg.coins=coinSel.join(',');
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
let wifiScanBusy=false;
function fillWifiScan(nets){
  const sel=$('wScan'); if(!sel) return;
  sel.innerHTML='';
  const ph=document.createElement('option'); ph.value='';
  ph.textContent=nets.length?('Elige una red ('+nets.length+')'):'No se encontraron redes';
  sel.appendChild(ph);
  for(const n of nets){
    const o=document.createElement('option');
    o.value=n.ssid; o.textContent=n.ssid+'  ('+n.rssi+' dBm)'+(n.secure?'':'  abierta');
    sel.appendChild(o);
  }
}
function finishWifiScan(){ wifiScanBusy=false; const sel=$('wScan'); if(sel) sel.disabled=false; }
async function scanWifi(){
  const sel=$('wScan'); if(!sel || wifiScanBusy) return;
  wifiScanBusy=true; sel.disabled=true;
  sel.innerHTML='<option value="">Buscando...</option>';
  setMsg('wMsg','Buscando redes...',true);
  // El escaneo pausa el AP: la respuesta puede perderse, por eso luego se
  // consulta el resultado con reintentos hasta que vuelva la conexion.
  try{
    const ctl=new AbortController(); const t=setTimeout(()=>ctl.abort(),2500);
    await fetch('/api/wifi/scan?force=1',{signal:ctl.signal});
    clearTimeout(t);
  }catch(e){}
  pollWifiScan(0);
}
async function pollWifiScan(attempt){
  if(attempt>30){ setMsg('wMsg','La busqueda tardo demasiado. Pulsa Buscar de nuevo.',false); finishWifiScan(); return; }
  try{
    const ctl=new AbortController(); const t=setTimeout(()=>ctl.abort(),3000);
    const r=await fetch('/api/wifi/scan/result',{signal:ctl.signal}); clearTimeout(t);
    const j=await r.json();
    if(j.running){ setTimeout(()=>pollWifiScan(attempt+1),1200); return; }
    if(r.status===503){ setMsg('wMsg',j.error||'No se pudo buscar redes. Pulsa Buscar de nuevo.',false); finishWifiScan(); return; }
    if(!j.ok) throw new Error(j.error||('HTTP '+r.status));
    const nets=j.networks||[];
    fillWifiScan(nets);
    setMsg('wMsg',nets.length?('Redes encontradas: '+nets.length+'. Elige una.'):'No se encontraron redes. Acerca el panel al router.',nets.length>0);
    finishWifiScan();
  }catch(e){
    // Durante el escaneo el AP puede cortarse unos segundos: reintentar.
    setTimeout(()=>pollWifiScan(attempt+1),1500);
  }
}
function pickWifi(){
  const v=$('wScan').value; if(!v) return;
  $('wSsid').value=v;
  const p=$('wPass'); if(p){ p.value=''; p.focus(); }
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
  if(filesBusy) return;  // evita apilar peticiones si la placa tarda
  filesBusy = true;
  const ctl = new AbortController();
  const timeout = setTimeout(()=>ctl.abort(), 8000);
  try{ const j=await api('/api/files',{signal:ctl.signal}); const box=$('fileList'); box.innerHTML='';
    renderDashboardImages(j.files);
    if(!j.files.length){ box.innerHTML='<div class="muted" style="padding:10px 0">Sin imagenes.</div>'; return; }
    for(const f of j.files){
      const d=document.createElement('div'); d.className='file';
      const n=document.createElement('span'); n.className='fname'; n.textContent=f.name;
      const z=document.createElement('span'); z.className='fsize'; z.textContent=(f.size/1024).toFixed(1)+' KB';
      const v=document.createElement('button'); v.className='btn'; v.textContent='Ver'; v.onclick=()=>showFile(f.name);
      const b=document.createElement('button'); b.className='btn danger'; b.textContent='Borrar'; b.onclick=()=>deleteFile(f.name);
      d.appendChild(n); d.appendChild(z); d.appendChild(v); d.appendChild(b); box.appendChild(d); }
  }catch(e){ console.log(e); }
  finally{ clearTimeout(timeout); filesBusy = false; }
}
async function showFile(name){ try{ const j=await api('/api/show?name='+encodeURIComponent(name)); if(!j.ok) setMsg('upMsg','Error al mostrar: '+(j.error||'desconocido'),false); else setMsg('upMsg','Mostrando '+j.name,true); loadStatus(); }catch(e){ setMsg('upMsg',String(e),false); } }
async function deleteFile(name){ if(!confirm('Borrar '+name+'?')) return; await fetch('/api/delete?name='+encodeURIComponent(name),{method:'POST'}); loadFiles(); loadStatus(); }
function uploadOne(file, onProgress){
  return new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest();
    xhr.open('POST', '/upload');
    xhr.upload.onprogress = e => { if (e.lengthComputable) onProgress(e.loaded / e.total); };
    xhr.onload = () => {
      try {
        const j = JSON.parse(xhr.responseText || '{}');
        if (j.ok) resolve(j); else reject(new Error(j.error || ('HTTP ' + xhr.status)));
      } catch (e) { reject(new Error('Respuesta invalida')); }
    };
    xhr.onerror = () => reject(new Error('Error de red'));
    xhr.onabort = () => reject(new Error('Subida cancelada'));
    const fd = new FormData(); fd.append('file', file, file.name); xhr.send(fd);
  });
}
async function optimizeImage(file){
  if (!/\.(jpe?g|png)$/i.test(file.name)) return file;
  try {
    const bmp = await createImageBitmap(file);
    const max = 480;
    const scale = Math.min(1, max / Math.max(bmp.width, bmp.height));
    const w = Math.max(1, Math.round(bmp.width * scale));
    const h = Math.max(1, Math.round(bmp.height * scale));
    const c = document.createElement('canvas');
    c.width = w; c.height = h;
    c.getContext('2d').drawImage(bmp, 0, 0, w, h);
    const type = /\.png$/i.test(file.name) ? 'image/png' : 'image/jpeg';
    const blob = await new Promise(res => c.toBlob(res, type, 0.92));
    try { bmp.close(); } catch (e) {}
    if (!blob) return file;
    return new File([blob], file.name, { type, lastModified: Date.now() });
  } catch (e) {
    return file;
  }
}
async function uploadFiles(){
  if (uploadBusy) return;
  const input = $('files'); const files = Array.from(input.files || []);
  if (!files.length) { setMsg('upMsg', 'Selecciona al menos una imagen.', false); return; }
  const btn = $('upBtn'), bar = $('upBar');
  uploadBusy = true; if (btn) btn.disabled = true;
  bar.style.width = '0';
  setMsg('upMsg', 'Optimizando imagenes...', true);
  const prepared = [];
  for (const f of files) prepared.push(await optimizeImage(f));
  const total = prepared.reduce((s, f) => s + (f.size || 0), 0);
  let done = 0;
  setMsg('upMsg', 'Preparando ' + prepared.length + ' archivo(s)...', true);
  for (let i = 0; i < prepared.length; i++) {
    const f = prepared[i];
    try {
      await uploadOne(f, pct => {
        if (pct >= 0.999) {
          bar.style.width = (total ? Math.round((done + f.size) * 100 / total) : 100) + '%';
          setMsg('upMsg', 'Guardando ' + f.name + ' en flash...', true);
        } else {
          const overall = total ? (done + f.size * pct) * 100 / total : pct * 100;
          bar.style.width = Math.min(99, Math.round(overall)) + '%';
          setMsg('upMsg', 'Subiendo ' + (i + 1) + '/' + prepared.length + ' · ' + f.name + ' · ' + Math.round(pct * 100) + '%', true);
        }
      });
      done += f.size;
      bar.style.width = (total ? Math.round(done * 100 / total) : 100) + '%';
      setMsg('upMsg', 'Guardado ' + (i + 1) + '/' + prepared.length + '.', true);
    } catch (e) {
      setMsg('upMsg', 'Error con ' + f.name + ': ' + e.message, false);
      uploadBusy = false; if (btn) btn.disabled = false;
      return;
    }
  }
  bar.style.width = '100%';
  setMsg('upMsg', 'Subida completada: ' + prepared.length + ' archivo(s).', true);
  input.value = ''; filePicked(input, 'filesInfo');
  loadFiles(); loadStatus();
  uploadBusy = false; if (btn) btn.disabled = false;
}
async function loadFirmware(){ try{ const f=await api('/api/firmware'); $('fwVer').textContent=f.version||'--'; $('fwPart').textContent=f.running||'--'; $('fwSlot').textContent=f.next||'--'; $('fwMax').textContent=f.ota_size?(f.ota_size/1048576).toFixed(1)+' MB':'--'; }catch(e){ console.log(e); } }
function uploadFirmware(){
  if(fwBusy) return;
  const input=$('fwFile'); const file=input.files&&input.files[0];
  if(!file){ setMsg('fwMsg','Selecciona un firmware .bin.',false); return; }
  if(!/\.bin$/i.test(file.name)){ setMsg('fwMsg','El archivo debe ser .bin.',false); return; }
  if(file.size>3*1024*1024){ setMsg('fwMsg','El firmware supera 3 MB.',false); return; }
  if(!confirm('Instalar '+file.name+' ('+fmtSize(file.size)+')?\n\nLa placa se reiniciara. No cortes la alimentacion.')) return;
  fwBusy=true; const btn=$('fwBtn'); if(btn) btn.disabled=true;
  const bar=$('fwBar'); bar.style.width='0'; setMsg('fwMsg','Subiendo '+file.name+' ('+fmtSize(file.size)+')...',true);
  const xhr=new XMLHttpRequest(); xhr.open('POST','/firmware');
  xhr.upload.onprogress=e=>{ if(!e.lengthComputable) return; const p=Math.round(e.loaded*100/e.total); bar.style.width=p+'%';
    if(p>=100) setMsg('fwMsg','Verificando e instalando...',true);
    else setMsg('fwMsg','Subiendo '+p+'% · '+file.name,true); };
  xhr.onload=()=>{ try{ const j=JSON.parse(xhr.responseText||'{}');
    if(j.ok){ bar.style.width='100%'; input.value=''; filePicked(input,'fwInfo'); setMsg('fwMsg','Instalado. Reiniciando...',true); }
    else { setMsg('fwMsg',j.error||('Error HTTP '+xhr.status),false); fwBusy=false; if(btn) btn.disabled=false; }
  }catch(e){ setMsg('fwMsg','Respuesta invalida',false); fwBusy=false; if(btn) btn.disabled=false; } };
  xhr.onerror=()=>{ setMsg('fwMsg','Error de red durante la subida.',false); fwBusy=false; if(btn) btn.disabled=false; };
  xhr.onabort=()=>{ setMsg('fwMsg','Subida cancelada.',false); fwBusy=false; if(btn) btn.disabled=false; };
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
)JS";
