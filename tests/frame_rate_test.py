#!/usr/bin/env python3
"""Cards that lost their frame wait (2026-12-23) must look the same at any
frame rate: trails as long and as bright, sparks thrown as far, one-light steps
at the same speed. Runs the production loops with fast frames and with frames
as slow as the ones they were tuned at. Looks remain a physical check.

SRC=<folder> runs another copy of the sources (without the limits)."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import tempfile
from render_regression_test import function, compile_and_run, SOURCE

SRC = Path(os.environ.get('SRC', SOURCE))
HARNESS = r'''
#include "TestDemo.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using std::min;using std::max;using std::swap;
#define RNDR_X CANVAS
#define RNDR_Y CANVAS
#define RNDR_Z 16
constexpr float RNDR_CX=(RNDR_X-1)*.5f,RNDR_CY=(RNDR_Y-1)*.5f,RNDR_CZ=7.5f;
constexpr int CUBE_SIZE=16;
#define PI 3.14159265f
#define TWO_PI 6.2831853f
template<class T,class A,class B>T constrain(T v,A a,B b){return v<a?T(a):v>b?T(b):v;}
struct CRGB{uint8_t r=0,g=0,b=0;enum HTMLColorCode{Black=0,White=0xFFFFFF};CRGB(){}CRGB(int r,int g,int b):r(r),g(g),b(b){}
 CRGB(HTMLColorCode c):r(c>>16),g(c>>8),b(c){}
 CRGB&nscale8(uint8_t v){r=r*(1+v)>>8;g=g*(1+v)>>8;b=b*(1+v)>>8;return *this;}CRGB&fadeToBlackBy(uint8_t v){return nscale8(255-v);}
 CRGB&operator+=(CRGB c){r=min(255,r+c.r);g=min(255,g+c.g);b=min(255,b+c.b);return *this;}
 CRGB&operator|=(CRGB c){r=max(r,c.r);g=max(g,c.g);b=max(b,c.b);return *this;}};
CRGB operator+(CRGB a,CRGB b){return a+=b;}bool operator==(CRGB a,CRGB b){return a.r==b.r&&a.g==b.g&&a.b==b.b;}
CRGB blend(CRGB a,CRGB b,uint8_t f){return CRGB((a.r*(255-f)+b.r*f)/255,(a.g*(255-f)+b.g*f)/255,(a.b*(255-f)+b.b*f)/255);}
struct CRGBPalette16{int id=0;CRGBPalette16(int i=0):id(i){}CRGBPalette16(CRGB):id(9){}};
constexpr int RainbowColors_p=0,CloudColors_p=1,PartyColors_p=2,LINEARBLEND=1,NOBLEND=0;
CRGB hueColor(uint8_t i){float h=i*6/256.f;int s=int(h);float f=h-s;int u=int(255*f),d=255-u;
 switch(s){case 0:return CRGB(255,u,0);case 1:return CRGB(d,255,0);case 2:return CRGB(0,255,u);case 3:return CRGB(0,d,255);case 4:return CRGB(u,0,255);default:return CRGB(255,0,d);}}
CRGB ColorFromPalette(CRGBPalette16,uint8_t i,uint8_t v=255,int=1){CRGB c=hueColor(i);c.nscale8(v);return c;}
struct CHSV{uint8_t h,s,v;CHSV(int h,int s,int v):h(h),s(s),v(v){}operator CRGB()const{return hueColor(h);}};
enum ShaderMode{MODE_SOLID,MODE_LINEAR_FLOW};enum RenderMode{RENDER_SOLID,RENDER_SHELL,RENDER_WIREFRAME};
struct PaletteDescription{};struct TexturePlan{ShaderMode sMode;CRGBPalette16 palette;PaletteDescription color;};
struct PaletteUtils{template<class...A>static void logTexture(A...){}static void describeSolid(CRGB){}static PaletteDescription lastPaletteDescription(){return {};}
 static TexturePlan getRandomTexturePlan(bool,bool){return {};}static CRGB getRandomVibrantColor(){return CRGB(255,0,0);}static CRGBPalette16 getRandomPalette(){return 0;}
 static CRGB fullValue(CRGB c){int m=max(c.r,max(c.g,c.b));return m?CRGB(c.r*255/m,c.g*255/m,c.b*255/m):c;}};
struct TextureState{float at=0;CRGBPalette16 palette;TextureState(int=0,CRGBPalette16 p=0,float=1):palette(p){}void advance(uint32_t ms){at+=.133f*ms;}
 CRGB getColor(int x,int y,int z)const{return hueColor(uint8_t(int(at)+x*4+y*4+z*8));}};
static uint32_t nowMs=0,frameMs=20,frames=0;uint32_t millis(){return nowMs;}void delay(uint32_t d){nowMs+=d;}static bool idle=false;void yield(){if(idle)++nowMs;idle=true;}
static uint32_t seed=1;uint32_t roll(){seed=seed*1664525u+1013904223u;return seed>>8;}
long random(int a,int b){return a+roll()%unsigned(b-a);}uint8_t random8(){return roll();}uint8_t random8(int n){return roll()%n;}uint8_t random8(int a,int b){return a+roll()%(b-a);}
uint16_t random16(){return roll();}uint16_t random16(int n){return roll()%n;}uint16_t random16(int a,int b){return a+roll()%unsigned(b-a);}
int16_t sin16(uint16_t a){return int16_t(32767*sinf(a*TWO_PI/65536));}int16_t cos16(uint16_t a){return sin16(a+16384);}
uint16_t scale16(uint16_t a,uint16_t b){return uint32_t(a)*(1u+b)>>16;}
uint16_t beatsin88(uint32_t bpm,uint32_t lo,uint32_t hi,uint32_t base=0,uint16_t ph=0){uint16_t b=uint16_t((uint64_t(nowMs-base)*bpm*280)>>16)+ph;return lo+uint32_t(sin16(b)+32768)*(hi-lo)/65536;}
uint16_t beatsin16(uint32_t bpm,uint32_t lo,uint32_t hi,uint32_t base=0,uint16_t ph=0){return beatsin88(bpm*256,lo,hi,base,ph);}
uint8_t beatsin8(uint32_t bpm,int lo,int hi,uint32_t base=0){return beatsin88(bpm*256,lo,hi,base);}uint8_t beat8(int bpm){return (uint64_t(nowMs)*bpm*256*280)>>24;}
uint8_t inoise8(int x,int y,int z){return uint8_t(128+60*sinf(x*.02f)+40*sinf(y*.023f+z*.02f));}
constexpr size_t SHARED_APP_MEMORY_BYTES=8192;alignas(8) uint8_t SharedAppMemory[8192];
CRGB voxels[16][16][16];void clearAll(){memset((void*)voxels,0,sizeof voxels);}void fadeAll(uint8_t f){for(auto&p:voxels)for(auto&r:p)for(auto&c:r)c.fadeToBlackBy(f);}
CRGB getVoxel(int x,int y,int z){return voxels[z][y][x];}
void setVoxel(int x,int y,int z,CRGB c){assert(x>=0&&x<RNDR_X&&y>=0&&y<RNDR_Y&&z>=0&&z<RNDR_Z);voxels[z][y][x]=c;}
// Light, paleness (smallest over largest channel), lit lights, spread of the
// light around the middle, and the picture changes that move something.
static double light=0,pale=0,lit=0,spread=0;static unsigned moves=0;static bool shapes=false;static bool was[4096];
void showCube(){nowMs+=frameMs;idle=false;++frames;double s=0,e=0;bool moved=false;int i=0;
 for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x,++i){CRGB c=voxels[z][y][x];int m=max(c.r,max(c.g,c.b));light+=m;pale+=min(c.r,min(c.g,c.b));lit+=m>12;s+=m;
  e+=m*sqrtf((x-RNDR_CX)*(x-RNDR_CX)+(y-RNDR_CY)*(y-RNDR_CY)+(z-9.6f)*(z-9.6f));moved|=was[i]!=(m>0);was[i]=m>0;}
 if(s)spread+=e/s;moves+=moved;}
int getDimSize(int a){return a==0?RNDR_X:a==1?RNDR_Y:RNDR_Z;}
__TRAIL__
__SOFT__
namespace GeometryEngine{
struct Point3{float x,y,z;};
__GEOMETRY__
}
__PARTICLES__
template<class Item> constexpr int ParticleEngine::ParticlePool<Item>::capacity;
struct Card{
static void drawPlane(int axis,int at,TextureState&t){for(int a=0;a<16;++a)for(int b=0;b<16;++b){int p[3];p[axis]=at;p[(axis+1)%3]=a;p[(axis+2)%3]=b;if(p[0]<RNDR_X&&p[1]<RNDR_Y&&p[2]<RNDR_Z)setVoxel(p[0],p[1],p[2],t.getColor(p[0],p[1],p[2]));}}
enum BlackHoleOrbit{ORBIT_SYNC,ORBIT_SPLIT,ORBIT_CHAOTIC};
__CARDS__
};
int main(int argc,char**argv){
 const bool check=argc<2;setvbuf(stdout,nullptr,_IOLBF,0);
 struct Case{const char*name;uint32_t tuned,wait;double lightLimit;void(*run)();};
 const Case cases[]={
  {"Plane Trails",38,20,.12,[]{Card::animatePlaneTrails(20000);}},
  {"Birds",33,15,.85, /* More frames fill the gaps between its dots. */ []{Card::animateChunchunVolumetric(20000,0,128,32);}},
  {"Lissajous",33,15,.12,[]{Card::animateChunchunLissajous(20000,0,128);}},
  {"Vector Arms",34,15,.12,[]{Card::animateVectorArms(20000,132);}},
  {"Comets",38,20,.12,[]{Card::animateComets(20000);}},
  {"Drift Rose",34,15,.25,[]{Card::animateDriftRose3D(20000,0,200,nullptr,nullptr,0,true);}},
  {"Drift Rose audio",34,15,.25,[]{Card::animateDriftRose3D(20000,0,200);}},
  {"Plasma Arms",39,16,.12,[]{Card::animatePlasmaArms(20000);}},
  {"Black Hole",33,15,.25,[]{Card::BLACKHOLE;}},
  {"Atom Smasher",33,15,.12,[]{Card::animateAtomSmasher(60000);}},
  {"Planes burst",34,16,.12,[]{for(int i=0;i<12;++i)Card::BURST;}},
  {"Tornado",60,0,.12,[]{Card::TORNADO;}},
  {"Splat",38,19,.03,[]{Card::animateSplat(60000,SPLATMS);}},
  {"Bounce",57,37,.03,[]{Card::animateBounce(60000,BOUNCEMS);}},
  {"Pipes",32,15,.12,[]{Card::animateVerticalPipes(30000,PIPESMS);}},
  {"Flying Box",44,25,.06,[]{Card::animateFlyingBox(60000,FLYMS);}},
 };
 for(const Case&c:cases){double base[5]={};
  for(uint32_t ms:check?std::vector<uint32_t>{c.tuned,17,25}:std::vector<uint32_t>{c.tuned-c.wait}){
   seed=7;nowMs=1000;frames=moves=0;light=pale=lit=spread=0;frameMs=ms;clearAll();c.run();
   const double got[5]={light/frames,pale/light,lit/frames,spread/frames,moves*1000./(nowMs-1000)};
   printf("%dx%d %-17s %2u ms | light %8.0f pale %.3f lit %6.1f spread %.2f moves/s %5.1f\n",CANVAS,CANVAS,c.name,check?ms:c.tuned,got[0],got[1],got[2],got[3],got[4]);
   if(!check)continue;
   if(ms==c.tuned){memcpy(base,got,sizeof base);continue;}
   if(fabs(got[0]-base[0])>c.lightLimit*base[0]||fabs(got[1]-base[1])>.06||fabs(got[3]-base[3])>.08*base[3]){printf("  ^ differs from %u ms\n",c.tuned);if(!getenv("LOOK"))return 1;}
  }}
}
'''


def main():
    read = {n: (SRC / (n + '.h')).read_text() for n in
            ('Planes', 'Streamers', 'Swirls', 'Boxes', 'Explosions', 'GeometryEngine', 'SoftPoint', 'ParticleEngine')}
    new = (SRC / 'TrailFade.h').exists()
    body = lambda f: '\n'.join(l for l in f.splitlines() if not l.startswith(('#include', '#pragma')))
    st, pl, sw, bx, ex, ge = (read[n] for n in ('Streamers', 'Planes', 'Swirls', 'Boxes', 'Explosions', 'GeometryEngine'))
    cards = [function(pl, 'static void ' + n + '(') for n in ('sweepAxisWithStatics', 'animatePlaneTrails', 'animateSplat', 'animateBounce')]
    st = st[st.index('static void animateFloatingRings('):]
    if '/*  static void animateVectorArms' in st:
        i = st.index('/*  static void animateVectorArms'); st = st[:i] + st[st.index('*/', i) + 2:]
    cards += [function(st, 'static void ' + n + '(') for n in (
        'animateVerticalPipes', 'animateChunchunVolumetric', 'animateChunchunLissajous', 'animateVectorArms',
        'animateComets', 'animateDriftRose3D', 'animatePlasmaArms')]
    cards += [function(sw, 'static void animateBlackHole('), function(sw, 'static void animateTornado(')]
    steps = ['template <typename Draw>\n' + function(bx, 'static void animateSteps(')] if 'animateSteps(' in bx else []
    cards += steps + [function(bx, 'static void animateFastCornerPulse('), function(bx, 'static void animateFlyingBox(')]
    cards += [function(ex, 'static void ' + n + '(') for n in ('drawKineticParticles', 'animateAtomSmasher', 'animateSmashingPlanesBurst')]
    geometry = [function(ge, 'inline void ' + n + '(') for n in ('drawWuVoxel', 'drawWuLine3D')]
    geometry += ['template <typename Plot>\n' + function(ge, 'inline void ' + n + '(') for n in ('rasterSphere', 'rasterFastBox')]
    geometry += [function(ge, 'inline void drawFastBox(')]
    calls = dict(BLACKHOLE='animateBlackHole(20000,%s0,MODE_LINEAR_FLOW)' % ('' if new else '15,'),
                 TORNADO='animateTornado(20000,%s0,.8f)' % ('' if new else '0,'),
                 BURST='animateSmashingPlanesBurst(i%%3%s)' % ('' if new else ',16'),
                 SPLATMS='38' if new else '19', BOUNCEMS='57' if new else '37',
                 PIPESMS='32' if new else '15', FLYMS='44' if new else '25')
    calls = {k: v.replace('%%', '%') for k, v in calls.items()}
    code = (HARNESS.replace('__TRAIL__', body((SRC / 'TrailFade.h').read_text()) if new else '')
            .replace('__SOFT__', body(read['SoftPoint'])).replace('__GEOMETRY__', '\n'.join(geometry))
            .replace('__PARTICLES__', PARTICLES(read['ParticleEngine'])).replace('__CARDS__', '\n'.join(cards)))
    for k, v in calls.items():
        code = code.replace(k, v)
    with tempfile.TemporaryDirectory(prefix='cubina-frames-') as temp:
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(lambda canvas: compile_and_run(
                Path(temp), 'frames_' + str(canvas), code if new else code.replace('argc<2', 'false'),
                '-O2', '-DCANVAS=' + str(canvas)), (16, 10)))


def PARTICLES(text):
    return '\n'.join(l for l in text.splitlines() if not l.startswith(('#include', '#pragma')))


if __name__ == '__main__':
    main()
