#pragma once
#include <Arduino.h>
// A small drawing for every animation, for the guest page (/art.js). Drawn by
// the tablet from these few lines, so they cost the cube only flash. Keys are
// the names in CardText.h; card_index_test.py checks that each has one. The
// canvas is 100 x 60, black.
static const char ANIMATION_ART_JS[] PROGMEM = R"JS(let artTools;const animationArt=(()=>{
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
// A ball with curved stripes, as if twisting.
const swirl=(x,y,r,t=0)=>R(6,i=>{const p=(q,a)=>pt([x+q*K(a),y+q*S(a)]),a=t+i*PI/3,b=a+PI/3;return G(`M${x} ${y}Q${p(r*.62,a-.75)} ${p(r,a)}A${r} ${r} 0 0 1 ${p(r,b)}Q${p(r*.62,b-.75)} ${x} ${y}Z`,i*60,i%2?46:60)})+D(x-r*.3,y-r*.4,r*.2,0,95,.6);
// A curved surface as a net of lines, z=f(u,v), u and v from -1 to 1.
const net=(f,h0,span)=>{const p=(u,v)=>pt([50+30*(u-v)*.95,31+13*(u+v)-14*f(u,v)]);let s='';for(let i=0;i<9;i++){const a=i/4-1,g=k=>'M'+Array.from({length:17},(_,j)=>k(j/8-1)).join('L');s+=L(g(t=>p(a,t)),h0+span*i/8,1.3)+L(g(t=>p(t,a)),h0+span*i/8,1.3)}return s};
const burst=(x,y,n,r,h,k=3)=>R(n,i=>R(k,j=>{const a=i*2*PI/n,q=r*(j+1)/k;return D(x+q*K(a),y+q*S(a),.8+j*.35,h+j*18,62,.4+.6*j/(k-1||1))}));
const liss=t=>[50+38*S(6*PI*t+.6),30+23*S(4*PI*t)],serp=t=>[10+80*t,30+20*S(t*5*PI)];
const word=(t,h,b,z=26)=>R(5,i=>Q(0,i*12,100,12,b+i*9,18+i*2))+`<text x="50" y="${30+z*.36}" text-anchor="middle" font-family="Arial,sans-serif" font-weight="900" font-size="${z}" fill="${hsl(h,h<0?100:56)}" stroke="none">${t}</text>`;
const rose=(w,l)=>R(60,i=>{const f=k=>{const a=k*2*PI/60,r=27*Math.abs(S(2.5*a));return[50+r*1.25*K(a),30+r*S(a)]};return L('M'+pt(f(i))+'L'+pt(f(i+1)),i*6,w,1,l)});
const hole=()=>[8,13,18,23,27].map((r,k)=>R(3,i=>{const f=t=>{const a=k+i*2*PI/3+t*1.3;return[50+r*1.5*K(a),30+r*S(a)]};return R(6,j=>L('M'+pt(f(j/6))+'L'+pt(f((j+1)/6)),k*70+i*25,2.2,.2+j*.16))})).join('')+D(50,30,3,-1);
const rings=w=>ring(38,30,19,8,-35,w,0)+ring(60,27,20,9,40,w,120)+ring(51,36,21,7,5,w,240);
const wall=(a,h,o)=>G(poly([[50,8],[50+36*K(a),8+12*S(a)],[50+36*K(a),46+12*S(a)],[50,50]]),h,55,o);
const sheet=(x,h,o=.8)=>G(poly([[x,14],[x+13,6],[x+13,46],[x,54]]),h,55,o);
const flame=(x,y,w,h,c,l)=>G(`M${x-w} ${y}C${x-w*1.3} ${y-h*.45} ${x-w*.2} ${y-h*.5} ${x} ${y-h}C${x+w*.3} ${y-h*.6} ${x+w*1.3} ${y-h*.4} ${x+w} ${y}Z`,c,l);
// A solid surface, far pieces first: at(i,j) gives x, y and height; tint
// gives hue and lightness, or a color, from the height.
const quads=(n,m,at,tint,kx,ky,kz,t,w=.5)=>{const c=[],p=(i,j)=>{const[x,y,z]=at(i,j),X=x*K(t)-y*S(t),Y=x*S(t)+y*K(t);return[50+X*kx*1.35,30+Y*ky*1.35-z*kz,z,Y]};for(let i=0;i<n;i++)for(let j=0;j<m;j++)c.push([p(i,j),p(i+1,j),p(i+1,j+1),p(i,j+1),i]);const d=q=>q[0][3]+q[1][3]+q[2][3]+q[3][3];return c.sort((a,b)=>d(a)-d(b)).map(q=>{const v=tint((q[0][2]+q[1][2]+q[2][2]+q[3][2])/4,q[4]),f=v.big?v:hsl(...v),e=poly(q.slice(0,4).map(v=>[v[0],v[1]]));return`<path d="${e}" fill="${f}" stroke="${f}" stroke-width="${w}"/>`}).join('')};
const blades=(n,r,h)=>R(n,i=>{const a=i*2*PI/n-PI/2,p=(q,b)=>pt([50+q*1.12*K(a+b),30+q*S(a+b)]);return G(`M50 30Q${p(r*.64,-.2)} ${p(r,.45)}Q${p(r*.64,.55)} 50 30Z`,h(i),56)});
artTools={PI,S,K,n1,R,rnd,L,G,D,E,poly,Q,V,B,ball,star,quads,rose,flame};  // for MusicArt.h
return{
'Box':()=>R(9,i=>{const y=i*2.9,a=22.6;return G(poly([[50-a,17+y],[50,30+y],[50,33+y],[50-a,20+y]]),i*40,55)+G(poly([[50+a,17+y],[50,30+y],[50,33+y],[50+a,20+y]]),i*40+20,42)})+R(6,i=>G(poly([[50-22.6+i*3.77,17-i*2.17],[50+i*3.77,30-i*2.17],[50+(i+1)*3.77,30-(i+1)*2.17],[50-22.6+(i+1)*3.77,17-(i+1)*2.17]]),i*50+30,66)),
'Waving Cell Deep':()=>Q(0,0,100,60,235,50)+R(3,i=>{const e=(t,o)=>[t*100,8+i*20+o+6*S(t*7+i*1.3)],a=R(21,j=>(j?'L':'M')+pt(e(j/20,0))),b=R(21,j=>'L'+pt(e(1-j/20,10)));return G(a+b+'Z',49,54)}),
'Sphere':()=>R(9,i=>D(50-i*.9,30-i*1.1,26-i*2.8,200+i*24,38+i*4)),
'Tetrahedron':()=>G('M50 4L22 48L56 56Z',330,58)+G('M50 4L56 56L80 40Z',275,42),
'Octahedron':()=>G('M50 3L26 28L54 34Z',10,58)+G('M50 3L54 34L76 27Z',10,42)+G('M50 57L26 28L54 34Z',130,50)+G('M50 57L54 34L76 27Z',130,34),
'Merkaba':()=>R(12,i=>{const p=k=>{const r=k%2?15.6:27,a=k*PI/6-PI/2;return[50+r*K(a),30+r*S(a)]};return G(poly([[50,30],p(i),p(i+1)]),i*30,i%2?58:46)}),
'Cylinder':()=>G('M32 14V46A18 7 0 0 0 68 46V14Z',205,50)+R(4,i=>G(`M${32+i*9} 14V${46+[3,6.5,6.5,3][i]}h4.500V14Z`,205,58))+`<ellipse cx="50" cy="14" rx="18" ry="7" fill="${hsl(35)}" stroke="none"/>`,
'Cylinder Smooth':()=>'<g transform="translate(50 30) rotate(-32) scale(.9) translate(-50 -30)">'+G('M32 14V46A18 7 0 0 0 68 46V14Z',205,50)+R(4,i=>G(`M${32+i*9} 14V${46+[3,6.5,6.5,3][i]}h4.500V14Z`,205,58))+`<ellipse cx="50" cy="14" rx="18" ry="7" fill="${hsl(35)}" stroke="none"/>`+'</g>',
'Hemispheres':()=>G('M25 5A25 24.5 0 0 0 75 5Z',290,56)+G('M25 55A25 24.5 0 0 1 75 55Z',50,54),
'Hemispheres Smooth':()=>'<g transform="translate(50 30) rotate(-38) scale(.78) translate(-50 -30)">'+G('M25 5A25 24.5 0 0 0 75 5Z',290,56)+G('M25 55A25 24.5 0 0 1 75 55Z',50,54)+'</g>',
'Cones':()=>G('M28 9L50 30L72 9Z',45,54)+G('M28 51L50 30L72 51Z',190,48)+`<ellipse cx="50" cy="9" rx="22" ry="5" fill="${hsl(45,70)}" stroke="none"/>`+G('M28 51A22 5 0 0 0 72 51Z',190,48),
'Shape Morph':()=>G('M18 16L4 44H32Z',0,56)+G('M41 22Q50 6 59 22Q74 44 50 45Q26 44 41 22Z',55,54)+B(83,30,15,140,170,200)+D(36,31,1,-1)+D(65,31,1,-1),
'Hinge Dance':()=>wall(PI*.95,280,.3)+wall(PI*.7,310,.45)+wall(PI*.4,340,.65)+wall(.1,20,1)+L('M50 5V54',-1,2),
'Plane Splat':()=>G('M44 13L60 4V47L44 56Z',325,55)+R(34,i=>{const l=i%2,x=l?4+rnd(i)*34:64+rnd(i)*32,y=5+rnd(i+40)*50,h=rnd(i+80)*360,w=4+rnd(i+9)*4;return L(`M${n1(x)} ${n1(y)}h${n1(l?-w:w)}`,h,1.1,.45)+D(x,y,1.6,h,62)}),
'Plane Bounce':()=>(()=>{const p=(x,y,z)=>[50+(x-y)*21,31+(x+y)*8.5-z*22],h=(a,b,z,c,l,o=1)=>G(poly([p(a,-1,z),p(b,-1,z),p(b,1,z),p(a,1,z)]),c,l,o),v=(x,a,b,c,l,o=1)=>G(poly([p(x,-1,a),p(x,1,a),p(x,1,b),p(x,-1,b)]),c,l,o);return h(-1,1,-.85,190,50,.22)+h(-1,1,-.45,190,50,.35)+v(-.95,-1,1,320,50,.22)+v(-.5,-1,1,320,50,.35)+h(-1,0,0,190,46)+v(0,-1,0,320,46)+h(0,1,0,190,56)+v(0,0,1,320,58)})(),
'Smashing Planes':()=>sheet(14,15,1)+sheet(73,195,1)+R(22,i=>{const a=rnd(i)*2*PI,r=5+rnd(i+50)*17;return Q(50+r*K(a)*.95,30+r*S(a)*1.3,2.6,2.600,i%2?15:195,60)}),
'Plane Trails':()=>R(7,j=>R(9,i=>{const h=(30+j*37)%88;return h-i*5<2?'':D(h-i*5,7+j*7.7,2.1,j*51,60,1-i*.11)})),
'Tartan / Passing Planes':()=>R(6,i=>Q(8+i*15,2,8,56,i*60,46))+`<g opacity=".6">`+R(4,i=>Q(4,6+i*14,92,7,i*60+30,55))+'</g>',
'Saddle':()=>quads(6,26,(i,j)=>{const r=i/6,a=j*2*PI/26;return[r*K(a)*1.15,r*S(a)*.85,.62*r*r*K(2*a)]},(z,i)=>[28+z*34,44+z*22+i*1.2],24,10,20,.5),
'Sine Wave':()=>quads(64,64,(i,j)=>{const x=i/32-1,y=j/32-1;return[x,y,K(Math.hypot(x,y)*4)]},z=>{const c=o=>n1(150+105*K((z-o)*2.1));return`rgb(${c(1)},${c(.05)},${c(-1)})`},23.5,9,16.5,.37,.2),
'Julia 3D':()=>{const a=['','','','','',''];for(let y=0;y<30;y++)for(let x=0;x<50;x++){let p=(x-25)/16.5,q=(y-15)/14,i=0;for(;i<30&&p*p+q*q<4;i++){const t=p*p-q*q-.78;q=2*p*q+.14;p=t}if(i>5)a[Math.min(5,(i-6)>>2)]+=`M${x*2} ${y*2}h2v2h-2z`}return a.map((d,i)=>d&&G(d,250+i*45,36+i*6)).join('')},
'Fractal Cavern':()=>(()=>{const a=['','','','','',''];for(let y=0;y<40;y++)for(let x=0;x<66;x++){const c=(x-46)/21,d=(y-19.5)/17.5;let p=0,q=0,i=0;for(;i<40&&p*p+q*q<4;i++){const t=p*p-q*q+c;q=2*p*q+d;p=t}if(i>1)a[i==40?5:Math.max(0,Math.min(4,(i-3)>>1))]+=`M${n1(x*1.5)} ${n1(y*1.5)}h1.6v1.6h-1.6z`}return a.map((d,i)=>d&&G(d,[225,265,310,20,50,185][i],[24,38,50,54,58,60][i])).join('')})(),
'Wobbling Dish':()=>ring(50,21,33,9,-14,3.4)+ring(50,39,33,9,14,3.4,180),
'Aurora':()=>R(2,k=>R(46,i=>{const y=26+k*12+6*S(i*.23+k*2);return L(`M${4+i*2} ${n1(y)}V${n1(y-13-7*S(i*.5+k))}`,130+k*50+i*2.6,2.1,.75)+L(`M${4+i*2} ${n1(y)}v6`,290+i,2.1,.4)})),
'Vertical Streamer':()=>R(4,k=>V(14,t=>[20+k*20+7*S(t*7+k*2),56-t*52],3.4,k*90,70)),
'What The Helix':()=>V(48,t=>[50+24*S(t*7*PI),56-t*52],5.5),
'DNA':()=>{const y=t=>56-52*t,x=(t,p)=>50+23*S(t*2.6*PI+p);return R(15,i=>{const t=(i+.5)/15;return i==6?'':L(`M${n1(x(t,0))} ${n1(y(t))}H${n1(x(t,PI))}`,i*25,1.6,.7)})+V(30,t=>[x(t,0),y(t)],4.6,0)+V(30,t=>[x(t,PI),y(t)],4.6,180)},
'Fibonacci':()=>R(4,k=>{let x=-1,y=-1,l=2;return R(5,i=>{const q=(a,b)=>{for(let j=0;j<k;j++)[a,b]=[-b,a];return pt([50+a*27,30+b*27])},p=q(x,y),d=i%4;d==0?x+=l:d==1?y+=l:d==2?x-=l:y-=l;l*=.618;return L('M'+p+'L'+q(x,y),k*90+i*36,2.6-i*.2).replace('/>',' stroke-linecap="square"/>')})}),
'Pretzel':()=>V(70,liss,1.8),
'Birds':()=>R(30,i=>D(...serp(i/29),1+i*.07,i*12)),
'Ghost Rider':()=>R(70,i=>{const t=i/70,a=t*8.2*PI,f=(1-S(a))/2;return D(50+(24-10*t)*K(a),55-t*45+4.5*S(a),.9+1.7*t*(1-f*.4),t*300,60-f*18,.35+.65*t)})+D(50+14*K(8.2*PI),10+4.5*S(8.2*PI),4.4,-1),
'Hula':()=>ring(50,32,36,14,-12,6.5),
'Floating Rings':()=>rings(5.2),
'Pipes':()=>R(9,i=>{const h=14+rnd(i)*36,y=rnd(i+9)*(56-h)+2;return L(`M${10+i*10} ${n1(y+3)}v${n1(h-6)}`,i*40,5.5)}),
'Waffles':()=>R(7,i=>L(`M${8+i*6} ${3+i*3.9}H${92-i*6}V${n1(57-i*3.9)}H${8+i*6}Z`,i*51,1.8)),
'Wild Mouse':()=>[['M6 12H30V34H52V8H70',0,70,8],['M10 52H40V44H62V26H88',130,88,26],['M92 52H74V38H84V14H92',210,92,14],['M4 30H18V44',50,18,44]].map(([d,h,x,y])=>L(d,h,2.6)+D(x,y,3.2,-1)).join(''),
'Comets':()=>[[78,14,0],[60,38,120],[88,46,230]].map(([x,y,h])=>R(14,i=>D(x-i*3.6,y+i*1.300,4.4-i*.29,h+i*16,60,1-i*.065))+D(x,y,2.4,-1)).join(''),
'Drift Rose':()=>rose(3.4,64),
'Vector Arms':()=>R(6,i=>{const a=i*PI/3+.3;return L(`M50 30L${n1(50+40*K(a))} ${n1(30+26*S(a))}`,i*60,3.4)+L(`M50 30L${n1(50+40*K(a-.22))} ${n1(30+26*S(a-.22))}`,i*60,3,.35)}),
'Plasma Arms':()=>R(7,k=>V(9,t=>{const a=k*2*PI/7+.5*S(t*6+k);return[50+44*t*K(a),30+28*t*S(a)]},3,k*51,120))+D(50,30,4,-1),
'Galaxy':()=>R(110,i=>{const k=i%2,t=(i>>1)/55,a=k*PI+t*6.5+rnd(i)*.45,r=3+27*t,x=r*1.45*K(a),y=r*.62*S(a);return D(50+x*.96+y*.3,30-x*.2+y,1.5+rnd(i+200)*.9,t*300,68)})+D(50,30,4,-1),
'Black Hole':()=>hole(),
'Attractor':()=>R(9,k=>R(9,i=>{const t=i/9,a=k*2*PI/9+t*2.2,r=30*(1-t)+4;return D(50+r*1.35*K(a),30+r*S(a),.7+t*1.3,k*40+t*60,60,.3+.7*t)}))+D(50,30,2.6,-1),
'Cyclone':()=>R(3,k=>V(26,t=>[50+26*S(t*3.3*PI+k*2.09),5+t*50],3.6,k*120,90)),
'Tornado':()=>V(80,t=>[50+(4+30*t)*K(t*15*PI)+5*S(t*5),56-t*49+(1+4*t)*S(t*15*PI)],2.2),
'Atomic Orbits':()=>R(4,i=>E(50,30,34,10,i*45,i*90,2))+ball(50,30,6,45)+R(4,i=>{const a=i*PI/4;return D(50+34*K(a),30+Math.min(34*S(a),27),2.3,-1)}),
'Ribbons':()=>[2.5,3.5,5.5].map((f,k)=>R(44,i=>{const y=t=>30+16*S(t*f*1.7+k*2.1),w=t=>7.5*K(t*f*1.9+k),q=t=>[4+92*t,y(t)-w(t)],r=t=>[4+92*t,y(t)+w(t)],a=i/44,b=(i+1)/44+.004;return G(poly([q(a),q(b),r(b),r(a)]),k*120+i*1.6,w((a+b)/2)>0?56:38)})).join(''),
'Pinwheel Arms':()=>[[7,29,205],[5,22,315],[3,15,50]].map(([n,r,h])=>blades(n,r,i=>h+i*7)).join('')+D(50,30,2,-1),
'Growing Pinwheel':()=>blades(8,28,i=>i*45),
'Atom Smasher':()=>R(8,i=>D(6+i*4,30,1+i*.3,200,60,.2+i*.1)+D(94-i*4,30,1+i*.3,20,60,.2+i*.1))+burst(50,30,12,24,50,4)+D(50,30,5,-1),
'Fireworks':()=>burst(28,20,12,16,330)+burst(70,17,10,13,180)+burst(58,42,12,15,50)+L('M28 58V38M58 59V58',30,1.4,.6),
'Meteor Impact':()=>R(12,i=>D(34+i*3.2,40-i*3.3,4.6-i*.33,45-i*4,60,1-i*.07))+R(11,i=>{const a=PI+i*PI/10;return D(33+(12+rnd(i)*12)*K(a),51+(9+rnd(i+5)*13)*S(a),1.3,i%2?30:200,60)})+E(33,53,24,4,0,200,1.6),
'Scatter-Gather':()=>R(80,i=>{const a=rnd(i)*2*PI,q=rnd(i+90),r=q<.55?q*22:12+(q-.55)*48;return D(38+r*K(a)*(K(a)>0?1.5:.95),30+r*S(a)*.8,q<.55?2.3:1.1,i*4.5,60,q<.55?1:.7)}),
'Flying Boxes':()=>B(64,29,19,325,265,205)+R(4,i=>L(`M${8+i*3} ${16+i*10}h${28-i*3}`,190+i*40,2,.7)),
'Voronoi':()=>{const p=Array.from({length:14},(_,i)=>[rnd(i+3)*100,rnd(i+40)*60]),a=p.map(()=>'');for(let y=0;y<30;y++)for(let x=0;x<50;x++){const d=p.map(q=>Math.hypot(q[0]-x*2-1,q[1]-y*2-1)),s=[...d].sort((m,n)=>m-n);if(s[1]-s[0]>1.8)a[d.indexOf(s[0])]+=`M${x*2} ${y*2}h2v2h-2z`}return a.map((d,i)=>G(d,i*77,50)).join('')},
'Kaleidoscope':()=>[29,24,19,14,9].map((r,i)=>G(i%2?star(50,30,6,r,r*.58):star(50,30,3,r,r,0),i*67,52)).join('')+D(50,30,2.5,-1),
'Lattice':()=>R(8,y=>R(14,x=>Q(2+x*7,2+y*7,6.2,6.2,(x^y)*24,(x^y)&1?58:42))),
'Moving Boxes':()=>B(24,22,12,10,30,350)+B(75,20,10,130,150,110)+B(52,40,15,220,250,200),
'Rolling Ball':()=>{const n=110,f=t=>{const a=t*4.4*PI-.4*PI-4.4*PI+.75*PI;return[50+(t-.5)*30+24*K(a),28+13*S(a)+(t-.5)*6,S(a)]},s=b=>R(n,i=>{const[x,y,z]=f(i/n);return(z>0)==b?D(x,y,1+i*.034+z*.8,i*3.3,b?58:36,b?1:.8):''}),e=f(1);return s(false)+s(true)+swirl(+n1(e[0]),+n1(e[1]),13,.3)},
'Bouncing Balls':()=>R(9,i=>ball(10+i*10,30-18*S(i*1.3),4.3,i*40))+R(9,i=>L(`M${7+i*10} 56h6`,i*40,1.4,.6)),
'Box of Balls':()=>L('M20 6V55H80V6',210,1.6)+R(40,i=>{const r=i/10|0;return ball(25.500+(i%10)*5.4+(r%2)*1.6,51-r*5.6-(r>2?rnd(i)*13:0),2.7,rnd(i+7)*360)}),
'Bouncing Ball':()=>ball(24,38,14,210)+ball(58,20,12,350)+ball(80,43,11,95),
'Lava Lamp':()=>G('M34 58C30 46 42 46 42 38C42 30 28 32 32 22C36 12 54 14 54 24C54 33 48 34 52 42C55 50 66 48 66 58Z',335,55)+ball(66,18,8,25)+ball(70,36,5,45)+D(46,8,3.5,335),
'Color Twinkles':()=>R(24,i=>G(star(5+rnd(i)*90,5+rnd(i+30)*50,4,2+rnd(i+60)*5,.8),i*47,64)),
'Rain':()=>R(26,i=>{const x=4+i*3.7,y=rnd(i)*46;return L(`M${n1(x)} ${n1(y)}v${n1(5+rnd(i+9)*6)}`,rnd(i+70)*360,2)}),
'Random Fall':()=>R(17,i=>{const y=5+(i*23%53),up=i%5==2;return R(6,j=>{const q=up?y+j*3.5:y-j*3.5;return q<2||q>58?'':D(6+i*5.5,q,2,q<20?360-q*.4:q<38?352-(q-20)*2.2:312-Math.min(q-38,9)*8.5,q>19&&q<40?68:56,1-j*.1)})}),
'Breathing':()=>R(6,y=>R(10,x=>(x+y)%2?'':Q(5+x*9,3+y*9,9,9,x*18+y*30,62-Math.hypot(x-4.5,y-2.5)*7))),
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
