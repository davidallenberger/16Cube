#!/usr/bin/env python3
"""Production particle reformation: arena bounds, carried color and smooth arrival."""
from pathlib import Path
import os, subprocess, tempfile
from render_regression_test import function
from kaleidoscope_test import HARNESS
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'render-board/src'
CHECKS=r'''
int main(){
 using namespace GeometryEngine;
 const auto purple=PaletteUtils::fullValue(CRGB(60,0,120));assert(purple.r==127&&purple.g==0&&purple.b==255);
 assert(PaletteUtils::fullValue(CRGB(0,0,0))==CRGB(0,0,0));

 // Compact ballistic particles fill the arena without a root/color grouping.
 static_assert(SculptureBurst::Count==170&&SculptureBurst::MemoryBytes==6800,"Compact burst budget");
 std::fill(scratch,scratch+sizeof(scratch),0xA5);
 {SculptureBurst::Motion burst;CRGB colors[SculptureBurst::Count];Point3 previous[SculptureBurst::Count];
  for(unsigned i=0;i<SculptureBurst::Count;++i){colors[i]=burst.grains[i].color;previous[i]=burst.displayed(i);}
  unsigned arrivals=0;bool lastHold=true;
  for(unsigned tick=0;tick<2400;++tick){burst.step(.025f);
   for(unsigned i=0;i<SculptureBurst::Count;++i){const auto p=burst.displayed(i),q=previous[i];const auto& g=burst.grains[i];
    assert(p.x>=0&&p.x<RNDR_X&&p.y>=0&&p.y<RNDR_Y&&p.z>=0&&p.z<RNDR_Z&&g.color==colors[i]&&max(g.color.r,max(g.color.g,g.color.b))==255);
    float d=sqrtf((p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y)+(p.z-q.z)*(p.z-q.z));assert(d<3);
    if(burst.holding&&lastHold)assert(d==0);if(burst.holding&&!lastHold)assert(d<.15f);
    previous[i]=p;}
   if(burst.holding&&!lastHold)++arrivals;
   if(!burst.holding&&lastHold){const auto v=burst.grains[0].motion.velocity,w=burst.grains[1].motion.velocity;
    assert(fabsf(v.x-w.x)+fabsf(v.y-w.y)+fabsf(v.z-w.z)>1);}
   lastHold=burst.holding;
   if(tick%8==0){clearAll();burst.draw();unsigned count=0;for(auto& p:voxels)for(auto& r:p)for(auto c:r)count+=lit(c);assert(count>25);}
   for(unsigned i=SculptureBurst::MemoryBytes;i<sizeof(scratch);++i)assert(scratch[i]==0xA5);
  }
  assert(arrivals>=19);
  printf("%ux%ux16: Burst, 170 independent sparks, 60s, smooth settling, Wu coverage and 6800-byte arena pass.\n",RNDR_X,RNDR_Y);
 }
 // A fractional spark distributes coverage instead of making eight full cores.
 clearAll();drawWuVoxel(384,384,384,CRGB(255,0,0),true);
 unsigned total=0;for(auto& p:voxels)for(auto& r:p)for(auto c:r){assert(c.r<=32);total+=c.r;}assert(total>200&&total<=255);
 clearAll();drawWuVoxel(256,256,256,CRGB(255,0,0));drawWuVoxel(256,256,256,CRGB(0,0,255));assert(voxels[1][1][1].r>240&&voxels[1][1][1].b>240); // Existing additive default.

}
'''
def main():
    geo=(SRC/'GeometryEngine.h').read_text();engine=(SRC/'ParticleEngine.h').read_text()
    parts=[function(geo,'struct '+n)+';' for n in ('Point3','FractalSample','TumbleRotation','StirredMaterialField')]
    parts+=[function(geo,'inline void drawWuVoxel('),'template<class Plot>\n'+function(geo,'inline void rasterSphere(')]
    harness=HARNESS.split('int main(')[0].replace('constexpr unsigned RNDR_X', 'constexpr int RNDR_X')
    harness=harness.replace('void nscale8', 'static const CRGB Black;bool operator==(CRGB c)const{return r==c.r&&g==c.g&&b==c.b;}CRGB operator+(CRGB c)const{return {min(255,int(r)+c.r),min(255,int(g)+c.g),min(255,int(b)+c.b)};}void nscale8')
    harness=harness.replace('int RainbowColors_p=0;', 'const CRGB CRGB::Black{};int RainbowColors_p=0,LINEARBLEND=0;')
    harness=harness.replace('ColorFromPalette(int,uint8_t index,uint8_t)', 'ColorFromPalette(int,uint8_t index,uint8_t,int=0)')
    harness=harness.replace('namespace GeometryEngine {__GEOMETRY__}', 'CRGB getVoxel(unsigned x,unsigned y,unsigned z){return voxels[z][y][x];}\nnamespace GeometryEngine {__GEOMETRY__}')
    engine_parts=[function(engine,'struct Motion')+';', 'template<class Item>\n'+function(engine,'class ParticlePool')+';', 'template<class Item>constexpr int ParticlePool<Item>::capacity;', function(engine,'inline void advance(Motion&'), function(engine,'enum class Side')+';', function(engine,'inline bool resolveSide('), function(engine,'enum class ParticleBlend')+';', function(engine,'inline void drawBall(')]
    support='#include <new>\nconstexpr unsigned SHARED_APP_MEMORY_BYTES=8192;alignas(16) uint8_t scratch[8256];uint8_t* SharedAppMemory=scratch;\nstruct PaletteUtils{__FULL_VALUE__static void describePalette(const char*,int){}static void logColor(const char*,const char*){}};\n'
    support=support.replace('__FULL_VALUE__',function((SRC/'TextureEngine.h').read_text(),'static CRGB fullValue('))
    support+='namespace ParticleEngine{using GeometryEngine::Point3;'+ '\n'.join(engine_parts)+'}\n'
    harness=harness.replace('__GEOMETRY__','\n'.join(parts)).replace('__PATTERNS__',support+function((SRC/'SculptureBurst.h').read_text(),'class SculptureBurst')+';')
    with tempfile.TemporaryDirectory(prefix='cubina-reform-') as tmp:
        source=Path(tmp)/'test.cpp';source.write_text('#include "'+str(SRC/'Easing.h')+'"\n'+harness+CHECKS)
        for size in (16,10):
            binary=Path(tmp)/str(size)
            subprocess.run([os.environ.get('CXX','clang++'),'-std=c++11','-O2','-fsanitize=address,undefined',f'-DCANVAS={size}',str(source),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)
if __name__=='__main__':main()
