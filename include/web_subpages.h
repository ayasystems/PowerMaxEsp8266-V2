/*
 * PowerMaxEsp8266 (PlatformIO v2.1.1) - Unified V2 Subpages (PROGMEM)
 * Author: EA4GKQ (ÁNGEL)
 * Co-author: GROK
 * Rebuild & adaptation date: 2026-12-20
 */

#pragma once

#include <Arduino.h>
#include <pgmspace.h>

// Shared V2 dark-slate CSS matching web/index.html design tokens (0 B RAM)
static const char V2_HEAD_A[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>)rawliteral";

static const char V2_HEAD_B[] PROGMEM = R"rawliteral( · PowerMax MQTT Gateway</title>
<style>
:root{
  --bg:#090e1a;--bg2:#0f172a;--card:#131c31;--card2:#18233c;--border:#23314d;
  --text:#e2e8f0;--muted:#94a3b8;--dim:#64748b;
  --ok:#10b981;--ok-bg:rgba(16,185,129,.14);--ok-bd:rgba(16,185,129,.35);
  --warn:#f59e0b;--warn-bg:rgba(245,158,11,.14);--warn-bd:rgba(245,158,11,.38);
  --err:#ef4444;--err-bg:rgba(239,68,68,.15);--err-bd:rgba(239,68,68,.4);
  --info:#38bdf8;--info-bg:rgba(56,189,248,.14);--info-bd:rgba(56,189,248,.35);
  --accent:#3b82f6;--radius:14px;
}
*{box-sizing:border-box;margin:0;padding:0}
body{
  font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Inter,Helvetica,Arial,sans-serif;
  background:radial-gradient(1200px 600px at 10% -10%,#172554 0%,transparent 55%),var(--bg);
  color:var(--text);min-height:100vh;line-height:1.45;-webkit-font-smoothing:antialiased;
}
.site-foot{margin-top:22px;padding:14px 8px 4px;border-top:1px solid rgba(148,163,184,.18);text-align:center;font-size:.8rem;color:var(--muted);line-height:1.6}.site-foot a{color:inherit;font-weight:600;text-decoration:none}.site-foot a:hover{color:var(--text);text-decoration:underline}
.wrap{max-width:980px;margin:0 auto;padding:18px 16px 40px}
header{
  display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:14px;
  padding:16px 20px;background:rgba(19,28,49,.88);backdrop-filter:blur(10px);
  border:1px solid var(--border);border-radius:var(--radius);margin-bottom:16px;
}
.brand{display:flex;align-items:center;gap:12px;text-decoration:none;color:inherit}
.brand-ico{
  width:42px;height:42px;border-radius:12px;display:grid;place-items:center;
  background:linear-gradient(135deg,#1d4ed8,#0ea5e9);color:#fff;flex-shrink:0;
  box-shadow:0 6px 18px rgba(37,99,235,.35);
}
.brand h1{font-size:1.12rem;font-weight:700;letter-spacing:-.01em}
.brand small{display:block;font-size:.78rem;color:var(--muted)}
.hdr-right{display:flex;flex-wrap:wrap;align-items:center;gap:8px}
.pill{
  display:inline-flex;align-items:center;gap:6px;padding:5px 11px;border-radius:999px;
  font-size:.78rem;font-weight:600;border:1px solid var(--border);background:var(--card2);color:var(--text);
}
.pill.ok{background:var(--ok-bg);border-color:var(--ok-bd);color:#6ee7b7}
.pill.warn{background:var(--warn-bg);border-color:var(--warn-bd);color:#fcd34d}
.pill.err{background:var(--err-bg);border-color:var(--err-bd);color:#fca5a5}
.pill.info{background:var(--info-bg);border-color:var(--info-bd);color:#7dd3fc}
.dot{width:8px;height:8px;border-radius:50%;background:currentColor;display:inline-block}
nav{
  display:flex;flex-wrap:wrap;align-items:center;gap:6px;padding:5px;margin-bottom:18px;
  background:var(--bg2);border:1px solid var(--border);border-radius:12px;
}
nav a{
  flex:0 0 auto;display:inline-flex;align-items:center;gap:7px;padding:8px 13px;
  border-radius:9px;background:transparent;color:var(--muted);font-size:.84rem;font-weight:600;
  text-decoration:none;transition:.15s;white-space:nowrap;
}
nav a:hover{color:var(--text);background:rgba(255,255,255,.05)}
nav a.active{background:var(--card2);color:#fff;box-shadow:inset 0 0 0 1px var(--border)}
nav .nav-util{margin-left:auto;display:flex;flex-wrap:wrap;gap:6px}
nav .nav-util a{font-size:.76rem;padding:6px 10px;color:var(--dim);border:1px solid transparent}
nav .nav-util a:hover{color:var(--info);border-color:var(--border);background:rgba(56,189,248,.07)}
.card{
  background:var(--card);border:1px solid var(--border);border-radius:var(--radius);padding:20px 22px;
  margin-bottom:14px;
}
.card-hdr{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px;margin-bottom:16px}
.card-title{font-size:.98rem;font-weight:700;color:#f1f5f9;display:flex;align-items:center;gap:8px}
.card-sub{font-size:.82rem;color:var(--muted);margin-top:2px}
.banner{
  display:flex;align-items:flex-start;gap:10px;padding:13px 15px;border-radius:12px;
  border:1px solid var(--info-bd);background:var(--info-bg);color:#e0f2fe;
  margin-bottom:16px;font-size:.85rem;
}
.banner.ok{border-color:var(--ok-bd);background:var(--ok-bg);color:#d1fae5}
.banner.warn{border-color:var(--warn-bd);background:var(--warn-bg);color:#fde68a}
.banner.err{border-color:var(--err-bd);background:var(--err-bg);color:#fecaca}
.fgrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}
.fgrid-host{display:grid;grid-template-columns:2fr 1fr;gap:14px}
.field{display:flex;flex-direction:column;gap:6px}
.field label{font-size:.8rem;font-weight:600;color:var(--muted)}
.field input[type=text],.field input[type=number],.field input[type=password]{
  width:100%;padding:10px 12px;background:var(--bg2);color:#fff;
  border:1px solid var(--border);border-radius:10px;font-size:.9rem;font-family:inherit;
  transition:.15s;
}
.field input:focus{outline:none;border-color:var(--info);box-shadow:0 0 0 3px rgba(56,189,248,.16)}
.field small{font-size:.74rem;color:var(--dim)}
.pw-wrap{position:relative;display:flex;align-items:center}
.pw-wrap input{padding-right:42px}
.pw-btn{
  position:absolute;right:8px;background:transparent;border:0;color:var(--muted);
  cursor:pointer;padding:5px;border-radius:7px;display:grid;place-items:center;
}
.pw-btn:hover{color:#fff;background:rgba(255,255,255,.06)}
.toggle-row{
  display:flex;align-items:center;justify-content:space-between;gap:12px;
  padding:12px 14px;background:var(--bg2);border:1px solid var(--border);border-radius:11px;
  margin-top:14px;cursor:pointer;
}
.toggle-row strong{display:block;font-size:.88rem;color:#f1f5f9}
.toggle-row span{font-size:.76rem;color:var(--muted)}
.sw{position:relative;width:44px;height:24px;flex-shrink:0}
.sw input{opacity:0;width:0;height:0;position:absolute}
.sw-trk{
  position:absolute;inset:0;background:#1e293b;border:1px solid var(--border);
  border-radius:999px;transition:.2s;
}
.sw-trk:before{
  content:"";position:absolute;width:18px;height:18px;left:2px;top:2px;
  background:#94a3b8;border-radius:50%;transition:.2s;
}
.sw input:checked+.sw-trk{background:var(--ok-bg);border-color:var(--ok-bd)}
.sw input:checked+.sw-trk:before{transform:translateX(20px);background:var(--ok)}
.btn-row{display:flex;flex-wrap:wrap;align-items:center;gap:10px;margin-top:18px}
.btn{
  display:inline-flex;align-items:center;justify-content:center;gap:8px;
  padding:10px 16px;border-radius:10px;border:1px solid var(--border);
  background:var(--card2);color:#fff;font-size:.86rem;font-weight:600;
  cursor:pointer;text-decoration:none;transition:.15s;font-family:inherit;
}
.btn:hover{filter:brightness(1.12);transform:translateY(-1px)}
.btn:active{transform:translateY(0)}
.btn:disabled{opacity:.55;cursor:not-allowed;transform:none}
.btn-primary{background:linear-gradient(135deg,#1d4ed8,#2563eb);border-color:rgba(96,165,250,.4)}
.btn-sm{padding:7px 11px;font-size:.8rem;border-radius:9px}
.ico{width:16px;height:16px;display:inline-block;vertical-align:-3px;flex-shrink:0}
.ico-lg{width:22px;height:22px}
.mono{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
.kv-strip{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px;margin-bottom:16px}
.kv-box{background:var(--bg2);border:1px solid var(--border);border-radius:11px;padding:10px 12px}
.kv-box small{display:block;font-size:.7rem;color:var(--muted);text-transform:uppercase;letter-spacing:.04em}
.kv-box strong{display:block;font-size:.9rem;color:#fff;margin-top:3px}
.dropzone{
  display:block;border:2px dashed var(--border);border-radius:12px;padding:28px 18px;
  text-align:center;background:rgba(15,23,42,.55);cursor:pointer;transition:.15s;
}
.dropzone:hover,.dropzone.drag{border-color:var(--info);background:rgba(56,189,248,.08)}
.dropzone input[type=file]{display:none}
.dz-ico{
  width:46px;height:46px;border-radius:12px;margin:0 auto 10px;display:grid;place-items:center;
  background:var(--info-bg);border:1px solid var(--info-bd);color:var(--info);
}
.dz-title{font-size:.94rem;font-weight:700;color:#fff}
.dz-sub{font-size:.8rem;color:var(--muted);margin-top:4px}
.file-chip{
  display:none;align-items:center;justify-content:space-between;gap:10px;margin-top:12px;
  padding:10px 13px;border-radius:10px;background:var(--bg2);border:1px solid var(--ok-bd);
  font-size:.84rem;
}
.file-chip.show{display:flex}
.prog-box{display:none;margin-top:16px}
.prog-box.show{display:block}
.prog-meta{display:flex;justify-content:space-between;font-size:.8rem;color:var(--muted);margin-bottom:6px}
.prog-trk{height:10px;background:var(--bg2);border:1px solid var(--border);border-radius:999px;overflow:hidden}
.prog-bar{height:100%;width:0%;background:linear-gradient(90deg,#2563eb,#38bdf8);transition:width .18s}
.term{background:var(--bg2);border:1px solid var(--border);border-radius:11px;overflow:hidden}
.log-row{
  display:grid;grid-template-columns:152px 1fr;gap:12px;padding:9px 13px;
  border-bottom:1px solid rgba(255,255,255,.05);font-size:.82rem;align-items:baseline;
}
.log-row:last-child{border-bottom:0}
.log-row:hover{background:rgba(255,255,255,.025)}
.log-ts{color:var(--info);font-size:.78rem;white-space:nowrap}
.log-msg{color:#e2e8f0;word-break:break-word}
.log-empty{padding:28px 16px;text-align:center;color:var(--muted);font-size:.86rem}
.toolbar{display:flex;flex-wrap:wrap;align-items:center;gap:8px}
.switch-inline{display:inline-flex;align-items:center;gap:7px;font-size:.8rem;color:var(--muted);cursor:pointer;padding:4px 8px;border-radius:8px;border:1px solid var(--border);background:var(--bg2)}
.switch-inline input{accent-color:var(--info)}
@media(max-width:640px){
  .wrap{padding:12px 10px 30px}
  header{padding:13px 14px}
  .card{padding:16px 14px}
  .fgrid,.fgrid-host{grid-template-columns:1fr}
  .kv-strip{grid-template-columns:repeat(2,minmax(0,1fr))}
  nav a{padding:7px 10px;font-size:.8rem}
  nav .nav-util{margin-left:0;width:100%;padding-top:4px;border-top:1px solid rgba(255,255,255,.06)}
  .log-row{grid-template-columns:1fr;gap:2px}
}
</style>
</head>
<body>
<div class="wrap">
  <header>
    <a class="brand" href="/">
      <div class="brand-ico">
        <svg class="ico-lg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/></svg>
      </div>
      <div>
        <h1>PowerMax · MQTT Gateway</h1>
        <small )rawliteral";

static const char V2_HEAD_C[] PROGMEM = R"rawliteral(</small>
      </div>
    </a>
    <div class="hdr-right">
)rawliteral";

static const char V2_HEAD_D[] PROGMEM = R"rawliteral(    </div>
  </header>
  <nav>
    <a href="/"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="15 18 9 12 15 6"/></svg><span data-es="Panel">Panel</span></a>
    <a href="/mqttconfig")rawliteral";

static const char V2_NAV_LOG[] PROGMEM = R"rawliteral(><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9a1.65 1.65 0 0 0 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/></svg><span data-es="Configuración MQTT">MQTT Config</span></a>
    <a href="/log")rawliteral";

static const char V2_NAV_OTA[] PROGMEM = R"rawliteral(><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="4 17 10 11 4 5"/><line x1="12" y1="19" x2="20" y2="19"/></svg><span data-es="Registro">Log</span></a>
    <a href="/update")rawliteral";

static const char V2_NAV_END[] PROGMEM = R"rawliteral(><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><polyline points="17 8 12 3 7 8"/><line x1="12" y1="3" x2="12" y2="15"/></svg><span data-es="Web OTA">Web OTA</span></a>
    <div class="nav-util">
      <a href="/status">Status JSON</a>
      <a href="/events">Events JSON</a>
    </div>
  </nav>
)rawliteral";

// Shared footer + auto-i18n script (reads pm_lang from localStorage, matches web/index.html)
static const char V2_FOOT_END[] PROGMEM = R"rawliteral(<footer class="site-foot"><a href="https://github.com/ayasystems/PowerMaxEsp8266-V2" target="_blank" rel="noopener">GitHub · PowerMaxEsp8266-V2</a><br><span data-es="¿Te resulta útil? ¡Dale una ⭐ estrella al repo como agradecimiento!">Enjoying it? Give the repo a ⭐ Star as a thank-you!</span></footer>
</div>
<script>
(function(){
  var l='en';
  try{l=localStorage.getItem('pm_lang')||navigator.language||'en';}catch(e){}
  if(l.toLowerCase().indexOf('es')===0){
    document.documentElement.lang='es';
    document.querySelectorAll('[data-es]').forEach(function(el){el.textContent=el.getAttribute('data-es');});
    document.querySelectorAll('[data-es-ph]').forEach(function(el){el.placeholder=el.getAttribute('data-es-ph');});
  }
})();
</script>
</body>
</html>
)rawliteral";

// /mqttconfig password toggle script
static const char V2_MQTT_SCRIPT[] PROGMEM = R"rawliteral(<script>
function togglePw(){
  var i=document.getElementById('mqttPass');
  if(!i)return;
  i.type=(i.type==='password')?'text':'password';
}
</script>
)rawliteral";

// /log live refresh + copy script
static const char V2_LOG_SCRIPT[] PROGMEM = R"rawliteral(<script>
(function(){
  var autoCb=document.getElementById('autoRef');
  var box=document.getElementById('logBody');
  var cnt=document.getElementById('logCnt');
  var timer=null;
  function esc(s){return String(s||'').replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');}
  window.refreshLog=function(){
    fetch('/log?format=json',{cache:'no-store'}).then(function(r){return r.json();}).then(function(arr){
      if(cnt)cnt.textContent=arr.length;
      if(!arr.length){box.innerHTML='<div class="log-empty">No log entries yet</div>';return;}
      box.innerHTML=arr.map(function(e){
        return '<div class="log-row"><span class="log-ts mono">'+esc(e.time)+'</span><span class="log-msg mono">'+esc(e.msg)+'</span></div>';
      }).join('');
    }).catch(function(){});
  };
  window.copyLog=function(){
    var lines=[];
    box.querySelectorAll('.log-row').forEach(function(r){
      lines.push(r.children[0].textContent+'  '+r.children[1].textContent);
    });
    if(navigator.clipboard)navigator.clipboard.writeText(lines.join('
'));
  };
  function syncTimer(){
    if(timer){clearInterval(timer);timer=null;}
    if(autoCb&&autoCb.checked)timer=setInterval(window.refreshLog,5000);
  }
  if(autoCb){autoCb.addEventListener('change',syncTimer);syncTimer();}
})();
</script>
)rawliteral";

// /update interactive drag-and-drop + XHR progress + reboot countdown script
static const char V2_OTA_SCRIPT[] PROGMEM = R"rawliteral(<script>
(function(){
  var isEs=false;
  try{isEs=(localStorage.getItem('pm_lang')||navigator.language||'en').toLowerCase().indexOf('es')===0;}catch(e){}
  var dz=document.getElementById('dropzone');
  var fi=document.getElementById('fwFile');
  var chip=document.getElementById('fileChip');
  var fn=document.getElementById('fileName');
  var fs=document.getElementById('fileSize');
  var btn=document.getElementById('btnFlash');
  var form=document.getElementById('otaForm');
  var pb=document.getElementById('progBox');
  var bar=document.getElementById('progBar');
  var pct=document.getElementById('progPct');
  var st=document.getElementById('progStatus');
  var res=document.getElementById('otaResult');

  function showFile(f){
    if(!f)return;
    fn.textContent=f.name;
    fs.textContent=(f.size/1024).toFixed(1)+' KB';
    chip.classList.add('show');
    btn.disabled=false;
  }
  fi.addEventListener('change',function(){if(fi.files&&fi.files[0])showFile(fi.files[0]);});
  ['dragenter','dragover'].forEach(function(ev){
    dz.addEventListener(ev,function(e){e.preventDefault();dz.classList.add('drag');});
  });
  ['dragleave','drop'].forEach(function(ev){
    dz.addEventListener(ev,function(e){e.preventDefault();dz.classList.remove('drag');});
  });
  dz.addEventListener('drop',function(e){
    var f=e.dataTransfer&&e.dataTransfer.files&&e.dataTransfer.files[0];
    if(!f)return;
    try{var dt=new DataTransfer();dt.items.add(f);fi.files=dt.files;}catch(err){}
    showFile(f);
  });

  function showMsg(cls,txt){
    res.className='banner '+cls;
    res.style.display='flex';
    res.textContent=txt;
  }

  form.addEventListener('submit',function(e){
    if(!fi.files||!fi.files[0])return;
    e.preventDefault();
    var fd=new FormData();
    fd.append('firmware',fi.files[0],fi.files[0].name);
    btn.disabled=true;
    pb.classList.add('show');
    res.style.display='none';
    bar.style.width='0%';pct.textContent='0%';
    st.textContent=isEs?'Subiendo firmware...':'Uploading firmware...';

    var xhr=new XMLHttpRequest();
    xhr.open('POST','/update',true);
    xhr.setRequestHeader('X-Requested-With','XMLHttpRequest');
    xhr.upload.onprogress=function(ev){
      if(ev.lengthComputable){
        var p=Math.round((ev.loaded/ev.total)*100);
        bar.style.width=p+'%';
        pct.textContent=p+'%';
        if(p>=100)st.textContent=isEs?'Escribiendo flash y reiniciando...':'Flashing & rebooting...';
      }
    };
    xhr.onload=function(){
      if(xhr.status===200){
        bar.style.width='100%';pct.textContent='100%';
        var sec=12;
        showMsg('ok',isEs?'Firmware actualizado. Reiniciando ESP8266... redirigiendo en '+sec+'s':'Firmware updated! Rebooting ESP8266... redirecting in '+sec+'s');
        var iv=setInterval(function(){
          sec--;
          if(sec<=0){clearInterval(iv);location.href='/';return;}
          res.textContent=isEs?'Firmware actualizado. Reiniciando ESP8266... redirigiendo en '+sec+'s':'Firmware updated! Rebooting ESP8266... redirecting in '+sec+'s';
        },1000);
      }else{
        var msg=xhr.responseText||('HTTP '+xhr.status);
        try{var j=JSON.parse(xhr.responseText);if(j.error)msg=j.error;}catch(err){}
        showMsg('err',(isEs?'Error al actualizar: ':'Update failed: ')+msg);
        btn.disabled=false;
      }
    };
    xhr.onerror=function(){
      showMsg('err',isEs?'Error de conexión durante la subida.':'Connection error during upload.');
      btn.disabled=false;
    };
    xhr.send(fd);
  });
})();
</script>
)rawliteral";
