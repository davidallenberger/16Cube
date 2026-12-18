#!/usr/bin/env python3
"""Sine Wave Crisp and Smooth: whole lights without holes, and the same waves anti-aliased."""
from pathlib import Path
import subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from render_regression_test import function
s=(ROOT/'render-board/src/Surfaces.h').read_text();g=(ROOT/'render-board/src/GeometryEngine.h').read_text()
code=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using std::min;using std::max;
template<class T>T constrain(T x,T a,T b){return min(b,max(a,x));}
constexpr float PI=3.141592653589793f;
constexpr int RNDR_X=CANVAS,RNDR_Y=CANVAS,RNDR_Z=16;
constexpr float RNDR_CX=(RNDR_X-1)*.5f,RNDR_CY=(RNDR_Y-1)*.5f,RNDR_CZ=(RNDR_Z-1)*.5f;
struct CRGB{uint8_t r,g,b;CRGB(int a=0,int c=0,int d=0):r(a),g(c),b(d){}void nscale8(uint8_t v){r=r*v/255;g=g*v/255;b=b*v/255;}};
CRGB operator+(CRGB a,CRGB b){return CRGB(min(255,a.r+b.r),min(255,a.g+b.g),min(255,a.b+b.b));}
struct TextureState{CRGB getColor(int x,int y,int z)const{assert(x>=0&&x<RNDR_X&&y>=0&&y<RNDR_Y&&z>=0&&z<RNDR_Z);return CRGB(255,0,0);}};
typedef uint8_t Frame[RNDR_X][RNDR_Y][RNDR_Z];
Frame frame;
void clearAll(){memset(frame,0,sizeof(frame));}
void setVoxel(int x,int y,int z,CRGB c){assert(x>=0&&x<RNDR_X&&y>=0&&y<RNDR_Y&&z>=0&&z<RNDR_Z);frame[x][y][z]=c.r;}
CRGB getVoxel(int x,int y,int z){return CRGB(frame[x][y][z]);}
int16_t sin16(uint16_t p){return lroundf(sinf(p*2*PI/65536)*32767);}
enum Orientation{AXIS_X,AXIS_Y,AXIS_Z};enum WaveShape{WAVE_LINEAR,WAVE_RADIAL};
namespace GeometryEngine{__GEOMETRY__}
struct Surfaces{__WAVES__};
// The rocking wave as it was before 2026-12-18; Smooth must still draw it.
void oldRocking(uint16_t phase,float angle,float amplitude,float angleScale,bool aroundY){
 const float sine=sinf(angle),cosine=cosf(angle);
 for(int x=0;x<RNDR_X;++x)for(int y=0;y<RNDR_Y;++y){
  const float u=x-RNDR_CX,v=y-RNDR_CY,h=GeometryEngine::sineWaveHeight(sqrtf(u*u+v*v),angleScale,phase,amplitude);
  const float along=aroundY?u:v,tipped=along*cosine-h*sine;
  GeometryEngine::drawWuVoxel(lroundf((aroundY?RNDR_CX+tipped:x)*256),lroundf((aroundY?y:RNDR_CY+tipped)*256),
                              lroundf((RNDR_CZ+along*sine+h*cosine)*256),CRGB(255,0,0));
 }
}
int main(){
 const TextureState tex;
 const float extent=min(RNDR_X,RNDR_Y),scale=65536/extent,amplitude=min(RNDR_CZ-.5f,extent*.28f);
 int drift=0; // Float rounding only.
 unsigned least=99999,most=0,filled=0;
 for(int around=0;around<2;++around)for(int tilt=-25;tilt<=25;tilt+=5)for(unsigned p=0;p<65536;p+=1021){
  const float angle=tilt*PI/180;
  clearAll();Surfaces::drawRockingWave(p,angle,amplitude,scale,around,Surfaces::WaveLook::Crisp,tex);
  unsigned lit=0;
  for(auto& a:frame)for(auto& b:a)for(uint8_t v:b){assert(v==0||v==255);lit+=v!=0;}
  least=min(least,lit);most=max(most,lit);filled+=lit>unsigned(RNDR_X*RNDR_Y);
  if(tilt==0)assert(lit==unsigned(RNDR_X*RNDR_Y)); // Level: one light per column.
  for(int c=0;c<CANVAS;++c){ // No empty row inside the sheet.
   bool started=false,gap=false;
   for(int a=0;a<CANVAS;++a){
    bool on=false;
    for(int z=0;z<RNDR_Z;++z)on|=(around?frame[a][c][z]:frame[c][a][z])!=0;
    assert(!(on&&gap));gap|=started&&!on;started|=on;
   }
   assert(started);
  }
  Frame smooth;
  clearAll();Surfaces::drawRockingWave(p,angle,amplitude,scale,around,Surfaces::WaveLook::Smooth,tex);
  memcpy(smooth,frame,sizeof(frame));
  clearAll();oldRocking(p,angle,amplitude,scale,around);
  for(int x=0;x<RNDR_X;++x)for(int y=0;y<RNDR_Y;++y)for(int z=0;z<RNDR_Z;++z)
   drift=max(drift,abs(int(smooth[x][y][z])-int(frame[x][y][z])));
 }
 printf("Largest difference from the old rocking wave: %d/255.\n",drift);
 assert(drift<=2);
 // Smooth radial: the crisp wave's light is the brighter of the two that share it.
 unsigned shared=0;
 for(int axis=0;axis<3;++axis)for(int degrees=0;degrees<360;degrees+=7){
  const int size=axis==AXIS_Z?RNDR_Z:axis==AXIS_Y?RNDR_Y:RNDR_X;
  clearAll();
  GeometryEngine::drawSineWave(size/2.f-1,360,degrees,size/2.f-.5f,axis==AXIS_X?-RNDR_CY:-RNDR_CX,axis==AXIS_Z?-RNDR_CY:-RNDR_CZ,axis,WAVE_RADIAL,tex);
  Frame crisp;memcpy(crisp,frame,sizeof(frame));
  clearAll();Surfaces::drawSmoothRadialWave(uint32_t(degrees)*65536/360,Orientation(axis),tex);
  unsigned total=0,expected=0;
  for(int x=0;x<RNDR_X;++x)for(int y=0;y<RNDR_Y;++y)for(int z=0;z<RNDR_Z;++z){
   if(crisp[x][y][z]){++expected;assert(frame[x][y][z]>=124);}
   else {assert(frame[x][y][z]<=129);shared+=frame[x][y][z]>20;}
   total+=frame[x][y][z];
  }
  assert(expected&&total>expected*248&&total<=expected*255);
 }
 assert(shared>1000);
 printf("%dx%dx16: rocking wave crisp, %u..%u full-brightness lights, no holes; Smooth matches the old rocking wave; radial shares light between layers.\n",CANVAS,CANVAS,least,most);
}
'''
code=code.replace('__GEOMETRY__','\n'.join(function(g,n) for n in ('inline void drawWuVoxel(','inline float sineWaveHeight(','inline void drawSineWave(')))
code=code.replace('__WAVES__','\n'.join(['enum class WaveLook { Crisp, Smooth };',function(s,'static void drawRockingWave('),function(s,'static void drawSmoothRadialWave(')]))
with tempfile.TemporaryDirectory(prefix='cubina-sine-') as tmp:
    path=Path(tmp)/'sine.cpp';path.write_text(code)
    for size in (16,10):
        exe=Path(tmp)/f'sine-{size}'
        subprocess.run(['clang++','-std=c++11','-O2','-fsanitize=address,undefined','-g',f'-DCANVAS={size}',str(path),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
