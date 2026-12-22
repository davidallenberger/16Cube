#pragma once
#include <Arduino.h>
// A small drawing for every animation, for the guest page (/art.js; owner,
// 2026-12-21). Drawn by the tablet from these few lines, so they cost the
// cube only flash. Keys are the names in CardText.h; card_index_test.py
// checks that each has one. The canvas is 100 x 60, black.
static const char ANIMATION_ART_JS[] PROGMEM = R"JS(const animationArt=(()=>{
const PI=Math.PI,S=Math.sin,K=Math.cos,n1=v=>v.toFixed(1),hsl=(h,l=58)=>h<0?'#fff':`hsl(${Math.round(h)},95%,${l}%)`;
const R=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join(''),pt=a=>a.map(n1).join(' ');
const rnd=i=>{const v=S(i*127.1+11.7)*43758.5;return v-Math.floor(v)};
const L=(d,h,w=2,o=1,l=58)=>`<path d="${d}" fill="none" stroke="${hsl(h,l)}" stroke-width="${w}" opacity="${n1(o)}"/>`;
const G=(d,h,l=58,o=1)=>`<path d="${d}" fill="${hsl(h,l)}" stroke="none" opacity="${n1(o)}"/>`;
const D=(x,y,r,h,l=58,o=1)=>`<circle cx="${n1(x)}" cy="${n1(y)}" r="${n1(r)}" fill="${hsl(h,l)}" stroke="none" opacity="${n1(o)}"/>`;
const E=(x,y,a,b,t,h,w=2)=>`<ellipse cx="${x}" cy="${y}" rx="${n1(a)}" ry="${n1(b)}" transform="rotate(${t} ${x} ${y})" fill="none" stroke="${hsl(h)}" stroke-width="${w}"/>`;
const poly=a=>'M'+a.map(pt).join('L')+'Z',Q=(x,y,w,h,c,l)=>G(`M${n1(x)} ${n1(y)}h${n1(w)}v${n1(h)}h${n1(-w)}z`,c,l);
// A curve in rainbow pieces: f(0..1) gives a point.
const V=(n,f,w=2,h0=0,span=360)=>R(n,i=>L('M'+pt(f(i/n))+'L'+pt(f((i+1)/n)),h0+span*i/n,w));
const ring=(x,y,a,b,t,w,h0=0)=>{t*=PI/180;return V(24,u=>{const p=a*K(u*2*PI),q=b*S(u*2*PI);return[x+p*K(t)-q*S(t),y+p*S(t)+q*K(t)]},w,h0)};
const star=(x,y,n,r,q,t=0)=>poly(Array.from({length:2*n},(_,i)=>{const a=t-PI/2+i*PI/n,s=i%2?q:r;return[x+s*K(a),y+s*S(a)]}));
// A solid box seen from a corner.
const B=(x,y,s,h,k=h,j=h)=>{const a=s*.87,b=s/2;return G(poly([[x,y-s],[x+a,y-b],[x,y],[x-a,y-b]]),h,70)+G(poly([[x-a,y-b],[x,y],[x,y+s],[x-a,y+b]]),k,52)+G(poly([[x+a,y-b],[x,y],[x,y+s],[x+a,y+b]]),j,38)};
const ball=(x,y,r,h)=>D(x,y,r,h,42)+D(x-r*.12,y-r*.12,r*.78,h,54)+D(x-r*.3,y-r*.32,r*.35,h,76);
// A curved surface as a net of lines, z=f(u,v), u and v from -1 to 1.
const net=(f,h0,span)=>{const p=(u,v)=>pt([50+30*(u-v)*.95,31+13*(u+v)-14*f(u,v)]);let s='';for(let i=0;i<9;i++){const a=i/4-1,g=k=>'M'+Array.from({length:17},(_,j)=>k(j/8-1)).join('L');s+=L(g(t=>p(a,t)),h0+span*i/8,1.3)+L(g(t=>p(t,a)),h0+span*i/8,1.3)}return s};
const burst=(x,y,n,r,h,k=3)=>R(n,i=>R(k,j=>{const a=i*2*PI/n,q=r*(j+1)/k;return D(x+q*K(a),y+q*S(a),.8+j*.35,h+j*18,62,.4+.6*j/(k-1||1))}));
const liss=t=>[50+38*S(6*PI*t+.6),30+23*S(4*PI*t)],serp=t=>[10+80*t,30+20*S(t*5*PI)];
const dna=(a,w,rung,gap)=>{const x=t=>10+80*t,y=(t,p)=>30+a*S(t*3.4*PI+p);return R(rung,i=>i%7==gap?'':L(`M${n1(x(i/(rung-1)))} ${n1(y(i/(rung-1),0))}V${n1(y(i/(rung-1),PI))}`,i*25,1.2,.6))+V(30,t=>[x(t),y(t,0)],w,0)+V(30,t=>[x(t),y(t,PI)],w,180)};
const word=(t,h,b,z=26)=>R(5,i=>Q(0,i*12,100,12,b+i*9,18+i*2))+`<text x="50" y="${30+z*.36}" text-anchor="middle" font-family="Arial,sans-serif" font-weight="900" font-size="${z}" fill="${hsl(h,h<0?100:56)}" stroke="none">${t}</text>`;
const rose=(w,l)=>R(60,i=>{const f=k=>{const a=k*2*PI/60,r=27*Math.abs(S(2.5*a));return[50+r*1.25*K(a),30+r*S(a)]};return L('M'+pt(f(i))+'L'+pt(f(i+1)),i*6,w,1,l)});
const hole=dots=>[8,13,18,23,27].map((r,k)=>dots?R(5+2*k,i=>{const a=i*2*PI/(5+2*k)+k;return D(50+r*1.5*K(a),30+r*S(a),1.3,k*70+i*12)}):R(3,i=>{const f=t=>{const a=k+i*2*PI/3+t*1.3;return[50+r*1.5*K(a),30+r*S(a)]};return R(6,j=>L('M'+pt(f(j/6))+'L'+pt(f((j+1)/6)),k*70+i*25,2.2,.2+j*.16))})).join('')+D(50,30,3,-1);
const rings=w=>ring(38,30,19,8,-35,w,0)+ring(60,27,20,9,40,w,120)+ring(51,36,21,7,5,w,240);
const wall=(a,h,o)=>G(poly([[50,8],[50+36*K(a),8+12*S(a)],[50+36*K(a),46+12*S(a)],[50,50]]),h,55,o);
const sheet=(x,h,o=.8)=>G(poly([[x,14],[x+13,6],[x+13,46],[x,54]]),h,55,o);
const flame=(x,y,w,h,c,l)=>G(`M${x-w} ${y}C${x-w*1.3} ${y-h*.45} ${x-w*.2} ${y-h*.5} ${x} ${y-h}C${x+w*.3} ${y-h*.6} ${x+w*1.3} ${y-h*.4} ${x+w} ${y}Z`,c,l);
return{
'Box':()=>R(9,i=>{const y=i*2.9,a=22.6;return G(poly([[50-a,17+y],[50,30+y],[50,33+y],[50-a,20+y]]),i*40,55)+G(poly([[50+a,17+y],[50,30+y],[50,33+y],[50+a,20+y]]),i*40+20,42)})+R(6,i=>G(poly([[50-22.6+i*3.77,17-i*2.17],[50+i*3.77,30-i*2.17],[50+(i+1)*3.77,30-(i+1)*2.17],[50-22.6+(i+1)*3.77,17-(i+1)*2.17]]),i*50+30,66)),
'Sphere':()=>R(9,i=>D(50-i*.9,30-i*1.1,26-i*2.8,200+i*24,38+i*4)),
'Tetrahedron':()=>G('M50 4L22 48L56 56Z',330,58)+G('M50 4L56 56L80 40Z',275,42),
'Octahedron':()=>G('M50 3L26 28L54 34Z',10,58)+G('M50 3L54 34L76 27Z',10,42)+G('M50 57L26 28L54 34Z',130,50)+G('M50 57L54 34L76 27Z',130,34),
'Merkaba':()=>R(12,i=>{const p=k=>{const r=k%2?15.6:27,a=k*PI/6-PI/2;return[50+r*K(a),30+r*S(a)]};return G(poly([[50,30],p(i),p(i+1)]),i*30,i%2?58:46)}),
'Cylinder':()=>G('M32 14V46A18 7 0 0 0 68 46V14Z',205,50)+R(4,i=>G(`M${32+i*9} 14V${46+[3,6.5,6.5,3][i]}h4.500V14Z`,205,58))+`<ellipse cx="50" cy="14" rx="18" ry="7" fill="${hsl(35)}" stroke="none"/>`,
'Hemispheres':()=>G('M26 26A24 22 0 0 1 74 26Z',290,56)+G('M26 35A24 22 0 0 0 74 35Z',50,54),
'Opposing Cones':()=>G('M28 9L50 30L72 9Z',45,54)+G('M28 51L50 30L72 51Z',190,48)+`<ellipse cx="50" cy="9" rx="22" ry="5" fill="${hsl(45,70)}" stroke="none"/>`+G('M28 51A22 5 0 0 0 72 51Z',190,48),
'Shape Morph':()=>G('M18 16L4 44H32Z',0,56)+G('M41 22Q50 6 59 22Q74 44 50 45Q26 44 41 22Z',55,54)+B(83,30,15,140,170,200)+D(36,31,1,-1)+D(65,31,1,-1),
'Hinge Dance':()=>wall(PI*.95,280,.3)+wall(PI*.7,310,.45)+wall(PI*.4,340,.65)+wall(.1,20,1)+L('M50 5V54',-1,2),
'Plane Splat':()=>L('M28 14L50 4L72 14V44L50 56L28 44Z',210,.8,.5)+G('M28 14L50 25V56L28 44Z',325,55)+R(4,i=>L(`M${8+i*2} ${20+i*9}h${13-i}`,325,2,.7))+G('M50 25L72 14L50 4L28 14Z',45,58,.85),
'Plane Bounce':()=>sheet(18,190)+sheet(43,320)+sheet(68,50)+L('M27 57H37M34 55l3 2-3 2M73 57H63M66 55l-3 2 3 2',-1,1.2),
'Smashing Planes':()=>sheet(14,15,1)+sheet(73,195,1)+R(22,i=>{const a=rnd(i)*2*PI,r=5+rnd(i+50)*17;return Q(50+r*K(a)*.95,30+r*S(a)*1.3,2.6,2.600,i%2?15:195,60)}),
'Plane Trails':()=>R(7,j=>R(9,i=>{const h=(30+j*37)%88;return h-i*5<2?'':D(h-i*5,7+j*7.7,2.1,j*51,60,1-i*.11)})),
'Tartan / Passing Planes':()=>R(6,i=>Q(8+i*15,2,8,56,i*60,46))+`<g opacity=".6">`+R(4,i=>Q(4,6+i*14,92,7,i*60+30,55))+'</g>',
'Saddle':()=>net((u,v)=>(u*u-v*v)*1.1,280,100),
'Sine Wave':()=>net((u,v)=>S((u+v)*3.4)*.75,150,130),
'Julia 3D':()=>{const a=['','','','','',''];for(let y=0;y<30;y++)for(let x=0;x<50;x++){let p=(x-25)/16.5,q=(y-15)/14,i=0;for(;i<30&&p*p+q*q<4;i++){const t=p*p-q*q-.78;q=2*p*q+.14;p=t}if(i>5)a[Math.min(5,(i-6)>>2)]+=`M${x*2} ${y*2}h2v2h-2z`}return a.map((d,i)=>d&&G(d,250+i*45,36+i*6)).join('')},
'Fractal Cavern':()=>{let s='';const f=(x,y,w,h,k)=>{if(!k)return;s+=Q(x+w/3,y+h/3,w/3,h/3,k*75+190,k*12+22);for(let i=0;i<9;i++)if(i!=4)f(x+(i%3)*w/3,y+(i/3|0)*h/3,w/3,h/3,k-1)};f(8,1,84,58,3);return s},
'Wobbling Dish':()=>ring(50,21,33,9,-14,3.4)+ring(50,39,33,9,14,3.4,180),
'Aurora':()=>R(2,k=>R(46,i=>{const y=26+k*12+6*S(i*.23+k*2);return L(`M${4+i*2} ${n1(y)}V${n1(y-13-7*S(i*.5+k))}`,130+k*50+i*2.6,2.1,.75)+L(`M${4+i*2} ${n1(y)}v6`,290+i,2.1,.4)})),
'Vertical Streamer':()=>R(4,k=>V(14,t=>[20+k*20+7*S(t*7+k*2),56-t*52],3.4,k*90,70)),
'What The Helix':()=>V(48,t=>[50+24*S(t*7*PI),56-t*52],5.5),
'DNA Spiral':()=>dna(19,3,22,3),
'DNA Spiral Smooth':()=>dna(25,4.6,22,9),
'Fibonacci Scaffold':()=>['M4 4h55v52h-55z','M59 4h34v32h-34z','M72 36h21v20h-21z','M59 44h13v12h-13z'].map((d,i)=>L(d,i*70+200,1.2,.8)).join('')+V(30,t=>{const a=t*3.6*PI,r=48*Math.exp(-.306*a);return[66.500-r*K(a)*1.1,42-r*S(a)*.95]},2.6,30,300),
'Chunchun Lissajous':()=>R(34,i=>D(...liss(i/34),1.4,i*10.6)),
'Chunchun Lissajous Smooth':()=>V(70,liss,1.8),
'Chunchun Lissajous Thick':()=>R(26,i=>D(...liss(i/26),3.4,i*13.8)),
'Chunchun Serpentine':()=>R(30,i=>D(...serp(i/29),1+i*.07,i*12)),
'Ghost Rider':()=>R(46,i=>{const t=i/46,a=t*19,r=2+t*13;return D(80-t*70,30+r*S(a),.8+1.3*(1-t),30+t*250,60,1-t*.6)})+D(83,30,5,-1),
'Hula':()=>ring(50,32,36,14,-12,6.5),
'Floating Rings':()=>rings(2.6),
'Floating Rings Thick':()=>rings(5.2),
'Pipes':()=>R(9,i=>{const h=14+rnd(i)*36,y=rnd(i+9)*(56-h)+2;return L(`M${10+i*10} ${n1(y+3)}v${n1(h-6)}`,i*40,5.5)}),
'Recursive Cube':()=>R(7,i=>L(`M${8+i*6} ${3+i*3.9}H${92-i*6}V${n1(57-i*3.9)}H${8+i*6}Z`,i*51,1.8)),
'Wild Mouse':()=>[['M6 12H30V34H52V8H70',0,70,8],['M10 52H40V44H62V26H88',130,88,26],['M92 52H74V38H84V14H92',210,92,14],['M4 30H18V44',50,18,44]].map(([d,h,x,y])=>L(d,h,2.6)+D(x,y,3.2,-1)).join(''),
'Comets':()=>[[78,14,0],[60,38,120],[88,46,230]].map(([x,y,h])=>R(14,i=>D(x-i*3.6,y+i*1.300,4.4-i*.29,h+i*16,60,1-i*.065))+D(x,y,2.4,-1)).join(''),
'Drift Rose':()=>rose(1.6,50),
'Drift Rose Brighter':()=>rose(3.4,64),
'Vector Arms':()=>R(6,i=>{const a=i*PI/3+.3;return L(`M50 30L${n1(50+40*K(a))} ${n1(30+26*S(a))}`,i*60,3.4)+L(`M50 30L${n1(50+40*K(a-.22))} ${n1(30+26*S(a-.22))}`,i*60,3,.35)}),
'Plasma Arms':()=>R(7,k=>V(9,t=>{const a=k*2*PI/7+.5*S(t*6+k);return[50+44*t*K(a),30+28*t*S(a)]},3,k*51,120))+D(50,30,4,-1),
'Galaxy':()=>R(110,i=>{const k=i%2,t=(i>>1)/55,a=k*PI+t*6.5+rnd(i)*.45,r=3+27*t,x=r*1.45*K(a),y=r*.62*S(a);return D(50+x*.96+y*.3,30-x*.2+y,.7+rnd(i+200)*.9,t*300,62)})+D(50,30,4,-1),
'Black Hole':()=>hole(1),
'Black Hole Smooth':()=>hole(0),
'Attractor':()=>R(9,k=>R(9,i=>{const t=i/9,a=k*2*PI/9+t*2.2,r=30*(1-t)+4;return D(50+r*1.35*K(a),30+r*S(a),.7+t*1.3,k*40+t*60,60,.3+.7*t)}))+D(50,30,2.6,-1),
'Cyclone':()=>R(3,k=>V(26,t=>[50+26*S(t*3.3*PI+k*2.09),5+t*50],3.6,k*120,90)),
'Tornado':()=>V(80,t=>[50+(4+30*t)*K(t*15*PI)+5*S(t*5),56-t*49+(1+4*t)*S(t*15*PI)],2.2),
'Atomic Orbits':()=>R(4,i=>E(50,30,34,10,i*45,i*90,2))+ball(50,30,6,45)+R(4,i=>{const a=i*PI/4;return D(50+34*K(a),30+Math.min(34*S(a),27),2.3,-1)}),
'Coprime Weave':()=>[2.5,3.5,5.5].map((f,k)=>V(30,t=>[5+90*t,30+19*S(t*f*2+k*2)],6.5,k*120,60)).join(''),
'Prime Symmetry':()=>[[7,28,200],[5,21,310],[3,14,50]].map(([n,r,h])=>L(star(50,30,n,r,r*.42),h,2.3)).join(''),
'Pinwheel Arms':()=>R(8,i=>{const a=i*PI/4,p=(r,b)=>pt([50+r*1.15*K(a+b),30+r*S(a+b)]);return G(`M50 30Q${p(18,-.2)} ${p(28,.45)}Q${p(18,.55)} 50 30Z`,i*45,56)}),
'Atom Smasher':()=>R(8,i=>D(6+i*4,30,1+i*.3,200,60,.2+i*.1)+D(94-i*4,30,1+i*.3,20,60,.2+i*.1))+burst(50,30,12,24,50,4)+D(50,30,5,-1),
'Fireworks':()=>burst(28,20,12,16,330)+burst(70,17,10,13,180)+burst(58,42,12,15,50)+L('M28 58V38M58 59V58',30,1.4,.6),
'Meteor Impact':()=>R(12,i=>D(34+i*3.2,40-i*3.3,4.6-i*.33,45-i*4,60,1-i*.07))+R(11,i=>{const a=PI+i*PI/10;return D(33+(12+rnd(i)*12)*K(a),51+(9+rnd(i+5)*13)*S(a),1.3,i%2?30:200,60)})+E(33,53,24,4,0,200,1.6),
'Vapor Burst / Reform':()=>R(80,i=>{const a=rnd(i)*2*PI,q=rnd(i+90),r=q<.55?q*22:12+(q-.55)*48;return D(38+r*K(a)*(K(a)>0?1.5:.95),30+r*S(a)*.8,q<.55?2.3:1.1,i*4.5,60,q<.55?1:.7)}),
'Flying Box':()=>B(64,29,19,325,265,205)+R(4,i=>L(`M${8+i*3} ${16+i*10}h${28-i*3}`,190+i*40,2,.7)),
'Voronoi':()=>{const p=Array.from({length:14},(_,i)=>[rnd(i+3)*100,rnd(i+40)*60]),a=p.map(()=>'');for(let y=0;y<30;y++)for(let x=0;x<50;x++){const d=p.map(q=>Math.hypot(q[0]-x*2-1,q[1]-y*2-1)),s=[...d].sort((m,n)=>m-n);if(s[1]-s[0]>1.8)a[d.indexOf(s[0])]+=`M${x*2} ${y*2}h2v2h-2z`}return a.map((d,i)=>G(d,i*77,50)).join('')},
'Kaleidoscope':()=>[29,24,19,14,9].map((r,i)=>G(i%2?star(50,30,6,r,r*.58):star(50,30,3,r,r,0),i*67,52)).join('')+D(50,30,2.5,-1),
'XOR Lattice':()=>R(8,y=>R(14,x=>Q(2+x*7,2+y*7,6.2,6.2,(x^y)*24,(x^y)&1?58:42))),
'Moving Boxes':()=>B(24,22,12,10,30,350)+B(75,20,10,130,150,110)+B(52,40,15,220,250,200),
'Rolling Ball':()=>L('M8 53H92',220,1.6)+R(3,i=>D(26+i*11,36,16,190+i*30,50,.13))+ball(62,36,16,320)+L('M50 26Q62 38 74 47M48 38Q56 46 62 51',50,2.6),
'Bouncing Balls':()=>R(9,i=>ball(10+i*10,30-18*S(i*1.3),4.3,i*40))+R(9,i=>L(`M${7+i*10} 56h6`,i*40,1.4,.6)),
'Box of Balls':()=>L('M20 6V55H80V6',210,1.6)+R(40,i=>{const r=i/10|0;return ball(25.500+(i%10)*5.4+(r%2)*1.6,51-r*5.6-(r>2?rnd(i)*13:0),2.7,rnd(i+7)*360)}),
'Bouncing Ball':()=>ball(24,38,14,210)+ball(58,20,12,350)+ball(80,43,11,95),
'Lava Lamp':()=>G('M34 58C30 46 42 46 42 38C42 30 28 32 32 22C36 12 54 14 54 24C54 33 48 34 52 42C55 50 66 48 66 58Z',335,55)+ball(66,18,8,25)+ball(70,36,5,45)+D(46,8,3.5,335),
'Color Twinkles':()=>R(24,i=>G(star(5+rnd(i)*90,5+rnd(i+30)*50,4,2+rnd(i+60)*5,.8),i*47,64)),
'Rain':()=>R(26,i=>{const x=4+i*3.7,y=rnd(i)*46;return L(`M${n1(x)} ${n1(y)}v${n1(5+rnd(i+9)*6)}`,rnd(i+70)*360,2)}),
'Random Fall':()=>R(9,i=>{const y=12+rnd(i+4)*36,up=i%4==2;return R(5,j=>{const q=up?y+j*3.6:y-j*3.600;return q<2||q>58?'':D(10+i*10,q,2.1,i*40,60,1-j*.21)})}),
'BPM Checkerboard':()=>R(6,y=>R(10,x=>(x+y)%2?'':Q(5+x*9,3+y*9,9,9,x*18+y*30,62-Math.hypot(x-4.5,y-2.5)*7))),
'The Matrix':()=>R(12,i=>{const y=16+rnd(i+2)*40;return R(8,j=>y-j*5<1?'':Q(4+i*8,y-j*5,3.6,3.6,j?125:-1,58-j*6))}),
'Fire':()=>flame(50,58,24,54,8,48)+flame(34,58,12,34,14,50)+flame(66,58,12,38,14,50)+flame(50,58,15,38,32,52)+flame(50,58,8,22,52,62)+D(32,14,1.200,30)+D(68,10,1.2,30)+D(60,5,1,45),
'Waterfall':()=>R(19,i=>L(`M${23+i*3} 5V${n1(46+rnd(i)*5)}`,195+rnd(i+8)*30,2.6,1,42+rnd(i+20)*32))+R(24,i=>D(15+rnd(i)*70,49+rnd(i+31)*8,1.7+rnd(i+3)*1.4,195,84,.85))+L('M18 5H82',210,3),
'Volcano':()=>R(5,k=>R(8,i=>{const t=(i+1)/8,x=(k-2)*15;return D(50+x*t,36-66*t*(1.05-t)*1.5+t*8,1.9,10+i*6,58)}))+G('M42 36H58L80 59H20Z',18,24)+G('M42 36H58L53 47L50 41L46 50Z',22,55),
'Eye of Sauron':()=>flame(50,40,40,38,5,42)+G('M8 32Q50 -6 92 32Q50 68 8 32Z',18,50)+G('M20 32Q50 6 80 32Q50 58 20 32Z',42,56)+'<path d="M50 9Q58 32 50 54Q42 32 50 9Z" fill="#000"/>',
'Tetris':()=>[[3,0,300],[4,0,300],[5,0,300],[4,1,300],[0,5,0],[1,5,0],[1,4,0],[2,4,0],[3,5,50],[4,5,50],[3,4,50],[4,4,50],[5,5,210],[6,5,210],[7,5,210],[7,4,210],[2,5,180],[0,4,120],[0,3,120],[0,2,120]].map(([x,y,h])=>Q(18+x*8,5+y*8.8,7.3,8,h,54)).join(''),
'Rubiks Cube':()=>{const c=[0,55,120,215,28,-1],f=(o,a,b,k)=>R(9,i=>{const u=i%3,v=i/3|0,q=(s,t)=>[o[0]+a[0]*s+b[0]*t,o[1]+a[1]*s+b[1]*t];return G(poly([q(u+.07,v+.07),q(u+.93,v+.07),q(u+.93,v+.93),q(u+.07,v+.93)]),c[Math.floor(rnd(i+k)*6)],52)});return f([50,3],[7.8,4.5],[-7.8,4.500],1)+f([26.6,16.5],[7.8,4.5],[0,9],20)+f([50,30],[7.8,-4.5],[0,9],44)},
'F Yeah':()=>word('F YEAH',55,0,23),
'Just Say Yes':()=>word('YES!',-1,115),
'Cubina':()=>word('CUBINA',45,200,23),
'Kinky Pizza':()=>G('M50 57L24 12Q50 0 76 12Z',42,58)+L('M24 12Q50 0 76 12',25,6,1,40)+[[42,20],[58,18],[50,32],[51,45]].map(([x,y])=>D(x,y,4,2,46)).join(''),
'Icons':()=>G('M20 44C2 30 8 16 16 18Q20 19 20 24Q20 19 24 18C32 16 38 30 20 44Z',350,55)+D(50,31,13,50)+'<path d="M44 27v2M56 27v2M43 35Q50 42 57 35" stroke="#000" stroke-width="2.4" fill="none"/>'+G(star(81,31,5,14,6),190,58),
'FYB':()=>word('FYB',55,0,34)};
})();
)JS";
