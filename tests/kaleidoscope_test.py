#!/usr/bin/env python3
"""Actual expanding contour fields and full cube-surface mapping on both canvases.

Color fixtures distinguish groups; firmware uses FastLED's actual Rainbow.
Pass an output directory to save face images for geometry inspection.
"""
from pathlib import Path
import os, subprocess, sys, tempfile
from render_regression_test import function
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'render-board/src'
HARNESS=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
using std::min;using std::max;using std::isfinite;
constexpr float PI=3.141592653589793f,TWO_PI=2*PI;
constexpr unsigned RNDR_X=CANVAS,RNDR_Y=CANVAS,RNDR_Z=16;
constexpr float RNDR_CX=(RNDR_X-1)*.5f,RNDR_CY=(RNDR_Y-1)*.5f,RNDR_CZ=(RNDR_Z-1)*.5f;
struct CRGB {uint8_t r=0,g=0,b=0;CRGB(){} CRGB(int a,int c,int d):r(a),g(c),b(d){}void nscale8(uint8_t w){r=r*w/255;g=g*w/255;b=b*w/255;}};
int RainbowColors_p=0;
CRGB ColorFromPalette(int,uint8_t index,uint8_t){
 float h=index*6.f/256;int section=int(h);float f=h-section;
 switch(section){case 0:return {255,int(255*f),0};case 1:return {int(255*(1-f)),255,0};case 2:return {0,255,int(255*f)};
 case 3:return {0,int(255*(1-f)),255};case 4:return {int(255*f),0,255};default:return {255,0,int(255*(1-f))};}
}
template<class T>T constrain(T x,T a,T b){return min(b,max(a,x));}
CRGB voxels[RNDR_Z][RNDR_Y][RNDR_X];
void setVoxel(unsigned x,unsigned y,unsigned z,CRGB color){assert(x<RNDR_X&&y<RNDR_Y&&z<RNDR_Z);voxels[z][y][x]=color;}
void clearAll(){for(auto& plane:voxels)for(auto& row:plane)for(auto& pixel:row)pixel=CRGB{};}
namespace AmbientMotion {template<class Step,class Draw>void run(const char*,uint32_t,Step,Draw,size_t,size_t,bool){}}
namespace GeometryEngine {__GEOMETRY__}
__PATTERNS__
bool lit(CRGB c){return max(c.r,max(c.g,c.b))>0;}
CRGB facePixel(unsigned face,unsigned u,unsigned v){
 const unsigned dims[3]={RNDR_X,RNDR_Y,RNDR_Z};unsigned p[3]={};
 const unsigned axis=face/2,ua=axis==0?1:0,va=axis==2?1:2;
 p[axis]=(face&1)?dims[axis]-1:0;p[ua]=u;p[va]=v;
 return voxels[p[2]][p[1]][p[0]];
}
uint64_t hashFace(){uint64_t h=1;for(auto& p:voxels)for(auto& r:p)for(auto c:r)h=h*131+c.r*17+c.g*7+c.b;return h;}

int main(int argc,char** argv){
 static Kaleidoscope::Gauges gauges;
 const unsigned dims[3]={RNDR_X,RNDR_Y,RNDR_Z};
 // Radii grow monotonically; crossing a generation boundary retains the
 // same physical shape identity/color in the next array slot, with no restart.
 static_assert(Kaleidoscope::LayerCount==6,"At most six contour layers");
 Kaleidoscope::Settings settings;
 const auto before=Kaleidoscope::frame(1/settings.layersPerSecond-.0001f,settings);
 const auto after=Kaleidoscope::frame(1/settings.layersPerSecond+.0001f,settings);
 for(unsigned i=0;i<Kaleidoscope::LayerCount-1;++i){assert(after.layers[i+1].radius>before.layers[i].radius);
  assert(after.layers[i+1].radius-before.layers[i].radius<.01f);
  assert(after.layers[i+1].secondary==before.layers[i].secondary);
  assert(after.layers[i+1].hue==before.layers[i].hue);
 }
 // Adjacent contours have clearly separated palette positions, not nearly
 // matching exit colors. Newborn shapes have zero size.
 assert(Kaleidoscope::frame(0,settings).layers[0].radius==0);
 for(unsigned i=1;i<Kaleidoscope::LayerCount;++i){
  const float delta=fmodf(fabsf(before.layers[i].hue-before.layers[i-1].hue),256);
  assert(min(delta,256-delta)>=80);
 }
 assert(fabsf(GeometryEngine::regularPolygonGauge(1,0,6,0)-1)<.00001f);
 assert(fabsf(GeometryEngine::starPolygonGauge(1,0,6,.5f)-1)<.00001f);
 assert(fabsf(GeometryEngine::starPolygonGauge(.5f*cosf(PI/6),.5f*sinf(PI/6),6,.5f)-1)<.00001f);
 for(unsigned look=0;look<2;++look){
  Kaleidoscope::prepare(Kaleidoscope::Look(look),gauges);
  // The six-slot rollover must not recolor the outer face or pop the center.
  CRGB saved[RNDR_Z][RNDR_Y][RNDR_X];
  clearAll();Kaleidoscope::drawFrame(gauges,1/settings.layersPerSecond-.0001f);
  for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x)saved[z][y][x]=voxels[z][y][x];
  clearAll();Kaleidoscope::drawFrame(gauges,1/settings.layersPerSecond+.0001f);
  for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x){
   const auto a=saved[z][y][x],b=voxels[z][y][x];
   assert(abs(int(a.r)-int(b.r))+abs(int(a.g)-int(b.g))+abs(int(a.b)-int(b.b))<=12);
  }
  uint64_t initial=0;bool changed=false;
  for(unsigned tick=0;tick<32;++tick){
   clearAll();const float time=tick*.25f;
   const auto small=Kaleidoscope::frame(time,settings),grown=Kaleidoscope::frame(time+.02f,settings);
   if(int(time*settings.layersPerSecond)==int((time+.02f)*settings.layersPerSecond))
    for(unsigned i=0;i<Kaleidoscope::LayerCount;++i)assert(grown.layers[i].radius>small.layers[i].radius);
   Kaleidoscope::drawFrame(gauges,time);
   for(unsigned x=1;x<RNDR_X-1;++x)for(unsigned y=1;y<RNDR_Y-1;++y)for(unsigned z=1;z<RNDR_Z-1;++z)assert(!lit(voxels[z][y][x]));
   for(unsigned face=0;face<6;++face){
    const unsigned axis=face/2,w=dims[axis==0?1:0],h=dims[axis==2?1:2];unsigned count=0;
    for(unsigned u=0;u<w;++u)for(unsigned v=0;v<h;++v){auto c=facePixel(face,u,v);count+=lit(c);
     assert(lit(c));assert(max(c.r,max(c.g,c.b))==255);
     const auto opposite=facePixel(face,w-1-u,h-1-v);
     if(abs(int(c.r)-int(opposite.r))+abs(int(c.g)-int(opposite.g))+abs(int(c.b)-int(opposite.b))>6)
      fprintf(stderr,"symmetry look=%u tick=%u face=%u u/v=%u/%u color=%u,%u,%u opposite=%u,%u,%u\n",look,tick,face,u,v,c.r,c.g,c.b,opposite.r,opposite.g,opposite.b);
     assert(abs(int(c.r)-int(opposite.r))+abs(int(c.g)-int(opposite.g))+abs(int(c.b)-int(opposite.b))<=6);
     if(!tick){const auto mirror=facePixel(face,w-1-u,v);
      assert(abs(int(c.r)-int(mirror.r))+abs(int(c.g)-int(mirror.g))+abs(int(c.b)-int(mirror.b))<=6);}
    }
    assert(count==w*h);
    if(argc>1 && tick%8==0){
     char path[1024];snprintf(path,sizeof(path),"%s/%u-%u-%u-%u.ppm",argv[1],CANVAS,look,face,tick);
     FILE* out=fopen(path,"wb");assert(out);fprintf(out,"P6\n%u %u\n255\n",w,h);
     for(unsigned v=0;v<h;++v)for(unsigned u=0;u<w;++u){const auto c=facePixel(face,u,h-1-v);const uint8_t rgb[3]={c.r,c.g,c.b};fwrite(rgb,1,3,out);}fclose(out);
    }
   }
   const auto hash=hashFace();if(!tick)initial=hash;else changed|=hash!=initial;
  }
  assert(changed);
 }
 printf("%ux%ux16: two outward-expanding nested fields, stable generation handoff, six fully lit faces including borders, empty interior and symmetry pass.\n",RNDR_X,RNDR_Y);
}
'''
def main():
    geometry=(SRC/'GeometryEngine.h').read_text();patterns=(SRC/'Kaleidoscope.h').read_text()
    parts=[function(geometry,'inline float regularPolygonGauge('),function(geometry,'inline float starPolygonGauge('),
           function(geometry,'inline float contourFillCoverage('),'template<class Field,class Material>\n'+function(geometry,'inline void paintCubeSurface(')]
    code=HARNESS.replace('__GEOMETRY__','\n'.join(parts)).replace('__PATTERNS__','alignas(4) uint8_t SharedAppMemory[8192];constexpr size_t SHARED_APP_MEMORY_BYTES=8192;\n'+function(patterns,'class Kaleidoscope')+';')
    with tempfile.TemporaryDirectory(prefix='cubina-kaleidoscope-') as tmp:
        source=Path(tmp)/'test.cpp';source.write_text(code)
        for size in (16,10):
            binary=Path(tmp)/f'test{size}'
            subprocess.run([os.environ.get('CXX','clang++'),'-std=c++11','-O2','-fsanitize=address,undefined',f'-DCANVAS={size}',str(source),'-o',str(binary)],check=True)
            subprocess.run([str(binary)]+sys.argv[1:],check=True)
if __name__=='__main__':main()
