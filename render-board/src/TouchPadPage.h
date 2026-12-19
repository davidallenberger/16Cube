#pragma once
// The touch game pad page, served at http://192.168.4.1/play (WebRemote.cpp).
// It asks the cube for its state four times a second and sends the pad on
// every change, plus every 100 ms while a game is on screen (TouchPad.h).
#if CUBINA_WEB_REMOTE
#include <Arduino.h>

static const char TOUCH_PAD_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Cubina games</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{height:100%;margin:0;overflow:hidden;overscroll-behavior:none}
body{background:#0b0b0f;color:#e8e8ee;font:18px -apple-system,system-ui,sans-serif;
 -webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
button{font:inherit;color:inherit;background:#23232d;border:1px solid #3a3a48;border-radius:14px;padding:12px 16px}
button:active,.down{background:#3b6cff!important;border-color:#7fa0ff!important}
button:disabled{opacity:.35}
[hidden]{display:none!important}
#pick{height:100%;overflow:auto;padding:20px}
h1{font-size:26px;margin:0 0 6px}
.sub{color:#9a9aa8;min-height:24px;margin-bottom:14px}
#tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(160px,1fr));gap:14px}
#tiles button{min-height:96px;font-size:21px}
#again{display:flex;gap:12px;margin-bottom:14px}
#again button{font-size:20px}
#resume{background:#1d4d33;border-color:#2f7d54}
#pad{height:100%;display:flex;flex-direction:column}
#bar{display:flex;align-items:center;gap:10px;padding:8px 10px}
#bar button{padding:8px 14px;border-radius:10px}
#title{flex:1;text-align:center;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#link{color:#9a9aa8;font-size:14px;text-align:right;min-width:96px}
#zones{flex:1;display:flex;min-height:0;gap:10px;padding:0 10px 10px}
#move{flex:1;position:relative;touch-action:none;background:#15151c;border:1px solid #2b2b36;border-radius:22px}
#btns{flex:1;display:grid;gap:10px;touch-action:none}
#btns.two,#btns.four{grid-template-columns:1fr 1fr}
#btns div{display:flex;align-items:center;justify-content:center;text-align:center;touch-action:none;
 background:#23232d;border:1px solid #3a3a48;border-radius:22px;font-size:24px;font-weight:600}
.ar{position:absolute;font-size:44px;color:#4a4a5a;transform:translate(-50%,-50%);pointer-events:none}
.ar.on{color:#7fa0ff}
#hint{position:absolute;left:0;right:0;top:50%;transform:translateY(-50%);text-align:center;color:#6d6d7c;pointer-events:none}
#knob{position:absolute;width:76px;height:76px;margin:-38px;border-radius:50%;background:#3b6cff88;pointer-events:none}
#stop{position:fixed;left:50%;top:22%;transform:translate(-50%,-50%);background:#5a2323;border-radius:14px;padding:14px 22px;
 text-align:center;pointer-events:none}
#turn{display:none;position:fixed;inset:0;background:#0b0b0f;font-size:26px;align-items:center;justify-content:center;text-align:center}
/* Horizontal only (owner, 2026-12-18). */
@media (orientation:portrait){#turn{display:flex}}
</style></head><body>
<div id="pick"><h1>Pick a game</h1><div class="sub" id="state">Connecting…</div>
<div id="again" hidden><button id="resume">Resume</button><button id="end">End game</button></div>
<div id="tiles"></div></div>
<div id="pad" hidden>
<div id="bar"><button id="exit">Exit</button><button id="restart">New game</button><div id="title"></div>
<button id="mode"></button><div id="link"></div></div>
<div id="zones"><div id="move">
<div class="ar" style="left:50%;top:12%">▲</div><div class="ar" style="left:50%;top:88%">▼</div>
<div class="ar" style="left:90%;top:50%">▶</div><div class="ar" style="left:10%;top:50%">◀</div>
<div id="hint"></div><div id="knob" hidden></div></div><div id="btns"></div></div></div>
<div id="stop" hidden></div>
<div id="turn">Turn the screen sideways</div>
<script>
const $=id=>document.getElementById(id),UP=1,DOWN=2,RIGHT=4,LEFT=8,A=16,B=32,X=64,Y=128,R1=1024;
// Controls per game. mv: how the move area works (stick games have no choice).
const GAMES={
 'Snake 2D':{mv:'swipe',b:[]},
 'Snake 3D':{mv:'swipe',b:[['Up',Y],['Down',A]]},
 'Tetris 2D':{mv:'arrows',b:[['Turn left',B],['Turn right',A]]},
 'Tetris 3D':{mv:'arrows',b:[['Tip',X],['Spin',A],['Tip back',B],['Faster',R1]]},
 'Breakout 2D':{mv:'stick',b:[['Launch',A]]},
 'Breakout 3D':{mv:'stick',b:[['Launch',A]]},
 'Asteroids 3D':{mv:'arrows',b:[['Shield',Y],['Teleport',A],['Fire',X],['Thrust',B]]},
 'Rubiks':{mv:'arrows',b:[['Turn back',B],['Turn',A]]}
};
const OTHER={mv:'arrows',b:[['X',X],['Y',Y],['A',A],['B',B]]};
let ws,st=null,heard=0,openedAt=0,playing=0,launchedAt=0,names=[],cfg=OTHER,mode='swipe',rtt=[],tileKey='';
let dir=0,sx=0,sy=0,last='',queued=false;const down=new Map(),keys=new Set();
const now=()=>Math.round(performance.now());
function connect(){
 openedAt=now();const w=ws=new WebSocket('ws://'+location.host+'/pad');
 w.onopen=()=>{heard=now();last='';ping()};
 w.onmessage=e=>{if(w!=ws)return;heard=now();st=JSON.parse(e.data);rtt.push(heard-st.t);if(rtt.length>40)rtt.shift();show()};
 w.onclose=()=>{if(w==ws){ws=null;setTimeout(connect,400)}};
}
const live=()=>ws&&ws.readyState==1;
function send(m){if(live())ws.send(m)}
function ping(){if(!document.hidden)send('ping:'+now())}
function bits(){let b=dir;down.forEach(v=>b|=v);keys.forEach(v=>b|=v);return b}
function push(force){
 if(!playing||document.hidden)return;
 const m='pad:'+bits().toString(16)+':'+sx+':'+sy;
 if(m!=last||force){last=m;send(m)}
}
function soon(){if(!queued){queued=true;setTimeout(()=>{queued=false;push()},16)}}
function letGo(){dir=sx=sy=0;down.clear();keys.clear();moveId=null;$('knob').hidden=true;
 document.querySelectorAll('.down').forEach(e=>e.classList.remove('down'));arrows()}
function nameOf(i){return names[i-st.first]||''}
function begin(i,launch){
 letGo();playing=i;last='';launchedAt=now();if(launch)send('play:'+i);
 const n=nameOf(i);cfg=GAMES[n]||OTHER;$('title').textContent=n;
 mode=cfg.mv=='stick'?'stick':localStorage.getItem('move '+n)||cfg.mv;
 const box=$('btns');box.innerHTML='';box.hidden=!cfg.b.length;box.className=cfg.b.length>2?'four':cfg.b.length>1?'two':'';
 cfg.b.forEach(([label,bit])=>{
  const d=document.createElement('div');d.textContent=label;box.append(d);
  d.onpointerdown=e=>{e.preventDefault();d.setPointerCapture(e.pointerId);down.set(e.pointerId,bit);d.classList.add('down');buzz();push()};
  d.onpointerup=d.onpointercancel=d.onlostpointercapture=e=>{if(down.delete(e.pointerId))push();if(![...down.values()].includes(bit))d.classList.remove('down')};
 });
 showMode();$('pick').hidden=true;$('pad').hidden=false;push(true);show();
}
function leave(){letGo();playing=0;$('pad').hidden=true;$('pick').hidden=false;show()}
// Full screen and locked sideways where the browser allows it (not iPhone).
function wide(){const d=document.documentElement;
 if(d.requestFullscreen&&!document.fullscreenElement)d.requestFullscreen().then(()=>screen.orientation.lock('landscape')).catch(()=>{})}
function buzz(){if(navigator.vibrate)navigator.vibrate(12)}
function showMode(){
 $('mode').hidden=mode=='stick';$('mode').textContent=mode=='swipe'?'Swipe':'Arrows';
 $('hint').textContent=mode=='swipe'?'Swipe anywhere here':mode=='stick'?'Touch and slide':'';
}
function arrows(){[UP,DOWN,RIGHT,LEFT].forEach((b,i)=>document.querySelectorAll('.ar')[i].classList.toggle('on',!!((dir|[...keys].reduce((a,v)=>a|v,0))&b)))}
// Move area: one finger. Swipe turns follow the finger, so it works without
// looking; Arrows goes by where the finger is; Stick is how far it has slid.
let moveId=null,ox=0,oy=0;
function heading(dx,dy){return Math.abs(dx)>Math.abs(dy)?(dx>0?RIGHT:LEFT):(dy>0?DOWN:UP)}
function steer(e){
 const r=$('move').getBoundingClientRect(),px=e.clientX,py=e.clientY;let d=dir;
 if(mode=='stick'){
  const c=v=>Math.max(-512,Math.min(512,Math.round(v*512/80)));sx=c(px-ox);sy=c(py-oy);
  $('knob').style.left=px-r.left+'px';$('knob').style.top=py-r.top+'px';soon();return;
 }
 if(mode=='swipe'){if(Math.hypot(px-ox,py-oy)>=22){d=heading(px-ox,py-oy);ox=px;oy=py}}
 else{const dx=px-r.left-r.width/2,dy=py-r.top-r.height/2;d=Math.hypot(dx,dy)<24?0:heading(dx/r.width,dy/r.height)}
 if(d!=dir){dir=d;if(d)buzz();arrows();push()}
}
const mv=$('move');
mv.onpointerdown=e=>{e.preventDefault();if(moveId!==null)return;moveId=e.pointerId;mv.setPointerCapture(moveId);
 ox=e.clientX;oy=e.clientY;$('knob').hidden=mode!='stick';steer(e)};
mv.onpointermove=e=>{if(e.pointerId===moveId)steer(e)};
mv.onpointerup=mv.onpointercancel=mv.onlostpointercapture=e=>{if(e.pointerId!==moveId)return;
 moveId=null;dir=sx=sy=0;$('knob').hidden=true;arrows();push()};
// Keyboard, for trying it on a computer.
const KEYS={ArrowUp:UP,ArrowDown:DOWN,ArrowLeft:LEFT,ArrowRight:RIGHT,z:A,x:B,a:X,s:Y};
onkeydown=e=>{const b=KEYS[e.key];if(b&&playing){e.preventDefault();keys.add(b);arrows();push()}};
onkeyup=e=>{if(keys.delete(KEYS[e.key])){arrows();push()}};
oncontextmenu=e=>e.preventDefault();
function show(){
 const quiet=!live()||now()-heard>700;
 if(st){
  names=st.games.split('|');
  // The cube left the game by itself (nobody playing, or a mode button).
  if(playing&&!quiet&&now()-launchedAt>1500&&(st.game!=playing||st.busy)){leave();return}
 }
 if(playing){
  const s=[...rtt].sort((a,b)=>a-b);
  $('link').textContent=s.length?s[s.length>>1]+' ms · max '+s[s.length-1]:'';
  const t=quiet?'Connection lost. Game paused.':st&&st.paused&&now()-launchedAt>1500?'Game paused':'';
  $('stop').hidden=!t;$('stop').textContent=t;return;
 }
 $('stop').hidden=true;
 const busy=st&&st.busy,on=st&&st.game;
 $('state').textContent=quiet||!st?'Connecting…':busy?'Someone else is playing'+(on?' '+nameOf(on):'')+'.':on?nameOf(on)+(st.paused?' is paused.':' is running.'):'The cube switches to your game at once.';
 $('again').hidden=quiet||!on||busy;if(on)$('resume').textContent='Resume '+nameOf(on);
 const key=st?st.games+(quiet||busy?1:0):'';
 if(key!=tileKey){tileKey=key;const g=$('tiles');g.innerHTML='';
  if(st)names.forEach((n,i)=>{const b=document.createElement('button');b.textContent=n;b.disabled=!!(quiet||busy);b.onclick=()=>{wide();begin(st.first+i,true)};g.append(b)})}
}
$('resume').onclick=()=>{if(st&&st.game){wide();begin(st.game,false)}};
$('end').onclick=()=>send('exit');
$('exit').onclick=()=>{send('exit');leave()};
$('restart').onclick=()=>begin(playing,true);
$('mode').onclick=()=>{mode=mode=='swipe'?'arrows':'swipe';localStorage.setItem('move '+$('title').textContent,mode);letGo();push();showMode()};
document.addEventListener('visibilitychange',()=>{if(document.hidden){letGo();if(playing)send('pad:0:0:0')}else push(true)});
setInterval(()=>push(true),100);
setInterval(()=>{ping();show();
 // A dead link can look open for a long time: replace it.
 if(ws&&!document.hidden&&now()-Math.max(heard,openedAt)>2500){const w=ws;ws=null;w.onclose=w.onmessage=w.onopen=null;try{w.close()}catch(e){}connect()}
},250);
connect();
</script></body></html>)HTML";
#endif
