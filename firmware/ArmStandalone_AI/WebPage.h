// WebPage.h - web panel served by the ESP32 (no internet needed, no external files).
// Open http://192.168.4.1 after joining the arm's Wi-Fi.
#pragma once

const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Brazo P8</title>
<style>
/* Pastel: lavender base, mint = OK/moving, peach = AI, rose = stop/record. Same palette day and night. */
:root{color-scheme:light;--bg:#f6f2fd;--card:#fffdfe;--ink:#3a3352;--mute:#857d9f;--line:#ebe4f7;--soft:#f3eefc;
--acc:#7466cf;--acc2:#b8aef0;--ai:#e8914a;--aiband:rgba(248,184,130,.30);--bad:#e8637c;--ok:#3f9f82;--rec:#ec7f93;
--mint:#ddf5ec;--mintInk:#2b6e5a;--peach:#ffeedd;--peachInk:#9a5420;--rose:#ffe3ea;--roseInk:#9e3550;--lilac:#ece6ff;--lilacInk:#54449f;--sky:#e1f0ff;--skyInk:#2f5f8f}
*{box-sizing:border-box}
body{margin:0;font:15px/1.45 ui-rounded,"SF Pro Rounded","Nunito","Varela Round",system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;color:var(--ink);padding-bottom:90px;
background:var(--bg) linear-gradient(165deg,#fdeef4 0%,#f4efff 38%,#eaf7f3 72%,#eef6ff 100%) fixed}
header{display:flex;align-items:center;gap:10px;padding:12px 16px;position:sticky;top:0;z-index:5;background:rgba(250,246,255,.82);backdrop-filter:blur(10px);-webkit-backdrop-filter:blur(10px);border-bottom:1px solid var(--line)}
h1{font-size:18px;margin:0;flex:1;min-width:0;letter-spacing:-.01em;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}h2{font-size:15px;margin:0 0 12px;color:var(--lilacInk)}
.pill{padding:4px 12px;border-radius:99px;font-size:13px;font-weight:700;background:var(--lilac);color:var(--lilacInk)}
.pill.play,.pill.move{background:var(--sky);color:var(--skyInk)}.pill.rec{background:var(--rose);color:var(--roseInk)}.pill.train,.pill.learn{background:var(--peach);color:var(--peachInk)}.pill.calib{background:var(--lilac);color:var(--lilacInk)}.pill.idle{background:var(--mint);color:var(--mintInk)}
.dot{width:11px;height:11px;border-radius:50%;background:var(--bad);box-shadow:0 0 0 3px var(--rose)}.dot.on{background:var(--ok);box-shadow:0 0 0 3px var(--mint)}
main{display:grid;gap:16px;padding:16px;max-width:1150px;margin:auto;grid-template-columns:minmax(0,1fr)}
@media(min-width:900px){main{grid-template-columns:minmax(0,1fr) minmax(0,1fr)}.wide{grid-column:1/-1}}
.card{background:var(--card);border:1px solid var(--line);border-radius:20px;padding:16px;box-shadow:0 8px 24px rgba(116,102,207,.08)}
button,.btn{font:inherit;font-weight:600;border:1px solid var(--line);background:var(--soft);color:var(--ink);border-radius:12px;padding:9px 14px;cursor:pointer;text-decoration:none;display:inline-block;transition:background .15s,transform .1s}
button:hover:not(:disabled),.btn:hover{background:var(--lilac)}button:active:not(:disabled){transform:scale(.97)}
button:focus-visible,.btn:focus-visible,input:focus-visible,select:focus-visible{outline:3px solid var(--acc2);outline-offset:2px}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff}button.pri:hover:not(:disabled){background:#6658c2}
button.recb{background:var(--rec);border-color:var(--rec);color:#fff}button.recb:hover:not(:disabled){background:#e36d83}
button:disabled{opacity:.4;cursor:not-allowed}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.rt{display:flex;align-items:center;gap:10px;padding:10px 12px;border:1px solid var(--line);border-radius:14px;margin-bottom:7px;cursor:pointer;background:#fff;transition:background .15s}
.rt:hover{background:var(--soft)}.rt.sel{border-color:var(--acc2);background:var(--lilac);box-shadow:inset 4px 0 0 var(--acc)}.rt.empty{color:var(--mute);background:transparent;border-style:dashed}
.rt .nm{flex:1;font-weight:700;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.rt.empty .nm{font-weight:400}
@media(max-width:480px){.rt{flex-wrap:wrap;row-gap:4px}.rt .nm{flex-basis:100%;white-space:normal}}
.badge{font-size:12px;font-weight:600;padding:2px 9px;border-radius:99px;background:var(--line);color:var(--mute);white-space:nowrap}.badge.ai{background:var(--peach);color:var(--peachInk)}.badge.lk{background:var(--mint);color:var(--mintInk)}
.num{font-variant-numeric:tabular-nums}.mute{color:var(--mute);font-size:13px}
input[type=text],input[type=number],select{font:inherit;padding:8px 11px;border:1px solid var(--line);border-radius:11px;background:#fff;color:var(--ink)}
input[type=range],input[type=checkbox]{accent-color:var(--acc)}input[type=range]{width:100%}
.bar{height:9px;background:var(--soft);border-radius:99px;overflow:hidden}.bar>i{display:block;height:100%;width:0;border-radius:99px;background:linear-gradient(90deg,var(--acc2),#f5a8c0)}
.charts{display:grid;gap:12px;grid-template-columns:minmax(0,1fr)}@media(min-width:700px){.charts{grid-template-columns:minmax(0,1fr) minmax(0,1fr)}}
.charts>div{background:#fff;border:1px solid var(--line);border-radius:14px;padding:8px 10px}
canvas{width:100%;height:150px;display:block}
table{border-collapse:collapse;width:100%;font-size:13px}th,td{padding:6px 7px;border-bottom:1px solid var(--line);text-align:right}th{color:var(--mute);font-weight:600}th:first-child,td:first-child{text-align:left}
.alert{display:none;background:linear-gradient(90deg,#ffd3dd,#ffe6ec);color:#8a2441;border-bottom:2px solid #f4a3b5;padding:12px 16px;font-weight:700;align-items:center;gap:10px}.alert.show{display:flex}
.alert button{background:var(--bad);color:#fff;border:0}
.recbox{display:none;background:var(--rose);color:var(--roseInk);border-radius:14px;padding:12px;margin-top:10px}.recbox.show{display:block}
#stop{position:fixed;left:12px;right:12px;bottom:12px;height:60px;font-size:21px;font-weight:800;letter-spacing:.04em;background:linear-gradient(90deg,#e8637c,#ef7d92);color:#fff;border:0;border-radius:18px;z-index:9;box-shadow:0 8px 22px rgba(232,99,124,.35)}
#stop:hover{background:#e0566f}
pre{margin:0;max-height:180px;overflow:auto;font-size:12px;white-space:pre-wrap;background:var(--soft);border-radius:12px;padding:10px;font-family:ui-monospace,Consolas,monospace}
.legend{display:flex;gap:14px;flex-wrap:wrap;font-size:12px;color:var(--mute);margin-bottom:10px}
.legend i{display:inline-block;width:18px;height:3px;border-radius:2px;vertical-align:middle;margin-right:5px}
#toast{position:fixed;left:50%;transform:translateX(-50%);bottom:88px;background:var(--ink);color:#fff;padding:10px 16px;border-radius:12px;display:none;z-index:10;max-width:90%;box-shadow:0 6px 18px rgba(58,51,82,.25)}
#vbar{display:flex;gap:8px;align-items:center;padding:10px 16px;background:rgba(236,230,255,.55);border-bottom:1px solid var(--line);flex-wrap:wrap}
#vbar input{flex:1;min-width:150px;font-size:16px;border-radius:99px;padding:9px 16px}
#vbar #vgo{border-radius:99px}
#mic{font-size:18px;min-width:46px;min-height:44px;border-radius:99px;background:#fff}#mic.on{background:var(--rec);border-color:var(--rec);color:#fff;animation:pulse 1.2s infinite}
@keyframes pulse{50%{box-shadow:0 0 0 8px rgba(236,127,147,.25)}}
#vst{width:100%;font-size:13px;color:var(--mute);min-height:1em}
#vhelp{width:100%;font-size:13px}#vhelp summary{cursor:pointer;color:var(--acc);font-weight:600}#vhelp ul{margin:6px 0 0;padding-left:18px;columns:2;column-gap:24px}@media(max-width:600px){#vhelp ul{columns:1}}
.lang{display:flex;border:1px solid var(--line);border-radius:99px;overflow:hidden;background:#fff}.lang button{border:0;border-radius:0;padding:5px 12px;font-weight:700;background:transparent}.lang button.on{background:var(--acc);color:#fff}
#logo{height:76px;width:auto;margin:-10px 0 -10px 4px;cursor:zoom-in;filter:drop-shadow(0 3px 6px rgba(58,51,82,.2))}
@media(max-width:600px){#logo{height:52px;margin:-6px 0 -6px 2px}}
@media(max-width:480px){#logo{height:50px}header{gap:7px;padding:10px 12px}h1{font-size:16px}}
#logoBig{position:fixed;inset:0;background:rgba(58,51,82,.45);display:none;align-items:center;justify-content:center;z-index:30;cursor:zoom-out;padding:20px}#logoBig.show{display:flex}
#logoBig img{width:min(80vw,340px);height:auto;filter:drop-shadow(0 10px 30px rgba(0,0,0,.3))}
@media (prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style></head><body>
<header><span class="dot" id="dot"></span><h1>Brazo P8 · IA</h1><span class="pill" id="mode">…</span>
<div class="lang"><button id="lgES" onclick="setLang('es')">ES</button><button id="lgEN" onclick="setLang('en')">EN</button></div>
<img id="logo" src="/logo.webp" alt="Robotic Arm Engineering Team" onclick="$('logoBig').classList.add('show')"></header>
<div id="logoBig" onclick="this.classList.remove('show')"><img src="/logo.webp" alt="Robotic Arm Engineering Team"></div>
<div id="vbar"><button id="mic" onclick="micClick()" data-tt="micTitle">🎤</button>
<input type="text" id="vin" enterkeyhint="send" autocomplete="off" data-p="vPh"><button id="vgo" onclick="sendVoice()" data-t="vSend">Enviar</button>
<div id="vst"></div>
<details id="vhelp"><summary data-t="vHelpT">Comandos de voz</summary><ul id="vlist"></ul></details></div>
<div class="alert" id="alert"><span id="alertTxt" style="flex:1"></span><button onclick="hideAlert()">OK</button></div>
<main>

<section class="card">
<h2 data-t="hRout">Rutinas</h2>
<div id="rlist"></div>
<div class="row" style="margin-top:8px">
<button class="pri" id="bPlay" onclick="cmd('/api/cmd?c=play')" data-t="bPlay">▶ Reproducir</button>
<button id="bRen" onclick="ren()" data-t="bRen">Renombrar</button>
<button id="bDel" onclick="del()" data-t="bDel">Borrar</button>
<button id="bLock" onclick="lock()">Desproteger</button>
</div>
<div class="mute" style="margin-top:8px" data-h="protNote"></div>
<div class="row" style="margin-top:8px"><a class="btn" href="/RutinasGuardadas.h" download data-t="bSaveCode">Guardar rutinas en el código</a>
<span class="mute" style="flex:1;min-width:180px" data-t="saveCodeNote"></span></div>
<div style="margin-top:14px;border-top:1px solid var(--line);padding-top:12px">
<div class="mute" style="margin-bottom:6px" data-t="recNote"></div>
<div class="row"><input type="text" id="rname" maxlength="23" data-p="rnamePh" style="flex:1;min-width:150px">
<select id="rslot"></select><button class="recb" id="bRec" onclick="rec()" data-t="bRec">● Grabar</button></div>
<div class="recbox" id="recbox"><b><span data-t="recording">Grabando</span> <span id="recNm"></span></b> · <span class="num" id="recS">0.0</span> <span data-t="of30">s de 30 s</span><br>
<span class="mute" style="color:inherit" data-t="gripNote"></span>
<div class="row" style="margin-top:8px"><button class="pri" onclick="cmd('/api/cmd?c=recstop')" data-t="bRecStop">■ Terminar y guardar</button></div></div>
</div>
</section>

<section class="card">
<h2 data-t="hPlay">Reproducción</h2>
<div class="row"><span data-t="speed">Velocidad</span><b class="num" id="spV" style="margin-left:auto">1.0×</b></div>
<input type="range" id="sp" min="0.5" max="2" step="0.1" value="1">
<div class="row mute"><span>0.5×</span><span style="margin-left:auto">2×</span></div>
<div class="row" style="margin-top:12px"><label><input type="checkbox" id="lp"> <span data-t="loop">Modo loop</span></label>
<input type="number" id="lpn" min="0" max="50" value="5" style="width:74px"><span class="mute" data-t="loopNote"></span></div>
<div style="margin-top:14px"><div class="row"><span id="cycTxt" class="mute"></span><span class="num mute" style="margin-left:auto" id="progTxt"></span></div>
<div class="bar"><i id="prog"></i></div></div>
<table style="margin-top:12px"><thead><tr><th data-t="thJoint">Articulación</th><th data-t="thMeas">Medido</th><th data-t="thCmd">Ordenado</th><th data-t="thLim">Límites</th></tr></thead><tbody id="angles"></tbody></table>
<div class="row" style="margin-top:12px">
<button id="bHome" onclick="cmd('/api/cmd?c=home')" data-t="bHome">Ir a home</button>
<button id="bGrip" onclick="cmd('/api/cmd?c=grip')">Gripper <span id="gripS"></span></button>
<button id="bCal" onclick="cal()" data-t="bCal">Calibrar</button></div>
</section>

<section class="card wide">
<h2 data-t="hLive">IA: lo que ve en vivo</h2>
<div class="legend"><span><i style="background:var(--ink)"></i><span data-t="lgErr"></span></span><span><i style="background:var(--ai)"></i><span data-t="lgExp"></span></span><span><i style="background:var(--aiband);height:10px"></i><span data-t="lgBand"></span></span><span><i style="background:var(--bad)"></i><span data-t="lgOut"></span></span></div>
<div class="charts" id="charts"></div>
<div class="mute" style="margin-top:6px" data-t="liveNote"></div>
</section>

<section class="card">
<h2 data-t="hTrain">IA: entrenamiento</h2>
<div id="aiState" style="margin-bottom:10px"></div>
<div class="row"><button class="pri" id="bTrain" onclick="train()" data-t="bTrain">Entrenar IA</button><button id="bWatch" onclick="cmd('/api/cmd?c=watch')" data-t="bWatch">Vigilancia on/off</button></div>
<div id="trainBox" style="display:none;margin-top:10px"><div class="row"><span id="trainTxt"></span></div><div class="bar"><i id="trainBar"></i></div></div>
<div style="margin-top:12px" class="mute" data-t="curveT"></div>
<canvas id="curve" style="height:140px"></canvas>
<div class="legend"><span><i style="background:var(--acc)"></i><span data-t="lgTrain"></span></span><span><i style="background:var(--ai)"></i><span data-t="lgVal"></span></span></div>
</section>

<section class="card">
<h2 data-t="hModel">IA: lo que aprendió</h2>
<table><thead><tr><th data-t="thJoint"></th><th data-t="thRms"></th><th data-t="thLeft"></th><th data-t="thLimNo"></th><th data-t="thLimAi"></th></tr></thead><tbody id="model"></tbody></table>
<div class="mute" style="margin-top:8px" data-t="modelNote"></div>
</section>

<section class="card wide">
<h2 data-t="hCyc">Ciclos de la última reproducción</h2>
<div style="overflow-x:auto"><table><thead><tr><th>#</th><th data-t="thSp"></th><th data-t="thCycS"></th><th data-t="thRoutS"></th><th data-t="thRms0"></th><th data-t="thRms1"></th><th data-t="thRms2"></th><th data-t="thRms3"></th><th data-t="thPk"></th></tr></thead><tbody id="cyc"></tbody></table></div>
<div class="row" style="margin-top:10px">
<a class="btn" href="/trace.csv" download data-t="dlTrace"></a>
<a class="btn" href="/cycles.csv" download data-t="dlCyc"></a>
<a class="btn" href="/ai.csv" download data-t="dlAi"></a></div>
<div class="mute" id="logInfo" style="margin-top:6px"></div>
</section>

<section class="card wide"><h2 data-t="hMsg">Mensajes</h2><pre id="con"></pre></section>
</main>
<button id="stop" onclick="cmd('/api/cmd?c=stop')">STOP</button>
<div id="toast"></div>
<script>
const $=id=>document.getElementById(id);
const T={
es:{
 joints:['Base','Hombro','Codo','Muñeca'],
 modes:{idle:'Quieto',rec:'Grabando',move:'Moviendo',play:'Reproduciendo',train:'IA: repeticiones limpias',learn:'IA aprendiendo',calib:'Calibrando',live:'Live'},
 micTitle:'Hablar (comandos por voz)',vPh:'Di o escribe un comando: «reproducir», «parar», «rutina dos»…',vSend:'Enviar',vHelpT:'Comandos de voz',
 vHelp:['«parar» / «alto» / «detener»','«reproducir» o «reproducir rutina dos»','«rutina tres» o el nombre de la rutina','«grabar» o «grabar llamada Saludo»','«terminar» o «guardar» (al grabar)','«velocidad 1,5» · «más rápido» · «más lento»','«loop 3 veces» · «quitar loop»','«abrir pinza» · «cerrar pinza»','«home» / «inicio»','«entrenar IA» · «calibrar»','«inglés» / «español»'],
 vListen:'Escuchando… di un comando.',vHeard:'Oí',vDid:'→',vNot:'No entendí',vNoMic:'Este navegador no permite el micrófono en esta página (http, sin internet). Toca el cuadro de texto y usa el 🎤 del teclado del celular: funciona igual.',vNoNet:'El reconocimiento de voz del navegador necesita internet y la red del brazo no tiene. Usa el 🎤 del teclado del celular en el cuadro de texto.',vErr:'Error de voz: ',vNoFree:'No hay espacios libres: desprotege o borra una rutina.',
 aStop:'Parar',aPlay:'Reproducir',aSel:'Seleccionar rutina',aRec:'Grabar',aRecStop:'Terminar grabación',aHome:'Ir a home',aOpen:'Abrir pinza',aClose:'Cerrar pinza',aGrip:'Pinza',aSpeed:'Velocidad',aLoopOn:'Loop',aLoopOff:'Quitar loop',aTrain:'Entrenar IA',aCal:'Calibrar',aLang:'Idioma',
 hRout:'Rutinas',bPlay:'▶ Reproducir',bRen:'Renombrar',bDel:'Borrar',bProt:'Proteger',bUnprot:'Desproteger',
 protNote:'Las rutinas quedan <b>protegidas</b> al guardarse: no se pueden grabar encima ni borrar hasta desprotegerlas.',
 bSaveCode:'Guardar rutinas en el código',saveCodeNote:'Pongan el archivo en la carpeta del sketch y vuelvan a subir: si la memoria se borra, el ESP32 las recupera solo.',
 recNote:'Grabar una rutina nueva: el brazo queda suelto, muévanlo a mano.',rnamePh:'Nombre (ej. Recoger cubo)',bRec:'● Grabar',recording:'Grabando',of30:'s de 30 s',gripNote:'GRIP abre/cierra el gripper (queda grabado).',bRecStop:'■ Terminar y guardar',
 empty:'(vacío)',aiBadge:'IA ✓',lkBadge:'🔒 protegida',optProt:' · protegida',optOver:' · sobrescribir',optEmpty:' · vacío',
 hPlay:'Reproducción',speed:'Velocidad',now:'ahora',loop:'Modo loop',loopNote:'ciclos (0 = hasta STOP)',cycle:'Ciclo',of:'de',loopStop:'(loop hasta STOP)',
 thJoint:'Articulación',thMeas:'Medido',thCmd:'Ordenado',thLim:'Límites',noCal:'sin calibrar',raw:'crudo',
 bHome:'Ir a home',bCal:'Calibrar',closed:'(cerrado)',open:'(abierto)',
 hLive:'IA: lo que ve en vivo',lgErr:'Error medido (pot − orden)',lgExp:'Lo que la IA esperaba',lgBand:'Tolerancia aprendida',lgOut:'Fuera de lo normal',liveNote:'Últimos 10 s en movimiento. Eje vertical en grados.',expected:'esperado',
 hTrain:'IA: entrenamiento',bTrain:'Entrenar IA',bWatch:'Vigilancia on/off',curveT:'Curva de aprendizaje (pérdida)',lgTrain:'Entrenamiento',lgVal:'Validación',curveEmpty:'Aparece al entrenar.',epochs:'épocas',
 aiNoCal:'Primero calibren el brazo (mantener REC 3 s o botón Calibrar).',aiEmpty:'Esta rutina está vacía.',aiUntrained:'<b>Sin entrenar</b> para "{n}". Pulsen Entrenar IA (o mantengan GRIP 2 s).',aiOff:'<b>Vigilancia apagada.</b> El modelo está listo.',aiOn:'<b style="color:var(--ok)">Vigilando</b> cada reproducción de "{n}".',aiTime:' Entrenó en {s} s en el ESP32.',
 trRun:'Repetición limpia {a} de {b} a {v}×. No toquen el brazo.',trLearn:'Aprendiendo: época {a} de {b}',
 hModel:'IA: lo que aprendió',thRms:'Error RMS',thLeft:'Queda tras IA',thLimNo:'Límite sin IA',thLimAi:'Límite con IA',noModel:'Sin modelo para esta rutina.',modelNote:'Grados. Un límite más estrecho detecta un choque antes y con menos fuerza.',
 stopMsg:'AI STOP: {j} se desvió {d}° de lo esperado (límite {l}°). ¿Obstáculo o empujón? El brazo se detuvo.',
 hCyc:'Ciclos de la última reproducción',thSp:'Vel.',thCycS:'Ciclo s',thRoutS:'Rutina s',thRms0:'RMS base',thRms1:'hombro',thRms2:'codo',thRms3:'muñeca',thPk:'Pico IA',noCyc:'Aún no hay ciclos.',
 dlTrace:'Descargar recorrido (CSV)',dlCyc:'Descargar ciclos (CSV)',dlAi:'Descargar IA (CSV)',logInfo:'Recorrido registrado: {n} muestras{f}. Descarguen con el brazo quieto.',logFull:' (memoria llena, se guardó el inicio)',
 hMsg:'Mensajes',noConn:'Sin conexión con el brazo',
 qRename:'Nuevo nombre',qUnprot:'Al desprotegerla se puede grabar encima o borrar "{n}". ¿Seguir?',qDel:'¿Borrar "{n}"? También se borra su modelo de IA.',qOver:'Se sobrescribirá "{n}". ¿Seguir?',qCal:'El brazo moverá cada articulación a 10° y 170°. Despejen el espacio. Los modelos de IA se borran. ¿Calibrar?',qTrain:'El brazo repetirá la rutina 3 veces (a 2×, 0.5× y 1×) y luego aprende. No lo toquen. ¿Empezar?'
},
en:{
 joints:['Base','Shoulder','Elbow','Wrist'],
 modes:{idle:'Idle',rec:'Recording',move:'Moving',play:'Playing',train:'AI: clean replays',learn:'AI learning',calib:'Calibrating',live:'Live'},
 micTitle:'Speak (voice commands)',vPh:'Say or type a command: "play", "stop", "routine two"…',vSend:'Send',vHelpT:'Voice commands',
 vHelp:['"stop" / "halt"','"play" or "play routine two"','"routine three" or the routine\'s name','"record" or "record named Wave"','"finish" or "save" (while recording)','"speed 1.5" · "faster" · "slower"','"loop 3 times" · "loop off"','"open gripper" · "close gripper"','"home"','"train AI" · "calibrate"','"Spanish" / "English"'],
 vListen:'Listening… say a command.',vHeard:'Heard',vDid:'→',vNot:'Did not understand',vNoMic:'This browser does not allow the microphone on this page (http, no internet). Tap the text box and use the 🎤 on the phone keyboard: it works the same.',vNoNet:'The browser\'s speech recognition needs internet and the arm\'s network has none. Use the 🎤 on the phone keyboard in the text box.',vErr:'Voice error: ',vNoFree:'No free slots: unprotect or delete a routine.',
 aStop:'Stop',aPlay:'Play',aSel:'Select routine',aRec:'Record',aRecStop:'Finish recording',aHome:'Go home',aOpen:'Open gripper',aClose:'Close gripper',aGrip:'Gripper',aSpeed:'Speed',aLoopOn:'Loop',aLoopOff:'Loop off',aTrain:'Train AI',aCal:'Calibrate',aLang:'Language',
 hRout:'Routines',bPlay:'▶ Play',bRen:'Rename',bDel:'Delete',bProt:'Protect',bUnprot:'Unprotect',
 protNote:'Routines are <b>protected</b> when saved: they cannot be recorded over or deleted until unprotected.',
 bSaveCode:'Save routines into the code',saveCodeNote:'Put the file in the sketch folder and upload again: if the memory is erased, the ESP32 restores them by itself.',
 recNote:'Record a new routine: the arm goes limp, move it by hand.',rnamePh:'Name (e.g. Pick cube)',bRec:'● Record',recording:'Recording',of30:'s of 30 s',gripNote:'GRIP opens/closes the gripper (it is recorded).',bRecStop:'■ Finish and save',
 empty:'(empty)',aiBadge:'AI ✓',lkBadge:'🔒 protected',optProt:' · protected',optOver:' · overwrite',optEmpty:' · empty',
 hPlay:'Playback',speed:'Speed',now:'now',loop:'Loop mode',loopNote:'cycles (0 = until STOP)',cycle:'Cycle',of:'of',loopStop:'(loop until STOP)',
 thJoint:'Joint',thMeas:'Measured',thCmd:'Commanded',thLim:'Limits',noCal:'not calibrated',raw:'raw',
 bHome:'Go home',bCal:'Calibrate',closed:'(closed)',open:'(open)',
 hLive:'AI: what it sees live',lgErr:'Measured error (pot − command)',lgExp:'What the AI expected',lgBand:'Learned tolerance',lgOut:'Out of normal',liveNote:'Last 10 s of motion. Vertical axis in degrees.',expected:'expected',
 hTrain:'AI: training',bTrain:'Train AI',bWatch:'Watch on/off',curveT:'Learning curve (loss)',lgTrain:'Training',lgVal:'Validation',curveEmpty:'Appears after training.',epochs:'epochs',
 aiNoCal:'Calibrate the arm first (hold REC 3 s or the Calibrate button).',aiEmpty:'This routine is empty.',aiUntrained:'<b>Not trained</b> for "{n}". Press Train AI (or hold GRIP 2 s).',aiOff:'<b>Watch off.</b> The model is ready.',aiOn:'<b style="color:var(--ok)">Watching</b> every replay of "{n}".',aiTime:' Trained in {s} s on the ESP32.',
 trRun:'Clean replay {a} of {b} at {v}×. Do not touch the arm.',trLearn:'Learning: epoch {a} of {b}',
 hModel:'AI: what it learned',thRms:'Error RMS',thLeft:'Left after AI',thLimNo:'Limit without AI',thLimAi:'Limit with AI',noModel:'No model for this routine.',modelNote:'Degrees. A tighter limit catches a collision sooner and with less force.',
 stopMsg:'AI STOP: {j} moved {d}° away from what was expected (limit {l}°). Obstacle or push? The arm stopped.',
 hCyc:'Cycles of the last replay',thSp:'Speed',thCycS:'Cycle s',thRoutS:'Routine s',thRms0:'RMS base',thRms1:'shoulder',thRms2:'elbow',thRms3:'wrist',thPk:'AI peak',noCyc:'No cycles yet.',
 dlTrace:'Download path (CSV)',dlCyc:'Download cycles (CSV)',dlAi:'Download AI (CSV)',logInfo:'Path logged: {n} samples{f}. Download with the arm still.',logFull:' (memory full, the start was kept)',
 hMsg:'Messages',noConn:'No connection with the arm',
 qRename:'New name',qUnprot:'Once unprotected, "{n}" can be recorded over or deleted. Continue?',qDel:'Delete "{n}"? Its AI model is deleted too.',qOver:'"{n}" will be overwritten. Continue?',qCal:'The arm will move each joint to 10° and 170°. Clear the space. AI models are deleted. Calibrate?',qTrain:'The arm will repeat the routine 3 times (at 2×, 0.5× and 1×) and then learn. Do not touch it. Start?'
}};
// server replies (Spanish, without accents) -> English
const ERR_EN={'Durante la reproduccion el gripper sigue la rutina.':'While playing, the gripper follows the routine.','No hay modelo de IA para esta rutina.':'No AI model for this routine.','El brazo esta ocupado. Pulsa STOP primero.':'The arm is busy. Press STOP first.','El brazo esta ocupado.':'The arm is busy.','Orden desconocida.':'Unknown command.','Rutina invalida.':'Invalid routine.','Primero calibra (mantener REC 3 s).':'Calibrate first (hold REC 3 s).','Esa rutina esta protegida. Desprotegela primero (candado).':'That routine is protected. Unprotect it first.','Esa rutina esta vacia.':'That routine is empty.','Termina la grabacion primero.':'Finish the recording first.','No se pudo borrar.':'Could not delete.','Rutina vacia.':'Empty routine.'};
let LANG='es';try{const l=localStorage.getItem('lang');if(l=='en'||l=='es')LANG=l;else if((navigator.language||'').startsWith('en'))LANG='en'}catch(e){}
const t=(k,v)=>{let s=(T[LANG][k]!==undefined?T[LANG][k]:T.es[k]);if(v&&typeof s=='string')for(const x in v)s=s.split('{'+x+'}').join(v[x]);return s};
const W=500;          // live charts: last 500 ticks = 10 s
let since=0,ls=0,D=null,pts=[],cycN=-1,stopSeen=-1,dragging=false,editLoop=false,lines=[];
const css=v=>getComputedStyle(document.documentElement).getPropertyValue(v).trim();
function toast(m){const e=$('toast');e.textContent=m;e.style.display='block';clearTimeout(e._t);e._t=setTimeout(()=>e.style.display='none',3500)}
async function cmd(u){try{const r=await fetch(u);if(!r.ok){const m=await r.text();toast(LANG=='en'&&ERR_EN[m]?ERR_EN[m]:m)}return r.ok}catch(e){toast(t('noConn'));return false}}
function sel(){return D?D.sel:0}
function ren(){const r=D.routines[sel()];const n=prompt(t('qRename'),r.name);if(n)cmd('/api/rename?i='+sel()+'&name='+encodeURIComponent(n))}
function lock(){const r=D.routines[sel()];if(r.lk&&!confirm(t('qUnprot',{n:r.name})))return;cmd('/api/lock?i='+sel()+'&on='+(r.lk?0:1))}
function del(){const r=D.routines[sel()];if(confirm(t('qDel',{n:r.name})))cmd('/api/delete?i='+sel())}
function rec(){const i=$('rslot').value;const r=D.routines[i];if(r.u&&!confirm(t('qOver',{n:r.name})))return;cmd('/api/record?i='+i+'&name='+encodeURIComponent($('rname').value))}
function cal(){if(confirm(t('qCal')))cmd('/api/cmd?c=calib')}
function train(){if(confirm(t('qTrain')))cmd('/api/cmd?c=train')}
function hideAlert(){$('alert').classList.remove('show')}
const sp=$('sp');sp.oninput=()=>{dragging=true;$('spV').textContent=(+sp.value).toFixed(1)+'×'};
sp.onchange=()=>{dragging=false;cmd('/api/speed?v='+sp.value)};
function sendLoop(){editLoop=false;cmd('/api/loop?on='+($('lp').checked?1:0)+'&n='+($('lpn').value||0))}
$('lp').onchange=sendLoop;$('lpn').onfocus=()=>editLoop=true;$('lpn').onchange=sendLoop;$('lpn').onblur=()=>editLoop=false;

// ---- language ----
function applyLang(){
 document.documentElement.lang=LANG;
 document.querySelectorAll('[data-t]').forEach(e=>e.textContent=t(e.dataset.t));
 document.querySelectorAll('[data-h]').forEach(e=>e.innerHTML=t(e.dataset.h));
 document.querySelectorAll('[data-p]').forEach(e=>e.placeholder=t(e.dataset.p));
 document.querySelectorAll('[data-tt]').forEach(e=>e.title=t(e.dataset.tt));
 document.querySelectorAll('[data-j]').forEach(e=>e.textContent=t('joints')[+e.dataset.j]);
 $('vlist').innerHTML='';t('vHelp').forEach(h=>{const li=document.createElement('li');li.textContent=h;$('vlist').appendChild(li)});
 $('lgES').classList.toggle('on',LANG=='es');$('lgEN').classList.toggle('on',LANG=='en');
 if(D){render(D);drawCurve(D.ai.curve);drawCharts()}cycN=-1;
}
function setLang(l){LANG=l;vst('');try{localStorage.setItem('lang',l)}catch(e){}applyLang();if(listening){listening=false;try{recog.stop()}catch(e){}setTimeout(micClick,300)}}

// ---- voice ----
const SR=window.SpeechRecognition||window.webkitSpeechRecognition;let recog=null,listening=false;
function vst(m){$('vst').textContent=m}
function updMic(){$('mic').classList.toggle('on',listening)}
function micClick(){
 if(listening){listening=false;try{recog.stop()}catch(e){}updMic();vst('');return}
 if(!SR||!window.isSecureContext){vst(t('vNoMic'));$('vin').focus();return}
 recog=new SR();recog.lang=LANG=='en'?'en-US':'es-ES';recog.continuous=true;recog.interimResults=false;
 recog.onresult=e=>{const r=e.results[e.results.length-1];if(r.isFinal)voice(r[0].transcript)};
 recog.onerror=e=>{if(e.error=='no-speech'||e.error=='aborted')return;listening=false;updMic();
  vst(e.error=='network'?t('vNoNet'):(e.error=='not-allowed'||e.error=='service-not-allowed'||e.error=='audio-capture')?t('vNoMic'):t('vErr')+e.error);$('vin').focus()};
 recog.onend=()=>{if(listening){try{recog.start()}catch(e){listening=false;updMic()}}else updMic()};
 listening=true;try{recog.start();vst(t('vListen'))}catch(e){listening=false;vst(t('vNoMic'))}updMic();
}
function sendVoice(){const v=$('vin').value.trim();if(v){voice(v);$('vin').value=''}}
$('vin').addEventListener('keydown',e=>{if(e.key=='Enter'){e.preventDefault();sendVoice()}});
const norm=s=>(' '+s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/[^a-z0-9.,]+/g,' ')+' ').replace(/\s+/g,' ');
const NW={un:1,uno:1,una:1,one:1,primera:1,primero:1,first:1,dos:2,two:2,segunda:2,segundo:2,second:2,tres:3,three:3,tercera:3,tercero:3,third:3,cuatro:4,four:4,cuarta:4,fourth:4,cinco:5,five:5,quinta:5,fifth:5,seis:6,six:6,siete:7,seven:7,ocho:8,eight:8,nueve:9,nine:9,diez:10,ten:10};
function num(s){const m=s.match(/(\d+(?:[.,]\d+)?)/);if(m)return parseFloat(m[1].replace(',','.'));for(const w of s.trim().split(' '))if(NW[w]!==undefined)return NW[w];return null}
const has=(s,words)=>new RegExp(' ('+words+') ').test(s);
const wait=ms=>new Promise(r=>setTimeout(r,ms));
async function voice(raw){
 if(!D)return;const s=norm(raw);let did='';
 const done=()=>vst(t('vHeard')+': «'+raw.trim()+'» '+(did?t('vDid')+' '+did:'· '+t('vNot')));
 if(has(s,'stop|para|parar|pare|paren|detener|detente|deten|detenga|alto|basta|halt|freeze|emergencia|emergency')){await cmd('/api/cmd?c=stop');did=t('aStop');return done()}
 if(has(s,'ingles|english')){setLang('en');did=t('aLang')+' EN';return done()}
 if(has(s,'espanol|spanish|castellano')){setLang('es');did=t('aLang')+' ES';return done()}
 if(D.mode=='rec'&&has(s,'termina|terminar|termine|guarda|guardar|guarde|listo|ya|fin|finish|done|save|end')){await cmd('/api/cmd?c=recstop');did=t('aRecStop');return done()}
 // routine by number or by name
 let idx=-1;const m=s.match(/ (rutina|routine|numero|number|la|the) ([a-z0-9]+) /);
 if(m){const n=num(' '+m[2]+' ');if(n>=1&&n<=D.routines.length)idx=n-1}
 if(idx<0)D.routines.forEach((r,i)=>{const nm=norm(r.name);if(r.u&&nm.trim().length>=3&&s.includes(nm))idx=i});
 const wantsRec=has(s,'graba|grabar|grabe|record');
 if(idx>=0&&!wantsRec&&idx!=D.sel){if(await cmd('/api/select?i='+idx)){did=t('aSel')+' '+(idx+1);await wait(350)}}
 if(has(s,'reproduce|reproducir|reproduzca|reproduzcan|play|ejecuta|ejecutar|corre|correr|inicia|iniciar|empieza|empezar|start|run|go|dale|arranca')){await cmd('/api/cmd?c=play');did=(did?did+' + ':'')+t('aPlay');return done()}
 if(wantsRec){let name='';const k=raw.match(/(?:llamad[ao]|nombre|named|called|como)\s+(.+)$/i);if(k)name=k[1].trim();
  let slot=-1;D.routines.forEach((r,i)=>{if(!r.u&&slot<0)slot=i});if(slot<0){toast(t('vNoFree'));did='';return done()}
  await cmd('/api/record?i='+slot+'&name='+encodeURIComponent(name));did=t('aRec')+' → '+(slot+1)+(name?' «'+name+'»':'');return done()}
 if(has(s,'home|inicio|casa|origen|reposo')){await cmd('/api/cmd?c=home');did=t('aHome');return done()}
 if(has(s,'abre|abrir|abra|abran|open|suelta|soltar|release')){if(D.grip=='closed')await cmd('/api/cmd?c=grip');did=t('aOpen');return done()}
 if(has(s,'cierra|cerrar|cierre|cierren|close|agarra|agarrar|grab|sujeta')){if(D.grip!='closed')await cmd('/api/cmd?c=grip');did=t('aClose');return done()}
 if(has(s,'pinza|gripper|garra')){await cmd('/api/cmd?c=grip');did=t('aGrip');return done()}
 if(has(s,'velocidad|speed|rapido|rapida|lento|lenta|despacio|faster|slower|fast|slow|acelera|frena')){
  let v=null;const n=num(s);
  if(has(s,'mas|faster|acelera|sube')&&!has(s,'lento|lenta|despacio|slower'))v=D.speed+0.5;
  else if(has(s,'menos|slower|frena|baja')||(has(s,'lento|lenta|despacio|slow')&&n==null))v=D.speed-0.5;
  else if(has(s,'media|half|mitad'))v=0.5;else if(has(s,'doble|double|maxima|max'))v=2;else if(has(s,'normal'))v=1;else if(n!=null)v=n;
  if(v!=null){v=Math.min(2,Math.max(0.5,Math.round(v*10)/10));await cmd('/api/speed?v='+v);did=t('aSpeed')+' '+v.toFixed(1)+'×';return done()}}
 if(has(s,'loop|bucle|repetir|repite|repeat|ciclos|cycles|veces|times')){
  if(has(s,'quita|quitar|quite|apaga|apagar|desactiva|desactivar|sin|off|no|stop'))
   {await cmd('/api/loop?on=0&n='+D.loopN);did=t('aLoopOff');return done()}
  let n=num(s);if(has(s,'siempre|infinito|forever|always|hasta'))n=0;if(n==null)n=D.loopN;n=Math.max(0,Math.min(50,Math.round(n)));
  await cmd('/api/loop?on=1&n='+n);did=t('aLoopOn')+' '+(n||'∞');return done()}
 if(has(s,'entrena|entrenar|entrene|train|aprende|aprender|learn')){train();did=t('aTrain');return done()}
 if(has(s,'calibra|calibrar|calibre|calibrate')){cal();did=t('aCal');return done()}
 return done();
}

// charts
const charts=[];
for(let j=0;j<4;j++){const d=document.createElement('div');d.innerHTML='<div class="row"><b data-j="'+j+'"></b><span class="mute num" style="margin-left:auto" id="cv'+j+'"></span></div><canvas id="c'+j+'"></canvas>';$('charts').appendChild(d);charts.push($('c'+j))}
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
  const p=pts[pts.length-1];$('cv'+j).textContent=p?((p[2+j]/100).toFixed(1)+'°'+(p[1]&1?' · '+t('expected')+' '+(p[6+j]/100).toFixed(1)+'° ±'+(p[10+j]/100).toFixed(1):'')):'';
 }
}
function drawCurve(c){
 const [g,w,h]=fit($('curve'));g.clearRect(0,0,w,h);if(!c||!c.length){g.fillStyle=css('--mute');g.font='12px system-ui';g.fillText(t('curveEmpty'),8,20);return}
 let mx=0;for(const p of c)mx=Math.max(mx,p[1],p[2]);const E=D.ai.epochs,L=34;
 const X=e=>L+(w-L-6)*e/E,Y=v=>6+(h-24)*(1-v/mx);
 g.strokeStyle=css('--line');g.fillStyle=css('--mute');g.font='11px system-ui';
 for(let k=0;k<=2;k++){const v=mx*k/2,y=Y(v);g.beginPath();g.moveTo(L,y);g.lineTo(w,y);g.stroke();g.fillText(v.toFixed(2),2,y+4)}
 g.fillText('0',L,h-4);g.fillText(String(E/2),X(E/2)-6,h-4);g.fillText(E+' '+t('epochs'),w-58,h-4);
 [[1,css('--acc')],[2,css('--ai')]].forEach(([k,col])=>{g.strokeStyle=col;g.lineWidth=2;g.beginPath();c.forEach((p,i)=>{i?g.lineTo(X(p[0]),Y(p[k])):g.moveTo(X(p[0]),Y(p[k]))});g.stroke()});
}
function render(d){
 const busy=!['idle','live'].includes(d.mode),r=d.routines,s=d.sel;
 $('mode').textContent=t('modes')[d.mode]||d.mode;$('mode').className='pill '+d.mode;
 // routines
 const L=$('rlist');L.textContent='';
 r.forEach((x,i)=>{const e=document.createElement('div');e.className='rt'+(i==s?' sel':'')+(x.u?'':' empty');
  const n=document.createElement('span');n.className='nm';n.textContent=(i+1)+'. '+(x.u?x.name:t('empty'));e.appendChild(n);
  if(x.u){const t=document.createElement('span');t.className='mute num';t.textContent=x.s.toFixed(1)+' s';e.appendChild(t)}
  if(x.ai){const b=document.createElement('span');b.className='badge ai';b.textContent=t('aiBadge');e.appendChild(b)}
  if(x.u&&x.lk){const b=document.createElement('span');b.className='badge lk';b.textContent=t('lkBadge');e.appendChild(b)}
  e.onclick=()=>{if(i!=D.sel)cmd('/api/select?i='+i)};L.appendChild(e)});
 const cur=r[s];
 $('bPlay').disabled=busy||!cur.u||!d.cal;$('bRen').disabled=!cur.u||d.mode=='rec';$('bDel').disabled=busy||!cur.u||cur.lk;
 $('bLock').disabled=!cur.u||d.mode=='rec';$('bLock').textContent=cur.lk?t('bUnprot'):t('bProt');
 $('bRec').disabled=busy||!d.cal;$('bHome').disabled=busy;$('bCal').disabled=busy;$('bGrip').disabled=d.mode=='play'||d.mode=='train';
 $('bTrain').disabled=busy||!cur.u||!d.cal;
 const rs=$('rslot'),keep=rs.value;let firstFree=-1;rs.textContent='';
 r.forEach((x,i)=>{const o=document.createElement('option');o.value=i;o.textContent=(i+1)+(x.u?(x.lk?t('optProt'):t('optOver')):t('optEmpty'));o.disabled=x.u&&x.lk;rs.appendChild(o);if(!x.u&&firstFree<0)firstFree=i});
 rs.value=(keep!==''&&rs._touched&&!(r[keep].u&&r[keep].lk))?keep:(firstFree>=0?firstFree:(cur.lk?'':s));rs.onchange=()=>rs._touched=true;
 if(rs.value==='')$('bRec').disabled=true;
 $('recbox').classList.toggle('show',d.mode=='rec');$('recNm').textContent='"'+cur.name+'"';$('recS').textContent=d.recS.toFixed(1);
 // replay
 if(!dragging&&document.activeElement!==sp){sp.value=d.speed;$('spV').textContent=d.speed.toFixed(1)+'×'+(Math.abs(d.speedNow-d.speed)>.05&&d.mode=='play'?' ('+t('now')+' '+d.speedNow.toFixed(1)+'×)':'')}
 if(!editLoop){$('lp').checked=d.loop;$('lpn').value=d.loopN}
 const playing=d.mode=='play'||d.mode=='move'||d.mode=='train';
 $('cycTxt').textContent=playing&&d.cycle?(t('cycle')+' '+d.cycle+(d.cycleTotal==0?' '+t('loopStop'):' '+t('of')+' '+d.cycleTotal)):(t('modes')[d.mode]||'');
 $('prog').style.width=(d.prog*100)+'%';$('progTxt').textContent=d.mode=='play'?Math.round(d.prog*100)+' %':'';
 $('gripS').textContent=d.grip=='closed'?t('closed'):t('open');
 let a='';for(let j=0;j<4;j++)a+='<tr><td>'+t('joints')[j]+'</td><td class="num">'+(d.jcal&&!d.jcal[j]?'<span style="color:var(--bad)">'+t('noCal')+'</span>'+(d.raw&&d.raw[j]?' <span class="mute">('+t('raw')+' '+d.raw[j]+')</span>':''):d.meas[j].toFixed(1)+'°')+'</td><td class="num">'+d.cmd[j].toFixed(1)+'°</td><td class="num mute">'+d.lim[0][j]+'–'+d.lim[1][j]+'°</td></tr>';
 $('angles').innerHTML=a;
 // AI
 const A=d.ai;let tx;
 if(!d.cal)tx=t('aiNoCal');
 else if(!cur.u)tx=t('aiEmpty');
 else if(!A.ready)tx=t('aiUntrained',{n:esc(cur.name)});
 else if(!A.watch)tx=t('aiOff');
 else tx=t('aiOn',{n:esc(cur.name)})+(A.trainS?t('aiTime',{s:A.trainS.toFixed(1)}):'');
 $('aiState').innerHTML=tx;
 const tb=$('trainBox');
 if(A.collect){tb.style.display='block';$('trainTxt').textContent=t('trRun',{a:A.run,b:A.runs,v:A.runSpeed.toFixed(1)});$('trainBar').style.width=((A.run-1+d.prog)/A.runs*100)+'%'}
 else if(d.mode=='learn'){tb.style.display='block';$('trainTxt').textContent=t('trLearn',{a:A.epoch,b:A.epochs});$('trainBar').style.width=(A.epoch/A.epochs*100)+'%'}
 else tb.style.display='none';
 drawCurve(A.curve);
 if(A.model){let m='';for(let j=0;j<4;j++)m+='<tr><td>'+t('joints')[j]+'</td><td class="num">'+A.model.rmsRaw[j].toFixed(2)+'</td><td class="num">'+A.model.rmsRes[j].toFixed(2)+'</td><td class="num">'+A.model.limNo[j].toFixed(1)+'</td><td class="num"><b>'+A.model.lim[j].toFixed(1)+'</b></td></tr>';$('model').innerHTML=m}
 else $('model').innerHTML='<tr><td colspan="5" class="mute">'+t('noModel')+'</td></tr>';
 if(stopSeen<0)stopSeen=A.stop.seq;
 else if(A.stop.seq>stopSeen){stopSeen=A.stop.seq;$('alertTxt').textContent=t('stopMsg',{j:t('joints')[A.stop.j],d:A.stop.dev.toFixed(1),l:A.stop.lim.toFixed(1)});$('alert').classList.add('show')}
 $('logInfo').textContent=d.logN?t('logInfo',{n:d.logN,f:d.logFull?t('logFull'):''}):'';
 if(d.cycles!=cycN){cycN=d.cycles;loadCycles()}
}
function esc(s){return s.replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
async function loadCycles(){try{const c=await (await fetch('/api/cycles')).json();let h='';
 for(const x of c)h+='<tr><td>'+x.n+'</td><td class="num">'+x.sp.toFixed(1)+'×</td><td class="num">'+x.t.toFixed(2)+'</td><td class="num">'+x.tp.toFixed(2)+'</td>'+x.rms.map(v=>'<td class="num">'+v.toFixed(2)+'°</td>').join('')+'<td class="num">'+(x.pk==null?'–':x.pk.toFixed(2))+'</td></tr>';
 $('cyc').innerHTML=h||'<tr><td colspan="9" class="mute">'+t('noCyc')+'</td></tr>'}catch(e){}}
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
applyLang();
poll();
</script></body></html>)HTML";
