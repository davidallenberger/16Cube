#!/usr/bin/env python3
"""What The Helix Smooth: the rope's distance math against a finely sampled curve."""
from pathlib import Path
import subprocess,tempfile
SRC=Path(__file__).resolve().parents[1]/'render-board/src'
body=(SRC/'StreamerGeometry.h').read_text();body=body[body.index('namespace StreamerGeometry'):]
code=r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
constexpr int RNDR_X=16,RNDR_Y=16,RNDR_Z=16;
"""+body+r"""
int main(){
 const float R=6.5f,thickness=1.5f,full=3*float(M_PI)/8;float worst=0;
 for(float twist:{0.f,.05f,.3f,.7f,full,-full})for(float rot:{0.f,1.1f,2.9f}){
  float previousMin=1;
  for(int z=0;z<16;++z){float peak=0;
   for(int x=0;x<16;++x)for(int y=0;y<16;++y){
    const float dx=x-7.5f,dy=y-7.5f,r=sqrtf(dx*dx+dy*dy);
    if(fabsf(r-R)>=thickness)continue;
    const float got=StreamerGeometry::helixDistance(r,R,atan2f(dy,dx)-rot-(z-8)*twist,twist);
    float best=1e9f;
    for(float s=-3;s<=3;s+=.01f){const float a=rot+(z+s-8)*twist;
     best=std::min(best,(dx-R*cosf(a))*(dx-R*cosf(a))+(dy-R*sinf(a))*(dy-R*sinf(a))+s*s);}
    best=sqrtf(best);
    const float a=std::min(1.f,std::max(0.f,thickness-got)),b=std::min(1.f,std::max(0.f,thickness-best));
    worst=std::max(worst,fabsf(a-b));peak=std::max(peak,a);
   }
   previousMin=std::min(previousMin,peak);
  }
  assert(previousMin>.75f); // A bright light in every layer: the rope never breaks.
 }
 printf("What The Helix Smooth: brightness within %.1f%% of the exact curve, rope unbroken in every layer.\n",100*worst);
 assert(worst<.03f);
}
"""
with tempfile.TemporaryDirectory(prefix='cubina-helix-') as tmp:
    path=Path(tmp)/'h.cpp';path.write_text(code);exe=Path(tmp)/'h'
    subprocess.run(['clang++','-std=c++11','-O2','-fsanitize=address,undefined','-g',str(path),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
