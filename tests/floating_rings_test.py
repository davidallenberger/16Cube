#!/usr/bin/env python3
"""Production Floating Rings geometry, continuous motion and ambient lifecycle."""
from pathlib import Path
import subprocess, tempfile
from render_regression_test import function
ROOT=Path(__file__).resolve().parents[1]
s=(ROOT/'render-board/src/Streamers.h').read_text()
g=(ROOT/'render-board/src/GeometryEngine.h').read_text()
geometry='\n'.join([function(g,'struct Point3')+';',function(g,'struct TumbleRotation')+';',
    function(g,'struct FractalSample')+';',function(g,'inline float torusDistance('),
    'template <typename Field, typename Material>\n'+function(g,'inline unsigned rasterFractalVolume(')])
code=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
using std::min;using std::max;using std::isfinite;
constexpr float PI=3.141592653589793f;
constexpr unsigned RNDR_X=CANVAS,RNDR_Y=CANVAS,RNDR_Z=16;
constexpr float RNDR_CX=(RNDR_X-1)*.5f,RNDR_CY=(RNDR_Y-1)*.5f,RNDR_CZ=(RNDR_Z-1)*.5f;
template<class T>T constrain(T x,T a,T b){return min(b,max(a,x));}
struct CRGB{uint8_t r=0,g=0,b=0;CRGB(){}CRGB(int a,int c,int d):r(a),g(c),b(d){}
 void nscale8(uint8_t w){r=r*w/255;g=g*w/255;b=b*w/255;}};
constexpr int RainbowColors_p=0,LINEARBLEND=0;
CRGB ColorFromPalette(int,uint8_t hue,uint8_t,int){
 float h=hue*6.f/256;int sector=int(h);float f=h-sector;
 switch(sector){case 0:return {255,int(255*f),0};case 1:return {int(255*(1-f)),255,0};case 2:return {0,255,int(255*f)};
 case 3:return {0,int(255*(1-f)),255};case 4:return {int(255*f),0,255};default:return {255,0,int(255*(1-f))};}}
CRGB voxels[RNDR_Z][RNDR_Y][RNDR_X];
void setVoxel(unsigned x,unsigned y,unsigned z,CRGB c){assert(x<RNDR_X&&y<RNDR_Y&&z<RNDR_Z);voxels[z][y][x]=c;}
void clearAll(){for(auto& p:voxels)for(auto& r:p)for(auto& c:r)c=CRGB();}
uint32_t clockMs=0;unsigned frames=0,stopAfter=10000;bool changed=false;uint64_t previousHash=0;
uint32_t millis(){return clockMs;}void delay(uint32_t ms){clockMs+=ms;}void yield(){}
void showCube(){uint64_t hash=1;unsigned lit=0;for(auto& p:voxels)for(auto& r:p)for(auto c:r){hash=hash*131+c.r*17+c.g*7+c.b;lit+=c.r||c.g||c.b;}
 assert(lit>0);if(frames&&hash!=previousHash)changed=true;previousHash=hash;++frames;clockMs+=16;}
namespace TestDemo{bool routineTimeRemaining(uint32_t elapsed,uint32_t duration){return elapsed<duration&&frames<stopAfter;}}
namespace GeometryEngine{__GEOMETRY__}
__MOTION__
class Streamers{public:__DIRECTOR__};
int main(){
 FloatingRingsMotion::Settings settings;
 const float span=FloatingRingsMotion::shortestSpan(),tube=settings.tubeFraction*span;
 const float expected=span*.5f-tube-settings.edgeClearanceFraction*span;
 const unsigned dims[3]={RNDR_X,RNDR_Y,RNDR_Z};
 for(unsigned tick=0;tick<12000;++tick)for(unsigned i=0;i<3;++i){
  auto r=FloatingRingsMotion::sampleRing(i,tick*.025f,settings);
  assert(fabsf(r.radius-expected)<.00001f);
  assert(fabsf(r.u.x*r.u.x+r.u.y*r.u.y+r.u.z*r.u.z-1)<.00001f);
  assert(fabsf(r.u.x*r.v.x+r.u.y*r.v.y+r.u.z*r.v.z)<.00001f);
  const float c[3]={r.center.x,r.center.y,r.center.z},u[3]={r.u.x,r.u.y,r.u.z},v[3]={r.v.x,r.v.y,r.v.z};
  for(unsigned axis=0;axis<3;++axis){float reach=r.radius*sqrtf(u[axis]*u[axis]+v[axis]*v[axis])+tube;
   assert(isfinite(c[axis])&&c[axis]-reach>=-.0001f&&c[axis]+reach<=dims[axis]-1+.0001f);}
 }
 Streamers::animateFloatingRings(1000);assert(frames==40&&clockMs==1000&&changed);
 frames=0;clockMs=0;stopAfter=3;Streamers::animateFloatingRings(1000);assert(frames==3&&clockMs==75);
 printf("%u canvas: equal constant near-face radii, five-minute bounds, real core rendering, changing frames, ambient duration and early-exit pass.\n",RNDR_X);
}
'''.replace('__GEOMETRY__',geometry).replace('__MOTION__',function(s,'namespace FloatingRingsMotion')).replace('__DIRECTOR__',function(s,'static void animateFloatingRings('))
with tempfile.TemporaryDirectory(prefix='floating-rings-') as tmp:
 p=Path(tmp)/'test.cpp';p.write_text(code)
 for size in (16,10):
  exe=str(Path(tmp)/str(size));subprocess.run(['c++','-std=c++11','-fsanitize=address,undefined',f'-DCANVAS={size}',str(p),'-o',exe],check=True);subprocess.run([exe],check=True)
