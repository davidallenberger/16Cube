#pragma once
#include <Arduino.h>
// A small drawing for every audio animation, for the guest page's Music app
// (/musicart.js). Made with AnimationArt.h's helpers, on the same black canvas
// of 100 x 60. Keys are the names in AudioCardText.h; card_index_test.py checks
// that each has one.
static const char MUSIC_ART_JS[] PROGMEM = R"JS(const musicArt=(()=>{
const{PI,S,K,n1,R,rnd,L,G,D,E,poly,Q,V,B,ball,star,quads,rose,flame}=artTools;
// The edges of a box, and of a pyramid, seen from a corner.
const box=(x,y,s,h,w=1.8,o=1)=>{const a=s*.87,b=s/2;return L(poly([[x,y-s],[x+a,y-b],[x+a,y+b],[x,y+s],[x-a,y+b],[x-a,y-b]])+`M${n1(x-a)} ${n1(y-b)}L${n1(x)} ${n1(y)}L${n1(x+a)} ${n1(y-b)}M${n1(x)} ${n1(y)}V${n1(y+s)}`,h,w,o)};
const tet=(x,y,s,h,w=1.8)=>L(poly([[x,y-s],[x+s*.95,y+s*.45],[x-s*.7,y+s*.75]])+`M${n1(x)} ${n1(y-s)}L${n1(x+s*.2)} ${n1(y+s*.05)}L${n1(x+s*.95)} ${n1(y+s*.45)}M${n1(x+s*.2)} ${n1(y+s*.05)}L${n1(x-s*.7)} ${n1(y+s*.75)}`,h,w);
// A box seen almost from the front, so that it is square.
const crate=(x,y,s,h)=>{const d=s*.42,f=(a,b)=>poly([[x-s+a,y-s+b],[x+s+a,y-s+b],[x+s+a,y+s+b],[x-s+a,y+s+b]]);return L(f(-d/2,d/2)+f(d/2,-d/2)+[[-s,-s],[s,-s],[s,s],[-s,s]].map(([a,b])=>`M${n1(x+a-d/2)} ${n1(y+b+d/2)}l${n1(d)} ${n1(-d)}`).join(''),h,2)};
const bars=[.45,.8,1,.7,.5,.85,.6,.38,.62,.3];
return{
'Cube Division':()=>box(22,30,23,195,2.4)+R(2,i=>R(2,j=>box(58+i*25,18+j*25,10.5,40+(i*2+j)*75,2))),
'Tetra Division':()=>tet(24,31,24,320,2.4)+R(2,i=>R(2,j=>tet(60+i*24,17+j*26,11,20+(i*2+j)*80,2))),
'Crystal':()=>R(6,i=>{const u=i/6,v=(i+1)/6,w=22;return G(poly([[50-w*u,4+26*u],[50+w*u,4+26*u],[50+w*v,4+26*v],[50-w*v,4+26*v]]),185+i*22,60-i*2)+G(poly([[50-w*u,56-26*u],[50+w*u,56-26*u],[50+w*v,56-26*v],[50-w*v,56-26*v]]),185+i*22,42)})+L('M50 2L73 30L50 58L27 30Z',-1,2)+[[14,12,1,1],[86,12,-1,1],[14,48,1,-1],[86,48,-1,-1]].map(([x,y,a,b])=>G(poly([[x-8*a,y-8*b],[x+15*a,y-8*b],[x-8*a,y+14*b]]),20,54)).join(''),
'Lattice':()=>R(5,i=>L(`M${10+i*20} 3V57`,190+i*14,4.500))+R(4,i=>L(`M3 ${9+i*14}H97`,320+i*16,4.5,1,56)),
'Tile Planet':()=>R(12,i=>{const a=i*PI/6,q=i%3==1?28:21,p=(r,b)=>[50+r*K(a+b),30+r*S(a+b)];return G(poly([p(12,-.24),p(q,-.2),p(q,.2),p(12,.24)]),i*30,i%3==1?66:50)})+D(50,30,15,225,34)+R(3,j=>R(4,i=>Q(38.5+i*6+(j%2)*2-1,21+j*6.4,4.6,4.8,200+i*18+j*30,54))),
'Cymatics':()=>R(3,j=>R(5,i=>D(12+i*19,11+j*19,8.4,(i+j)%2?285:55,(i+j)%2?42:46)+D(12+i*19,11+j*19,4.6,(i+j)%2?285:55,68))),
'Breathe':()=>[27,21,15,9].map((r,i)=>D(50,30,r,200+i*30,28+i*12)).join('')+[[13,1],[87,-1]].map(([x,d])=>L(`M${x} 30h${12*d}M${x+7*d} 25l${5*d} 5l${-5*d} 5`,-1,2)).join(''),
'Puddle Beat':()=>[[26,22,17,200],[70,37,20,320],[50,12,8,50],[22,49,7,110],[88,12,6,20]].map(([x,y,r,h])=>D(x,y,r,h,40)+D(x,y,r*.68,h+20,55)+D(x,y,r*.32,h+40,74)).join(''),
'Corner Burst':()=>R(7,i=>{const r=12+i*8;return L(`M${6+r*1.2} 57A${n1(r*1.2)} ${r} 0 0 0 6 ${57-r}`,i*42,i>4?3.4:7.4,i>4?.95-(i-5)*.3:1)})+D(8,55,5,-1),
'Freqwave':()=>[18,11.5,5].map((r,i)=>crate(26,30,r,[0,95,215][i])).join('')+[21,14,7].map((r,i)=>E(75,30,r,r,0,[40,170,290][i],2.6)).join('')+D(26,30,1.8,-1)+D(75,30,2.4,-1),
'Static Cartoons':()=>[[24,20,13],[62,16,10],[80,42,14],[42,44,11],[10,48,7]].map(([x,y,r])=>L(`M${x} ${y}h${r}`,0,3)+L(`M${x} ${y}v${-r}`,120,3)+L(`M${x} ${y}l${n1(-r*.8)} ${n1(r*.6)}`,225,3,1,64)+D(x,y,3.2,-1)).join(''),
'Rain':()=>R(3,k=>R(11,i=>{const x=6+i*8.8+k*2,y=3+k*20+rnd(i+k*20)*8;return L(`M${n1(x)} ${n1(y)}v${n1(5+rnd(i+k*31)*4)}`,k*110+190,2.6,1-k*.12)})),
'Equalizer':()=>R(10,i=>{const n=Math.round(bars[i]*9);return R(n,j=>Q(5+i*9.2,52-j*5.6,7,4.200,i*32,58))}),
'Particle Equalizer':()=>R(7,i=>R(11,j=>{const q=j/10,h=18+34*bars[i],d=(rnd(i*13+j)-.5)*13*q;return D(10+i*13.4+d,56-h*S(q*PI*.62),2.5-q*1.200,i*48,50+q*20)})),
'Frequency Planes':()=>[.35,.6,.95,.75,.95,.6,.35].map((w,i)=>G(poly([[50,8+i*7.300-10*w*.55],[50+44*w,8+i*7.3],[50,8+i*7.3+10*w*.55],[50-44*w,8+i*7.3]]),Math.abs(i-3)*75,56,.92)).join(''),
'Frequency Cubes':()=>R(8,i=>B(14+(i%4)*24,16+(i>>2)*29,[8,12,6,10,13,7,11,5][i],i*43)),
'Funky Plank':()=>R(5,y=>R(12,x=>{const v=rnd(x*3+y*17);return v<.28?'':Q(3+x*8,2+y*11.5,7,10,Math.floor(v*8)*45,56)})),
'Air Dancer':()=>[[22,200,-1],[49,325,1],[80,85,1]].map(([x,h,d])=>L(`M${x} 57C${x-9*d} 44 ${x+11*d} 36 ${x+1*d} 24C${x-3*d} 18 ${x+3*d} 12 ${x+9*d} 9`,h,6.500)+L(`M${x+3*d} 29l${-11*d} -7M${x+3*d} 29l${11*d} 3`,h,2.6)+D(x+10*d,8,5,h,64)).join(''),
'Bouncing Balls':()=>R(4,p=>{const x=5+p*24.5,h=[0,30,0,30][p],c=[205,20,120,290][p];return(h?R(3,i=>L(`M${x+i*5.6} 56V${n1(58-h+3)}`,c,1.6,.4)):'')+R(9,q=>{const j=2-(q/3|0),i=q%3;return ball(x+i*5.6+j*2.6,55-h-j*4.2,2.7,c)})}),
'Bouncing Balls Wave':()=>R(3,j=>R(13,i=>ball(5+i*7.4+j*1.5,25+j*12-13*S(i*.62+j*.7),3.4,i*26+j*20))),
'Audio Shapes':()=>'<g transform="translate(50 30) rotate(-28) scale(.8) translate(-50 -30)">'+G('M36 14V46A14 6 0 0 0 64 46V14Z',330,50)+E(50,14,14,6,0,55,1)+G('M36 14A14 6 0 0 0 64 14A14 6 0 0 0 36 14Z',55,60)+'</g>'+[[11,13],[89,13],[11,47],[89,47]].map(([x,y],i)=>B(x,y,8+i%2*2,190+i*25)).join(''),
'Fire':()=>flame(50,58,24,52,8,48)+flame(50,58,15,36,32,52)+flame(50,58,8,20,52,64)+R(2,s=>R(4,i=>L(`M${s?80+i*4.500:20-i*4.5} ${46-i*3}v${8+i*2}`,-1,1.8,.9-i*.2))),
'Waverly':()=>R(24,i=>{const f=k=>14+7*S(k*.42)+5*S(k*.9+1),a=f(i),b=f(23-i),x=2+i*4;return Q(x,60-a,4.1,a,i*13,52)+Q(x,60-a,4.1,2.5,i*13,76)+Q(x,0,4.1,b,(23-i)*13,52)+Q(x,b-2.5,4.1,2.5,(23-i)*13,76)}),
'Drift Rose':()=>rose(3.4,60)+D(50,30,4,-1),
'Plasmoid':()=>R(25,i=>{const t=i/24,w=8+9*S(i*.5),y=30+7*S(i*.33);return Q(t*96,y-w,4.2,w*2,200+i*13,40+18*Math.abs(S(i*.42)))}),
'Music Sheet':()=>R(5,j=>V(20,t=>[4+92*t,14+j*8+7*S(t*9+j*.45)],3,j*30+180,120)),
'Rotating Planes':()=>R(3,i=>{const a=i*PI/3+.35,x=30*K(a),y=22*S(a);return G(poly([[50-x,30-y-7],[50+x,30+y-7],[50+x,30+y+7],[50-x,30-y+7]]),i*120+10,56,.82)})+[[8,1],[92,-1]].map(([x,d])=>L(`M${x} 38Q${x+1*d} 22 ${x+12*d} 13`,-1,2)).join(''),
'Vector Arms':()=>R(7,i=>{const a=i*2*PI/7+.3,p=(r,b)=>`${n1(50+r*1.45*K(a+b))} ${n1(30+r*S(a+b))}`;return L(`M50 30Q${p(16,.45)} ${p(27,0)}`,i*51,3.6)+D(+p(27,0).split(' ')[0],+p(27,0).split(' ')[1],2.6,i*51,72)})+D(50,30,4,-1),
'Soap':()=>[[32,30,24],[70,22,17],[72,47,10],[50,8,6]].map(([x,y,r])=>R(4,i=>D(x-i*r*.07,y-i*r*.09,r*(1-i*.23),180+i*55+x,46+i*6))+D(x-r*.4,y-r*.45,r*.13,-1)).join(''),
'Linear Flow':()=>R(9,i=>G(poly([[i*14-14,0],[i*14,0],[i*14-14,60],[i*14-28,60]].map(([x,y])=>[x+12,y])),i*40,55)),
'Distance Field':()=>[[30,24,19],[58,36,21],[80,20,12]].map(([x,y,r],k)=>R(5,i=>D(x,y,r*(1-i*.19),260+i*32+k*12,26+i*11))).join('')
};
})();
)JS";
