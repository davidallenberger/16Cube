#!/usr/bin/env python3
"""SoftPoint: anti-aliased points and balls that stay bright (Black Hole, Drift Rose, Chunchun Thick)."""
from pathlib import Path
import subprocess,tempfile
SRC=Path(__file__).resolve().parents[1]/'render-board/src'
body=(SRC/'SoftPoint.h').read_text();body=body[body.index('namespace SoftPoint'):]
code=r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
using std::min;using std::max;
constexpr int RNDR_X=CANVAS,RNDR_Y=CANVAS,RNDR_Z=16;
struct CRGB{uint8_t r,g,b;CRGB(int a=0,int c=0,int d=0):r(a),g(c),b(d){}void nscale8(uint8_t v){r=r*v/255;g=g*v/255;b=b*v/255;}};
CRGB operator+(CRGB a,CRGB b){return CRGB(min(255,a.r+b.r),min(255,a.g+b.g),min(255,a.b+b.b));}
CRGB frame[RNDR_X][RNDR_Y][RNDR_Z];
CRGB getVoxel(int x,int y,int z){assert(x>=0&&x<RNDR_X&&y>=0&&y<RNDR_Y&&z>=0&&z<RNDR_Z);return frame[x][y][z];}
void setVoxel(int x,int y,int z,CRGB c){getVoxel(x,y,z);frame[x][y][z]=c;}
"""+body+r"""
unsigned lit,peak;
void count(){lit=peak=0;for(auto& a:frame)for(auto& b:a)for(auto& c:b){lit+=c.r>0;peak=max(peak,unsigned(c.r));}}
void clear(){for(auto& a:frame)for(auto& b:a)for(auto& c:b)c=CRGB();}
int main(){
 const CRGB red(255,0,0);
 clear();SoftPoint::draw(3,4,5,red);count();
 assert(lit==1&&frame[3][4][5].r==255); // Exactly on a light: that light only.
 float boosted=0,plain=0;unsigned samples=0;
 for(float x=0;x<=RNDR_X-1;x+=.37f)for(float y=0;y<=RNDR_Y-1;y+=.41f)for(float z=0;z<=15;z+=.43f){
  clear();SoftPoint::draw(x,y,z,red);count();
  assert(peak==255&&lit<=8&&frame[int(x+.5f)][int(y+.5f)][int(z+.5f)].r>=254);
  clear();SoftPoint::draw(x,y,z,red,.35f,true);count();boosted+=peak;
  clear();SoftPoint::draw(x,y,z,red,0,true);count();plain+=peak;++samples;
  clear();SoftPoint::drawBall(x,y,z,1.2f,red);count();
  assert(peak>=210&&lit<=33); // Centered between eight lights, the nearest is 0.87 away: 83%.
 }
 assert(plain/samples<125&&boosted/samples>1.25f*plain/samples&&boosted/samples<200);
 clear();SoftPoint::draw(-.4f,RNDR_Y-.6f,15.4f,red);SoftPoint::drawBall(-.5f,0,15.5f,1.2f,red); // Edges stay in bounds.
 clear();frame[3][4][5]=CRGB(0,200,0);
 SoftPoint::plot(3,4,5,red,.5f);assert(frame[3][4][5].g==200&&frame[3][4][5].r==0); // The brighter light wins.
 SoftPoint::plot(3,4,5,red,.5f,true);assert(frame[3][4][5].g==200&&frame[3][4][5].r>120); // Or they add up.
 printf("%dx%dx16: soft points keep a full-color light; brightest light averages %.0f%% plain, %.0f%% at boost 0.35; balls at least 82%% and in bounds.\n",
        CANVAS,CANVAS,plain/samples/2.55f,boosted/samples/2.55f);
}
"""
with tempfile.TemporaryDirectory(prefix='cubina-soft-') as tmp:
    path=Path(tmp)/'soft.cpp';path.write_text(code)
    for size in (16,10):
        exe=Path(tmp)/f'soft-{size}'
        subprocess.run(['clang++','-std=c++11','-O2','-fsanitize=address,undefined','-g',f'-DCANVAS={size}',str(path),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
