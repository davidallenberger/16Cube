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
#tiles{display:grid;grid-template-columns:repeat(6,1fr);gap:14px;max-width:1100px}
#tiles button{padding:8px 8px 10px;font-size:18px;min-width:0}
/* One sheet of 5 x 2 pictures (web/make_game_icons.py). */
#tiles i{display:block;width:100%;aspect-ratio:1;border-radius:10px;margin-bottom:8px;background:#15151c url(/icons3.jpg);background-size:500% 200%}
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
#shapes{flex:1;display:grid;grid-template-columns:repeat(5,1fr);gap:10px}
#shapes div{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:6px;touch-action:none;
 background:#23232d;border:1px solid #3a3a48;border-radius:22px;font-size:18px;font-weight:600}
#shapes div.down{background:#3b4a8a}
#shapes svg{width:62%;max-height:64%;fill:none;stroke-width:5;stroke-linejoin:round;stroke-linecap:round}
#cube{flex:1;min-width:0;width:100%;height:100%;touch-action:none}
#btns{flex:1;display:grid;gap:10px;touch-action:none}
#btns.one{flex:.22}
#btns.two{flex:.6}
#btns.col{flex:.375}
#btns.side{flex:.25}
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
<div id="hint"></div><div id="knob" hidden></div></div><div id="btns"></div><div id="shapes" hidden></div><canvas id="cube" hidden></canvas></div></div>
<div id="stop" hidden></div>
<div id="turn">Turn the screen sideways</div>
<script>
const $=id=>document.getElementById(id),UP=1,DOWN=2,RIGHT=4,LEFT=8,A=16,B=32,X=64,Y=128,L2=512,R2=2048;
// Controls per game. mv: how the move area works (stick games have no choice).
const GAMES={
 'Snake 2D':{mv:'swipe',b:[]},
 'Snake 3D':{mv:'swipe',b:[['Up',Y],['Down',A]]},
 // Slide to move, swipe down to drop (owner, 2026-12-20). ms: how quick the
 // swipe must be. In 3D a slow slide down brings the piece toward you (deep).
 'Tetris 2D':{mv:'slide',drop:UP,ms:200,b:[['Turn left',B],['Turn right',A]]},
 'Tetris 3D':{mv:'slide',drop:L2|R2,ms:200,deep:true,b:[['Tip',X],['Spin',A],['Tip back',B]]},
 // The paddle follows the finger: slow drags are precise, fast swipes go up to
 // 3x as far, and a flick glides to a stop (owner, 2026-12-20).
 // At the start Launch plays Classic, Zoom thru the ball that smashes on
 // through the bricks and steers, Watch lets the cube play (owner, 2026-12-20).
 // In a game any of them launches.
 'Breakout 2D':{mv:'paddle',b:[['Launch',A],['Zoom thru',X]]},
 'Breakout 3D':{mv:'paddle',b:[['Launch',A],['Zoom thru',X],['Watch',Y]]},
 // Shape Fun (owner, 2026-12-20): tap a shape, it lands on the cube and fades.
 'Shape Fun':{mv:'shapes',b:[]},
 'Frogger':{mv:'swipe',hint:'Swipe to hop. One hop for each swipe.',b:[]},
 'Pellet Chase 2D':{mv:'swipe',b:[]},
 'Rubiks':{mv:'cube',b:[]}
};
// Order of the pictures in the sheet.
const ICONS=['Tetris 3D','Tetris 2D','Breakout 3D','Breakout 2D','Snake 3D','Snake 2D','Rubiks','Frogger','Pellet Chase 2D','Shape Fun'];
// Menu order: six across, so the 2D games and Rubik's fill the top row.
const MENU=['Tetris 2D','Breakout 2D','Snake 2D','Frogger','Pellet Chase 2D','Rubiks','Tetris 3D','Breakout 3D','Snake 3D','Shape Fun'];
const OTHER={mv:'arrows',b:[['X',X],['Y',Y],['A',A],['B',B]]};
let ws,st=null,heard=0,openedAt=0,playing=0,launchedAt=0,names=[],cfg=OTHER,mode='swipe',rtt=[],tileKey='';
let steps=[],trail=[],dropped=false,dir=0,sx=0,sy=0,last='',queued=false;const down=new Map(),keys=new Set();
const now=()=>Math.round(performance.now());
function connect(){
 openedAt=now();const w=ws=new WebSocket('ws://'+location.host+'/pad');
 w.onopen=()=>{heard=now();last='';ping()};
 w.onmessage=e=>{if(w!=ws)return;heard=now();st=JSON.parse(e.data);if(playing&&cfg.mv=='cube')R.sync();rtt.push(heard-st.t);if(rtt.length>40)rtt.shift();show()};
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
function letGo(){dir=sx=sy=0;steps=[];down.clear();keys.clear();moveId=null;$('knob').hidden=true;
 document.querySelectorAll('.down').forEach(e=>e.classList.remove('down'));arrows()}
function nameOf(i){return names[i-st.first]||''}
function begin(i,launch){
 letGo();playing=i;last='';launchedAt=now();if(launch)send('play:'+i);
 const n=nameOf(i);cfg=GAMES[n]||OTHER;$('title').textContent=n;
 const solid=cfg.mv=='cube',sh=cfg.mv=='shapes';$('move').hidden=solid||sh;$('shapes').hidden=!sh;if(sh)shapeGrid();$('cube').hidden=!solid;if(solid)R.reset();
 mode=solid||cfg.mv=='shapes'||cfg.mv=='paddle'||cfg.mv=='stick'||cfg.mv=='slide'?cfg.mv:localStorage.getItem('move '+n)||cfg.mv;
 const box=$('btns');box.innerHTML='';box.hidden=!cfg.b.length;box.className=cfg.mv=='slide'?'col':cfg.mv=='paddle'?'side':cfg.b.length>2?'four':cfg.b.length>1?'two':'one';
 cfg.b.forEach(([label,bit])=>{
  const d=document.createElement('div');d.textContent=label;box.append(d);
  d.onpointerdown=e=>{e.preventDefault();d.setPointerCapture(e.pointerId);down.set(e.pointerId,bit);d.classList.add('down');buzz();push()};
  d.onpointerup=d.onpointercancel=d.onlostpointercapture=e=>{if(down.delete(e.pointerId))push();if(![...down.values()].includes(bit))d.classList.remove('down')};
 });
 showMode();$('pick').hidden=true;$('pad').hidden=false;push(true);show();if(solid)R.draw();
}
function leave(){letGo();playing=0;$('pad').hidden=true;$('pick').hidden=false;show()}
// Full screen and locked sideways where the browser allows it (not iPhone).
function wide(){const d=document.documentElement;
 if(d.requestFullscreen&&!document.fullscreenElement)d.requestFullscreen().then(()=>screen.orientation.lock('landscape')).catch(()=>{})}
function buzz(){if(navigator.vibrate)navigator.vibrate(12)}
function showMode(){
 $('mode').hidden=mode=='stick'||mode=='paddle'||mode=='slide'||mode=='shapes';document.querySelectorAll('.ar').forEach((e,i)=>e.hidden=mode=='slide'&&!cfg.deep&&i<1);$('mode').textContent=mode=='cube'?'Reset view':mode=='swipe'?'Swipe':'Arrows';
 $('hint').textContent=mode=='swipe'?cfg.hint||'Swipe anywhere here':mode=='stick'?'Touch and slide':mode=='paddle'?'Drag to move. Swipe fast to go far.':mode=='slide'?(cfg.deep?'Slide to move. Flick down to drop.':'Slide to move. Swipe down to drop.'):'';
}
function arrows(){[UP,DOWN,RIGHT,LEFT].forEach((b,i)=>document.querySelectorAll('.ar')[i].classList.toggle('on',!!((dir|[...keys].reduce((a,v)=>a|v,0))&b)))}
// Move area: one finger. Swipe turns follow the finger, so it works without
// looking; Arrows goes by where the finger is; Stick is how far it has slid.
let moveId=null,ox=0,oy=0,tapped=false;
function heading(dx,dy){return Math.abs(dx)>Math.abs(dy)?(dx>0?RIGHT:LEFT):(dy>0?DOWN:UP)}
function steer(e){
 const r=$('move').getBoundingClientRect(),px=e.clientX,py=e.clientY;let d=dir;
 if(mode=='stick'){
  const c=v=>Math.max(-512,Math.min(512,Math.round(v*512/80)));sx=c(px-ox);sy=c(py-oy);
  $('knob').style.left=px-r.left+'px';$('knob').style.top=py-r.top+'px';soon();return;
 }
 if(mode=='paddle'){paddle(px,py);return}
 if(mode=='slide'){trail.push([now(),px,py]);slide();return}
 if(mode=='swipe'){if(Math.hypot(px-ox,py-oy)>=22){d=heading(px-ox,py-oy);ox=px;oy=py}}
 else{const dx=px-r.left-r.width/2,dy=py-r.top-r.height/2;d=Math.hypot(dx,dy)<24?0:heading(dx/r.width,dy/r.height)}
 if(d)tapped=false;
 if(d!=dir){dir=d;if(d)buzz();arrows();push()}
}
// Slide: one step for every 34 px, however fast. A swipe down drops, once for
// each touch, after the steps already made.
function add(n,plus,minus){const d=n>0?plus:minus,back=n>0?minus:plus;
 if(steps.includes(back))steps=steps.filter(s=>s!=back);for(let i=Math.abs(n);i&&steps.length<15;i--)steps.push(d);buzz()}
function slide(){
 if(moveId===null||dropped||!trail.length)return;
 const[,x,y]=trail[trail.length-1],t=now();
 while(trail.length>1&&t-trail[0][0]>cfg.ms)trail.shift();
 if(trail.length==1)trail[0][0]=t;
 const dx=x-trail[0][1],dy=y-trail[0][2];
 // 2D: any swipe down since the last sideways step; 3D: only a quick one.
 const fall=cfg.deep?dy>=60&&dy>2*Math.abs(dx):y-oy>=70&&y-oy>2*Math.abs(x-ox);
 if(fall){dropped=true;steps.push(cfg.drop);buzz();return}
 const nx=Math.trunc((x-ox)/34),ny=Math.trunc((y-oy)/34),side=Math.abs(x-ox)>=Math.abs(y-oy);
 if(!cfg.deep){if(nx&&Math.abs(x-ox)>=y-oy){ox+=nx*34;oy=Math.min(oy,y);add(nx,RIGHT,LEFT)}if(y<oy)oy=y;return}
 if(side&&nx){ox+=nx*34;oy=y;add(nx,RIGHT,LEFT)}
 // Down waits until it is clearly not a flick.
 else if(!side&&ny&&(ny<0||dy<30)){oy+=ny*34;ox=x;add(ny,DOWN,UP)}
}
// Shape Fun: our ten shapes, in ShapeType order (Shapes.h). Each tap sends
// one; the cube picks the place, size and colors.
const SHAPES=[
 ['Box','<path d="M20 38 50 22 80 38 80 72 50 88 20 72Z M20 38 50 54 80 38 M50 54V88" stroke="#ff4060"/>'],
 ['Sphere','<circle cx="50" cy="55" r="32" stroke="#40c0ff"/><ellipse cx="50" cy="55" rx="32" ry="11" stroke="#40c0ff"/>'],
 ['Ovoid','<ellipse cx="50" cy="55" rx="24" ry="36" stroke="#ffb000"/>'],
 ['Tetrahedron','<path d="M50 18 84 82 16 82Z M50 18 58 64 84 82 M58 64 16 82" stroke="#40ff80"/>'],
 ['Octahedron','<path d="M50 14 82 55 50 96 18 55Z M18 55 50 66 82 55" stroke="#c060ff"/>'],
 ['Merkaba','<path d="M50 16 84 74 16 74Z M50 94 16 36 84 36Z" stroke="#ff60d0"/>'],
 ['Torus','<ellipse cx="50" cy="55" rx="36" ry="22" stroke="#ff7020"/><ellipse cx="50" cy="55" rx="14" ry="7" stroke="#ff7020"/>'],
 ['Cylinder','<ellipse cx="50" cy="26" rx="26" ry="9" stroke="#20e0d0"/><path d="M24 26V84 M76 26V84 M24 84A26 9 0 0 0 76 84" stroke="#20e0d0"/>'],
 ['Hemispheres','<path d="M18 52A32 32 0 0 1 82 52Z M18 58A32 32 0 0 0 82 58Z" stroke="#ffe040"/>'],
 ['Hourglass','<path d="M20 16H80L50 55 80 94H20L50 55Z" stroke="#80a0ff"/>']];
function shapeGrid(){const g=$('shapes');if(g.childElementCount)return;
 SHAPES.forEach(([n,art],i)=>{const d=document.createElement('div');d.innerHTML='<svg viewBox="0 0 100 110">'+art+'</svg>'+n;g.append(d);
  d.onpointerdown=e=>{e.preventDefault();send('shape:'+i);buzz();d.classList.add('down');setTimeout(()=>d.classList.remove('down'),150)}})}
// Paddle: 50 px of finger is one light; faster than 0.4 px/ms the gain
// rises, to 3x at 1.6 px/ms. Sent at most every 16 ms. Letting go while
// moving fast glides on, slowing to a stop in about a third of a second.
const PX=50;let pv={x:0,y:0,t:0,vx:0,vy:0},owe={x:0,y:0},glide=0,nudging=false;
function gain(v){return 1+2*Math.max(0,Math.min(1,(v-.4)/1.2))}
function owed(dx,dy){owe.x+=dx;owe.y+=dy;if(!nudging){nudging=true;setTimeout(sendNudge,16)}}
function sendNudge(){nudging=false;const x=Math.round(owe.x*100),y=Math.round(owe.y*100);if(!x&&!y)return;
 owe.x-=x/100;owe.y-=y/100;send('nudge:'+x+':'+y)}
function paddle(px,py){const t=now(),dt=Math.max(1,t-pv.t),dx=px-pv.x,dy=py-pv.y;
 if(pv.t){const k=gain(Math.hypot(dx,dy)/dt)/PX;owed(dx*k,dy*k);pv.vx=.6*pv.vx+.4*dx/dt;pv.vy=.6*pv.vy+.4*dy/dt}
 pv.x=px;pv.y=py;pv.t=t}
function fling(){clearInterval(glide);const s=Math.hypot(pv.vx,pv.vy);if(s<.8)return;
 let vx=pv.vx,vy=pv.vy;const k=gain(s)/PX;glide=setInterval(()=>{vx*=.8;vy*=.8;owed(vx*16*k,vy*16*k);if(Math.hypot(vx,vy)<.1)clearInterval(glide)},16)}
const mv=$('move');
mv.onpointerdown=e=>{e.preventDefault();if(moveId!==null)return;moveId=e.pointerId;mv.setPointerCapture(moveId);
 ox=e.clientX;oy=e.clientY;tapped=true;trail=[];dropped=false;clearInterval(glide);pv={x:e.clientX,y:e.clientY,t:now(),vx:0,vy:0};$('knob').hidden=mode!='stick';steer(e)};
mv.onpointermove=e=>{if(e.pointerId===moveId)steer(e)};
mv.onpointerup=mv.onpointercancel=mv.onlostpointercapture=e=>{if(e.pointerId!==moveId)return;
 if(e.type=='pointerup'&&mode=='swipe'&&cfg.tap&&tapped){dir=cfg.tap;buzz();push()}
 if(mode=='slide'&&cfg.deep&&!dropped){const n=Math.trunc((e.clientY-oy)/34);if(e.type=='pointerup'&&n>0&&Math.abs(e.clientX-ox)<e.clientY-oy)add(n,DOWN,UP)}
 if(mode=='paddle'&&e.type=='pointerup'&&now()-pv.t<60)fling();
 moveId=null;if(mode!='slide')dir=0;sx=sy=0;$('knob').hidden=true;arrows();push()};
// Rubik's: the page shows the same puzzle the cube shows. Flick a sticker and
// its layer turns that way; drag beside the puzzle to look around it. The
// turning rule is RubiksTurn.h's; the cube's own stickers have the last word.
const R=(()=>{
 const cv=$('cube'),g=cv.getContext('2d'),N=[[0,1,0],[0,-1,0],[0,0,1],[0,0,-1],[-1,0,0],[1,0,0]],
  INK={W:'#fff',Y:'#ffd500',G:'#00b84a',B:'#1a5cff',O:'#ff7a00',R:'#e8102a'},DIST=9;
 let S=[],yaw,pitch,anim=null,queue=[],sentAt=0,faces=[],hold=null,w=0,h=0,used=0;
 const ready=()=>S.length==54;
 function spin(v,a,d){const b=(a+1)%3,c=(a+2)%3,r=[...v];r[b]=-d*v[c];r[c]=d*v[b];return r}
 function swing(v,a,t){const b=(a+1)%3,c=(a+2)%3,r=[...v],C=Math.cos(t),s=Math.sin(t);r[b]=v[b]*C-v[c]*s;r[c]=v[b]*s+v[c]*C;return r}
 function each(f){N.forEach((n,i)=>{for(let x=-1;x<2;x++)for(let y=-1;y<2;y++)for(let z=-1;z<2;z++)if(x*n[0]+y*n[1]+z*n[2]==1)f([x,y,z],n,i)})}
 function load(t){S=[];let i=0;each((p,n)=>S.push({p,n,c:t[i++]}))}
 function text(){const m={};S.forEach(s=>m[s.p+'|'+s.n]=s.c);let t='';each((p,n)=>t+=m[p+'|'+n]);return t}
 // The light cube's x, y, z as seen by the player: right, up, toward them.
 const seen=v=>st&&st.burn?[v[1],v[2],-v[0]]:[-v[0],v[2],-v[1]];
 function eye(v){let[x,y,z]=seen(v),C=Math.cos(yaw),s=Math.sin(yaw);[x,z]=[x*C+z*s,z*C-x*s];C=Math.cos(pitch);s=Math.sin(pitch);[y,z]=[y*C-z*s,y*s+z*C];return[x,y,z]}
 function flat(e){const k=DIST/(DIST-e[2])*Math.min(w,h)/5.4;return[w/2+e[0]*k,h/2-e[1]*k]}
 function size(){const r=cv.getBoundingClientRect(),d=devicePixelRatio||1;w=r.width;h=r.height;cv.width=w*d;cv.height=h*d;g.setTransform(d,0,0,d,0,0)}
 function draw(){
  if(cv.hidden)return;size();g.clearRect(0,0,w,h);faces=[];
  if(!ready()){g.fillStyle='#9a9aa8';g.font='20px system-ui';g.textAlign='center';g.fillText('Scrambling…',w/2,h/2);return}
  const ink={};S.forEach(s=>ink[s.p+'|'+s.n]=s);
  const a=anim?anim.a:2,t=anim?anim.t:0,mine=p=>anim&&p[a]==anim.l,put=(v,p)=>mine(p)?swing(v,a,t):v;
  // Slabs across the turning axis never overlap: far ones first.
  const along=eye([0,1,2].map(i=>i==a?1:0))[2]*DIST;
  const deep=p=>{const e=eye(put(p,p));return e[0]**2+e[1]**2+(DIST-e[2])**2};
  const cubies=[];for(let x=-1;x<2;x++)for(let y=-1;y<2;y++)for(let z=-1;z<2;z++)cubies.push([x,y,z]);
  cubies.map(p=>({p,s:Math.abs(p[a]-along),d:deep(p)})).sort((m,n)=>Math.abs(m.s-n.s)>.01?n.s-m.s:n.d-m.d).forEach(({p})=>N.forEach(n=>{
   const mid=eye(put(p.map((v,i)=>v+n[i]*.5),p)),out=eye(put(n,p));
   if(-mid[0]*out[0]-mid[1]*out[1]+(DIST-mid[2])*out[2]<=0)return;
   const q=n.findIndex(v=>v),b=(q+1)%3,c=(q+2)%3;
   const path=(half,fill)=>{const pts=[[1,1],[1,-1],[-1,-1],[-1,1]].map(([m,k])=>{const v=p.map((e,i)=>e+n[i]*.5);v[b]+=m*half;v[c]+=k*half;return flat(eye(put(v,p)))});
    const o=new Path2D();pts.forEach((e,i)=>i?o.lineTo(...e):o.moveTo(...e));o.closePath();g.fillStyle=fill;g.fill(o);return o};
   const body=path(.5,'#101016'),s=ink[p+'|'+n];if(s)path(.43,INK[s.c]);faces.push({o:body,s});
  }));
 }
 function step(){
  if(!anim){anim=queue.shift()||null;if(!anim)return;anim.from=performance.now()}
  const k=Math.min(1,(performance.now()-anim.from)/200);anim.t=anim.d*Math.PI/2*(1-Math.cos(k*Math.PI))/2;
  if(k>=1){const{a,l,d}=anim;S.forEach(s=>{if(s.p[a]==l){s.p=spin(s.p,a,d);s.n=spin(s.n,a,d)}});S.forEach(s=>{s.p=s.p.map(v=>v+0);s.n=s.n.map(v=>v+0)});anim=null}
  draw();if(anim||queue.length)setTimeout(step,16);
 }
 function turn(a,l,d){if(queue.length>5)return;sentAt=now();send('turn:'+a+':'+(l+1)+':'+(d>0?1:0));buzz();const idle=!anim&&!queue.length;queue.push({a,l,d});if(idle)step()}
 function flick(s,dx,dy){
  let best=null,top=0;const from=s.p.map((v,i)=>v+s.n[i]*.5),m=flat(eye(from));
  for(let a=0;a<3;a++)if(!s.n[a])for(const d of[1,-1]){
   const e=flat(eye(swing(from,a,d*.12))),ex=e[0]-m[0],ey=e[1]-m[1],fit=(ex*dx+ey*dy)/(Math.hypot(ex,ey)||1);
   if(fit>top){top=fit;best=[a,s.p[a],d]}}
  if(best)turn(...best);
 }
 const at=e=>{const r=cv.getBoundingClientRect();return[e.clientX-r.left,e.clientY-r.top]};
 function hit(x,y){const d=devicePixelRatio||1;for(let i=faces.length-1;i>=0;i--)if(g.isPointInPath(faces[i].o,x*d,y*d))return faces[i].s||null;return null}
 cv.onpointerdown=e=>{e.preventDefault();if(hold||!ready())return;const[x,y]=at(e);cv.setPointerCapture(e.pointerId);hold={id:e.pointerId,x,y,s:anim?null:hit(x,y),busy:!!anim}};
 cv.onpointermove=e=>{if(!hold||e.pointerId!=hold.id||hold.done)return;const[x,y]=at(e),dx=x-hold.x,dy=y-hold.y;
  if(hold.busy){if(!anim){hold.busy=false;hold.s=hit(hold.x,hold.y)}return}
  if(hold.s){if(Math.hypot(dx,dy)>=18){hold.done=true;flick(hold.s,dx,dy)}return}
  yaw+=dx*.009;pitch=Math.max(-1.3,Math.min(1.3,pitch+dy*.009));hold.x=x;hold.y=y;follow();draw();if(now()-used>5000){used=now();send('use')}};
 cv.onpointerup=cv.onpointercancel=cv.onlostpointercapture=e=>{if(hold&&e.pointerId==hold.id)hold=null};
 addEventListener('resize',()=>draw());
 // The light cube shows the side that faces you here (owner, 2026-12-20):
 // turn the view past half way, plus a little so it cannot flip back and
 // forth, and the whole puzzle turns a quarter on the cube while this view
 // turns back by the same quarter, so what you see here does not move.
 function follow(){
  if(!ready()||anim||queue.length||Math.abs(yaw)<.87)return;
  const k=Math.sign(yaw),ny=yaw-k*Math.PI/2,lay=(v,y)=>{const[x,,z]=seen(v);return[x*Math.cos(y)+z*Math.sin(y),z*Math.cos(y)-x*Math.sin(y)]};
  const a=lay([1,0,0],yaw),d=[1,-1].find(d=>{const b=lay(spin([1,0,0],2,d),ny);return Math.abs(a[0]-b[0])+Math.abs(a[1]-b[1])<1e-6});
  S.forEach(s=>{s.p=spin(s.p,2,d);s.n=spin(s.n,2,d)});yaw=ny;sentAt=now();send('turn:2:3:'+(d>0?1:0));
 }
 function view(){yaw=-.55;pitch=.5;draw()}
 view();
 return{draw,view,text,turn,reset(){S=[];queue=[];anim=null;sentAt=now();view()},
  // Take the cube's stickers only when they include every turn sent.
  sync(){if(st.game!=playing||st.turns||anim||queue.length||st.t<=sentAt||!st.cube)return;if(!ready()||text()!=st.cube){load(st.cube);draw()}}};
})();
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
  // 2D games and Rubik's on the top row, 3D on the bottom (owner, 2026-12-20).
  const rank=n=>{const k=MENU.indexOf(n);return k<0?99:k};
  if(st)names.map((n,i)=>[n,i]).sort((a,b)=>rank(a[0])-rank(b[0])||a[1]-b[1]).forEach(([n,i])=>{const b=document.createElement('button');const k=ICONS.indexOf(n);if(k>=0){const p=document.createElement('i');p.style.backgroundPosition=(k%5)*25+'% '+(k/5|0)*100+'%';b.append(p)}b.append(n);b.disabled=!!(quiet||busy);b.onclick=()=>{wide();begin(st.first+i,true)};g.append(b)})}
}
$('resume').onclick=()=>{if(st&&st.game){wide();begin(st.game,false)}};
$('end').onclick=()=>send('exit');
$('exit').onclick=()=>{send('exit');leave()};
$('restart').onclick=()=>begin(playing,true);
$('mode').onclick=()=>{if(mode=='cube'){R.view();return}mode=mode=='swipe'?'arrows':'swipe';localStorage.setItem('move '+$('title').textContent,mode);letGo();push();showMode()};
document.addEventListener('visibilitychange',()=>{if(document.hidden){letGo();if(playing)send('pad:0:0:0')}else push(true)});
setInterval(()=>push(true),100);
// Slide steps go out as short presses, spaced so the cube sees each one.
setInterval(()=>{if(!playing||mode!='slide')return;slide();if(dir)dir=0;else if(steps.length)dir=steps.shift();else return;arrows();push()},60);
setInterval(()=>{ping();show();
 // A dead link can look open for a long time: replace it.
 if(ws&&!document.hidden&&now()-Math.max(heard,openedAt)>2500){const w=ws;ws=null;w.onclose=w.onmessage=w.onopen=null;try{w.close()}catch(e){}connect()}
},250);
connect();
</script></body></html>)HTML";
#endif
