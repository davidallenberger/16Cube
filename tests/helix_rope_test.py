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
 // DNA Spiral Smooth, one 20 ms desktop frame at a time through many turns.
 // The original's missing rung switches lights fully on or off in one frame.
 const float D=7.5f,twist=2*float(M_PI)/12.8f,step=20*.002f*.85f*1.75f;
 float jump=0,dimmest=1;double inside=0,outside=0;unsigned least=4096,most=0,columns=256;
 static float before[16][16][16];
 for(int f=0;f<600;++f){
  const float turn=fmodf(f*step,2*float(M_PI)),climb=fmodf(f*step/twist,4);unsigned lit=0,used=0;
  float peak[16][2]={};
  for(int x=-3;x<19;++x)for(int y=-3;y<19;++y){
   const float dx=x-7.5f,dy=y-7.5f,r=sqrtf(dx*dx+dy*dy),place=atan2f(dx,dy),reach=StreamerGeometry::dnaReach(place);
   const bool in=x>=0&&x<16&&y>=0&&y<16;bool any=false;
   for(int z=0;z<16;++z){
    const float miss=place-turn-z*twist;
    if(r>5){const float strand=StreamerGeometry::dnaLevel(r,D,reach,miss,twist,0); // Height 0: no rung.
     (in?inside:outside)+=strand;float&p=peak[z][cosf(miss)>0];if(in)p=std::max(p,strand);}
    if(!in)continue;
    const float v=StreamerGeometry::dnaLevel(r,D,reach,miss,twist,z+climb);
    if(f)jump=std::max(jump,fabsf(v-before[x][y][z]));
    before[x][y][z]=v;if(v>.04f){++lit;any=true;}
   }
   used+=any;
  }
  for(auto&layer:peak)for(float p:layer)dimmest=std::min(dimmest,p);
  least=std::min(least,lit);most=std::max(most,lit);columns=std::min(columns,used);
 }
 const double cut=outside/(inside+outside);
 printf("DNA Spiral Smooth: %u..%u lights in at least %u of 256 columns, strands at least %.0f%% bright in every layer, %.0f%% cut off by the faces, largest change in one frame %.0f%%.\n",least,most,columns,100*dimmest,100*cut,100*jump);
 assert(dimmest>.7f&&most<1050&&columns>230&&cut<.05&&jump<.6f);
}
"""
with tempfile.TemporaryDirectory(prefix='cubina-helix-') as tmp:
    path=Path(tmp)/'h.cpp';path.write_text(code);exe=Path(tmp)/'h'
    subprocess.run(['clang++','-std=c++11','-O2','-fsanitize=address,undefined','-g',str(path),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
