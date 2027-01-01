#pragma once
// The guest page, served at http://192.168.4.1 (WebRemote.cpp): the menu, the
// touch game pad and Animations.
// It asks the cube for its state four times a second and sends the pad on
// every change, plus every 100 ms while a game is on screen (TouchPad.h).
#if CUBINA_WEB_REMOTE
#include <Arduino.h>

static const char TOUCH_PAD_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Cubina</title>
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
/* With Music there are two big tiles: eight across, so it all still fits. */
#tiles.two{grid-template-columns:repeat(8,minmax(0,1fr));max-width:1240px}
#tiles.two button{font-size:16px}#tiles.two .hero{font-size:26px}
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
/* 15 puzzle and 2048: the cube's board, with numbers. */
#board{flex:1;min-width:0;display:flex;justify-content:center;gap:18px}
#grid{position:relative;height:100%;aspect-ratio:1;max-width:72vw;touch-action:none;background:#000;border:1px solid #3a3a48;border-radius:16px;overflow:hidden}
#grid .t{position:absolute;width:25%;height:25%;padding:3px;transition:left .13s,top .13s;pointer-events:none}
#grid .t>div{position:relative;width:100%;height:100%;border-radius:12px;display:flex;align-items:center;justify-content:center;overflow:hidden;
 font-weight:800;color:#fff;-webkit-text-stroke:0;text-shadow:0 0 4px #000,0 0 4px #000,0 2px 6px #000;image-rendering:pixelated;background-size:400% 400%}
#grid .pop>div{animation:pop .2s}
@keyframes pop{from{transform:scale(.4)}}
#grid .cycle>div{animation:cycle 2s linear infinite}
@keyframes cycle{0%,100%{background:#f00}17%{background:#fc0}33%{background:#0f0}50%{background:#0cf}67%{background:#00f}83%{background:#c0f}}
#grid .dots{position:absolute;right:7%;top:7%;width:20%;height:20%}
#grid .dots b{position:absolute;width:42%;height:42%;border-radius:50%;background:#0008}
#grid .dots b.on{background:#fff}
#grid.pics .t>div{align-items:flex-start;justify-content:flex-start;padding:5px 8px}
#side{width:220px;display:flex;flex-direction:column;gap:12px;font-size:18px;color:#9a9aa8}
#side big{display:block;font-size:44px;font-weight:700;color:#fff}
#looks{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
#looks button{padding:6px;aspect-ratio:1;font-size:15px}
#looks button.on{border-color:#fff;box-shadow:0 0 0 2px #7fa0ff}
#looks img{width:100%;image-rendering:pixelated;display:block}
/* Piano. */
#piano{flex:1;min-width:0;display:flex;flex-direction:column;gap:10px}
#pbar{display:flex;align-items:center;gap:10px}
#pbar span{min-width:96px;text-align:center;font-weight:600}
#pbar i{flex:1}
#pbar button{padding:9px 18px}
#pbar button.on{background:#3b4a8a}
#pkeys{flex:1;min-height:0;position:relative;touch-action:none;background:#000;border-radius:0 0 12px 12px;overflow:hidden;border-top:6px solid #7a1022}
#pkeys div{position:absolute;top:0;display:flex;align-items:flex-end;justify-content:center;pointer-events:none;border-radius:0 0 8px 8px}
#pkeys .wh{height:100%;background:linear-gradient(#e4e4e4,#fff 12%);border:1px solid #8a8a8a;border-top:0;color:#555;font-size:18px;padding-bottom:14px}
#pkeys .bl{height:62%;background:linear-gradient(#111,#333 88%,#111);border:1px solid #000;border-top:0;box-shadow:2px 4px 6px #0007;z-index:1}
/* Message. The whole page scrolls. */
#compose{flex:1;min-width:0;display:grid;grid-template-columns:minmax(0,1fr) 330px;align-content:start;gap:10px;min-height:0;overflow-y:auto;-webkit-overflow-scrolling:touch;touch-action:pan-y}
/* Room to scroll everything above the on-screen keyboard. */
#compose.typing{padding-bottom:50vh}
#mprev{grid-column:1/3;width:100%;height:min(190px,24vh);background:#000;border-radius:14px}
/* Stays in sight while the rest scrolls. */
#mrow{grid-column:1/3;position:sticky;top:0;z-index:2;background:#0b0b0f;padding:6px 0;min-width:0;display:flex;gap:10px;align-items:stretch}
#medit{flex:1;min-width:0;min-height:58px;padding:10px 14px;font-size:26px;line-height:38px;background:#15151c;border:1px solid #3a3a48;border-radius:14px;
 outline:none;-webkit-user-select:text;user-select:text;white-space:pre;overflow-x:auto;overflow-y:hidden}
#medit:empty::before{content:'Tap ABC to type, or tap pictures';color:#5d5d6c}
#medit .pic{display:inline-block;position:relative;vertical-align:middle;margin:0 2px;-webkit-user-select:none;user-select:none}
.pic img,#mpics img,#mex img{width:32px;height:32px;image-rendering:pixelated;vertical-align:middle;pointer-events:none}
#medit .pic::after{content:attr(data-b);position:absolute;right:-6px;top:-10px;font-size:13px;line-height:1}
#msend{font-size:22px;font-weight:700;background:#1d4d33;border-color:#2f7d54;padding:0 26px}
#mpics{display:grid;grid-template-columns:repeat(auto-fill,minmax(56px,1fr));gap:8px;align-content:start;touch-action:pan-y}
#mpics div{display:flex;align-items:center;justify-content:center;aspect-ratio:1;background:#1b1b24;border:1px solid #2b2b36;border-radius:12px}
#mpics img{width:40px;height:40px}
#mpics div.down,#mpics div.abc.on{background:#3b4a8a}
#mpics div.abc{font-size:20px;font-weight:800;border-color:#7fa0ff}
#mopts{display:flex;flex-direction:column;gap:6px;font-size:15px;color:#9a9aa8}
#mopts>div{display:flex;flex-wrap:wrap;gap:6px}
#mopts button{padding:7px 11px;border-radius:10px;font-size:15px}
#mopts button.on{border-color:#fff;box-shadow:0 0 0 2px #7fa0ff}
#mopts .sw{width:34px;height:34px;padding:0}
#mopts .sw.wide{width:64px}
#mspeed{width:100%;height:34px;margin:0;accent-color:#3b6cff}
#mex button{display:flex;align-items:center;gap:2px}
#minfo{grid-column:1/3;color:#9a9aa8;font-size:15px;min-height:20px}
#mhold{position:fixed;display:flex;gap:6px;padding:6px;background:#23232d;border:1px solid #5a5a70;border-radius:14px;z-index:5;box-shadow:0 6px 20px #000a}
#mhold button{font-size:18px;padding:10px 14px}
#mhold button.on{background:#3b6cff}
/* The first app, four tiles in size. */
#tiles .hero{grid-column:span 2;grid-row:span 2;display:flex;flex-direction:column;font-size:28px;font-weight:700;border-color:#7a4cff}
#tiles .hero i{flex:1;aspect-ratio:auto;min-height:0;background:#000 center/contain no-repeat}
#tiles .hero small{font-size:16px;font-weight:400;color:#9a9aa8}
/* Animations: the list, and the page for one. */
#anim{height:100%;display:flex;flex-direction:column}
#abar{display:flex;align-items:center;gap:10px;padding:10px 14px}
#abar img{width:40px;height:40px}
#anow{flex:1;min-width:0;text-align:center;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;color:#9a9aa8}
#anow b{color:#e8e8ee}
#aidx{flex:1;min-height:0;display:flex;gap:12px;padding:0 14px 0}
#agr{width:190px;overflow-y:auto;display:flex;flex-direction:column;gap:6px;padding-bottom:14px}
#agr button{padding:9px 12px;text-align:left;font-size:17px;border-radius:10px;flex:none}
#agr button.on{background:#3b4a8a}
#alist{flex:1;min-width:0;overflow-y:auto;position:relative;-webkit-overflow-scrolling:touch;padding-bottom:14px}
#alist h2{font-size:18px;margin:12px 0 8px;color:#9a9aa8}
#alist h2:first-child{margin-top:0}
#alist .g{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:10px}
#alist .g button{padding:8px 6px 10px;font-size:16px;line-height:1.2;display:flex;flex-direction:column;align-items:center;gap:6px;overflow-wrap:anywhere}
#alist .g button.on{border-color:#fff;box-shadow:0 0 0 2px #7fa0ff}
#alist .g svg,#apic svg{width:100%;height:58px;border-radius:9px;background:#000;stroke-linecap:round;stroke-linejoin:round;pointer-events:none}
#acard{flex:1;min-height:0;overflow-y:auto;display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.25fr);gap:18px;align-content:start;padding:4px 14px 20px}
#acard h2{font-size:30px;margin:0 0 6px}
#atext{font-size:20px;color:#c8c8d4;margin-bottom:14px}
#apic svg{height:210px;margin-bottom:14px}
@media(max-height:700px){#apic svg{height:130px}}
.r2{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:10px}
.r2 button{font-size:21px;padding:17px 8px}
#aauto.on{background:#3b4a8a}
#aleft{color:#9a9aa8;font-size:16px}
.opt{background:#15151c;border:1px solid #2b2b36;border-radius:14px;padding:10px 14px;margin-bottom:10px}
.opt>span{display:block;color:#9a9aa8;font-size:15px;margin-bottom:6px}
.arw{display:flex;align-items:center;gap:12px}
.arw button{flex:0 0 64px;font-size:22px;padding:12px 0}
.arw>div{flex:1;min-width:0;text-align:center;font-size:21px}
.arw small{display:block;color:#9a9aa8;font-size:14px}
#astrip{display:flex;height:16px;border-radius:5px;overflow:hidden;margin-top:6px}
#astrip i{flex:1}
.vs{display:flex;flex-wrap:wrap;gap:8px}
.vs button{font-size:18px;padding:11px 15px}
.vs button.on{background:#3b4a8a;border-color:#7fa0ff}
#aheard{font-size:21px}#aheard small{display:block;font-size:15px;opacity:.7}#aheard b{font-size:34px;margin-right:8px}
#anone{background:#3a2a10;border-radius:10px;padding:10px 14px;margin:0 14px 10px;font-size:17px}
#aspd{width:100%;height:40px;margin:0;accent-color:#3b6cff}
#turn{display:none;position:fixed;inset:0;background:#0b0b0f;font-size:26px;align-items:center;justify-content:center;text-align:center}
/* A phone on its side: the picture moves beside the name, so that all four
   buttons show without scrolling. */
@media(max-height:480px){#abar{padding:6px 14px}#acard{padding:0 14px 10px;gap:14px;grid-template-columns:repeat(2,minmax(0,1fr))}
#acard>div:first-child{display:grid;grid-template-columns:minmax(0,1fr) 96px;column-gap:10px;grid-template-rows:auto 1fr;align-self:start}
#acard h2{font-size:21px;margin:0 0 2px}#atext{font-size:15px;line-height:1.2;margin-bottom:8px}
#apic{grid-column:2;grid-row:1/3}#apic svg{height:70px;margin-bottom:8px}
.r2,#aleft{grid-column:1/3}.r2{gap:8px;margin-bottom:6px}.r2 button{font-size:18px;padding:11px 4px}
.opt{padding:7px 12px;margin-bottom:8px}.opt>span{margin-bottom:4px}.vs{gap:6px}.vs button{font-size:16px;padding:9px 11px}}
/* Horizontal only. */
@media (orientation:portrait){#turn{display:flex}}
</style></head><body>
<div id="pick"><h1>Cubina</h1><div class="sub" id="state">Connecting…</div>
<div id="again" hidden><button id="resume">Resume</button><button id="end">End game</button></div>
<div id="tiles"></div></div>
<div id="anim" hidden>
<div id="abar"><button id="amenu">‹ Menu</button><button id="aall">‹ All animations</button><img id="astar" alt=""><div id="anow"></div><button id="arnd">Surprise me</button></div>
<div id="anone" hidden></div>
<div id="aidx"><div id="agr"></div><div id="alist"></div></div>
<div id="acard" hidden><div><h2 id="aname"></h2><div id="atext"></div><div id="apic"></div>
<div class="r2"><button id="aprev">◀ Previous</button><button id="anext">Next ▶</button><button id="aremix">Remix</button><button id="aauto"></button></div><div id="aleft"></div></div>
<div><div class="opt" id="apaint"><span>Paintbrush</span><div class="arw"><button id="ap0">◀</button><div id="apn"></div><button id="ap1">▶</button></div></div>
<div class="opt" id="acolor"><span>Colors</span><div class="arw"><button id="ac0">◀</button><div><div id="acn"></div><div id="astrip"></div></div><button id="ac1">▶</button></div></div>
<div class="opt" id="afix"><span>Paint and colors</span>This one always wears its own.</div>
<div id="avars"></div>
<div class="opt" id="ahear"><span>What the cube hears</span><div id="aheard"></div></div>
<div class="opt" id="aspeed"><span>Speed <b id="aspdv"></b></span><input type="range" id="aspd" min="25" max="400" step="5" value="100"></div></div></div>
</div>
<div id="pad" hidden>
<div id="bar"><button id="exit">Exit</button><button id="restart">New game</button><button id="watch" hidden>Watch</button><button id="snd" hidden></button><div id="title"></div>
<button id="mode"></button><div id="link"></div></div>
<div id="zones"><div id="move">
<div class="ar" style="left:50%;top:12%">▲</div><div class="ar" style="left:50%;top:88%">▼</div>
<div class="ar" style="left:90%;top:50%">▶</div><div class="ar" style="left:10%;top:50%">◀</div>
<div id="hint"></div><div id="knob" hidden></div></div><div id="btns"></div><div id="shapes" hidden></div><div id="piano" hidden><div id="pbar"><button id="pdown">◀ Lower</button><span id="prange"></span><button id="pup">Higher ▶</button><i></i><button id="poct"></button><button id="pnames">Note names</button></div><div id="pkeys"></div></div><div id="board" hidden><div id="grid"></div><div id="side"><div><span id="bname"></span><big id="bcount"></big><span id="bbest"></span></div><div id="bnote"></div><div id="looks"></div></div></div><div id="compose" hidden><canvas id="mprev"></canvas>
<div id="mrow"><div id="medit" contenteditable="true" inputmode="none" autocapitalize="sentences" autocorrect="off" spellcheck="false" enterkeyhint="done"></div><button id="mclear">Clear</button><button id="msend">Start over</button></div>
<div id="mpics"></div><div id="mopts"><label for="mspeed">Speed <span id="mpct"></span></label><input type="range" id="mspeed" min="50" max="400" step="10">Text<div id="mink"></div>Size<div id="msize"></div>Background<div id="mbg"></div>Background colors<div id="mpal"></div>Try one<div id="mex"></div></div>
<div id="minfo"></div></div><canvas id="cube" hidden></canvas></div></div>
<div id="stop" hidden></div><div id="mhold" hidden></div>
<div id="turn">Turn the screen sideways</div>
<script src="/names.js"></script><script src="/art.js"></script><script src="/musicart.js"></script><script>
const $=id=>document.getElementById(id),UP=1,DOWN=2,RIGHT=4,LEFT=8,A=16,B=32,X=64,Y=128,L2=512,R2=2048;
// Controls per game. mv: how the move area works (stick games have no choice).
const GAMES={
 'Snake 2D':{mv:'swipe',b:[]},
 'Snake 3D':{mv:'swipe',b:[['Up',Y],['Down',A]]},
 // Slide to move, swipe down to drop. ms: how quick the
 // swipe must be. In 3D a slow slide down brings the piece toward you (deep).
 'Tetris 2D':{mv:'slide',drop:UP,ms:200,b:[['Turn left',B],['Turn right',A]]},
 'Tetris 3D':{mv:'slide',drop:L2|R2,ms:200,deep:true,watch:true,b:[['Tip',X],['Spin',A],['Tip back',B]]},
 // watch: a Watch button beside New game; the cube plays until you slide or
 // tap a button.
 // The paddle follows the finger: slow drags are precise, fast swipes go up to
 // 3x as far, and a flick glides to a stop.
 // At the start Launch plays Classic, Zoom thru the ball that smashes on
 // through the bricks and steers, Watch lets the cube play.
 // In a game any of them launches.
 'Breakout 2D':{mv:'paddle',b:[['Launch',A],['Zoom thru',X]]},
 'Breakout 3D':{mv:'paddle',b:[['Launch',A],['Zoom thru',X],['Watch',Y]]},
 // Shape Fun: tap a shape, it lands on the cube and fades.
 'Shape Fun':{mv:'shapes',b:[]},
 'Piano':{mv:'piano',b:[]},
 'Frogger':{mv:'swipe',hint:'Swipe to hop. One hop for each swipe.',b:[]},
 'Pacman':{mv:'swipe',b:[]},
 'Rubiks':{mv:'cube',b:[]},
 'Text Message':{mv:'message',b:[]},
 '15 Puzzle':{mv:'board',kind:'f',b:[]},
 '2048':{mv:'board',kind:'m',b:[]}
};
// Order of the pictures in the sheet.
const ICONS=['Tetris 3D','Tetris 2D','Breakout 3D','Breakout 2D','Snake 3D','Snake 2D','Rubiks','Frogger','Pacman','Shape Fun'];
// Menu order: six across, Message first, then the 2D
// games and Rubik's.
const MENU=['Text Message','Tetris 2D','Breakout 2D','Snake 2D','Frogger','Pacman','Rubiks','15 Puzzle','2048','Tetris 3D','Breakout 3D','Snake 3D','Shape Fun','Piano'];
const OTHER={mv:'arrows',b:[['X',X],['Y',Y],['A',A],['B',B]]};
let ws,st=null,heard=0,openedAt=0,playing=0,launchedAt=0,names=[],cfg=OTHER,mode='swipe',rtt=[],tileKey='';
let steps=[],trail=[],dropped=false,dir=0,sx=0,sy=0,last='',queued=false;const down=new Map(),keys=new Set();
const now=()=>Math.round(performance.now());
function connect(){
 openedAt=now();const w=ws=new WebSocket('ws://'+location.host+'/pad');
 // The cube has no clock: each new link tells it the time.
 w.onopen=()=>{heard=now();last='';send('time:'+Math.floor(Date.now()/1000));ping()};
 w.onmessage=e=>{if(w!=ws)return;heard=now();if(e.data[0]!='{'){Snd.hear(e.data);return}st=JSON.parse(e.data);Snd.sync();if(playing&&cfg.mv=='cube')R.sync();rtt.push(heard-st.t);if(rtt.length>40)rtt.shift();show()};
 w.onclose=()=>{if(w==ws){ws=null;setTimeout(connect,400)}};
}
// Game sounds. The cube says what to play (GameSound.h):
// s3 once, l7 over and over (l0 stops it), x silence. A tune is played alone:
// the loop waits for its end and a second tune follows it; l0 cuts it short.
// They play here until the command board has its own DAC.
const Snd=(()=>{
 let ac=null,out,list=null,got=0,busy=false,tuneEnd=0,bg=null,bgId=0,seen=0,live=new Set(),tunes=[],last={},late=0,on=localStorage.getItem('sound')!='off';
 function make(){if(ac)return;const C=window.AudioContext||window.webkitAudioContext;if(!C)return;ac=new C();
  out=ac.createGain();out.gain.value=on?1:0;const c=ac.createDynamicsCompressor();out.connect(c);c.connect(ac.destination)}
 // The pack: how long the index is, the index, then an MP3 for each sound.
 // MP3 begins with a little silence: from skips it.
 async function load(id){busy=true;
  try{const b=await(await fetch('/sounds.bin?v='+id)).arrayBuffer(),n=new DataView(b).getUint32(0,true),x=JSON.parse(new TextDecoder().decode(new Uint8Array(b,4,n)));
   make();if(!ac)return;
   list=await Promise.all(x.sounds.map(async s=>{const a=b.slice(4+n+s.at,4+n+s.at+s.size);s.buf=await new Promise((y,z)=>ac.decodeAudioData(a,y,z));const d=s.buf.getChannelData(0);let k=0;while(k<d.length&&Math.abs(d[k])<.003)k++;s.from=s.loop?0:k/s.buf.sampleRate;return s}));got=id;
   if(late&&playing)play(late);late=0;const g=bgId;bgId=0;if(playing)loop(g);
  }catch(e){setTimeout(()=>busy=false,5000);return}
  busy=false}
 function start(s,at){const n=ac.createBufferSource();n.buffer=s.buf;n.connect(out);live.add(n);n.onended=()=>live.delete(n);
  if(s.loop){n.loop=true;n.loopStart=s.loop[0];n.loopEnd=s.loop[1];n.start(at,s.loop[0])}else n.start(at,s.from);return n}
 function play(i){if(!list){late=i;return}const s=list[i-1],t=ac.currentTime;if(!s)return;
  if(s.tune){const at=Math.max(t,tuneEnd);tunes.push(start(s,at));tuneEnd=at+s.tune;return}
  if(t-(last[i]||-1)<.03)return;last[i]=t;start(s,t)}
 function stop(n){try{n.stop()}catch(e){}}
 function loop(i){if(i==bgId)return;bgId=i;if(bg){stop(bg);bg=null}
  if(!list||!i||!list[i-1])return;const s=list[i-1];if(!s.loop)s.loop=[0,s.buf.duration];bg=start(s,Math.max(ac.currentTime,tuneEnd))}
 function cut(){loop(0);tunes.forEach(stop);tunes=[];tuneEnd=0}
 function quiet(){live.forEach(stop);live.clear();bg=null;tunes=[];bgId=seen=late=tuneEnd=0}
 function label(){$('snd').textContent=on?'Sound on':'Sound off'}
 return{quiet,on:()=>on,wake(){make();if(ac&&ac.state!='running')ac.resume()},
  hear(m){if(playing)m.split(',').forEach(c=>{const i=+c.slice(1);c[0]=='s'?play(i):c[0]!='l'?quiet():i?loop(i):cut()})},
  // Every state names the loop; twice the same means one was missed.
  sync(){if(st.snd&&st.snd!=got&&!busy)load(st.snd);$('snd').hidden=!st.snd&&!(playing&&cfg.mv=='piano');label();
   if(playing&&st.game==playing&&now()-launchedAt>1500){if(st.loop==seen&&seen!=bgId)loop(seen);seen=st.loop}},
  hold(h){h=h||document.hidden;if(ac&&list){if(h&&ac.state=='running')ac.suspend();if(!h&&ac.state=='suspended')ac.resume()}},
  toggle(){on=!on;localStorage.setItem('sound',on?'on':'off');if(out)out.gain.value=on?1:0;label()}}
})();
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
function letGo(){dir=sx=sy=0;steps=[];down.clear();keys.clear();moveId=null;$('knob').hidden=true;Keys.off();
 document.querySelectorAll('.down').forEach(e=>e.classList.remove('down'));arrows()}
function nameOf(i){return names[i-st.first]||''}
function begin(i,launch){
 Snd.wake();Snd.quiet();letGo();playing=i;last='';launchedAt=now();if(launch)send('play:'+i);
 const n=nameOf(i);cfg=GAMES[n]||OTHER;$('title').textContent=n;
 const solid=cfg.mv=='cube',sh=cfg.mv=='shapes',ms=cfg.mv=='message',bd=cfg.mv=='board',pn=cfg.mv=='piano';$('move').hidden=solid||sh||ms||bd||pn;$('piano').hidden=!pn;if(pn)Keys.open();$('board').hidden=!bd;if(bd)Tiles.open();$('compose').hidden=!ms;$('restart').hidden=ms||pn;$('watch').hidden=!cfg.watch;if(ms)M.open();$('shapes').hidden=!sh;if(sh)shapeGrid();$('cube').hidden=!solid;if(solid)R.reset();
 mode=solid||cfg.mv=='shapes'||cfg.mv=='message'||bd||pn||cfg.mv=='paddle'||cfg.mv=='stick'||cfg.mv=='slide'?cfg.mv:localStorage.getItem('move '+n)||cfg.mv;
 const box=$('btns');box.innerHTML='';box.hidden=!cfg.b.length;box.className=cfg.mv=='slide'?'col':cfg.mv=='paddle'?'side':cfg.b.length>2?'four':cfg.b.length>1?'two':'one';
 cfg.b.forEach(([label,bit])=>{
  const d=document.createElement('div');d.textContent=label;box.append(d);
  d.onpointerdown=e=>{e.preventDefault();d.setPointerCapture(e.pointerId);down.set(e.pointerId,bit);d.classList.add('down');buzz();push()};
  d.onpointerup=d.onpointercancel=d.onlostpointercapture=e=>{if(down.delete(e.pointerId))push();if(![...down.values()].includes(bit))d.classList.remove('down')};
 });
 showMode();$('pick').hidden=true;$('pad').hidden=false;push(true);show();if(solid)R.draw();
}
function leave(){Snd.quiet();letGo();playing=0;$('pad').hidden=true;$('pick').hidden=false;show()}
// Full screen and locked sideways where the browser allows it (not iPhone).
function wide(){const d=document.documentElement;
 if(d.requestFullscreen&&!document.fullscreenElement)d.requestFullscreen().then(()=>screen.orientation.lock('landscape')).catch(()=>{})}
function buzz(){if(navigator.vibrate)navigator.vibrate(12)}
function showMode(){
 $('mode').hidden=mode=='piano'||mode=='message'||mode=='board'||mode=='stick'||mode=='paddle'||mode=='slide'||mode=='shapes';document.querySelectorAll('.ar').forEach((e,i)=>e.hidden=mode=='slide'&&!cfg.deep&&i<1);$('mode').textContent=mode=='cube'?'Reset view':mode=='swipe'?'Swipe':'Arrows';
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
 let S=[],M,anim=null,queue=[],sentAt=0,faces=[],hold=null,w=0,h=0,used=0;
 const ready=()=>S.length==54;
 function spin(v,a,d){const b=(a+1)%3,c=(a+2)%3,r=[...v];r[b]=-d*v[c];r[c]=d*v[b];return r}
 function swing(v,a,t){const b=(a+1)%3,c=(a+2)%3,r=[...v],C=Math.cos(t),s=Math.sin(t);r[b]=v[b]*C-v[c]*s;r[c]=v[b]*s+v[c]*C;return r}
 function each(f){N.forEach((n,i)=>{for(let x=-1;x<2;x++)for(let y=-1;y<2;y++)for(let z=-1;z<2;z++)if(x*n[0]+y*n[1]+z*n[2]==1)f([x,y,z],n,i)})}
 function load(t){S=[];let i=0;each((p,n)=>S.push({p,n,c:t[i++]}))}
 function text(){const m={};S.forEach(s=>m[s.p+'|'+s.n]=s.c);let t='';each((p,n)=>t+=m[p+'|'+n]);return t}
 // The light cube's x, y, z as seen by the player: right, up, toward them.
 const seen=v=>st&&st.burn?[v[1],v[2],-v[0]]:[-v[0],v[2],-v[1]];
 // The view: M's rows are the player's right, up and toward them.
 const mul=(A,B)=>A.map(r=>[0,1,2].map(j=>r[0]*B[0][j]+r[1]*B[1][j]+r[2]*B[2][j]));
 const about=(a,t)=>[0,1,2].map(i=>swing([0,1,2].map(j=>+(i==j)),a,-t));
 function eye(v){const u=seen(v);return M.map(r=>r[0]*u[0]+r[1]*u[1]+r[2]*u[2])}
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
  M=mul(about(0,dy*.009),mul(M,about(1,dx*.009)));hold.x=x;hold.y=y;follow();draw();if(now()-used>5000){used=now();send('use')}};
 cv.onpointerup=cv.onpointercancel=cv.onlostpointercapture=e=>{if(hold&&e.pointerId==hold.id){hold=null;level()}};
 addEventListener('resize',()=>draw());
 // The light cube shows the side that faces you here, and
 // the view goes all the way around in every direction.
 // When another side faces you more, by enough that it cannot flip back and
 // forth, the whole puzzle turns on the cube, and this view turns back by the
 // same quarters, so what you see here does not move.
 const MORE=1.185,most=(r,not)=>{let k=-1;r.forEach((v,i)=>{if(i!=not&&(k<0||Math.abs(v)>Math.abs(r[k])))k=i});return k};
 // M after the puzzle turns a quarter about a.
 function back(m,a,d){const P=[[],[],[]];[0,1,2].forEach(i=>{const e=[0,0,0];e[i]=1;const f=seen(spin(e,a,d)),t=seen(e),j=f.findIndex(v=>v);for(let k=0;k<3;k++)P[k][j]=t[k]*f[j]+0});return mul(m,P)}
 function follow(){
  if(!ready()||anim||queue.length||st.turns>6)return;
  const f=most(M[2]),up=most(M[1],f),front=Math.abs(M[2][f]),top=Math.abs(M[1][up]);
  if(front<=MORE*M[2][2]&&top<=MORE*M[1][1])return;
  // The fewest quarter turns that bring that side to the front, right way up.
  let ways=[{m:M,t:[]}],best=null;
  for(let n=0;n<4&&!best;n++){ways=ways.flatMap(w=>[0,1,2].flatMap(a=>[1,-1].map(d=>({m:back(w.m,a,d),t:[...w.t,[a,d]]}))));
   best=ways.filter(w=>w.m[2][2]>front-1e-6&&w.m[1][1]*MORE>=top).sort((p,q)=>q.m[1][1]-p.m[1][1])[0]}
  if(!best)return;
  best.t.forEach(([a,d])=>{S.forEach(s=>{s.p=spin(s.p,a,d).map(v=>v+0);s.n=spin(s.n,a,d).map(v=>v+0)});send('turn:'+a+':3:'+(d>0?1:0))});
  M=best.m;sentAt=now();
 }
 // Let go: the view rolls level, so the top edge is never left at a slant.
 let rolling=0;
 function level(){clearTimeout(rolling);if(hold)return;const r=Math.atan2(M[0][1],M[1][1]);if(Math.abs(r)<1e-3)return;
  M=mul(about(2,Math.abs(r)<.02?r:r*.22),M);draw();rolling=setTimeout(level,16)}
 function view(){clearTimeout(rolling);M=mul(about(0,.5),about(1,-.55));draw()}
 view();
 return{draw,view,text,turn,reset(){S=[];queue=[];anim=null;sentAt=now();view()},
  // Take the cube's stickers only when they include every turn sent.
  sync(){if(st.game!=playing||st.turns||anim||queue.length||st.t<=sentAt||!st.cube)return;if(!ready()||text()!=st.cube){load(st.cube);draw()}}};
})();
// The 15 puzzle and 2048. The cube keeps the board; this
// draws what it reports, with real numbers, and sends taps and swipes. Colors,
// dots and pictures are TileLogic.h's; the host test compares them.
const Tiles=(()=>{
 const ROWS=['#FF0000','#FFC800','#00FF00','#0000FF'],
  VALUES=['#FF0000','#FF6400','#FFDC00','#00FF00','#0096FF','#1E00FF','#AA00FF','#FFFFFF'],CHECKS='conic-gradient(#00f 25%,#f00 0 50%,#00f 0 75%,#f00 0)',
  PUZZLES=[['Butterfly',85],['Pizza',30],['Peace',23],['Mushroom',49],['Fire',73],['Sun',69],['Lotus',61],['Eye',53]],
  RAINBOW=['#FF0000','#FFDC00','#00FF00','#0064FF'],BANDS=RAINBOW.map((c,i)=>c+' '+i*25+'% '+(i+1)*25+'%').join(',');
 const grid=$('grid');let shown='',was=[],hold=null,done=false;
 const dots=n=>'<span class="dots">'+[[0,0],[58,58],[58,0],[0,58]].map(([x,y],i)=>'<b'+(i<n?' class="on"':'')+' style="left:'+x+'%;top:'+y+'%"></b>').join('')+'</span>';
 const ink=v=>v<=8?VALUES[v-1]:v==9?CHECKS:v==10?'linear-gradient(90deg,'+BANDS+')':v==11?'linear-gradient('+BANDS+')':'#f00';
 // The menu picture.
 function tile(kind){const fifteen=kind=='f',n=fifteen?4:3;let s='';
  for(let i=0;i<n*n-(fifteen?1:0);i++){const x=i%n*(96/n)+3,y=(i/n|0)*(96/n)+3,w=96/n-2,v=i+1,c=fifteen?ROWS[i>>2]:VALUES[i]||'#f00',t=fifteen?v:2**v;
   s+='<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+w+'" rx="4" fill="'+c+'"/>'+(!fifteen&&v==9?'<path d="M'+(x+w/2)+' '+y+'h'+w/2+'v'+w/2+'h-'+w+'v'+w/2+'h'+w/2+'z" fill="#00f"/>':'')+'<text x="'+(x+w/2)+'" y="'+(y+w/2+5)+'" font-family="system-ui" font-size="'+(fifteen?14:15)+'" font-weight="800" text-anchor="middle" fill="#fff" stroke="#000" stroke-width="3" paint-order="stroke">'+t+'</text>'}
  return'data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect width="100" height="100" fill="#15151c"/>'+s+'</svg>').replace(/'/g,'%27')}
 function open(){shown='';was=[];grid.innerHTML='';$('bnote').textContent='';$('bcount').textContent='';$('bbest').textContent='';
  $('bname').textContent=cfg.kind=='f'?'Moves':'Score';$('looks').hidden=cfg.kind!='f';M.load().then(()=>{shown='';looks(0);sync()}).catch(()=>{})}
 // The numbered puzzle's button: its first tiles (not "dots").
 const NUMBERS='data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">'+[1,2,5,6].map((n,i)=>{const x=i%2*51,y=(i>>1)*51;
  return'<rect x="'+x+'" y="'+y+'" width="48" height="48" rx="8" fill="'+ROWS[i>>1]+'"/><text x="'+(x+24)+'" y="'+(y+37)+'" font-family="system-ui" font-size="38" font-weight="800" text-anchor="middle" fill="#fff" stroke="#000" stroke-width="5" paint-order="stroke">'+n+'</text>'}).join('')+'</svg>');
 function looks(icon){const b=$('looks');if(!b.childElementCount||!b.querySelector('.art')&&M.pic(85)){b.innerHTML='';
   [['Numbers',0],...PUZZLES].forEach(([n,id],i)=>{const d=document.createElement('button');d.title=n;d.dataset.icon=id;const u=id?M.pic(id):NUMBERS;
    if(u){const im=document.createElement('img');im.src=u;if(id)im.className='art';d.append(im)}else d.textContent=n;d.onclick=()=>{buzz();go(32+i)};b.append(d)})}
  [...b.children].forEach(d=>d.classList.toggle('on',+d.dataset.icon==icon))}
 function go(n){send('move:'+n);setTimeout(ping,45);setTimeout(ping,160)}
 function place(e,c){e.style.left=c%4*25+'%';e.style.top=(c>>2)*25+'%'}
 function make(html,style){const e=document.createElement('div');e.className='t';e.innerHTML='<div>'+html+'</div>';Object.assign(e.firstChild.style,style);grid.append(e);return e}
 function sync(){if(!st||st.game!=playing||!st.board||st.board[0]!=cfg.kind||st.board==shown)return;
  const[kind,icon,text,count,state]=st.board.split(':'),cells=[...text].map(c=>c.charCodeAt(0)-97),size=grid.clientHeight/4;
  shown=st.board;done=state==2;$('bcount').textContent=count;
  if(kind=='f'){
   // One element for each tile, so it glides when it moves.
   const url=+icon&&M.pic(+icon);if(grid.dataset.look!=icon+!!url||!grid.childElementCount){grid.dataset.look=icon+!!url;grid.innerHTML='';was=[];grid.classList.toggle('pics',!!url);
    for(let t=1;t<17;t++){const h=t-1,x=h%4,y=h>>2;was[t]=make(url?t:t+dots(x+1),url?{backgroundImage:'url('+url+')',backgroundPosition:x*100/3+'% '+y*100/3+'%',backgroundColor:'hsl('+(x+y)*45+',100%,14%)',fontSize:size*.24+'px'}:{backgroundColor:ROWS[y],fontSize:size*.5+'px'})}}
   for(let t=1;t<17;t++){const c=t<16?cells.indexOf(t):15;place(was[t],c)}
   was[16].hidden=!done;looks(+icon);
   $('bnote').textContent=state==0?'Mixing…':done?'Solved in '+count+' moves! Tap New game to play again.':'Tap a tile in line with the gap.'}
  else{grid.classList.remove('pics');grid.dataset.look='';grid.innerHTML='';
   cells.forEach((v,c)=>{if(!v)return;const n=2**v,e=make(n,{background:ink(v),fontSize:size*[.5,.5,.44,.34,.28,.24][(''+n).length-1]+'px'});place(e,c);if(v>11)e.classList.add('cycle');if(v==8)Object.assign(e.firstChild.style,{color:'#000',textShadow:'none'});if(was[c]!=v)e.classList.add('pop')});was=cells;
   const best=Math.max(+count,+localStorage.getItem('2048 best')||0);localStorage.setItem('2048 best',best);$('bbest').textContent='Best '+best;
   $('bnote').textContent=done?'No moves left. Tap New game to play again.':Math.max(...cells)>=11?'You made 2048! Keep going.':'Swipe anywhere on the board. Equal tiles join.'}}
 grid.onpointerdown=e=>{e.preventDefault();if(hold)return;grid.setPointerCapture(e.pointerId);const r=grid.getBoundingClientRect();
  hold={id:e.pointerId,x:e.clientX,y:e.clientY};if(cfg.kind!='f'||done)return;
  const k=v=>Math.max(0,Math.min(3,Math.floor(v*4)));buzz();go(k((e.clientY-r.top)/r.height)*4+k((e.clientX-r.left)/r.width))};
 // 2048: one move for each swipe.
 grid.onpointermove=e=>{if(!hold||hold.id!=e.pointerId||hold.sent||cfg.kind=='f')return;const dx=e.clientX-hold.x,dy=e.clientY-hold.y;
  if(Math.hypot(dx,dy)<24)return;hold.sent=true;buzz();go(16+(Math.abs(dx)>Math.abs(dy)?(dx>0?1:3):(dy>0?2:0)))};
 grid.onpointerup=grid.onpointercancel=grid.onlostpointercapture=e=>{if(hold&&hold.id==e.pointerId)hold=null};
 addEventListener('resize',()=>{if(playing&&cfg.mv=='board'){shown='';grid.dataset.look='';sync()}});
 return{open,sync,tile}
})();
// Piano. The keys held go to the cube as one line of hex
// (PianoLogic.h). Several fingers at once; sliding plays every key it meets.
// The sound is made here until the command board has its own DAC; then the
// recordings move there with all other audio.
const Keys=(()=>{
 const box=$('pkeys'),FIRST=21,isBlack=n=>[1,3,6,8,10].includes(n%12),NAMES=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
 // The cube's colors for the 12 notes (Piano.cpp).
 const INK=['255,0,0','255,80,0','255,150,0','255,230,0','130,255,0','0,255,0','0,255,130','0,220,255','0,90,255','40,0,255','150,0,255','255,0,140'];
 const name=n=>NAMES[n%12]+(Math.floor(n/12)-1);
 let low=48,oct=2,names=localStorage.getItem('piano names')!='0';
 const touch=new Map(),els={};let last='',sent=0;
 const high=()=>low+12*oct;
 function build(){off();box.innerHTML='';for(const k in els)delete els[k];
  const whites=[];for(let n=low;n<=high();n++)if(!isBlack(n))whites.push(n);const w=100/whites.length;
  for(let n=low,at=0;n<=high();n++){const d=document.createElement('div'),b=isBlack(n);d.className=b?'bl':'wh';
   d.style.width=(b?w*.6:w)+'%';d.style.left=(b?at-w*.3:at)+'%';if(!b){at+=w;d.textContent=names?name(n):''}box.append(d);els[n]=d}
  $('prange').textContent=name(low)+' – '+name(high());$('poct').textContent=oct+' octaves';
  $('pdown').disabled=low<=24;$('pup').disabled=high()>=108;$('pnames').classList.toggle('on',names)}
 // The key under a finger: black keys lie on top.
 function at(e){const r=box.getBoundingClientRect(),x=e.clientX-r.left,y=e.clientY-r.top;if(x<0||x>=r.width||y<-30||y>r.height+30)return null;
  let hit=null;for(const k in els){const d=els[k],l=d.offsetLeft;if(x>=l&&x<l+d.offsetWidth){if(isBlack(+k)){if(y<d.offsetHeight)return+k}else hit=+k}}return hit}
 function flush(again){const v=Array(22).fill(0);touch.forEach(n=>{if(n!=null)v[(n-FIRST)>>2]|=1<<((n-FIRST)&3)});
  const m='keys:'+low+':'+high()+':'+v.map(d=>d.toString(16)).join('');if(m!=last||again){last=m;sent=now();send(m)}}
 const used=(n,id)=>[...touch].some(([k,v])=>v==n&&k!=id);
 function set(id,n){const was=touch.get(id);if(was===n)return;
  if(n===undefined)touch.delete(id);else touch.set(id,n);
  if(was!=null&&!used(was,id)){lit(was,false);stop(was)}
  if(n!=null&&!used(n,id)){lit(n,true);start(n)}
  flush()}
 function lit(n,on){const d=els[n];if(d)d.style.background=on?'rgb('+INK[n%12]+')':''}
 function off(){[...touch.keys()].forEach(id=>set(id,undefined))}
 box.onpointerdown=e=>{e.preventDefault();box.setPointerCapture(e.pointerId);wake();set(e.pointerId,at(e))};
 box.onpointermove=e=>{if(touch.has(e.pointerId))set(e.pointerId,at(e))};
 box.onpointerup=box.onpointercancel=box.onlostpointercapture=e=>{wake();if(touch.has(e.pointerId))set(e.pointerId,undefined)};
 // Held keys are told again, so the cube knows someone is still playing.
 setInterval(()=>{if(touch.size&&now()-sent>500)flush(true)},250);
 // ---- Sound: a real upright piano (tools/pack_piano.py, public domain) ----
 // 15 recorded notes; the ones between play the nearest, faster or slower.
 let ctx=null,out=null,notes=null,busy=false;const voices=new Map(),ringing=[];
 // Browsers only allow sound after a tap.
 function wake(){if(!ctx){const A=window.AudioContext||window.webkitAudioContext;if(!A)return;ctx=new A();
   const c=ctx.createDynamicsCompressor();out=ctx.createGain();out.gain.value=.6;out.connect(c);c.connect(ctx.destination)}
  if(ctx.state!='running')ctx.resume();load()}
 async function load(){if(notes||busy)return;busy=true;
  try{const b=await(await fetch('/piano1.bin')).arrayBuffer(),n=new DataView(b).getUint32(0,true),x=JSON.parse(new TextDecoder().decode(new Uint8Array(b,4,n)));
   // MP3 begins with a little silence: from skips it, or every key feels late.
   notes=await Promise.all(x.notes.map(async s=>{const a=b.slice(4+n+s.at,4+n+s.at+s.size);s.buf=await new Promise((y,z)=>ctx.decodeAudioData(a,y,z));
    const d=s.buf.getChannelData(0);let k=0;while(k<d.length&&Math.abs(d[k])<.01)k++;s.from=Math.max(0,k/s.buf.sampleRate-.001);return s}))}
  catch(e){setTimeout(()=>{busy=false;if(playing&&cfg.mv=='piano')load()},3000);return}busy=false}
 function end(v,t,fade){v.g.gain.setTargetAtTime(0,t,fade);v.o.stop(t+fade*8)}
 function start(n){if(!Snd.on()||!ctx||!notes)return;stop(n);
  const t=ctx.currentTime,s=notes.reduce((a,b)=>Math.abs(b.n-n)<Math.abs(a.n-n)?b:a),o=ctx.createBufferSource(),g=ctx.createGain();
  o.buffer=s.buf;o.playbackRate.value=Math.pow(2,(n-s.n-s.off/100)/12);o.connect(g);
  // Low notes a little to the left, high ones to the right, as for the player.
  let e=g;if(ctx.createStereoPanner){e=ctx.createStereoPanner();e.pan.value=Math.max(-.5,Math.min(.5,(n-60)/60));g.connect(e)}e.connect(out);
  const v={o,g};o.onended=()=>{e.disconnect();const i=ringing.indexOf(v);if(i>=0)ringing.splice(i,1)};o.start(t,s.from);
  voices.set(n,v);ringing.push(v);if(ringing.length>24)end(ringing.shift(),t,.02)}
 // Letting go: the damper takes a moment to silence the string.
 function stop(n){const v=voices.get(n);if(v){voices.delete(n);end(v,ctx.currentTime,.11)}}
 const move=d=>{buzz();low=Math.max(24,Math.min(108-12*oct,low+d));build();flush()};
 $('pdown').onclick=()=>move(-12);$('pup').onclick=()=>move(12);$('poct').onclick=()=>{oct=oct==4?2:oct+1;move(0)};
 $('pnames').onclick=()=>{names=!names;localStorage.setItem('piano names',names?1:0);build()};
 const tile='data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect width="100" height="100" fill="#15151c"/>'+
  [0,1,2,3,4].map(i=>'<rect x="'+(6+i*18)+'" y="16" width="16.5" height="70" rx="3" fill="'+['#f00','#fff','#82ff00','#fff','#00dcff'][i]+'"/>').join('')+
  [0,1,3].map(i=>'<rect x="'+(18+i*18)+'" y="16" width="11" height="42" rx="2" fill="#111"/>').join('')+'</svg>');
 return{open(){low=48;oct=2;last='';build();wake();flush()},off,tile}
})();
// Keyboard, for trying it on a computer.
const KEYS={ArrowUp:UP,ArrowDown:DOWN,ArrowLeft:LEFT,ArrowRight:RIGHT,z:A,x:B,a:X,s:Y};
onkeydown=e=>{if(M.keys(e))return;const b=KEYS[e.key];if(b&&playing){e.preventDefault();keys.add(b);arrows();push()}};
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
  Snd.hold(!!t);$('stop').hidden=!t;$('stop').textContent=t;if(cfg.mv=='message')M.status();if(cfg.mv=='board')Tiles.sync();return;
 }
 $('stop').hidden=true;
 const busy=st&&st.busy,on=st&&st.game;
 $('state').textContent=quiet||!st?'Connecting…':busy?'Someone else is playing'+(on?' '+nameOf(on):'')+'.':on?nameOf(on)+(st.paused?' is paused.':' is running.'):'Pick something. The cube switches at once.';
 $('again').hidden=quiet||!on||busy;if(on)$('resume').textContent='Resume '+nameOf(on);
 const key=st?st.games+(quiet||busy?1:0)+An.count(0)+','+An.count(1):'';
 if(key!=tileKey){tileKey=key;const g=$('tiles');g.innerHTML='';g.className=An.count(1)?'two':'';
  if(st)[['Animations',STAR,' to explore'],['Music',NOTE,' that dance to it']].forEach(([title,pic,more],k)=>{if(k&&!An.count(1))return;
   const b=document.createElement('button'),p=document.createElement('i'),c=document.createElement('small');b.className='hero';p.style.backgroundImage='url("'+pic+'")';
   c.textContent=An.count(k)?An.count(k)+more:'';b.append(p,title,c);b.disabled=!!(quiet||busy);b.onclick=()=>{wide();An.start(k)};g.append(b)});
  // 2D games and Rubik's on the top row, 3D on the bottom.
  const rank=n=>{const k=MENU.indexOf(n);return k<0?99:k};
  if(st)names.map((n,i)=>[n,i]).sort((a,b)=>rank(a[0])-rank(b[0])||a[1]-b[1]).forEach(([n,i])=>{const b=document.createElement('button');const k=ICONS.indexOf(n);if(k>=0){const p=document.createElement('i');p.style.backgroundPosition=(k%5)*25+'% '+(k/5|0)*100+'%';b.append(p)}
   else if((GAMES[n]||{}).mv=='board'){const p=document.createElement('i');p.style.background='url('+Tiles.tile(GAMES[n].kind)+') center/100%';b.append(p)}
   else if(n=='Piano'){const p=document.createElement('i');p.style.background='url("'+Keys.tile+'") center/100%';b.append(p)}
   else if(n=='Text Message'&&M.icon()){const p=document.createElement('i');p.style.background='#15151c url('+M.icon()+') center/55% no-repeat';p.style.imageRendering='pixelated';b.append(p)}b.append(n);b.disabled=!!(quiet||busy);b.onclick=()=>{wide();begin(st.first+i,true)};g.append(b)})}
}
$('resume').onclick=()=>{if(st&&st.game){wide();begin(st.game,false)}};
$('end').onclick=()=>send('exit');
$('snd').onclick=()=>{Snd.wake();Keys.off();Snd.toggle()};
$('exit').onclick=()=>{send('exit');leave()};
$('watch').onclick=()=>{buzz();letGo();push();send('watch')};
$('restart').onclick=()=>begin(playing,true);
$('mode').onclick=()=>{if(mode=='cube'){R.view();return}mode=mode=='swipe'?'arrows':'swipe';localStorage.setItem('move '+$('title').textContent,mode);letGo();push();showMode()};
document.addEventListener('visibilitychange',()=>{if(document.hidden){Snd.hold(true);letGo();if(playing)send('pad:0:0:0')}else push(true)});
setInterval(()=>push(true),100);
// Slide steps go out as short presses, spaced so the cube sees each one.
setInterval(()=>{if(!playing||mode!='slide')return;slide();if(dir)dir=0;else if(steps.length)dir=steps.shift();else return;arrows();push()},60);
setInterval(()=>{ping();show();
 // A dead link can look open for a long time: replace it.
 if(ws&&!document.hidden&&now()-Math.max(heard,openedAt)>2500){const w=ws;ws=null;w.onclose=w.onmessage=w.onopen=null;try{w.close()}catch(e){}connect()}
},250);
// Message: type a message, add pictures, pick colors and
// a moving background; it is on the cube while they type, and Start over sends
// it back to its beginning. Hold a
// picture for its turn and shimmer choices. The preview draws the band of
// lights around the cube the way the cube's scroller does (Letters.cpp),
// from the cube's own pictures and font (/art5.bin).
const M=(()=>{
 // Same order as MessageLogic.h: name, first frame, frames, and the frame
 // the page shows when it is not the first.
 const PICS=[['Pac-Man',1,3,2],['Ms. Pac-Man',4,3,5],['Pinky',7,4],['Blinky',11,4],['Inky',15,4],['Clyde',33,4],
  ['Scared ghost',19,2],['Heart',21,1],['Yin-yang',22,1],['Peace',23,1],['Mushroom',24,1],['Music notes',25,1],
  ['Heart note',26,1],['Burning Man',27,1],['Om',28,1],['Pizza',30,1],['Smiley',31,1],['Cocktail',32,1],
  ['Speaker',37,4],['Acid smiley',41,4],['Dancer',45,4],['Magic mushroom',49,4],['Eye',53,4],['Lightning',57,4],
  ['Lotus',61,4],['Eighth notes',65,4],['Playa sun',69,4],['Headphones',77,4],['Heartbeat',81,4],
  ['Butterfly',85,4],['Pinwheel',89,4],['Eggplant',93,1],['Peach',94,1],
  ['Fire',73,1],['Party popper',74,1],['Poop',75,1],['Party face',76,1],['Tears of joy',95,1],['Rolling laugh',96,1],
  ['Smiling eyes',97,1],['Smiling with hearts',98,1],['Heart eyes',99,1],['Blowing a kiss',100,1],['Winking',101,1],['Star-struck',102,1]];
 const INK=[[255,0,0],[255,110,0],[255,230,0],[0,255,40],[0,220,255],[0,40,255],[150,0,255],[255,0,140],[255,255,255]];
 const BGS=['Flow','Clouds','Hiphotic','Waves','Lava lamp','Glitter','Soap','Off'];
 // Text colors: INK, then PALS flowing through the letters.
 const OFF=BGS.length-1,HIP=2,LOOK={size:1,color:INK.length,bg:OFF,pal:0,speed:100};
 const PALS=['Rainbow','Party','Ocean','Lava','Forest','Heat','Cloud'];
 const MAX_TEXT=40; // letters and pictures together
 const EXAMPLES=[['I ',[7,'C'],' YOU'],[[1,''],' CUBINA ',[1,'']],[[0,''],[3,''],[2,''],[4,''],[5,'']],['PEACE ',[9,'C'],' LOVE']];
 const ed=$('medit'),cv=$('mprev'),g=cv.getContext('2d'),hold=$('mhold');
 let art=null,cache={},set={...LOOK},starter=0,pieces=[],good='',range=null,menu=null,timer=0,shown=false;
 function load(){if(art)return Promise.resolve(art);
  return fetch('/art5.bin').then(r=>r.arrayBuffer()).then(b=>{const u=new Uint8Array(b),n=u[1],nc=u[2],np=u[3];let o=4;
   const pics=u.subarray(o,o+=n*256),cols=[];for(let i=0;i<nc;i++,o+=3)cols.push([u[o],u[o+1],u[o+2]]);
   const font=u.subarray(o,o+=95*8),pals=[];for(let i=0;i<np;i++){const p=[];for(let k=0;k<16;k++,o+=3)p.push([u[o],u[o+1],u[o+2]]);pals.push(p)}
   return art={pics,cols,font,pals}})}
 // A picture as the cube shows it (Pac-Man's frames 1-6 face the other way).
 function icon(id){if(cache[id])return cache[id];const c=document.createElement('canvas');c.width=c.height=16;
  const x=c.getContext('2d'),im=x.createImageData(16,16);
  for(let y=0;y<16;y++)for(let i=0;i<16;i++){const k=art.pics[id*256+y*16+(id>=1&&id<=6?15-i:i)];if(k)im.data.set([...art.cols[k],255],(y*16+i)*4)}
  x.putImageData(im,0,0);return cache[id]=c.toDataURL()}
 const face=i=>icon(PICS[i][3]||PICS[i][1]);
 const BADGE={C:'🌈',R:'⟳',L:'⟲'};
 function chip(i,m){const s=document.createElement('span');s.className='pic';s.contentEditable='false';s.dataset.i=i;
  const im=document.createElement('img');im.src=face(i);im.alt=PICS[i][0];s.append(im);setMode(s,m||'');return s}
 function setMode(s,m){s.dataset.m=m;s.dataset.b=[...m].map(c=>BADGE[c]).join('')}
 function read(){const out=[];(function walk(n){n.childNodes.forEach(c=>{
  if(c.nodeType==3)for(const ch of c.data)out.push(ch);
  else if(c.classList&&c.classList.contains('pic'))out.push({i:+c.dataset.i,m:c.dataset.m});
  else if(c.nodeName!='BR')walk(c)})})(ed);return out}
 const FIX={'‘':"'",'’':"'",'“':'"','”':'"','–':'-','—':'-','…':'...','\u00a0':' '};
 // Only plain letters, numbers and punctuation; nothing else gets in.
 // Changing the text sends the browser's cursor to its start (a space did that), so it is put back after the same letters.
 const plain=t=>[...t].map(ch=>FIX[ch]!=null?FIX[ch]:ch.charCodeAt(0)>=32&&ch.charCodeAt(0)<127&&ch!='`'?ch:'').join('');
 function clean(n){n.childNodes.forEach(c=>{if(c.nodeType==3){const t=plain(c.data);if(t==c.data)return;
   const s=getSelection(),at=s.rangeCount&&s.anchorNode==c?plain(c.data.slice(0,s.anchorOffset)).length:-1;c.data=t;if(at>=0)s.collapse(c,at)}
  else if(!(c.classList&&c.classList.contains('pic')))clean(c)})}
 function count(ps){let letters=0,pics=0,cols=0;const w=set.size?16:12;ps.forEach(p=>{if(typeof p=='string'){letters++;cols+=w}else{pics++;cols+=16}});return{letters,pics,cols}}
 const fits=c=>c.letters+c.pics<=MAX_TEXT;
 function changed(){clean(ed);const ps=read(),c=count(ps);
  if(!fits(c)){ed.innerHTML=good;ed.querySelectorAll('.pic').forEach(s=>s.firstChild.src=face(s.dataset.i));caretEnd();buzz();note('That is as long as a message can be.');return}
  good=ed.innerHTML;pieces=ps;if(!starter)localStorage.setItem('last message',JSON.stringify(ps));follow();info();showNow()}
 // The last message stays until someone clears it, also after the page is
 // loaded again.
 function restore(){if(read().length)return;let ps=[];try{ps=JSON.parse(localStorage.getItem('last message'))||[]}catch(e){}
  if(Array.isArray(ps))ps.forEach(p=>{if(typeof p=='string')ed.append(p);else if(p&&PICS[p.i])ed.append(chip(p.i,/^C?[LR]?$/.test(p.m)?p.m:''))});ed.normalize();if(!read().length)unwritten()}
 // Nothing written: Ms. Pac-Man, CUBINA, Ms. Pac-Man.
 // The first letter or picture takes its place.
 function fill(x){ed.innerHTML='';x.forEach(p=>typeof p=='string'?ed.append(p):ed.append(chip(p[0],p[1])))}
 function unwritten(){starter=1;fill(EXAMPLES[1])}
 function writing(){if(!starter)return;starter=0;ed.innerHTML='';range=null}
 function caretEnd(){const r=document.createRange();r.selectNodeContents(ed);r.collapse(false);range=r.cloneRange();select(r)}
 // Only ABC opens the on-screen keyboard: with input mode
 // none, a tap on the line just moves the cursor. The browser takes a new
 // mode when the line gains focus. A real keyboard works either way.
 let typing=false;
 function keyboard(on){const at=range&&range.cloneRange();ed.blur();if(!on)return;
  if(starter){writing();changed();starter=2}typing=true;ed.inputMode='text';ed.focus();if(at&&ed.contains(at.startContainer)){range=at;select(at.cloneRange())}else caretEnd();look()}
 function look(){$('compose').classList.toggle('typing',typing);const k=$('mabc');if(k)k.classList.toggle('on',typing);fit()}
 function select(r){if(document.activeElement!=ed)return;const s=getSelection();s.removeAllRanges();s.addRange(r)}
 function insert(i,m){writing();cursor();const s=chip(i,m);
  if(range&&ed.contains(range.startContainer)){range.deleteContents();range.insertNode(s);range.setStartAfter(s);range.collapse(true)}
  else{ed.append(s);range=null}
  if(range)select(range.cloneRange());else caretEnd();changed()}
 // Where the cursor is, while the keyboard is open; range remembers it after.
 function cursor(){const s=getSelection();if(document.activeElement==ed&&s.rangeCount&&ed.contains(s.getRangeAt(0).startContainer))range=s.getRangeAt(0).cloneRange()}
 document.addEventListener('selectionchange',cursor);
 ed.addEventListener('beforeinput',e=>{if(e.inputType=='insertParagraph'||e.inputType=='insertLineBreak'){e.preventDefault();ed.blur()}else if(starter==1&&/^insert/.test(e.inputType))writing()});
 ed.addEventListener('focus',look);
 ed.addEventListener('blur',()=>{const s=getSelection();if(s.rangeCount&&ed.contains(s.getRangeAt(0).startContainer))range=s.getRangeAt(0).cloneRange();typing=false;ed.inputMode='none';look();
  if(starter==2&&!read().length){unwritten();changed()}});
 // The keyboard covers the page rather than shrinking it: fit the page into
 // what is still visible.
 let covered=false;
 function fit(e){const v=window.visualViewport,p=$('pad');if(!v)return;const up=playing&&cfg.mv=='message'&&innerHeight-v.height>80;
  // Put away by the phone's own button: the next tap must not bring it back.
  if(covered&&!up&&typing)setTimeout(()=>{if(!covered&&typing)ed.blur()},50);covered=up;
  p.style.height=up?v.height+'px':'';p.style.transform=up?'translateY('+v.offsetTop+'px)':'';
  if(up&&e&&e.type=='resize')$('compose').scrollTop=Math.max($('compose').scrollTop,$('mprev').offsetHeight)}
 if(window.visualViewport){visualViewport.addEventListener('resize',fit);visualViewport.addEventListener('scroll',fit)}
 ed.addEventListener('input',()=>{starter=0;changed()});
 ed.addEventListener('paste',e=>{e.preventDefault();document.execCommand('insertText',false,(e.clipboardData.getData('text/plain')||'').replace(/\s+/g,' '))});
 // The hold menu: three choices above a picture.
 function openMenu(el,opts){closeMenu();hold.innerHTML='';opts.forEach(([label,on,act])=>{const b=document.createElement('button');b.textContent=label;b.classList.toggle('on',!!on);
   b.onpointerdown=e=>{e.preventDefault();e.stopPropagation();act();buzz()};hold.append(b)});
  hold.hidden=false;const r=el.getBoundingClientRect(),h=hold.getBoundingClientRect();
  hold.style.left=Math.max(6,Math.min(innerWidth-h.width-6,r.left+r.width/2-h.width/2))+'px';hold.style.top=Math.max(6,r.top-h.height-8)+'px';menu=el}
 function closeMenu(){hold.hidden=true;menu=null}
 document.addEventListener('pointerdown',e=>{if(menu&&!hold.contains(e.target))closeMenu()},true);
 function trayMenu(d,i){openMenu(d,[['⟲ Left',0,()=>{insert(i,'L');closeMenu()}],['🌈 Shimmer',0,()=>{insert(i,'C');closeMenu()}],['⟳ Right',0,()=>{insert(i,'R');closeMenu()}]])}
 // A picture already in the message: change its turn and shimmer, or remove it.
 function chipMenu(s){const m=s.dataset.m,turn=m.replace('C',''),c=m.includes('C');
  const put=(cc,t)=>{starter=0;setMode(s,(cc?'C':'')+t);changed();chipMenu(s)};
  openMenu(s,[['⟲ Left',turn=='L',()=>put(c,turn=='L'?'':'L')],['🌈 Shimmer',c,()=>put(!c,turn)],['⟳ Right',turn=='R',()=>put(c,turn=='R'?'':'R')],
   ['✕',0,()=>{starter=0;s.remove();closeMenu();changed()}]])}
 ed.addEventListener('pointerdown',e=>{const s=e.target.closest&&e.target.closest('.pic');if(s){e.preventDefault();chipMenu(s)}});
 function tray(){const t=$('mpics');if(t.childElementCount)return;
  const k=document.createElement('div');k.id='mabc';k.className='abc';k.textContent='ABC';k.title='Keyboard';t.append(k);
  k.onpointerdown=e=>e.preventDefault();k.onclick=()=>{buzz();closeMenu();keyboard(!typing)};
  PICS.forEach(([n],i)=>{const d=document.createElement('div');d.title=n;const im=document.createElement('img');im.src=face(i);d.append(im);t.append(d);
   d.onpointerdown=e=>{e.preventDefault();d.classList.add('down');clearTimeout(timer);shown=false;timer=setTimeout(()=>{shown=true;buzz();trayMenu(d,i)},450)};
   d.onpointerup=e=>{d.classList.remove('down');clearTimeout(timer);if(!shown){insert(i,'');buzz()}};
   d.onpointerleave=d.onpointercancel=()=>{d.classList.remove('down');clearTimeout(timer)}})}
 function swatch(box,list,key,paint,from=0){const b=$(box);b.innerHTML='';list.forEach((v,k)=>{const i=(k+from)%list.length,d=document.createElement('button');paint(d,list[i],i);d.classList.toggle('on',set[key]==i);
  d.onclick=()=>{set[key]=i;options();changed()};b.append(d)})}
 const grad=p=>'linear-gradient(90deg,'+p.map(c=>'rgb('+c+')').join(',')+')';
 function options(){
  // Flowing colors first, then the plain ones, white last.
  swatch('mink',[...INK,...PALS],'color',(d,v,i)=>{const k=i-INK.length;d.className=k<0?'sw':'sw wide';d.style.background=k<0?'rgb('+v+')':grad(art.pals[PALS.length+k]);if(k>=0)d.title=v},INK.length);
  swatch('msize',['Big','Full'],'size',(d,v)=>d.textContent=v);
  swatch('mbg',BGS,'bg',(d,v)=>d.textContent=v,OFF);
  // Hiphotic makes its own rainbow.
  swatch('mpal',PALS,'pal',(d,v,i)=>{d.className='sw wide';d.style.background=grad(art.pals[i]);d.title=v;d.disabled=set.bg==OFF||set.bg==HIP});
  $('mex').innerHTML='';EXAMPLES.forEach(x=>{const b=document.createElement('button');
   x.forEach(p=>{if(typeof p=='string')b.append(p);else{const im=document.createElement('img');im.src=face(p[0]);b.append(im)}});
   b.onclick=()=>{starter=0;fill(x);caretEnd();changed()};$('mex').append(b)})}
 // On the cube while it is typed: every change goes up,
 // at most eight a second, and an empty line takes the message
 // down and leaves the background.
 const wire=k=>k+':'+[set.size,set.color,set.bg,set.pal].join(':')+':'+pieces.map(p=>typeof p=='string'?p:'`'+p.m+p.i+'`').join('');
 let up='',upAt=0,wait=0,pos=0;
 function showNow(){if(!wait)wait=setTimeout(()=>{wait=0;flush()},Math.max(0,120-(now()-upAt)))}
 function flush(){if(!live())return;const w=wire('now');if(w==up)return;up=w;upAt=now();send(w)}
 // The preview keeps its place like the cube does (MessageLogic.h livePosition).
 let shape='',total=0;
 function follow(){const c=count(pieces).cols,t=c+gap(),k=set.size+pieces.map(p=>typeof p=='string'?p:'`'+p.i+p.m).join('');if(k==shape)return;
  pos=total?pos%total:0;if(pos<c-1||pos>=t)pos=Math.max(0,c-1);shape=k;total=t}
 const step=()=>(st&&st.burn?150:95)*100/set.speed;
 // The slider also changes a message already going around.
 let told=0;const tell=()=>{told=now();send('msgspeed:'+set.speed)};
 const speedText=()=>{$('mspeed').value=set.speed;$('mpct').textContent=set.speed+'%'};
 $('mspeed').oninput=()=>{set.speed=+$('mspeed').value;speedText();info();if(now()-told>150)tell()};
 $('mspeed').onchange=tell;
 // Writing or choosing counts as using the cube.
 let used=0;const use=()=>{if(now()-used>5000){used=now();send('use')}};
 ['pointerdown','input'].forEach(k=>$('compose').addEventListener(k,use));
 // Blank columns after the message: all the way around, so it leaves before it comes in again.
 const gap=()=>{const w=set.size?16:12;return Math.max(1,Math.ceil(perim()/w))*w};
 function secs(){return Math.round((count(pieces).cols+gap())*step()/1000)}
 let flash=0;function note(t){$('minfo').textContent=t;flash=now()+2500}
 function info(){if(now()<flash)return;const c=count(pieces),busy=st&&st.msg;
  // The cube lost it (a dropped link, say): put it up again.
  if(up&&c.cols&&!busy&&live()&&st&&st.game==playing&&now()-upAt>2000){up='';flush()}
  $('msend').disabled=!c.cols||!live();
  $('minfo').textContent=!c.cols?'Tap ABC to type, or tap a picture: it shows on the cube as you go. Hold a picture to make it turn or shimmer.':
   'On the cube now, '+secs()+' s each time around, until you clear it or a minute after the last touch · '+(c.letters+c.pics)+' of '+MAX_TEXT+' letters and pictures'}
 $('msend').onclick=()=>{if(!pieces.length)return;closeMenu();buzz();ed.blur();
  send(wire('msg'));up=wire('now');upAt=now();pos=0};
 $('mclear').onclick=()=>{closeMenu();buzz();starter=0;ed.innerHTML='';range=null;changed()};
 // ---- Preview ----
 const w0=()=>st?st.w:16,d0=()=>st?st.d:16,perim=()=>2*(w0()+d0())-4;
 function around(p){const a=w0()-1,b=d0()-1;return p<a?[p,0]:p<a+b?[a,p-a]:p<2*a+b?[a-(p-a-b),b]:[0,b-(p-2*a-b)]}
 function pal(i,v){const p=art.pals[i];v=((v%256)+256)%256;const k=v/16|0,f=v/16-k,a=p[k],b=p[(k+1)%16];return[a[0]+(b[0]-a[0])*f,a[1]+(b[1]-a[1])*f,a[2]+(b[2]-a[2])*f]}
 function hsv(h){const s=h/256*6,k=s|0,f=s-k,q=255*(1-f),t=255*f;return[[255,t,0],[q,255,0],[0,255,t],[0,q,255],[t,0,255],[255,0,q]][k%6]}
 // Close to the cube's shaders, not exact.
 function field(mode,pals,u,w,h,t){const S=Math.sin;let v;
  switch(mode){case 0:v=(11*u+7*w+13*h)*3+t*60;break;
   case 1:v=128+60*S(u*.45+t*.6)+50*S(h*.38-t*.5)+40*S((w+h)*.3+t*.4);break;
   case 2:return hsv((((128+127*S(u*.33+t)*Math.cos(h*.29-t*.8+w*.2))%256)+256)%256);
   case 3:v=128+127*S(Math.hypot(u-7.5,h-7.5,w-7.5)*.9-t*2);break;
   case 4:{const b=[[8+6*S(t*.5),8+6*S(t*.7),8+6*S(t*.3)],[8+6*S(t*.4+2),8+6*S(t*.6+1),8+6*S(t*.5+3)]];v=b.reduce((a,c)=>a+600/(1+(u-c[0])**2+(w-c[1])**2+(h-c[2])**2),0);break}
   case 5:v=u*71+w*31+h*113+t*200;break;
   case 6:v=128+90*S(u*.25+S(h*.3+t)*2)+60*S(w*.3-t*.7);break;
   default:return[0,0,0]}
  return pal(pals,v)}
 // With no text and no background, the cube's dim rainbow, top and bottom.
 const back=(u,w,h,t)=>(set.bg==OFF&&!pieces.length&&h%15==0?field(0,0,u,w,h,t):field(set.bg,set.pal,u,w,h,t)).map(c=>c*64/255);
 let was=0;
 function draw(){if(cv.hidden||!art)return;requestAnimationFrame(draw);
  const r=cv.getBoundingClientRect(),dpr=devicePixelRatio||1;if(cv.width!=Math.round(r.width*dpr)){cv.width=Math.round(r.width*dpr);cv.height=Math.round(r.height*dpr)}
  const P=perim(),sz=Math.min(cv.width/P,cv.height/16),ox=(cv.width-sz*P)/2,oy=(cv.height-sz*16)/2,ms=performance.now(),t=ms/1000;
  const W=set.size?16:12,sc=set.size?2:1.5,H=Math.round(8*sc),off=(16-H)/2;
  const list=[];let tot=0;pieces.forEach(p=>{if(typeof p=='string'){list.push({c:p.charCodeAt(0),x:tot,w:W});tot+=W}else{const[,f,n]=PICS[p.i];list.push({f,n,m:p.m,x:tot,w:16});tot+=16}});
  const pad=tot+gap(),s=Math.floor(pos+=Math.min(200,ms-was)/step()),anim=Math.floor(ms/120),rb=Math.floor(ms/30)*8;
  was=ms;g.fillStyle='#000';g.fillRect(0,0,cv.width,cv.height);
  for(let p=0;p<P;p++){const[u,w]=around(p),mc=tot?((s-p)%pad+pad)%pad:-1;let it=null;
   if(mc>=0&&mc<tot)for(const q of list)if(mc>=q.x&&mc<q.x+q.w){it=q;break}
   for(let h=0;h<16;h++){let c=back(u,w,h,t);const vh=15-h;
    if(it){const lx=mc-it.x;
     if(it.c!=null){if(vh>=off&&vh<off+H){const fy=Math.min(7,Math.floor((vh-off)/sc)),fx=Math.min(7,Math.floor(lx/sc));
       if(art.font[(it.c-32)*8+fy]&(1<<(7-fx)))c=set.color<INK.length?INK[set.color]:field(0,PALS.length+set.color-INK.length,u,w,h,t)}}
     else{const id=it.f+anim%it.n;let ix=lx,iy=vh;if(id>=1&&id<=6)ix=15-ix;
      if(/[RL]/.test(it.m)){const ph=it.m.includes('L')?16-anim%16:anim%16,a=ph%16*Math.PI/8,dx=ix-7.5,dy=iy-7.5;
       ix=Math.max(0,Math.min(15,Math.trunc(7.5+Math.round(dx*Math.cos(a)-dy*Math.sin(a)))));iy=Math.max(0,Math.min(15,Math.trunc(7.5+Math.round(dx*Math.sin(a)+dy*Math.cos(a)))))}
      const k=art.pics[id*256+iy*16+ix];if(k)c=it.m.includes('C')?hsv((k*16+rb)%256):art.cols[k]}}
    g.fillStyle='rgb('+c.map(Math.round)+')';g.beginPath();g.arc(ox+(P-1-p+.5)*sz,oy+(15-h+.5)*sz,sz*.42,0,7);g.fill()}}
  // Corners of the cube.
  g.fillStyle='#3a3a48';for(let k=1;k<4;k++){const x=ox+(P-k*P/4)*sz;g.fillRect(x-1,oy,2,16*sz)}}
 return{
  open(){load().then(()=>{tray();
   // Always starts with the usual look, not what the last person picked: Flow in rainbow, Full, no background, 100 %
   // (so it is easy to read).
   Object.assign(set,LOOK);starter=0;
   speedText();up='';tell();restore();options();changed();draw()}).catch(()=>note('Could not load the pictures from the cube.'))},
  status:info,load,icon:()=>art&&icon(21),pic:id=>art&&icon(id),
  keys:e=>e.target==ed||ed.contains(e.target)};
})();
M.load().then(()=>tileKey='').catch(()=>{});
// Animations: the list opens first; a tap plays that one on
// the cube and opens its page. It has its own link, /show, which cannot
// change the brightness (WebRemote.cpp). Left alone for a minute, the cube
// goes back to random play by itself and this page back to the menu.
const STAR=(()=>{
 const p=(r,k)=>{const a=k*Math.PI/6-Math.PI/2;return(50+r*Math.cos(a)).toFixed(1)+','+(50+r*Math.sin(a)).toFixed(1)};
 let s='';const at=[0,1,2,3,4,5];
 s+='<polygon points="'+at.map(k=>p(41,2*k)).join(' ')+'" fill="#3d0a6e" stroke="#b13cff" stroke-width="1.2"/>';
 s+=at.map(k=>'<circle cx="'+p(41,2*k).replace(',','" cy="')+'" r="8.5" fill="url(#o)" stroke="#d58cff" stroke-width=".8"/>').join('');
 for(let k=0;k<12;k++){const r=[33,19.05];s+='<polygon points="50,50 '+p(r[k%2],k)+' '+p(r[(k+1)%2],k+1)+'" fill="hsl('+k*30+',100%,52%)" stroke="hsl('+k*30+',100%,52%)" stroke-width=".4"/>'}
 for(const o of[0,2])s+='<polygon points="'+[0,4,8].map(k=>p(33,k+o)).join(' ')+'" fill="none" stroke="#fff" stroke-opacity=".85" stroke-width=".9"/>';
 return'data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><radialGradient id="o"><stop offset="0" stop-color="#e06bff"/><stop offset="1" stop-color="#7a12d6"/></radialGradient><rect width="100" height="100" rx="12"/>'+s+'</svg>')})();
// Music's picture: two notes over rainbow bars.
const NOTE='data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect width="100" height="100" rx="12"/>'+
 [30,52,74,60,86,66,42,56,34].map((h,i)=>'<rect x="'+(6+i*10)+'" y="'+(94-h)+'" width="8" height="'+h+'" rx="2" fill="hsl('+i*40+',100%,50%)" opacity=".6"/>').join('')+
 '<g fill="#fff" stroke="#000" stroke-width="2.500"><path d="M36 26L72 17V64H65V34L43 39.500V72H36Z"/><ellipse cx="33" cy="73" rx="11" ry="8.500" transform="rotate(-18 33 73)"/><ellipse cx="62" cy="65" rx="11" ry="8.500" transform="rotate(-18 62 65)"/></g></svg>');
// Two apps in one: Animations (0), and Music (1), whose animations follow the
// sound the command board hears. A cube without one has no Music.
const An=(()=>{
 let mu=0,cards=null;const lists=[null,null],url=['/cards.json','/music.json'];
 // Each animation's own small drawing (AnimationArt.h, MusicArt.h).
 const art=n=>{const a=mu?musicArt:animationArt;return'<svg viewBox="0 0 100 60">'+(a[n]?a[n]():'')+'</svg>'};
 let w=null,s=null,open=false,seen=0,used=0,told=0,last=0,drag=0,varKey='',spy=0;
 // An animation tapped before the link is up goes out as soon as it is.
 let late='',lateAt=0;
 const say=m=>{used=now();if(w&&w.readyState==1)w.send(m);else if(/^(music|go):/.test(m)){late=m;lateAt=now()}};
 function link(){if(!open||w)return;const x=w=new WebSocket('ws://'+location.host+'/show');seen=now();x.onopen=()=>{if(late&&now()-lateAt<5000)x.send(late);late='';check()};
  x.onmessage=e=>{if(x!=w)return;seen=now();s=JSON.parse(e.data);draw()};
  x.onclose=()=>{if(x==w){w=null;setTimeout(link,500)}}}
 function load(){url.forEach((u,k)=>{if(!lists[k])get(k).then(c=>{lists[k]=c;if(open&&k==mu){cards=c;list();draw()}}).catch(()=>setTimeout(load,1500))})}
 const get=k=>fetch(url[k],{cache:'no-store'}).then(r=>r.json());
 // Both cubes have the same Wi-Fi name and address, but not the same list (the
 // BurnCube has no Julia). A page left open from the other one would show the
 // wrong animation from there on, so each new link checks the list.
 function check(){const k=mu;if(lists[k])get(k).then(c=>{if(''+c!=''+lists[k])location.reload()}).catch(()=>{})}
 function list(){
  const box=$('alist'),gr=$('agr');box.textContent=gr.textContent='';let g='',grid;
  cards.forEach(([group,name],i)=>{
   if(group!=g){g=group;const h=document.createElement('h2'),b=document.createElement('button');h.textContent=b.textContent=g;h.dataset.g=g;box.append(h);
    b.onclick=()=>{box.scrollTop=h.offsetTop;mark()};gr.append(b);grid=document.createElement('div');grid.className='g';box.append(grid)}
   const b=document.createElement('button');b.innerHTML=art(name);b.append(name);b.dataset.n=i+1;b.onclick=()=>{buzz();say((mu?'music:':'go:')+(i+1));last=i+1;spy=now();card(true)};grid.append(b)});
  mark()}
 // The group at the top of the list lights up on the left.
 function mark(){const box=$('alist'),h=[...box.querySelectorAll('h2')],at=box.scrollTop+box.clientHeight/4;let g=h[0];for(const x of h)if(x.offsetTop<=at)g=x;
  if(g)[...$('agr').children].forEach(b=>b.classList.toggle('on',b.textContent==g.dataset.g))}
 $('alist').addEventListener('scroll',()=>{used=now();mark()},{passive:true});
 function card(on){$('acard').hidden=!on;$('aidx').hidden=on;$('aall').hidden=!on;$('amenu').hidden=on;if(on)$('acard').scrollTop=0;else mark();varKey='';draw()}
 function draw(){
  if(!open)return;
  const quiet=!w||now()-seen>1500,on=s&&(mu?s.music:s.ambient&&s.step),n=spy&&now()-spy<1200?last:on||0;if(!quiet&&now()-spy>1200)last=n;
  const c=cards&&cards[n-1],name=c?c[1]:s?s.name:'';
  $('anow').innerHTML='';if(quiet||!s)$('anow').textContent='Connecting…';else if(n){$('anow').append(s.mode?'Now playing: ':'Random play: ');const b=document.createElement('b');b.textContent=name;$('anow').append(b)}
  $('alist').querySelectorAll('.g button').forEach(b=>b.classList.toggle('on',b.dataset.n==n));
  hear(quiet);if($('acard').hidden||!s)return;
  if($('aname').textContent!=name){$('aname').textContent=name;$('atext').textContent=c?c[2]:'';$('apic').innerHTML=c?art(c[1]):''}
  const auto=!s.holdReq;$('aauto').textContent='Auto-play '+(auto?'On':'Off');$('aauto').className=auto?'on':'';
  $('aleft').textContent=auto&&!s.dur?'Next one when the words have gone around.':auto?'Next one in '+Math.ceil(s.left/1000)+' s':'Stays on this one until you choose another.';
  const p=!mu&&s.sn>1,k=!mu&&s.cn>1;$('apaint').hidden=!p;$('acolor').hidden=!k;$('afix').hidden=mu||p||k;$('aremix').hidden=!!mu&&!s.remix;
  if(p)pos('apn',paint(s.shader,s.color),s.sp,s.sn);
  if(k){pos('acn',s.color.replace(/^Solid /,'').replace(/ \(ID \d+\)/g,''),s.cp,s.cn);if($('astrip').dataset.c!=s.strip){$('astrip').dataset.c=s.strip;$('astrip').innerHTML=(s.strip.match(/.{6}/g)||[]).map(h=>'<i style="background:#'+h+'"></i>').join('')}}
  if(!drag)$('aspd').value=s.spd;$('aspdv').textContent=$('aspd').value+'%';
  const key=JSON.stringify([s.serial,s.variants]);if(key!=varKey){varKey=key;versions()}}
 function pos(id,text,at,n){$(id).textContent=text;const x=document.createElement('small');x.textContent=at>=0?at+1+' of '+n:n+' to try';$(id).append(x)}
 // What the owner says is plugged in (CubinaWire::InputId).
 const INPUTS=['','Bluetooth','the Mac cable','the DFPlayer','the microphone'];
 // Heard: 0 no command board, 1 starting to listen, 2 quiet, 3 music.
 function hear(quiet){
  const h=s?s.heard:3,note=!mu||quiet||!s?'':h==0?'The sound board does not answer, so these cannot hear the music. Check its power and cable.':h==2&&s.music?'It is quiet. Play some music'+(INPUTS[s.inp]?' ('+(s.inp==4?'':'through ')+INPUTS[s.inp]+(s.inp==4?' is listening':'')+')':'')+' and the cube will follow.':'';
  $('anone').hidden=!note;$('anone').textContent=note;if(!mu||!s)return;
  const box=$('aheard'),text=h==3?s.bpm+'':'',key=text+'|'+h+'|'+s.inp;if(box.dataset.t==key)return;box.dataset.t=key;box.textContent='';
  if(text){const b=document.createElement('b');b.textContent=text;box.append(b,'beats a minute')}else box.textContent=['Nothing: no sound board','Listening…','Silence'][h];
  if(h&&INPUTS[s.inp]){const i=document.createElement('small');i.textContent='from '+INPUTS[s.inp];box.append(i)}}
 // The card's own choices: direction, version, motion... Box's textures are
 // the Paintbrush arrows.
 function versions(){const box=$('avars'),serial=s.serial;box.textContent='';
  for(const v of s.variants){if(!v.tap||v.label=='Textures')continue;
   const d=document.createElement('div'),t=document.createElement('span'),r=document.createElement('div');d.className='opt';t.textContent=v.label;r.className='vs';d.append(t,r);
   v.options.split('|').forEach((o,i)=>{const b=document.createElement('button');o=o.replace(/ \d+%$/,'');b.textContent=v.label=='Paintbrush'?paint(o,'any'):o;b.className=i==v.sel?'on':'';b.onclick=()=>{buzz();say('pick:'+v.line+':'+i+':'+serial)};r.append(b)});box.append(d)}}
 $('aprev').onclick=()=>say('prev');$('anext').onclick=()=>say('next');$('aremix').onclick=()=>say('remix');
 $('arnd').onclick=()=>{buzz();say(mu?'musicrandom':'random');card(true)};
 $('aauto').onclick=()=>say('hold:'+(s&&s.holdReq?0:1));
 $('aall').onclick=()=>{used=now();card(false);const b=$('alist').querySelector('.g .on');if(b&&(b.offsetTop<$('alist').scrollTop||b.offsetTop>$('alist').scrollTop+$('alist').clientHeight-60))b.scrollIntoView({block:'center'})};
 $('amenu').onclick=()=>close();
 [['ap',0],['ac',1]].forEach(([id,c])=>[0,1].forEach(on=>$(id+on).onclick=()=>{if(s)say('look:'+c+':'+on+':'+s.step)}));
 let sent=0;$('aspd').oninput=()=>{drag=1;const t=now();if(t-sent>120){sent=t;say('spd:'+$('aspd').value)}$('aspdv').textContent=$('aspd').value+'%'};
 $('aspd').onchange=()=>{say('spd:'+$('aspd').value);setTimeout(()=>drag=0,600)};
 $('anim').addEventListener('pointerdown',()=>used=now(),true);
 function close(){if(!open)return;open=false;const x=w;w=null;if(x)x.close();$('anim').hidden=true;$('pick').hidden=false;show()}
 setInterval(()=>{if(!open)return;
  if(now()-used>60000){close();return}
  // Looking through the list counts as using the cube.
  if(used>told&&now()-told>5000&&w&&w.readyState==1){told=now();w.send('use')}
  if(w&&!document.hidden&&now()-seen>3000){const x=w;w=null;x.onclose=x.onmessage=null;try{x.close()}catch(e){}link()}draw()},500);
 const ic=document.createElement('link');ic.rel='icon';ic.href=STAR;document.head.append(ic);
 return{count:k=>lists[k]?lists[k].length:0,load,
  start(k){late='';mu=k;cards=lists[k];spy=last=0;$('astar').src=k?NOTE:STAR;$('aall').textContent=k?'‹ All music animations':'‹ All animations';
   $('aspeed').hidden=!!k;$('ahear').hidden=!k;$('aname').textContent='';if(cards)list();
   if(st&&st.game)send('exit');open=true;used=now();s=null;$('pick').hidden=true;$('anim').hidden=false;card(false);load();link()}}
})();
An.load();
connect();
</script></body></html>)HTML";
#endif
