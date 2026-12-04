#!/usr/bin/env python3
"""Production spring physics and shared coil rasterization on both canvases."""
from pathlib import Path
import os,subprocess,tempfile
from render_regression_test import function
from kaleidoscope_test import HARNESS
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'render-board/src'
CHECKS=r'''int main(){
 SpringSculpture::Settings settings;SpringSculpture::Body body(settings,17);
 const float startEnergy=body.energy();float low=1000,high=0,side=0;unsigned changes=0;uint64_t previous=0;
 for(unsigned i=0;i<2400;++i){body.step(.025f);
  assert(isfinite(body.top.x)&&isfinite(body.top.y)&&isfinite(body.top.z));
  assert(body.top.z>=body.low&&body.top.z<=body.high);
  low=min(low,body.top.z);high=max(high,body.top.z);side=max(side,fabsf(body.top.x-body.base.x)+fabsf(body.top.y-body.base.y));
  for(unsigned k=0;k<=96;++k){auto p=GeometryEngine::coiledSpringPoint(body.base,body.top,body.coilRadius(),settings.turns,k/96.f);
   assert(p.x>=0&&p.x<=RNDR_X-1&&p.y>=0&&p.y<=RNDR_Y-1&&p.z>=0&&p.z<=RNDR_Z-1);}
  if(i%4==0){clearAll();SpringSculpture::draw(body);unsigned count=0;for(auto& plane:voxels)for(auto& row:plane)for(auto c:row)count+=lit(c);
   assert(count>30);auto hash=hashFace();if(i)changes+=hash!=previous;previous=hash;
  }
 }
 assert(body.kicks>=5&&body.contacts>0&&high-low>(RNDR_Z-1)*.4f&&side>1&&changes>500);
 SpringSculpture::Body settling(settings,17);
 for(unsigned i=0;i<1200;++i)settling.step(.025f,false);
 assert(settling.kicks==0&&settling.energy()<startEnergy*.001f);
 assert(fabsf(settling.top.z-(settling.base.z+settling.rest-settling.gravity/settings.stiffness))<.05f);
 SpringSculpture::Body a(settings,77),b(settings,77);
 for(unsigned i=0;i<400;++i)a.step(.025f);
 for(unsigned i=0;i<600;++i)b.step(1.f/60);
 assert(fabsf(a.top.z-b.top.z)<.2f&&fabsf(a.top.x-b.top.x)<.2f&&a.kicks==b.kicks);
 auto start=GeometryEngine::coiledSpringPoint(body.base,body.top,body.coilRadius(),3,0);
 auto end=GeometryEngine::coiledSpringPoint(body.base,body.top,body.coilRadius(),3,1);
 assert(fabsf(start.z-body.base.z)<.0001f&&fabsf(end.z-body.top.z)<.0001f);
 printf("%ux%ux16: 60s bounded spring dynamics, gravity/settling, wall/floor contacts, kicks, time-step consistency and actual core coil drawing pass; height %.1f..%.1f.\n",RNDR_X,RNDR_Y,low,high);
}
'''
def main():
    geo=(SRC/'GeometryEngine.h').read_text()
    parts=[function(geo,'struct Point3')+';',function(geo,'inline void drawSdfLine3D('),
           function(geo,'inline Point3 coiledSpringPoint('),
           'template<class Material>\n'+function(geo,'inline void drawCoiledSpring(')]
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
