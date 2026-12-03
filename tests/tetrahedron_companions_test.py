#!/usr/bin/env python3
"""Production tetrahedron sequence and corner-pyramid geometry on both canvases."""
from pathlib import Path
import subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from render_regression_test import function
s=(ROOT/'render-board/src/Shapes.h').read_text();g=(ROOT/'render-board/src/GeometryEngine.h').read_text()
geometry='\n'.join([function(g,'struct Point3')+';',function(g,'inline uint8_t getCoverage('),function(g,'inline void drawTetrahedron('),function(g,'struct FractalSample')+';',function(g,'enum class CornerPyramidMode')+';',function(g,'inline FractalSample tetrahedronCornerPyramidField('),function(g,'inline uint8_t tetrahedronCornerPyramidWireCoverage(')])
sequence=function(s,'namespace ShapeTiming')+'\n'+function(s,'namespace TetrahedronCompanions')
code=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
using std::min;using std::max;
template<class T>T constrain(T x,T a,T b){return min(b,max(a,x));}
constexpr float PI=3.141592653589793f;
constexpr unsigned RNDR_X=CANVAS,RNDR_Y=CANVAS,RNDR_Z=16;
constexpr float RNDR_CX=(RNDR_X-1)*.5f,RNDR_CY=(RNDR_Y-1)*.5f,RNDR_CZ=(RNDR_Z-1)*.5f;
struct CRGB{enum Named{Black};uint8_t r=0,g=0,b=0;CRGB(){}CRGB(Named){}CRGB(int a,int c,int d):r(a),g(c),b(d){}void nscale8(uint8_t v){r=r*v/255;g=g*v/255;b=b*v/255;}};
struct TextureState{CRGB getColor(unsigned,unsigned,unsigned)const{return {255,0,0};}};
enum RenderMode{RENDER_SOLID,RENDER_SHELL,RENDER_WIREFRAME};
CRGB voxels[RNDR_Z][RNDR_Y][RNDR_X];
void setVoxel(unsigned x,unsigned y,unsigned z,CRGB c){assert(x<RNDR_X&&y<RNDR_Y&&z<RNDR_Z);voxels[z][y][x]=c;}
int16_t sin16(uint16_t p){return lroundf(sinf(p*2*PI/65536)*32767);}
int16_t cos16(uint16_t p){return sin16(uint16_t(p+16384));}
namespace GeometryEngine{__GEOMETRY__}
__SEQUENCE__
enum ShapeType{SHAPE_BOX,SHAPE_TETRAHEDRON,SHAPE_OCTAHEDRON};
enum ShaderMode{MODE_SOLID};using CRGBPalette16=int;
unsigned dieRoll=0,dieCalls=0,classicCalls=0,companionCalls=0;
RenderMode receivedMode=RENDER_SOLID;bool receivedFill=false;
GeometryEngine::CornerPyramidMode receivedPyramids=GeometryEngine::CornerPyramidMode::FourCorners;
uint8_t random8(uint8_t bound){assert(bound==3);++dieCalls;return dieRoll;}
struct SerialStub{template<class... Args>void printf(const char*,Args...) {}}Serial;
struct DirectorHarness{
 struct ShapeConfig{int drawFunc;float expandMaxRadius;};
 static ShapeConfig getShapeConfig(ShapeType){return {0,7.5f};}
 static int applyShapeColorHacks(ShapeType,int p,ShaderMode){return p;}
 static RenderMode applyShapeRenderHacks(ShapeType,RenderMode mode){return mode;}
 template<class... Args>static void animateExpandingCollapsingBoxInternal(Args...){}
 template<class... Args>static void animateExpandingCollapsingBase(Args...){++classicCalls;}
 static void animateTetrahedronCompanionsInternal(uint32_t,RenderMode mode,ShaderMode,uint32_t,int,float,bool,bool fill,
                                                 GeometryEngine::CornerPyramidMode pyramids){
  ++companionCalls;receivedMode=mode;receivedFill=fill;receivedPyramids=pyramids;
 }
 __DIRECTOR__
};
int main(){
 for(RenderMode mode:{RENDER_SOLID,RENDER_WIREFRAME})for(unsigned roll=0;roll<3;++roll){
  dieRoll=roll;dieCalls=classicCalls=companionCalls=0;
  DirectorHarness::animateExpandingCollapsing(SHAPE_TETRAHEDRON,1000,mode,0,MODE_SOLID);
  assert(dieCalls==1&&classicCalls==(roll==0)&&companionCalls==(roll!=0));
  if(roll){assert(receivedMode==mode&&receivedFill==(roll==2));
   assert((receivedPyramids==GeometryEngine::CornerPyramidMode::EightCorners)==(roll==2));}
 }

 const uint32_t speedMs=50;
 const float seconds=.75f,baseCycle=3.6f*seconds+.15f;
 assert(ShapeTiming::expansionHoldMs(50)==150&&ShapeTiming::expansionHoldMs(25)==75);
 // The peak pause matches classic expansion: 3*speedMs, not 320 ms.
 assert(TetrahedronCompanions::sample(1.50f+.149f,seconds,50,false).stage==2);
 assert(TetrahedronCompanions::sample(1.50f+.151f,seconds,50,false).stage==3);
 assert(TetrahedronCompanions::sample(2.10f+.149f,seconds,50,true).stage==3);
 assert(TetrahedronCompanions::sample(2.10f+.151f,seconds,50,true).stage==4);
 // Only Companions has the new center-full pause before side growth.
 auto waiting=TetrahedronCompanions::sample(seconds+.149f,seconds,50,false);
 auto growing=TetrahedronCompanions::sample(seconds+.151f,seconds,50,false);
 assert(waiting.main==1&&waiting.companions==0&&growing.companions>0);
 assert(TetrahedronCompanions::sample(seconds+.1f,seconds,50,true).main<1);
 for(bool sequential:{false,true}){
  const float cycle=baseCycle+(sequential?0:.15f);
  bool seen[5]={};
  for(unsigned tick=0;tick<14000;++tick){auto f=TetrahedronCompanions::sample(tick*.001f,seconds,speedMs,sequential);
   assert(f.main>=-.00001f&&f.main<=1.00001f&&f.companions>=-.00001f&&f.companions<=1.00001f);
   seen[f.stage]=true;assert(f.eight==0);
   if(sequential){
    assert(f.main==0||f.companions==0); // Center and pyramids never coexist.
    if(f.stage<2)assert(f.companions==0);else assert(f.main==0);
    if(f.stage==3)assert(f.companions==1);
   }else{
    if(f.stage>=1&&f.stage<=3)assert(f.main==1);
    if(f.stage==2)assert(f.companions==1);
    if(f.stage==0||f.stage==4)assert(f.companions==0);
   }
  }
  for(bool stage:seen)assert(stage);
  assert(!TetrahedronCompanions::sample(cycle-.001f,seconds,speedMs,sequential).inverted);
  assert(TetrahedronCompanions::sample(cycle+.001f,seconds,speedMs,sequential).inverted);
 }
 bool sawFour=false,sawEight=false;
 for(unsigned tick=0;tick<14000;++tick){
  const float t=tick*.001f;
  auto f=TetrahedronCompanions::sample(t,seconds,speedMs,true,true);
  auto baseline=TetrahedronCompanions::sample(t,seconds,speedMs,true,false);
  assert(f.main==baseline.main&&f.stage==baseline.stage&&f.inverted==baseline.inverted);
  assert((f.main>0)+(f.companions>0)+(f.eight>0)<=1);
  if(f.inverted){assert(f.eight==baseline.companions&&f.companions==0);sawEight|=f.eight>0;}
  else{assert(f.companions==baseline.companions&&f.eight==0);sawFour|=f.companions>0;}
 }
 assert(sawFour&&sawEight);
 const float radius=RNDR_X==16?7.5f:4.f,aspect=RNDR_CZ/RNDR_CX;
 // Eight-corner growth starts at all outer tips and surrounds an octahedral
 // central opening at full size.
 for(int x:{-1,1})for(int y:{-1,1})for(int z:{-1,1}){
  using Mode=GeometryEngine::CornerPyramidMode;
  GeometryEngine::Point3 corner{x*radius,y*radius,z*radius*aspect};
  auto inward=GeometryEngine::tetrahedronCornerPyramidField(corner,radius,.25f,false,aspect,Mode::EightCorners);
  assert(inward.distance<=.0001f);
  for(unsigned sample=0;sample<33;++sample){
   GeometryEngine::Point3 p{corner.x*sample/32,corner.y*sample/32,corner.z*sample/32};
   auto a=GeometryEngine::tetrahedronCornerPyramidField(p,radius,1,false,aspect,Mode::EightCorners);
   const float l1=fabsf(p.x)+fabsf(p.y)+fabsf(p.z/aspect);
   assert((a.distance<=.0001f)==(l1>=radius-.0001f));
  }
 }

 TextureState tex;
 for(unsigned inverted=0;inverted<2;++inverted){
  for(auto& p:voxels)for(auto& r:p)for(auto& c:r)c=CRGB();
  GeometryEngine::drawTetrahedron(RNDR_CX,RNDR_CY,RNDR_CZ,radius,RENDER_SOLID,tex,0,0,inverted?90:0,true,aspect);
  // Four alternate corner vertices belong to the main tetrahedron; the
  // other four are empty and available to the companion tips.
  unsigned used=0,unused=0;
  for(int x:{-1,1})for(int y:{-1,1})for(int z:{-1,1}){
   // Probe one voxel inward: cuboid vertices lie between LEDs, and rounding
   // outward is not a reliable coverage test of a mathematical corner.
   const float probe=radius-1;
   unsigned px=lroundf(RNDR_CX+x*probe),py=lroundf(RNDR_CY+y*probe),pz=lroundf(RNDR_CZ+z*probe*aspect);
   bool expected=x*y*z==(inverted?-1:1);bool lit=voxels[pz][py][px].r>0;
   assert(lit==expected);used+=lit;unused+=!lit;
  }
  assert(used==4&&unused==4);
  // Wireframe preserves edges but does not paint the interiors of faces.
  for(auto mode:{GeometryEngine::CornerPyramidMode::FourCorners,GeometryEngine::CornerPyramidMode::EightCorners}){
   const float sx=inverted?1.f:-1.f;
   GeometryEngine::Point3 corner{sx*radius,-radius,-radius*aspect};
   GeometryEngine::Point3 face{sx*radius/3,-radius/3,-radius*aspect/3};
   assert(GeometryEngine::tetrahedronCornerPyramidWireCoverage(corner,radius,1,inverted,aspect,mode)==255);
   assert(GeometryEngine::tetrahedronCornerPyramidWireCoverage(face,radius,1,inverted,aspect,mode)==0);
  }
  // Full corner pyramids exactly complement the central tetrahedron in
  // its box; the previous regular companions do not have this property.
  for(unsigned iz=0;iz<17;++iz)for(unsigned iy=0;iy<17;++iy)for(unsigned ix=0;ix<17;++ix){
   const float x=-radius+2*radius*ix/16,y=-radius+2*radius*iy/16,z=-radius+2*radius*iz/16;
   const float q=inverted?-x:x;
   const float face=max(max(-q-y-z,-q+y+z),max(q-y+z,q+y-z));
   const auto full=GeometryEngine::tetrahedronCornerPyramidField({x,y,z*aspect},radius,1,inverted,aspect);
   assert(face<=radius+.0001f||full.distance<=.0001f);
   if(face<radius-.0001f)assert(full.distance>0);
   if(face>radius+.0001f)assert(full.distance<=.0001f);
   float previous=1e9f;
   for(float progress:{.25f,.5f,.75f,1.f}){float d=GeometryEngine::tetrahedronCornerPyramidField({x,y,z*aspect},radius,progress,inverted,aspect).distance;
    assert(d<=previous+.0001f);previous=d;}
  }

 }
 printf("%u canvas: three-way classic dispatch, filled/wireframe selection, companion/alternating sequences and exact gap geometry pass.\n",RNDR_X);
}
'''.replace('__GEOMETRY__',geometry).replace('__SEQUENCE__',sequence).replace('__DIRECTOR__',function(s,'static void animateExpandingCollapsing(ShapeType shape, uint32_t durationMs, RenderMode rMode, CRGBPalette16 pal'))
with tempfile.TemporaryDirectory(prefix='tetra-companions-') as tmp:
 p=Path(tmp)/'test.cpp';p.write_text(code)
 for size in (16,10):
  exe=str(Path(tmp)/str(size));subprocess.run(['c++','-std=c++11','-fsanitize=address,undefined',f'-DCANVAS={size}',str(p),'-o',exe],check=True);subprocess.run([exe],check=True)
