#!/usr/bin/env python3
"""Production crystal geometry and rasterization on both supported canvases."""
from pathlib import Path
import os, subprocess, tempfile
from render_regression_test import function
from kaleidoscope_test import HARNESS
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'render-board/src'
CHECKS=r'''int main(){
 using namespace GeometryEngine;
 unsigned solids=0,gradients=0;
 for(unsigned i=0;i<100;++i){auto plan=PaletteUtils::getRandomStaticTexturePlan();
  assert(PaletteUtils::fullPool&&!PaletteUtils::dark);assert(plan.color==7);
  solids+=plan.sMode==MODE_SOLID;gradients+=plan.sMode==MODE_SPATIAL_GRADIENT;
 }
 assert(solids==33&&gradients==67);
 PaletteUtils::getRandomStaticTexturePlan(false,true);assert(!PaletteUtils::fullPool&&PaletteUtils::dark);

 // Distinct large landmarks and the existing inward-pointing hemisphere convention.
 assert(ShapeMorphField::keyframe({.9f,.9f,.9f},0)<0);
 assert(ShapeMorphField::keyframe({.9f,.9f,.9f},1)>0);
 assert(ShapeMorphField::keyframe({.9f,0,0},2)<0);
 assert(ShapeMorphField::keyframe({.6f,.6f,0},2)>0);
 assert(ShapeMorphField::keyframe({.8f,0,.95f},3)<0);
 assert(ShapeMorphField::keyframe({.8f,0,.1f},3)>0);
 assert(ShapeMorphField::keyframe({.8f,0,.95f},4)<0);
 assert(ShapeMorphField::keyframe({.8f,0,.1f},4)>0);
 assert(ShapeMorphField::keyframe({.5f,0,.2f},4)<0);
 assert(ShapeMorphField::keyframe({.5f,0,.2f},3)>0);
 ShapeMorph::Settings settings;TextureState texture;
 // The introductory cube is empty at zero, then grows monotonically.
 ShapeMorph::State intro;unsigned previousCount=0;
 for(unsigned k=0;k<=32;++k){clearAll();ShapeMorph::drawFrame(0,settings,intro,texture,nullptr,k/32.f);
  unsigned count=0;for(auto& plane:voxels)for(auto& row:plane)for(auto c:row)count+=lit(c);
  if(!k)assert(count==0);assert(count>=previousCount);previousCount=count;
 }
 assert(previousCount==RNDR_X*RNDR_Y*RNDR_Z);
 assert(ShapeMorph::materialBlend(0,settings)==0&&ShapeMorph::materialBlend(1,settings)==1);
 assert(fabsf(ShapeMorph::materialBlend(.5f,settings)-.5f)<.00001f);
 // Material changes during morph, but the arrived frame equals the new hold.
 TextureState red(0,2,0);ShapeMorph::State fade;fade.current=0;fade.target=2;
 clearAll();ShapeMorph::drawFrame(1.5f,settings,fade,texture,&red);
 auto center=voxels[RNDR_Z/2][RNDR_Y/2][RNDR_X/2];assert(center.r>100&&center.g>100);
 clearAll();ShapeMorph::drawFrame(2.4999f,settings,fade,texture,&red);auto arrived=hashFace();
 ShapeMorph::advance(fade,1);clearAll();ShapeMorph::drawFrame(2.5001f,settings,fade,red,&texture);assert(hashFace()==arrived);
 for(unsigned from=0;from<5;++from){
  bool seen[5]={};
  for(unsigned roll=0;roll<4;++roll){unsigned to=ShapeMorph::nextShape(from,roll);assert(to<5&&to!=from&&!seen[to]);seen[to]=true;}
  for(unsigned to=0;to<5;++to)if(from!=to){
   ShapeMorph::State state;state.current=from;state.target=to;
   for(float t:{0.f,.25f,.499f}){auto p=ShapeMorph::pose(t,settings);assert(p.holding&&p.blend==0);}
   assert(fabsf(ShapeMorph::pose(1.5f,settings).blend-.5f)<.00001f);
   clearAll();ShapeMorph::drawFrame(.1f,settings,state,texture);const auto held=hashFace();
   clearAll();ShapeMorph::drawFrame(.4f,settings,state,texture);assert(hashFace()==held);
   for(unsigned tick=0;tick<=20;++tick){clearAll();ShapeMorph::drawFrame(tick*.125f,settings,state,texture);
    bool full=false;unsigned count=0;
    for(auto& plane:voxels)for(auto& row:plane)for(auto c:row){count+=lit(c);full|=c.g>=250;assert(c.r==0&&c.g==c.b);}
    assert(full&&count>0);
   }
   // Changing the random target at the next hold cannot alter the arrived shape.
   clearAll();ShapeMorph::drawFrame(2.4999f,settings,state,texture);
   CRGB before[RNDR_Z][RNDR_Y][RNDR_X];std::copy(&voxels[0][0][0],&voxels[0][0][0]+RNDR_X*RNDR_Y*RNDR_Z,&before[0][0][0]);
   ShapeMorph::advance(state,1);assert(state.current==to&&state.target!=to&&state.target<5);
   clearAll();ShapeMorph::drawFrame(2.5001f,settings,state,texture);
   for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x){auto a=before[z][y][x],b=voxels[z][y][x];
    assert(abs(int(a.r)-int(b.r))<=1&&abs(int(a.g)-int(b.g))<=1&&abs(int(a.b)-int(b.b))<=1);
   }
  }
 }
 printf("%ux%ux16: five full-size solids, named 0.5s holds, all 20 directed morphs, uniform nonrepeating target selection, stationary material sampling and bounds pass.\n",RNDR_X,RNDR_Y);
}
'''
def main():
    geo=(SRC/'GeometryEngine.h').read_text()
    parts=[function(geo,'struct Point3')+';',function(geo,'struct FractalSample')+';',
           function(geo,'struct ShapeMorphField')+';',
           'template <typename Field, typename Material>\n'+function(geo,'inline unsigned rasterFractalVolume(')]
    harness=HARNESS.split('int main(')[0]
    harness=harness.replace('__GEOMETRY__','\n'.join(parts)).replace('__PATTERNS__',
        '''enum ShaderMode {MODE_SOLID,MODE_SPATIAL_GRADIENT};
uint8_t random8(unsigned limit){static unsigned roll=0;return (roll++)%limit;}
struct TexturePlan{ShaderMode sMode=MODE_SOLID;int palette=0,color=0;};
CRGB blend(CRGB a,CRGB b,uint8_t t){return CRGB((a.r*(255-t)+b.r*t)/255,(a.g*(255-t)+b.g*t)/255,(a.b*(255-t)+b.b*t)/255);}
struct TextureState{int shade;TextureState(int=0,int p=0,float=0):shade(p){} CRGB getColor(uint8_t,uint8_t,uint8_t)const{return shade==2?CRGB(255,0,0):CRGB(0,255,255);}};
struct PaletteUtils{
 static bool fullPool,dark;
 static int getSmartPalette(ShaderMode,bool full,bool allowDark){fullPool=full;dark=allowDark;return 1;}
 static int lastPaletteDescription(){return 7;}
 __STATIC_PICKER__
 static void logTexture(const char*,const TexturePlan&){}
};bool PaletteUtils::fullPool=false;bool PaletteUtils::dark=false;
struct SerialStub{void println(const char*){} template<class... T>void printf(const char*,T...){}} Serial;\n#include "'''+str(SRC/'Easing.h')+'"\n'+function((SRC/'ShapeMorph.h').read_text(),'class ShapeMorph')+';')
    harness=harness.replace('__STATIC_PICKER__',function((SRC/'TextureEngine.h').read_text(),'static TexturePlan getRandomStaticTexturePlan('))
    with tempfile.TemporaryDirectory(prefix='cubina-crystal-') as tmp:
        source=Path(tmp)/'test.cpp';source.write_text(harness+CHECKS)
        for size in (16,10):
            binary=Path(tmp)/str(size)
            subprocess.run([os.environ.get('CXX','clang++'),'-std=c++11','-O2','-fsanitize=address,undefined',f'-DCANVAS={size}',str(source),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)
if __name__=='__main__':main()
