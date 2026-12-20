#!/usr/bin/env python3
"""What The Helix and DNA Spiral Smooth: rope distance math, whole strands, no jumps."""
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
 printf("What The Helix: brightness within %.1f%% of the exact curve, rope unbroken in every layer.\n",100*worst);
 assert(worst<.03f);
 // DNA Spiral Smooth, one BurnCube frame (33 ms) at a time through many turns.
 // The old card's missing rung switches lights fully on or off in one frame.
 const float twist=2*float(M_PI)/12.8f,step=33*.002f*.425f;
 float jump=0,dimmest=1,outside=0;unsigned least=4096,most=0;
 static float before[16][16][16];
 for(int f=0;f<900;++f){
  const float turn=fmodf(f*step,2*float(M_PI)),climb=fmodf(f*step/twist,4);unsigned lit=0;
  for(int z=0;z<16;++z)for(int strand=0;strand<2;++strand){
   const float a=turn+z*twist+strand*float(M_PI);
   float peak=0; // Rung height 0 is the missing rung: the strand alone.
   for(int x=lroundf(7.5f+R*sinf(a))-1,i=0;i<9;++i){
    const float dx=x+i%3-7.5f,dy=lroundf(7.5f+R*cosf(a))-1+i/3-7.5f;
    if(fabsf(dx)<8&&fabsf(dy)<8)peak=std::max(peak,StreamerGeometry::dnaLevel(sqrtf(dx*dx+dy*dy),R,atan2f(dx,dy)-turn-z*twist,twist,0));
   }
   dimmest=std::min(dimmest,peak);
  }
  for(int x=-2;x<18;++x)for(int y=-2;y<18;++y)for(int z=0;z<16;++z){
   const float dx=x-7.5f,dy=y-7.5f;
   const float v=StreamerGeometry::dnaLevel(sqrtf(dx*dx+dy*dy),R,atan2f(dx,dy)-turn-z*twist,twist,z+climb);
   if(x<0||x>15||y<0||y>15){outside=std::max(outside,v);continue;}
   if(f)jump=std::max(jump,fabsf(v-before[x][y][z]));
   before[x][y][z]=v;lit+=v>.04f;
  }
  least=std::min(least,lit);most=std::max(most,lit);
 }
 printf("DNA Spiral Smooth: %u..%u lights, strand at least %.0f%% bright in every layer, largest change in one frame %.0f%%, cut off outside %.0f%%.\n",least,most,100*dimmest,100*jump,100*outside);
 assert(dimmest>.6f&&most<900&&jump<.35f&&outside<.01f);
}
"""
with tempfile.TemporaryDirectory(prefix='cubina-helix-') as tmp:
    path=Path(tmp)/'h.cpp';path.write_text(code);exe=Path(tmp)/'h'
    subprocess.run(['clang++','-std=c++11','-O2','-fsanitize=address,undefined','-g',str(path),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
