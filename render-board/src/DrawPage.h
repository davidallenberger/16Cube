#pragma once
// The 3D drawing page, served at http://192.168.4.1/draw (WebRemote.cpp).
// A finger gives two directions; the guide surface under it gives the third.
// The strip moves that surface, also while drawing, so a line can travel
// anywhere in the cube. The page works out the lights; the cube stores them
// (Games/DrawLogic.h has the messages and the same guide lines).
#if CUBINA_WEB_REMOTE
#include <Arduino.h>

static const char DRAW_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Cubina drawing</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{height:100%;margin:0;overflow:hidden;overscroll-behavior:none}
body{background:#0b0b0f;color:#e8e8ee;font:17px -apple-system,system-ui,sans-serif;display:flex;flex-direction:column;
 -webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
button{font:inherit;color:inherit;background:#23232d;border:1px solid #3a3a48;border-radius:12px;padding:9px 13px}
button:active,button.on{background:#3b6cff;border-color:#7fa0ff}
button:disabled{opacity:.35}
[hidden]{display:none!important}
#bar{display:flex;gap:8px;padding:8px 10px;align-items:center}
#bar .gap{flex:1}
#main{flex:1;display:flex;min-height:0;gap:10px;padding:0 10px 10px}
#strip{width:92px;position:relative;touch-action:none;background:#15151c;border:1px solid #2b2b36;border-radius:20px;text-align:center;font-size:14px;color:#9a9aa8}
#strip span{position:absolute;left:0;right:0;pointer-events:none}
#knob{position:absolute;left:8px;right:8px;height:34px;margin-top:-17px;border-radius:12px;background:#3b6cff;pointer-events:none}
#view{flex:1;min-width:0;height:100%;touch-action:none}
#side{width:150px;display:flex;flex-direction:column;gap:8px}
#tools{display:flex;flex-wrap:wrap;gap:8px}
#tools button{flex:1 1 60px;padding:9px 4px}
#inks{flex:1;display:grid;grid-template-columns:repeat(3,1fr);gap:8px;min-height:0}
#inks div{border-radius:12px;border:3px solid transparent}
#inks div.on{border-color:#fff;box-shadow:0 0 0 3px #3b6cff}
#over{position:fixed;inset:0;background:#0b0b0fdd;display:flex;flex-direction:column;gap:16px;align-items:center;justify-content:center;font-size:24px;text-align:center}
#over button{font-size:21px;padding:14px 22px}
#turn{display:none;position:fixed;inset:0;background:#0b0b0f;font-size:26px;align-items:center;justify-content:center}
@media (orientation:portrait){#turn{display:flex}}
</style></head><body>
<div id="bar"><button id="exit">Exit</button><div class="gap"></div>
<button id="sheet">Sheet</button><button id="ball">Ball</button><button id="box">Box</button>
<button id="lines">Hide guide</button><div class="gap"></div>
<button id="reset">Reset view</button><button id="undo">Undo</button><button id="clear">Clear</button></div>
<div id="main"><div id="strip"><span id="hi" style="top:10px"></span><span id="lo" style="bottom:10px"></span><div id="knob"></div></div>
<canvas id="view"></canvas>
<div id="side"><div id="tools"><button id="draw">Draw</button><button id="erase">Erase</button><button id="move">Move guide</button></div><div id="inks"></div></div></div>
<div id="over"><div id="say">Connecting…</div><div id="ask"></div></div>
<div id="turn">Turn the screen sideways</div>
<script>
const $=id=>document.getElementById(id),now=()=>Math.round(performance.now());
// Same order as INK in Draw3d.cpp.
const INK=[[255,255,255],[255,30,30],[255,120,0],[255,215,0],[150,255,0],[0,225,40],[0,240,160],[0,205,255],[50,80,255],[145,50,255],[255,0,200],[255,110,130]];
const NONE=0,SHEET=1,BALL=2,BOX=3,DIST=46;
let ws,st=null,heard=0,openedAt=0;
let N=null,H=null,cells=new Uint8Array(0);   // canvas size, half size, the drawing
let want='',synced=0,askedAt=0,started=false,startedAt=0;
let kind=SHEET,facing=0,level={},size={},mid=[0,0,0],lines=true,tool='draw',ink=1,yaw,pitch;
let undo=[],stroke=null,queue=[],usedAt=0,guideSent='';

// ---- Link ----
const live=()=>ws&&ws.readyState==1;
function send(m){if(live())ws.send(m)}
function connect(){
 openedAt=now();const w=ws=new WebSocket('ws://'+location.host+'/pad');w.binaryType='arraybuffer';
 w.onopen=()=>{heard=now();if(synced){synced=0;want='push'}send('ping:'+now())};
 w.onmessage=e=>{if(w!=ws)return;heard=now();
  if(typeof e.data!='string'){take(new Uint8Array(e.data));return}
  st=JSON.parse(e.data);if(!N)shape();follow()};
 w.onclose=()=>{if(w==ws){ws=null;setTimeout(connect,400)}};
}
const mine=()=>st&&st.canvas&&!st.busy&&nameOf(st.game)=='Draw 3D';
const nameOf=i=>st.games.split('|')[i-st.first];
function shape(){
 N=[st.w,st.d,st.h];H=N.map(n=>(n-1)/2);cells=new Uint8Array(N[0]*N[1]*N[2]);
 const r=Math.min(...H);level={0:.5,1:.5,2:.5};size={[BALL]:r*.7,[BOX]:r*.7};
 guides();sizeView();
}
// Keep the page and the cube showing the same drawing.
function follow(){
 if(st.busy){started=false;say('Someone else is using the cube.');return}
 if(mine()){
  if(synced==st.canvas){say('');return}
  started=true;
  if(want=='push'){want='';synced=st.canvas;send('clear');resend();guideSent='';guides();say('')}
  else if(want=='clean'){want='';synced=st.canvas;cells.fill(0);undo=[];guideSent='';guides();draw();say('')}
  else if(now()-askedAt>1500){askedAt=now();send('canvas')}
  return;
 }
 if(synced)synced=0;
 if(started&&now()-startedAt<2500)return;
 if(started){started=false;choose('The cube went back to its show.');return}
 if($('ask').childElementCount)return;
 if(saved()||cells.some(v=>v))choose('Draw in 3D');else start('clean');
}
function take(b){if(b.length!=cells.length||!mine())return;cells=b;synced=st.canvas;undo=[];guideSent='';guides();draw();say('')}
function start(how){want=how;started=true;startedAt=now();say('Starting…');send('play:'+(st.first+st.games.split('|').indexOf('Draw 3D')))}
function choose(text){
 say(text);const a=$('ask'),add=(t,f)=>{const b=document.createElement('button');b.textContent=t;b.onclick=f;a.append(b,' ')};
 add('New drawing',()=>start('clean'));
 if(cells.some(v=>v))add('Keep drawing',()=>start('push'));
 else if(saved())add('Bring back last drawing',()=>{load();start('push')});
}
function say(t){$('ask').innerHTML='';$('say').textContent=t;$('over').hidden=!t}
const key=()=>'drawing '+N;
const saved=()=>/[1-9a-f]/.test(localStorage.getItem(key())||'');
function load(){const s=localStorage.getItem(key());for(let i=0;i<cells.length;i++)cells[i]=parseInt(s[i],16)||0}
function keep(){try{if(cells.some(v=>v))localStorage.setItem(key(),Array.from(cells,v=>v.toString(16)).join(''))}catch(e){}}
const where=i=>[i%N[0],(i/N[0]|0)%N[1],i/(N[0]*N[1])|0];
const code=i=>where(i).map(v=>v.toString(16)).join('');
function flush(){
 for(let i=0;i<queue.length;){const c=queue[i][1];let t='';for(let n=0;n<40&&i<queue.length&&queue[i][1]==c;n++,i++)t+=code(queue[i][0]);send('v:'+c.toString(16)+':'+t)}
 queue=[];
}
function resend(){queue=[];cells.forEach((c,i)=>{if(c)queue.push([i,c])});queue.sort((a,b)=>a[1]-b[1]);flush()}
function alive(){if(now()-usedAt>5000){usedAt=now();send('use')}}

// ---- Guide ----
// Positions from here on are centered: 0,0,0 is the middle of the cube.
// A sheet faces you (0), lies flat (1) or stands sideways (2).
const axisOf=()=>facing==1?2:(facing==0)==!st.burn?1:0;
const flip=()=>facing==2&&!st.burn?-1:1;   // the desktop's x runs right to left
const span=()=>H[axisOf()];
// Everything sits exactly on a layer of lights, so lines do not jitter
// between two of them.
const snug=()=>Math.round(size[kind]-.5)+.5;
const halves=()=>H.map(h=>Math.min(kind==BOX?snug():size[BOX],h));
const inside=(c,h)=>c.map((v,i)=>Math.max(h[i]-H[i],Math.min(H[i]-h[i],v)));
const full=()=>kind==BOX?Math.max(...H):Math.min(...H);
function surface(){           // the guide as it is at this moment
 if(kind==SHEET){const a=axisOf();return{kind,a,pos:Math.round((level[facing]*2-1)*span()*flip()+span())-span()}}
 const r=snug(),h=kind==BOX?halves():[r,r,r];
 return{kind,r,h,c:inside(mid.map(Math.round),h)};
}
function guides(){
 if(!N)return;
 $('sheet').textContent='Sheet'+(kind==SHEET?[': facing you',': flat',': sideways'][facing]:'');
 [['sheet',SHEET],['ball',BALL],['box',BOX]].forEach(([id,k])=>$(id).classList.toggle('on',kind==k));
 ['draw','erase','move'].forEach(t=>$(t).classList.toggle('on',tool==t));
 $('move').hidden=kind==SHEET;$('lines').textContent=lines?'Hide guide':'Show guide';
 [$('hi').textContent,$('lo').textContent]=kind==SHEET?[['Farther','Nearer'],['Higher','Lower'],['Right','Left']][facing]:['Bigger','Smaller'];
 $('knob').style.top=10+80*(1-value())+'%';
 const g=surface(),t=(v,i)=>Math.round((v+H[i])*10);
 let m='g:0:0:0:0:0:0';
 if(lines)m=kind==SHEET?'g:1:'+g.a+':'+[0,1,2].map(i=>t(i==g.a?g.pos:0,i)).join(':')+':0':'g:'+kind+':0:'+g.c.map(t).join(':')+':'+Math.round(g.r*10);
 if(m!=guideSent&&synced){guideSent=m;guideDue=m}
 draw();
}
let guideDue='';
const value=()=>kind==SHEET?level[facing]:(size[kind]-1)/(full()-1);
function setValue(v){v=Math.max(0,Math.min(1,v));if(kind==SHEET)level[facing]=v;else size[kind]=1+v*(full()-1)}

// ---- View: the light cube as the person in front of it sees it ----
let w=0,h=0;const cv=$('view'),g2=cv.getContext('2d');
const seen=v=>st.burn?[v[1],v[2],-v[0]]:[-v[0],v[2],-v[1]];
const unseen=s=>st.burn?[-s[2],s[0],s[1]]:[-s[0],-s[2],s[1]];
function eye(v){let[x,y,z]=seen(v),C=Math.cos(yaw),s=Math.sin(yaw);[x,z]=[x*C+z*s,z*C-x*s];C=Math.cos(pitch);s=Math.sin(pitch);return[x,y*C-z*s,y*s+z*C]}
function uneye([x,y,z]){let C=Math.cos(pitch),s=Math.sin(pitch);[y,z]=[y*C+z*s,z*C-y*s];C=Math.cos(yaw);s=Math.sin(yaw);[x,z]=[x*C-z*s,z*C+x*s];return unseen([x,y,z])}
const zoom=()=>Math.min(w,h)/29;
const near=z=>DIST/(DIST-z)*zoom();
function flat(v){const e=eye(v),k=near(e[2]);return[w/2+e[0]*k,h/2-e[1]*k,e[2]]}
function ray(x,y){const k=zoom(),o=uneye([0,0,DIST]),p=uneye([(x-w/2)/k,(h/2-y)/k,0]);return{o,d:p.map((v,i)=>v-o[i])}}
const along=(r,t)=>r.o.map((v,i)=>v+r.d[i]*t);
// How far along a ray the guide is first met, or null.
function meet(r,g){
 if(g.kind==SHEET){
  if(Math.abs(r.d[g.a])<1e-3*DIST)return null;
  const t=(g.pos-r.o[g.a])/r.d[g.a],p=along(r,t);
  return t>0&&p.every((v,i)=>i==g.a||Math.abs(v)<=H[i]+.5)?t:null;
 }
 const o=r.o.map((v,i)=>v-g.c[i]);
 if(g.kind==BALL){
  const a=r.d.reduce((s,v)=>s+v*v,0),b=o.reduce((s,v,i)=>s+v*r.d[i],0),c=o.reduce((s,v)=>s+v*v,0)-g.r*g.r,q=b*b-a*c;
  return q<0?null:(-b-Math.sqrt(q))/a;
 }
 let lo=-1e9,hi=1e9;
 for(let i=0;i<3;i++){const d=r.d[i]||1e-9,a=(-g.h[i]-o[i])/d,b=(g.h[i]-o[i])/d;lo=Math.max(lo,Math.min(a,b));hi=Math.min(hi,Math.max(a,b))}
 return lo<=hi?lo:null;
}
function cellAt(x,y){
 const r=ray(x,y),t=meet(r,surface());if(t===null)return-1;
 const p=along(r,t).map((v,i)=>Math.round(v+H[i]));
 for(let i=0;i<3;i++){if(p[i]<0||p[i]>=N[i]){if(p[i]<-1||p[i]>N[i])return-1;p[i]=Math.max(0,Math.min(N[i]-1,p[i]))}}
 return p[0]+N[0]*(p[1]+N[1]*p[2]);
}

// ---- Picture ----
let due=false;
function draw(){if(!due){due=true;setTimeout(()=>{due=false;paint()},16)}}
function sizeView(){const r=cv.getBoundingClientRect(),d=devicePixelRatio||1;w=r.width;h=r.height;cv.width=w*d;cv.height=h*d;g2.setTransform(d,0,0,d,0,0);draw()}
function path(pts,color,fill,wide){g2.beginPath();pts.forEach((p,i)=>i?g2.lineTo(p[0],p[1]):g2.moveTo(p[0],p[1]));
 if(fill){g2.closePath();g2.fillStyle=fill;g2.fill()}if(color){g2.strokeStyle=color;g2.lineWidth=wide||1;g2.stroke()}}
function boxFaces(c,q,each){for(let a=0;a<3;a++)for(const s of[-1,1]){const b=(a+1)%3,e=(a+2)%3,p=(m,k)=>{const v=[...c];v[a]+=s*q[a];v[b]+=m*q[b];v[e]+=k*q[e];return v};
 const n=[0,0,0];n[a]=s;each([p(-1,-1),p(1,-1),p(1,1),p(-1,1)],n)}}
const EYE=()=>uneye([0,0,DIST]);
function facingUs(v,n,o){return n.reduce((s,k,i)=>s+k*(o[i]-v[i]),0)>0}
function guidePicture(g){
 const line='rgba(140,170,255,.55)',skin='rgba(80,120,255,.13)',o=EYE();
 if(g.kind==SHEET){
  const b=(g.a+1)%3,e=(g.a+2)%3,at=(m,k)=>{const v=[0,0,0];v[g.a]=g.pos;v[b]=m;v[e]=k;return flat(v)},B=H[b]+.5,E=H[e]+.5;
  path([at(-B,-E),at(B,-E),at(B,E),at(-B,E)],line,skin,2);
  for(let m=-B+2;m<B;m+=2)path([at(m,-E),at(m,E)],'rgba(140,170,255,.16)');
  for(let k=-E+2;k<E;k+=2)path([at(-B,k),at(B,k)],'rgba(140,170,255,.16)');
 }else if(g.kind==BOX)boxFaces(g.c,g.h.map(v=>v+.5),(p,n)=>{const on=facingUs(p[0],n,o);path([...p,p[0]].map(flat),on?line:'rgba(140,170,255,.12)',on?skin:null,on?2:1)});
 else{
  const c=flat(g.c),r=(g.r+.5)*near(c[2]);g2.beginPath();g2.arc(c[0],c[1],r,0,7);g2.fillStyle='rgba(80,120,255,.2)';g2.fill();g2.strokeStyle=line;g2.lineWidth=2;g2.stroke();
  for(let a=0;a<3;a++)for(let i=0;i<48;i++){const at=j=>{const v=[0,0,0],t=j*Math.PI/24;v[(a+1)%3]=Math.cos(t);v[(a+2)%3]=Math.sin(t);return v},n=at(i),p=n.map((v,j)=>g.c[j]+v*(g.r+.5)),q=at(i+1).map((v,j)=>g.c[j]+v*(g.r+.5));
   path([flat(p),flat(q)],facingUs(p,n,o)?line:'rgba(140,170,255,.1)')}
 }
}
function lights(){const a=[];cells.forEach((c,i)=>{if(c){const v=where(i).map((p,k)=>p-H[k]),f=flat(v);a.push({i,c,v,x:f[0],y:f[1],z:f[2]})}});return a.sort((p,q)=>p.z-q.z)}
function paint(){
 if(!N||!w)return;g2.clearRect(0,0,w,h);
 const out=H.map(v=>v+.5),o=EYE(),g=surface();
 boxFaces([0,0,0],out,(p,n)=>{if(!facingUs(p[0],n,o))path([...p,p[0]].map(flat),'#3c3c4c')});
 const toward=unseen([0,0,1]),base=unseen([0,-1,0]),right=unseen([1,0,0]),edge=s=>flat(out.map((v,i)=>v*(toward[i]+base[i]+s*right[i])));
 const all=lights(),dot=l=>{const s=near(l.z)*.86,k=.62+.38*Math.max(0,Math.min(1,(l.z+12)/24)),c=INK[l.c-1];
  g2.fillStyle='rgb('+c.map(v=>Math.round(v*k)).join()+')';g2.fillRect(l.x-s/2,l.y-s/2,s,s)};
 if(lines){
  const front=[];
  all.forEach(l=>{const d=l.v.map((v,i)=>v-o[i]),t=meet({o,d},g),len=Math.hypot(...d);if(t!==null&&t<1-1.1/len)dot(l);else front.push(l)});
  guidePicture(g);front.forEach(dot);
 }else all.forEach(dot);
 boxFaces([0,0,0],out,(p,n)=>{if(facingUs(p[0],n,o))path([...p,p[0]].map(flat),'rgba(120,120,150,.35)')});
 path([edge(-1),edge(1)],'#7fa0ff',null,3);
 const a=edge(0);g2.fillStyle='#7fa0ff';g2.font='14px system-ui';g2.textAlign='center';g2.fillText('front',a[0],a[1]+18);
}

// ---- Fingers ----
let pen=null,thumb=null;
const spot=e=>{const r=cv.getBoundingClientRect();return[e.clientX-r.left,e.clientY-r.top]};
function set(i,c){if(i<0||cells[i]==c)return;if(!stroke.has(i))stroke.set(i,cells[i]);cells[i]=c;queue.push([i,c])}
function rub(x,y){          // the nearest light that was showing under the finger
 for(let k=pen.lit.length-1;k>=0;k--){const l=pen.lit[k],r=near(l.z)*.5+5;if(Math.abs(l.x-x)<r&&Math.abs(l.y-y)<r){set(l.i,0);return}}
}
// From the last point to this one, in steps smaller than a light. The strip
// may have moved too, so the surface moves along with the finger.
function drawTo(x,y,v){
 const rows=kind==SHEET?2*span():full(),n=Math.max(1,Math.ceil(Math.max(Math.hypot(x-pen.x,y-pen.y)/(zoom()*.3),Math.abs(v-pen.v)*rows*3)));
 const a=[pen.x,pen.y,pen.v];
 for(let i=1;i<=n;i++){const t=i/n,px=a[0]+(x-a[0])*t,py=a[1]+(y-a[1])*t;
  if(tool=='erase')rub(px,py);else{setValue(a[2]+(v-a[2])*t);set(cellAt(px,py),ink)}}
 setValue(v);pen.x=x;pen.y=y;pen.v=v;draw();
}
cv.onpointerdown=e=>{e.preventDefault();if(pen||!synced)return;const[x,y]=spot(e);cv.setPointerCapture(e.pointerId);
 const on=cellAt(x,y)>=0;pen={id:e.pointerId,x,y,v:value(),do:'turn'};
 if(tool=='move'&&kind!=SHEET){if(on)pen.do='move'}
 else if(tool=='erase'){pen.lit=lights();if(on||pen.lit.some(l=>Math.hypot(l.x-x,l.y-y)<near(l.z)+8))pen.do='draw'}
 else if(on)pen.do='draw';
 if(pen.do=='draw'){stroke=new Map();drawTo(x,y,pen.v)}};
cv.onpointermove=e=>{if(!pen||e.pointerId!=pen.id)return;const[x,y]=spot(e);
 if(pen.do=='draw'){drawTo(x,y,value());return}
 alive();
 if(pen.do=='move'){const c=surface().c,z=eye(c)[2],k=near(z),d=uneye([(x-pen.x)/k,(pen.y-y)/k,0]);mid=inside(mid.map((v,i)=>v+d[i]),surface().h);guides()}
 else{yaw+=(x-pen.x)*.009;pitch=Math.max(-1.5,Math.min(1.5,pitch+(y-pen.y)*.009));draw()}
 pen.x=x;pen.y=y};
cv.onpointerup=cv.onpointercancel=cv.onlostpointercapture=e=>{if(!pen||e.pointerId!=pen.id)return;pen=null;endStroke()};
function endStroke(){if(stroke&&stroke.size){undo.push(stroke);if(undo.length>60)undo.shift();keep()}stroke=null}
const strip=$('strip');
strip.onpointerdown=e=>{e.preventDefault();if(thumb||!synced)return;strip.setPointerCapture(e.pointerId);thumb={id:e.pointerId,y:e.clientY,v:value()}};
// Relative, so touching the strip never makes the surface jump.
strip.onpointermove=e=>{if(!thumb||e.pointerId!=thumb.id)return;alive();
 const v=Math.max(0,Math.min(1,thumb.v+(thumb.y-e.clientY)/(strip.clientHeight*.8)));
 if(pen&&pen.do=='draw')drawTo(pen.x,pen.y,v);else setValue(v);guides()};
strip.onpointerup=strip.onpointercancel=strip.onlostpointercapture=e=>{if(thumb&&e.pointerId==thumb.id)thumb=null};
function letGo(){pen=thumb=null;endStroke()}

// ---- Buttons ----
INK.forEach((c,i)=>{const d=document.createElement('div');d.style.background='rgb('+c+')';d.onpointerdown=()=>{letGo();ink=i+1;tool='draw';inks();guides()};$('inks').append(d)});
function inks(){[...$('inks').children].forEach((d,i)=>d.classList.toggle('on',i+1==ink))}
const pick=k=>()=>{letGo();if(k==SHEET&&kind==SHEET)facing=(facing+1)%3;kind=k;if(tool=='move'&&k==SHEET)tool='draw';guides()};
$('sheet').onclick=pick(SHEET);$('ball').onclick=pick(BALL);$('box').onclick=pick(BOX);
['draw','erase','move'].forEach(t=>$(t).onclick=()=>{letGo();tool=t;guides()});
$('lines').onclick=()=>{letGo();lines=!lines;guides()};
function home(){yaw=-.5;pitch=.35;draw()}
$('reset').onclick=()=>{letGo();home()};
$('undo').onclick=()=>{letGo();const s=undo.pop();if(!s||!synced)return;flush();[...s].sort((a,b)=>a[1]-b[1]).forEach(([i,c])=>{cells[i]=c;queue.push([i,c])});flush();keep();draw()};
$('clear').onclick=()=>{letGo();if(!synced||!cells.some(v=>v))return;const s=new Map();cells.forEach((c,i)=>{if(c)s.set(i,c)});undo.push(s);cells.fill(0);queue=[];send('clear');draw()};
$('exit').onclick=()=>{keep();send('exit');setTimeout(()=>location.href='/play',80)};
oncontextmenu=e=>e.preventDefault();
addEventListener('resize',()=>{letGo();sizeView()});
document.addEventListener('visibilitychange',()=>{if(document.hidden)letGo()});
inks();home();
setInterval(()=>{if(!synced)return;if(queue.length)flush();if(guideDue){send(guideDue);guideDue=''}},33);
setInterval(()=>{if(started&&!document.hidden)send('pad:0:0:0')},100);
setInterval(()=>{if(!document.hidden)send('ping:'+now());
 if(now()-heard>900&&!document.hidden){letGo();say('Connection lost. Your drawing is safe.')}
 if(ws&&!document.hidden&&now()-Math.max(heard,openedAt)>2500){const o=ws;ws=null;o.onclose=o.onmessage=o.onopen=null;try{o.close()}catch(e){}connect()}
},250);
connect();
</script></body></html>)HTML";
#endif
