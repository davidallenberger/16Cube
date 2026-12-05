#!/usr/bin/env python3
"""Production spring physics and shared coil rasterization on both canvases."""
from pathlib import Path
import os,subprocess,tempfile
from render_regression_test import function
from kaleidoscope_test import HARNESS
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'render-board/src'
CHECKS=r'''int main(){
 using Body=SpringSculpture::Body;SpringSculpture::Settings settings;Body body(settings,17);
 assert(body.supportFace<4&&body.targetFace>=4);
 unsigned bands[7]={};for(unsigned i=0;i<700;++i)++bands[SpringSculpture::colorBand((i+.5f)/700)];for(unsigned size:bands)assert(size==100);
 unsigned changes=0,compressions=0,bothMoving=0,seen=1u<<body.supportFace,lastLandings=0,lastFace=body.supportFace;uint64_t previous=0;float minimum=1000,maximum=0;
 for(unsigned i=0;i<4800;++i){const auto old0=body.ends[0],old1=body.ends[1];body.step(.025f);
  if(body.landings!=lastLandings){assert((body.supportFace>=4)!=(lastFace>=4));seen|=1u<<body.supportFace;lastFace=body.supportFace;lastLandings=body.landings;}
  if(!body.compressing){assert((body.targetFace>=4)!=(body.supportFace>=4));const auto delta=Body::add(body.landing,body.supportPoint,-1);assert(Body::dot(delta,delta)>=Body::span()*Body::span()*.75f*.75f-.01f);}
  auto contact=body.supportPoint,anchor=body.ends[body.supportEnd];if(body.compressing)assert(fabsf(contact.x-anchor.x)+fabsf(contact.y-anchor.y)+fabsf(contact.z-anchor.z)<.001f);
  if(!body.compressing&&body.phase>.30f&&body.phase<.55f){assert(Body::dot(Body::add(anchor,contact,-1),Body::normal(body.supportFace))>.05f);++bothMoving;}
  for(unsigned end=0;end<2;++end){auto p=body.ends[end],old=end?old1:old0;
   assert(isfinite(p.x)&&p.x>=.64f&&p.x<=RNDR_X-1-.64f&&p.y>=.64f&&p.y<=RNDR_Y-1-.64f&&p.z>=.64f&&p.z<=RNDR_Z-1-.64f);
   assert(sqrtf(Body::dot(Body::add(p,old,-1),Body::add(p,old,-1)))<3.5f);
  }
  const auto axis=Body::unit(Body::add(body.ends[1],body.ends[0],-1));assert(fabsf(Body::dot(axis,body.radial))<.0001f&&fabsf(Body::dot(body.radial,body.radial)-1)<.0001f);
  const auto delta=Body::add(body.ends[1],body.ends[0],-1);const float length=sqrtf(Body::dot(delta,delta));minimum=min(minimum,length);maximum=max(maximum,length);
  if(body.compressing){++compressions;assert(Body::dot(Body::add(body.ends[1-body.supportEnd],anchor,-1),Body::normal(body.supportFace))>=Body::span()*settings.minimumFraction-.01f);}
  for(unsigned k=0;k<=120;++k){auto p=GeometryEngine::bentSpringPoint(body.ends[0],body.ends[1],body.radial,body.bow(),Body::span()*settings.radiusFraction,settings.turns,k/120.f,SpringSculpture::endPlane(body,0),SpringSculpture::endPlane(body,1));
   assert(p.x>=0&&p.x<=RNDR_X-1&&p.y>=0&&p.y<=RNDR_Y-1&&p.z>=0&&p.z<=RNDR_Z-1);}
  if(i%8==0){clearAll();SpringSculpture::draw(body);unsigned count=0;for(auto& plane:voxels)for(auto& row:plane)for(auto c:row)count+=lit(c);assert(count>25);
   auto hash=hashFace();if(i)changes+=hash!=previous;previous=hash;
  }
 }
 assert(body.landings>100&&seen==63&&compressions>300&&maximum>Body::span()*.70f&&minimum<Body::span()*.20f&&changes>550&&bothMoving>500);
 Body a(settings,77),b(settings,77);for(unsigned i=0;i<400;++i)a.step(.025f);for(unsigned i=0;i<600;++i)b.step(1.f/60);
 assert(a.landings==b.landings&&a.supportFace==b.supportFace&&fabsf(a.ends[0].x-b.ends[0].x)<.2f&&fabsf(a.ends[1].z-b.ends[1].z)<.2f);
 printf("%ux%ux16: 120s distant random landings, floor/ceiling alternation, equal wire-color regions, alternating support ends, compression, frame transport and bounded core coil drawing pass; %u landings, length %.1f..%.1f.\n",RNDR_X,RNDR_Y,body.landings,minimum,maximum);
}

'''
def main():
    geo=(SRC/'GeometryEngine.h').read_text()
    parts=[function(geo,'struct Point3')+';',function(geo,'inline void drawSdfLine3D('),
           function(geo,'inline Point3 bentSpringPoint('),'template<class Material>\n'+function(geo,'inline void drawBentCoiledSpring(')]
    harness=HARNESS.split('int main(')[0].replace('int RainbowColors_p=0;', 'int RainbowColors_p=0,LINEARBLEND=0;').replace('ColorFromPalette(int,uint8_t index,uint8_t)', 'ColorFromPalette(int,uint8_t index,uint8_t,int=0)')
    harness=harness.replace('namespace GeometryEngine {__GEOMETRY__}', 'CRGB getVoxel(unsigned x,unsigned y,unsigned z){return voxels[z][y][x];}\nCRGB operator+(CRGB a,CRGB b){return CRGB(min(255,int(a.r)+b.r),min(255,int(a.g)+b.g),min(255,int(a.b)+b.b));}\nnamespace GeometryEngine {__GEOMETRY__}')
    harness=harness.replace('__GEOMETRY__','\n'.join(parts)).replace('__PATTERNS__',
        'uint16_t random16(){return 17;} struct PaletteUtils{static void describePalette(const char*,int){}static void logColor(const char*,const char*){}};\n'+function((SRC/'SpringSculpture.h').read_text(),'class SpringSculpture')+';')
    with tempfile.TemporaryDirectory(prefix='cubina-spring-') as tmp:
        source=Path(tmp)/'test.cpp';source.write_text(harness+CHECKS)
        for size in (16,10):
            binary=Path(tmp)/str(size)
            subprocess.run([os.environ.get('CXX','clang++'),'-std=c++11','-O2','-fsanitize=address,undefined',f'-DCANVAS={size}',str(source),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)
if __name__=='__main__':main()
