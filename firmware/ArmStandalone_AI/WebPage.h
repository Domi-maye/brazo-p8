// WebPage.h - web panel served by the ESP32 (no internet needed, no external files).
// Open http://192.168.4.1 after joining the arm's Wi-Fi.
#pragma once

const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Brazo P8</title>
<style>
:root{--bg:#f4f5f7;--card:#fff;--ink:#1d2330;--mute:#6b7280;--line:#e3e6eb;--acc:#2563eb;--ai:#d97706;--aiband:rgba(217,119,6,.16);--bad:#dc2626;--ok:#16a34a;--rec:#dc2626}
@media(prefers-color-scheme:dark){:root{--bg:#111318;--card:#1b1e25;--ink:#e8eaee;--mute:#9aa1ad;--line:#2c313b;--acc:#60a5fa;--aiband:rgba(245,158,11,.18);--ai:#f59e0b}}
*{box-sizing:border-box}body{margin:0;font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--ink);padding-bottom:84px}
header{display:flex;align-items:center;gap:10px;padding:12px 16px;position:sticky;top:0;background:var(--bg);z-index:5;border-bottom:1px solid var(--line)}
h1{font-size:17px;margin:0;flex:1}h2{font-size:15px;margin:0 0 10px}
.pill{padding:3px 10px;border-radius:99px;font-size:13px;font-weight:600;background:var(--line)}
.pill.play,.pill.move{background:#dbeafe;color:#1e40af}.pill.rec{background:#fee2e2;color:#991b1b}.pill.train,.pill.learn{background:#fef3c7;color:#92400e}.pill.calib{background:#ede9fe;color:#5b21b6}
.dot{width:10px;height:10px;border-radius:50%;background:var(--bad)}.dot.on{background:var(--ok)}
main{display:grid;gap:14px;padding:14px;max-width:1150px;margin:auto;grid-template-columns:1fr}
@media(min-width:900px){main{grid-template-columns:1fr 1fr}.wide{grid-column:1/-1}}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px}
button,.btn{font:inherit;border:1px solid var(--line);background:var(--card);color:var(--ink);border-radius:9px;padding:8px 12px;cursor:pointer;text-decoration:none;display:inline-block}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff}button.recb{background:var(--rec);border-color:var(--rec);color:#fff}
button:disabled{opacity:.45;cursor:not-allowed}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.rt{display:flex;align-items:center;gap:10px;padding:9px 10px;border:1px solid var(--line);border-radius:9px;margin-bottom:6px;cursor:pointer}
.rt.sel{border-color:var(--acc);box-shadow:inset 3px 0 0 var(--acc)}.rt.empty{color:var(--mute)}
.rt .nm{flex:1;font-weight:600;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.rt.empty .nm{font-weight:400}
.badge{font-size:12px;padding:1px 7px;border-radius:99px;background:var(--line);color:var(--mute)}.badge.ai{background:#fef3c7;color:#92400e}.badge.lk{background:#dcfce7;color:#166534}
.num{font-variant-numeric:tabular-nums}.mute{color:var(--mute);font-size:13px}
input[type=text],input[type=number],select{font:inherit;padding:7px 9px;border:1px solid var(--line);border-radius:8px;background:var(--card);color:var(--ink)}
input[type=range]{width:100%}
.bar{height:8px;background:var(--line);border-radius:99px;overflow:hidden}.bar>i{display:block;height:100%;background:var(--acc);width:0}
.charts{display:grid;gap:10px;grid-template-columns:1fr}@media(min-width:700px){.charts{grid-template-columns:1fr 1fr}}
canvas{width:100%;height:150px;display:block}
table{border-collapse:collapse;width:100%;font-size:13px}th,td{padding:5px 6px;border-bottom:1px solid var(--line);text-align:right}th:first-child,td:first-child{text-align:left}
.alert{display:none;background:var(--bad);color:#fff;padding:12px 16px;font-weight:600;align-items:center;gap:10px}.alert.show{display:flex}
.recbox{display:none;background:#fee2e2;color:#7f1d1d;border-radius:9px;padding:10px;margin-top:10px}.recbox.show{display:block}
#stop{position:fixed;left:12px;right:12px;bottom:12px;height:58px;font-size:20px;font-weight:800;background:var(--bad);color:#fff;border:0;border-radius:14px;z-index:9;box-shadow:0 4px 14px rgba(0,0,0,.25)}
pre{margin:0;max-height:180px;overflow:auto;font-size:12px;white-space:pre-wrap}
.legend{display:flex;gap:14px;flex-wrap:wrap;font-size:12px;color:var(--mute);margin-bottom:8px}
.legend i{display:inline-block;width:18px;height:3px;vertical-align:middle;margin-right:5px}
#toast{position:fixed;left:50%;transform:translateX(-50%);bottom:84px;background:#111;color:#fff;padding:9px 14px;border-radius:9px;display:none;z-index:10;max-width:90%}
</style></head><body>
<header><span class="dot" id="dot"></span><h1>Brazo P8 · IA</h1><span class="pill" id="mode">…</span></header>
<div class="alert" id="alert"><span id="alertTxt" style="flex:1"></span><button onclick="hideAlert()">OK</button></div>
<main>

<section class="card">
<h2>Rutinas</h2>
<div id="rlist"></div>
<div class="row" style="margin-top:8px">
<button class="pri" id="bPlay" onclick="cmd('/api/cmd?c=play')">▶ Reproducir</button>
<button id="bRen" onclick="ren()">Renombrar</button>
<button id="bDel" onclick="del()">Borrar</button>
<button id="bLock" onclick="lock()">Desproteger</button>
</div>
<div class="mute" style="margin-top:8px">Las rutinas quedan <b>protegidas</b> al guardarse: no se pueden grabar encima ni borrar hasta desprotegerlas.</div>
<div class="row" style="margin-top:8px"><a class="btn" href="/RutinasGuardadas.h" download>Guardar rutinas en el código</a>
<span class="mute" style="flex:1;min-width:180px">Pongan el archivo en la carpeta del sketch y vuelvan a subir: si la memoria se borra, el ESP32 las recupera solo.</span></div>
<div style="margin-top:14px;border-top:1px solid var(--line);padding-top:12px">
<div class="mute" style="margin-bottom:6px">Grabar una rutina nueva: el brazo queda suelto, muévanlo a mano.</div>
<div class="row"><input type="text" id="rname" maxlength="23" placeholder="Nombre (ej. Recoger cubo)" style="flex:1;min-width:150px">
<select id="rslot"></select><button class="recb" id="bRec" onclick="rec()">● Grabar</button></div>
<div class="recbox" id="recbox"><b>Grabando <span id="recNm"></span></b> · <span class="num" id="recS">0.0</span> s de 30 s<br>
<span class="mute" style="color:inherit">GRIP abre/cierra el gripper (queda grabado).</span>
<div class="row" style="margin-top:8px"><button class="pri" onclick="cmd('/api/cmd?c=recstop')">■ Terminar y guardar</button></div></div>
</div>
</section>

<section class="card">
<h2>Reproducción</h2>
<div class="row"><span>Velocidad</span><b class="num" id="spV" style="margin-left:auto">1.0×</b></div>
<input type="range" id="sp" min="0.5" max="2" step="0.1" value="1">
<div class="row mute"><span>0.5×</span><span style="margin-left:auto">2×</span></div>
<div class="row" style="margin-top:12px"><label><input type="checkbox" id="lp"> Modo loop</label>
<input type="number" id="lpn" min="0" max="50" value="5" style="width:74px"><span class="mute">ciclos (0 = hasta STOP)</span></div>
<div style="margin-top:14px"><div class="row"><span id="cycTxt" class="mute">Quieto</span><span class="num mute" style="margin-left:auto" id="progTxt"></span></div>
<div class="bar"><i id="prog"></i></div></div>
<table style="margin-top:12px"><thead><tr><th>Articulación</th><th>Medido</th><th>Ordenado</th><th>Límites</th></tr></thead><tbody id="angles"></tbody></table>
<div class="row" style="margin-top:12px">
<button id="bHome" onclick="cmd('/api/cmd?c=home')">Ir a home</button>
<button id="bGrip" onclick="cmd('/api/cmd?c=grip')">Gripper <span id="gripS"></span></button>
<button id="bCal" onclick="cal()">Calibrar</button></div>
</section>

<section class="card wide">
<h2>IA: lo que ve en vivo</h2>
<div class="legend"><span><i style="background:var(--ink)"></i>Error medido (pot − orden)</span><span><i style="background:var(--ai)"></i>Lo que la IA esperaba</span><span><i style="background:var(--aiband);height:10px"></i>Tolerancia aprendida</span><span><i style="background:var(--bad)"></i>Fuera de lo normal</span></div>
<div class="charts" id="charts"></div>
<div class="mute" style="margin-top:6px">Últimos 10 s en movimiento. Eje vertical en grados.</div>
</section>

<section class="card">
<h2>IA: entrenamiento</h2>
<div id="aiState" style="margin-bottom:10px"></div>
<div class="row"><button class="pri" id="bTrain" onclick="train()">Entrenar IA</button><button id="bWatch" onclick="cmd('/api/cmd?c=watch')">Vigilancia on/off</button></div>
<div id="trainBox" style="display:none;margin-top:10px"><div class="row"><span id="trainTxt"></span></div><div class="bar"><i id="trainBar"></i></div></div>
<div style="margin-top:12px" class="mute">Curva de aprendizaje (pérdida)</div>
<canvas id="curve" style="height:140px"></canvas>
<div class="legend"><span><i style="background:var(--acc)"></i>Entrenamiento</span><span><i style="background:var(--ai)"></i>Validación</span></div>
</section>

<section class="card">
<h2>IA: lo que aprendió</h2>
<table><thead><tr><th>Articulación</th><th>Error RMS</th><th>Queda tras IA</th><th>Límite sin IA</th><th>Límite con IA</th></tr></thead><tbody id="model"><tr><td colspan="5" class="mute">Sin modelo para esta rutina.</td></tr></tbody></table>
<div class="mute" style="margin-top:8px">Grados. Un límite más estrecho detecta un choque antes y con menos fuerza.</div>
</section>

<section class="card wide">
<h2>Ciclos de la última reproducción</h2>
<div style="overflow-x:auto"><table><thead><tr><th>#</th><th>Vel.</th><th>Ciclo s</th><th>Rutina s</th><th>RMS base</th><th>hombro</th><th>codo</th><th>muñeca</th><th>Pico IA</th></tr></thead><tbody id="cyc"></tbody></table></div>
<div class="row" style="margin-top:10px">
<a class="btn" href="/trace.csv" download>Descargar recorrido (CSV)</a>
<a class="btn" href="/cycles.csv" download>Descargar ciclos (CSV)</a>
<a class="btn" href="/ai.csv" download>Descargar IA (CSV)</a></div>
<div class="mute" id="logInfo" style="margin-top:6px"></div>
</section>

<section class="card wide"><h2>Mensajes</h2><pre id="con"></pre></section>
</main>
<button id="stop" onclick="cmd('/api/cmd?c=stop')">STOP</button>
<div id="toast"></div>
<script>
const $=id=>document.getElementById(id);
const J=['Base','Hombro','Codo','Muñeca'],JN=['BASE','SHOULDER','ELBOW','WRIST'],W=500;
const MODES={idle:'Quieto',rec:'Grabando',move:'Moviendo',play:'Reproduciendo',train:'IA: repeticiones limpias',learn:'IA aprendiendo',calib:'Calibrando',live:'Live'};
let since=0,ls=0,D=null,pts=[],cycN=-1,stopSeen=-1,dragging=false,editLoop=false,lines=[];
const css=v=>getComputedStyle(document.documentElement).getPropertyValue(v).trim();
function toast(t){const e=$('toast');e.textContent=t;e.style.display='block';clearTimeout(e._t);e._t=setTimeout(()=>e.style.display='none',3500)}
async function cmd(u){try{const r=await fetch(u);if(!r.ok)toast(await r.text())}catch(e){toast('Sin conexión con el brazo')}}
function sel(){return D?D.sel:0}
function ren(){const r=D.routines[sel()];const n=prompt('Nuevo nombre',r.name);if(n)cmd('/api/rename?i='+sel()+'&name='+encodeURIComponent(n))}
function lock(){const r=D.routines[sel()];if(r.lk&&!confirm('Al desprotegerla se puede grabar encima o borrar "'+r.name+'". ¿Seguir?'))return;cmd('/api/lock?i='+sel()+'&on='+(r.lk?0:1))}
function del(){const r=D.routines[sel()];if(confirm('¿Borrar "'+r.name+'"? También se borra su modelo de IA.'))cmd('/api/delete?i='+sel())}
function rec(){const i=$('rslot').value;const r=D.routines[i];if(r.u&&!confirm('Se sobrescribirá "'+r.name+'". ¿Seguir?'))return;cmd('/api/record?i='+i+'&name='+encodeURIComponent($('rname').value))}
function cal(){if(confirm('El brazo moverá cada articulación a 10° y 170°. Despejen el espacio. Los modelos de IA se borran. ¿Calibrar?'))cmd('/api/cmd?c=calib')}
function train(){if(confirm('El brazo repetirá la rutina 3 veces (a 2×, 0.5× y 1×) y luego aprende. No lo toquen. ¿Empezar?'))cmd('/api/cmd?c=train')}
function hideAlert(){$('alert').classList.remove('show')}
const sp=$('sp');sp.oninput=()=>{dragging=true;$('spV').textContent=(+sp.value).toFixed(1)+'×'};
sp.onchange=()=>{dragging=false;cmd('/api/speed?v='+sp.value)};
function sendLoop(){editLoop=false;cmd('/api/loop?on='+($('lp').checked?1:0)+'&n='+($('lpn').value||0))}
$('lp').onchange=sendLoop;$('lpn').onfocus=()=>editLoop=true;$('lpn').onchange=sendLoop;$('lpn').onblur=()=>editLoop=false;

// charts
const charts=[];
for(let j=0;j<4;j++){const d=document.createElement('div');d.innerHTML='<div class="row"><b>'+J[j]+'</b><span class="mute num" style="margin-left:auto" id="cv'+j+'"></span></div><canvas id="c'+j+'"></canvas>';$('charts').appendChild(d);charts.push($('c'+j))}
function fit(c){const r=c.getBoundingClientRect(),k=devicePixelRatio||1;if(c.width!=Math.round(r.width*k)){c.width=Math.round(r.width*k);c.height=Math.round(r.height*k)}const g=c.getContext('2d');g.setTransform(k,0,0,k,0,0);return[g,r.width,r.height]}
function drawCharts(){
 const ink=css('--ink'),ai=css('--ai'),band=css('--aiband'),bad=css('--bad'),line=css('--line'),mute=css('--mute');
 const last=pts.length?pts[pts.length-1][0]:0;
 for(let j=0;j<4;j++){
  const [g,w,h]=fit(charts[j]);g.clearRect(0,0,w,h);
  let lo=-2,hi=2;for(const p of pts){const e=p[2+j]/100;lo=Math.min(lo,e);hi=Math.max(hi,e);if(p[1]&1){const m=p[6+j]/100,l=p[10+j]/100;lo=Math.min(lo,m-l);hi=Math.max(hi,m+l)}}
  const pad=(hi-lo)*.1;lo-=pad;hi+=pad;const L=34;
  const X=s=>L+(w-L-4)*(1-(last-s)/W),Y=v=>4+(h-20)*(1-(v-lo)/(hi-lo));
  g.font='11px system-ui';g.fillStyle=mute;g.strokeStyle=line;g.lineWidth=1;
  const raw=(hi-lo)/4,p10=Math.pow(10,Math.floor(Math.log10(raw))),step=[1,2,5,10].map(k=>k*p10).find(k=>k>=raw);
  for(let v=Math.ceil(lo/step)*step;v<=hi;v+=step){const y=Y(v);g.beginPath();g.moveTo(L,y);g.lineTo(w,y);g.stroke();g.fillText((Math.abs(v)<1e-9?0:v).toFixed(step<1?1:0),2,y+4)}
  // band
  g.fillStyle=band;
  for(let i=1;i<pts.length;i++){const a=pts[i-1],b=pts[i];if(!(a[1]&1&&b[1]&1)||b[0]-a[0]>3)continue;
   const x0=X(a[0]),x1=X(b[0]);g.beginPath();g.moveTo(x0,Y((a[6+j]+a[10+j])/100));g.lineTo(x1,Y((b[6+j]+b[10+j])/100));g.lineTo(x1,Y((b[6+j]-b[10+j])/100));g.lineTo(x0,Y((a[6+j]-a[10+j])/100));g.fill()}
  // expected
  g.strokeStyle=ai;g.setLineDash([5,4]);g.lineWidth=1.5;g.beginPath();let pen=false;
  for(let i=0;i<pts.length;i++){const p=pts[i];if(!(p[1]&1)||(i&&p[0]-pts[i-1][0]>3)){pen=false;if(!(p[1]&1))continue}const x=X(p[0]),y=Y(p[6+j]/100);pen?g.lineTo(x,y):g.moveTo(x,y);pen=true}
  g.stroke();g.setLineDash([]);
  // measured
  g.lineWidth=2;
  for(let i=1;i<pts.length;i++){const a=pts[i-1],b=pts[i];if(b[0]-a[0]>3)continue;
   const out=(b[1]&1)&&Math.abs(b[2+j]-b[6+j])>b[10+j];g.strokeStyle=out?bad:ink;g.beginPath();g.moveTo(X(a[0]),Y(a[2+j]/100));g.lineTo(X(b[0]),Y(b[2+j]/100));g.stroke()}
  for(const p of pts)if(p[1]&2){const x=X(p[0]);g.strokeStyle=bad;g.lineWidth=2;g.beginPath();g.moveTo(x,0);g.lineTo(x,h-14);g.stroke();g.fillStyle=bad;g.fillText('AI stop',Math.min(x+3,w-46),12)}
  const p=pts[pts.length-1];$('cv'+j).textContent=p?((p[2+j]/100).toFixed(1)+'°'+(p[1]&1?' · esperado '+(p[6+j]/100).toFixed(1)+'° ±'+(p[10+j]/100).toFixed(1):'')):'';
 }
}
function drawCurve(c){
 const [g,w,h]=fit($('curve'));g.clearRect(0,0,w,h);if(!c||!c.length){g.fillStyle=css('--mute');g.font='12px system-ui';g.fillText('Aparece al entrenar.',8,20);return}
 let mx=0;for(const p of c)mx=Math.max(mx,p[1],p[2]);const E=D.ai.epochs,L=34;
 const X=e=>L+(w-L-6)*e/E,Y=v=>6+(h-24)*(1-v/mx);
 g.strokeStyle=css('--line');g.fillStyle=css('--mute');g.font='11px system-ui';
 for(let k=0;k<=2;k++){const v=mx*k/2,y=Y(v);g.beginPath();g.moveTo(L,y);g.lineTo(w,y);g.stroke();g.fillText(v.toFixed(2),2,y+4)}
 g.fillText('0',L,h-4);g.fillText(String(E/2),X(E/2)-6,h-4);g.fillText(E+' épocas',w-58,h-4);
 [[1,css('--acc')],[2,css('--ai')]].forEach(([k,col])=>{g.strokeStyle=col;g.lineWidth=2;g.beginPath();c.forEach((p,i)=>{i?g.lineTo(X(p[0]),Y(p[k])):g.moveTo(X(p[0]),Y(p[k]))});g.stroke()});
}
function render(d){
 const busy=!['idle','live'].includes(d.mode),r=d.routines,s=d.sel;
 $('mode').textContent=MODES[d.mode]||d.mode;$('mode').className='pill '+d.mode;
 // routines
 const L=$('rlist');L.textContent='';
 r.forEach((x,i)=>{const e=document.createElement('div');e.className='rt'+(i==s?' sel':'')+(x.u?'':' empty');
  const n=document.createElement('span');n.className='nm';n.textContent=(i+1)+'. '+(x.u?x.name:'(vacío)');e.appendChild(n);
  if(x.u){const t=document.createElement('span');t.className='mute num';t.textContent=x.s.toFixed(1)+' s';e.appendChild(t)}
  if(x.ai){const b=document.createElement('span');b.className='badge ai';b.textContent='IA ✓';e.appendChild(b)}
  if(x.u&&x.lk){const b=document.createElement('span');b.className='badge lk';b.textContent='🔒 protegida';e.appendChild(b)}
  e.onclick=()=>{if(i!=D.sel)cmd('/api/select?i='+i)};L.appendChild(e)});
 const cur=r[s];
 $('bPlay').disabled=busy||!cur.u||!d.cal;$('bRen').disabled=!cur.u||d.mode=='rec';$('bDel').disabled=busy||!cur.u||cur.lk;
 $('bLock').disabled=!cur.u||d.mode=='rec';$('bLock').textContent=cur.lk?'Desproteger':'Proteger';
 $('bRec').disabled=busy||!d.cal;$('bHome').disabled=busy;$('bCal').disabled=busy;$('bGrip').disabled=d.mode=='play'||d.mode=='train';
 $('bTrain').disabled=busy||!cur.u||!d.cal;
 const rs=$('rslot'),keep=rs.value;let firstFree=-1;rs.textContent='';
 r.forEach((x,i)=>{const o=document.createElement('option');o.value=i;o.textContent=(i+1)+(x.u?(x.lk?' · protegida':' · sobrescribir'):' · vacío');o.disabled=x.u&&x.lk;rs.appendChild(o);if(!x.u&&firstFree<0)firstFree=i});
 rs.value=(keep!==''&&rs._touched&&!(r[keep].u&&r[keep].lk))?keep:(firstFree>=0?firstFree:(cur.lk?'':s));rs.onchange=()=>rs._touched=true;
 if(rs.value==='')$('bRec').disabled=true;
 $('recbox').classList.toggle('show',d.mode=='rec');$('recNm').textContent='"'+cur.name+'"';$('recS').textContent=d.recS.toFixed(1);
 // replay
 if(!dragging&&document.activeElement!==sp){sp.value=d.speed;$('spV').textContent=d.speed.toFixed(1)+'×'+(Math.abs(d.speedNow-d.speed)>.05&&d.mode=='play'?' (ahora '+d.speedNow.toFixed(1)+'×)':'')}
 if(!editLoop){$('lp').checked=d.loop;$('lpn').value=d.loopN}
 const playing=d.mode=='play'||d.mode=='move'||d.mode=='train';
 $('cycTxt').textContent=playing&&d.cycle?('Ciclo '+d.cycle+(d.cycleTotal==0?' (loop hasta STOP)':' de '+d.cycleTotal)):(MODES[d.mode]||'');
 $('prog').style.width=(d.prog*100)+'%';$('progTxt').textContent=d.mode=='play'?Math.round(d.prog*100)+' %':'';
 $('gripS').textContent=d.grip=='closed'?'(cerrado)':'(abierto)';
 let a='';for(let j=0;j<4;j++)a+='<tr><td>'+J[j]+'</td><td class="num">'+d.meas[j].toFixed(1)+'°</td><td class="num">'+d.cmd[j].toFixed(1)+'°</td><td class="num mute">'+d.lim[0][j]+'–'+d.lim[1][j]+'°</td></tr>';
 $('angles').innerHTML=a;
 // AI
 const A=d.ai;let t;
 if(!d.cal)t='Primero calibren el brazo (mantener REC 3 s o botón Calibrar).';
 else if(!cur.u)t='Esta rutina está vacía.';
 else if(!A.ready)t='<b>Sin entrenar</b> para "'+esc(cur.name)+'". Pulsen Entrenar IA (o mantengan GRIP 2 s).';
 else if(!A.watch)t='<b>Vigilancia apagada.</b> El modelo está listo.';
 else t='<b style="color:var(--ok)">Vigilando</b> cada reproducción de "'+esc(cur.name)+'".'+(A.trainS?' Entrenó en '+A.trainS.toFixed(1)+' s en el ESP32.':'');
 $('aiState').innerHTML=t;
 const tb=$('trainBox');
 if(A.collect){tb.style.display='block';$('trainTxt').textContent='Repetición limpia '+A.run+' de '+A.runs+' a '+A.runSpeed.toFixed(1)+'×. No toquen el brazo.';$('trainBar').style.width=((A.run-1+d.prog)/A.runs*100)+'%'}
 else if(d.mode=='learn'){tb.style.display='block';$('trainTxt').textContent='Aprendiendo: época '+A.epoch+' de '+A.epochs;$('trainBar').style.width=(A.epoch/A.epochs*100)+'%'}
 else tb.style.display='none';
 drawCurve(A.curve);
 if(A.model){let m='';for(let j=0;j<4;j++)m+='<tr><td>'+J[j]+'</td><td class="num">'+A.model.rmsRaw[j].toFixed(2)+'</td><td class="num">'+A.model.rmsRes[j].toFixed(2)+'</td><td class="num">'+A.model.limNo[j].toFixed(1)+'</td><td class="num"><b>'+A.model.lim[j].toFixed(1)+'</b></td></tr>';$('model').innerHTML=m}
 else $('model').innerHTML='<tr><td colspan="5" class="mute">Sin modelo para esta rutina.</td></tr>';
 if(stopSeen<0)stopSeen=A.stop.seq;
 else if(A.stop.seq>stopSeen){stopSeen=A.stop.seq;$('alertTxt').textContent='AI STOP: '+J[A.stop.j]+' se desvió '+A.stop.dev.toFixed(1)+'° de lo esperado (límite '+A.stop.lim.toFixed(1)+'°). ¿Obstáculo o empujón? El brazo se detuvo.';$('alert').classList.add('show')}
 $('logInfo').textContent=d.logN?('Recorrido registrado: '+d.logN+' muestras'+(d.logFull?' (memoria llena, se guardó el inicio)':'')+'. Descarguen con el brazo quieto.'):'';
 if(d.cycles!=cycN){cycN=d.cycles;loadCycles()}
}
function esc(s){return s.replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
async function loadCycles(){try{const c=await (await fetch('/api/cycles')).json();let h='';
 for(const x of c)h+='<tr><td>'+x.n+'</td><td class="num">'+x.sp.toFixed(1)+'×</td><td class="num">'+x.t.toFixed(2)+'</td><td class="num">'+x.tp.toFixed(2)+'</td>'+x.rms.map(v=>'<td class="num">'+v.toFixed(2)+'°</td>').join('')+'<td class="num">'+(x.pk==null?'–':x.pk.toFixed(2))+'</td></tr>';
 $('cyc').innerHTML=h||'<tr><td colspan="9" class="mute">Aún no hay ciclos.</td></tr>'}catch(e){}}
async function poll(){
 try{const r=await fetch('/api/poll?since='+since+'&ls='+ls);const d=await r.json();$('dot').classList.add('on');
  if(d.liveSeq<since){since=0;pts=[]}if(d.logSeq<ls)ls=0;
  for(const p of d.live)pts.push(p);since=d.liveSeq;if(pts.length&&pts[0][0]<since-W)pts=pts.filter(p=>p[0]>=since-W);
  for(const l of d.lines)lines.push(l);ls=d.logSeq;if(lines.length>80)lines=lines.slice(-80);
  const con=$('con'),atEnd=con.scrollTop+con.clientHeight>=con.scrollHeight-5;con.textContent=lines.join('\n');if(atEnd)con.scrollTop=con.scrollHeight;
  D=d;render(d);drawCharts();
 }catch(e){$('dot').classList.remove('on')}
 setTimeout(poll,250);
}
addEventListener('resize',()=>{if(D){drawCharts();drawCurve(D.ai.curve)}});
poll();
</script></body></html>)HTML";
