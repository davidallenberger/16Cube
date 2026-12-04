#!/usr/bin/env python3
"""Production warped torus: material transport, bounds and LED connectivity."""
from pathlib import Path
import os, subprocess, tempfile
from render_regression_test import function
from kaleidoscope_test import HARNESS
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'render-board/src'
CHECKS=r'''unsigned connected(unsigned threshold){
 bool seen[RNDR_Z][RNDR_Y][RNDR_X]={};unsigned queue[RNDR_X*RNDR_Y*RNDR_Z],head=0,tail=0,total=0;
 for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x){auto c=voxels[z][y][x];
  if(max(c.r,max(c.g,c.b))<threshold)continue;++total;
  if(!tail){queue[tail++]=(z*RNDR_Y+y)*RNDR_X+x;seen[z][y][x]=true;}
 }
 assert(total>0);
 while(head<tail){unsigned id=queue[head++],x=id%RNDR_X,y=(id/RNDR_X)%RNDR_Y,z=id/(RNDR_X*RNDR_Y);
  const int offsets[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
  for(auto& off:offsets){int xx=x+off[0],yy=y+off[1],zz=z+off[2];
   if(xx<0||yy<0||zz<0||xx>=RNDR_X||yy>=RNDR_Y||zz>=RNDR_Z||seen[zz][yy][xx])continue;
   auto c=voxels[zz][yy][xx];if(max(c.r,max(c.g,c.b))<threshold)continue;
   seen[zz][yy][xx]=true;queue[tail++]=(zz*RNDR_Y+yy)*RNDR_X+xx;
  }
 }
 if(tail!=total)fprintf(stderr,"disconnected %u/%u at threshold %u\n",tail,total,threshold);
 assert(tail==total);return total;
}
int main(){
 using namespace GeometryEngine;
 const float half=min(RNDR_CX,min(RNDR_CY,RNDR_CZ));
 unsigned minimum=100000,maximum=0;uint64_t first=0;unsigned changes=0;
 for(unsigned tick=0;tick<320;++tick){float time=tick*.25f;LiquidSculptureField field(time,half);
  // Inverse transport retains every material point and its rainbow identity.
  for(unsigned i=0;i<32;++i)for(unsigned j=0;j<8;++j){
   float a=i*TWO_PI/32,b=(j+.5f)*PI/8;
   Point3 q{LiquidSculptureField::Radius*sinf(b)*cosf(a),LiquidSculptureField::Radius*sinf(b)*sinf(a),LiquidSculptureField::Radius*cosf(b)};
   Point3 p=field.worldPoint(q),back=field.materialPoint(p);
   assert(fabsf(q.x-back.x)<.001f&&fabsf(q.y-back.y)<.001f&&fabsf(q.z-back.z)<.001f);
   assert(max(fabsf(p.x),max(fabsf(p.y),fabsf(p.z)))<=half-.349f);
   auto sample=field(p);assert(fabsf(sample.distance)<.001f);
   float hue=LiquidSculptureField::materialHue(q);float delta=fmodf(fabsf(sample.orbitTrap-hue),256.f);assert(min(delta,256-delta)<1.f);
  }
  clearAll();LiquidSculpture::drawFrame(time);
  auto count=connected(1);connected(96);
  minimum=min(minimum,count);maximum=max(maximum,count);
  if(!tick)first=hashFace();else changes+=hashFace()!=first;
 }
 assert(changes==319&&minimum>100&&maximum<RNDR_X*RNDR_Y*RNDR_Z*9/10);
 printf("%ux%ux16: 80s of connected core/AA voxels, invertible deformation, bounded surface and persistent rainbow material pass (lit %u..%u).\n",RNDR_X,RNDR_Y,minimum,maximum);
}
'''
def main():
    geometry=(SRC/'GeometryEngine.h').read_text()
    parts=[function(geometry,'struct Point3')+';',function(geometry,'struct FractalSample')+';',
           function(geometry,'struct TumbleRotation')+';',function(geometry,'struct LiquidSculptureField')+';',function(geometry,'inline unsigned keepLargestVoxelComponent('),
           'template <typename Field, typename Material>\n'+function(geometry,'inline unsigned rasterFractalVolume(')]
    harness=HARNESS.split('int main(')[0].replace('int RainbowColors_p=0;', 'int RainbowColors_p=0,LINEARBLEND=0;').replace('ColorFromPalette(int,uint8_t index,uint8_t)', 'ColorFromPalette(int,uint8_t index,uint8_t,int=0)')
    harness=harness.replace('namespace GeometryEngine {__GEOMETRY__}', 'CRGB getVoxel(unsigned x,unsigned y,unsigned z){return voxels[z][y][x];}\nnamespace GeometryEngine {__GEOMETRY__}')
    harness=harness.replace('__GEOMETRY__','\n'.join(parts)).replace('__PATTERNS__',
        'constexpr unsigned SHARED_APP_MEMORY_BYTES=8192;uint8_t liquidScratch[8192];uint8_t* SharedAppMemory=liquidScratch;\nstruct PaletteUtils{static void describePalette(const char*,int){}static void logColor(const char*,const char*){}};\n'+function((SRC/'LiquidSculpture.h').read_text(),'class LiquidSculpture')+';')
    with tempfile.TemporaryDirectory(prefix='cubina-liquid-') as tmp:
        source=Path(tmp)/'test.cpp';source.write_text(harness+CHECKS)
        for size in (16,10):
            binary=Path(tmp)/str(size)
            subprocess.run([os.environ.get('CXX','clang++'),'-std=c++11','-O2','-fsanitize=address,undefined',f'-DCANVAS={size}',str(source),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)
if __name__=='__main__':main()
