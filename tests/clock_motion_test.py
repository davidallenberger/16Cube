#!/usr/bin/env python3
"""Cards moved from a step per frame to the clock (2026-12-23): Moving Boxes,
Rain, Random Fall, Saddle, Vert Streamer. Runs the production loops with slow
and fast frames and checks that the speed stays the same, and that the smooth
Moving Boxes keep their light. Looks remain a physical check.
"""
from pathlib import Path
import tempfile
from render_regression_test import function, compile_and_run, SOURCE

HARNESS = r'''
#include "TestDemo.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
using std::min;using std::max;
constexpr int RNDR_X=CANVAS,RNDR_Y=CANVAS,RNDR_Z=16;
constexpr float RNDR_CX=(RNDR_X-1)*.5f,RNDR_CY=(RNDR_Y-1)*.5f,RNDR_CZ=7.5f,TWO_PI=6.2831853f;
struct CRGB{uint8_t r=0,g=0,b=0;enum HTMLColorCode{Black=0,Blue=1,Red=2};CRGB(){}CRGB(int r,int g,int b):r(r),g(g),b(b){}
 CRGB(HTMLColorCode c):r(c==Red?255:0),b(c==Blue?255:0){}
 void nscale8(uint8_t v){r=r*v/255;g=g*v/255;b=b*v/255;}CRGB&operator+=(CRGB c){r=min(255,r+c.r);g=min(255,g+c.g);b=min(255,b+c.b);return *this;}};
CRGB blend(CRGB a,CRGB b,uint8_t f){return CRGB((a.r*(255-f)+b.r*f)/255,(a.g*(255-f)+b.g*f)/255,(a.b*(255-f)+b.b*f)/255);}
uint8_t scale8(uint8_t a,uint8_t b){return (a*(1+b))>>8;}
using CRGBPalette16=int;using ShaderMode=int;constexpr int MODE_SCATTER=99,NOBLEND=0;enum RenderMode{RENDER_SOLID,RENDER_SHELL,RENDER_WIREFRAME};
CRGB ColorFromPalette(int,int,int,int){return CRGB(255,255,255);}
struct PaletteDescription{};struct TexturePlan{ShaderMode sMode;CRGBPalette16 palette;PaletteDescription color;};
struct PaletteUtils{static PaletteDescription lastPaletteDescription(){return {};}static void logTexture(const char*,const TexturePlan&,unsigned=0){}
 static TexturePlan getRandomMovingTexturePlan(){return {};}static TexturePlan getRandomTexturePlan(bool,bool){return {};}};
struct TextureState{float internalPhase=0;uint32_t phase=0;TextureState(int=0,int=0,float=1){}void initMath(){}void advance(uint32_t){}CRGB getColor(int,int,int)const{return CRGB(255,255,255);}};
float constrain(float v,float a,float b){return min(b,max(a,v));}
static uint32_t nowMs=0,frameMs=20,frames=0;uint32_t millis(){return nowMs;}void delay(uint32_t d){nowMs+=d;}void yield(){}
static uint32_t seed=1;uint32_t roll(){return seed=seed*1664525u+1013904223u,seed>>8;}
long random(int a,int b){return a+roll()%unsigned(b-a);}uint8_t random8(){return roll();}uint8_t random8(int n){return roll()%n;}uint16_t random16(int a,int b){return a+roll()%unsigned(b-a);}
CRGB voxels[16][16][16];void clearAll(){memset((void*)voxels,0,sizeof voxels);}
CRGB getVoxel(int x,int y,int z){return voxels[z][y][x];}
void setVoxel(int x,int y,int z,CRGB c){assert(x>=0&&x<RNDR_X&&y>=0&&y<RNDR_Y&&z>=0&&z<RNDR_Z);voxels[z][y][x]=c;}
static double lit=0;void showCube(){nowMs+=frameMs;++frames;for(auto&p:voxels)for(auto&r:p)for(auto c:r)lit+=max(c.r,max(c.g,c.b))==255;}
static double turned=0;static float lastTurn=0;static int flips=0,lastSign=1;
namespace GeometryEngine{
__RASTER__
__FASTBOX__
void drawHyperbolicParaboloid(int bend,int sign,float,float,float rz,const TextureState&){assert(bend>=0&&bend<22);
 float d=rz-lastTurn;if(d<0)d+=360;turned+=d;lastTurn=rz;flips+=sign!=lastSign;lastSign=sign;}
}
namespace StreamerGeometry{
__THICKNESS__
}
static double slid=0;static float was[3][3];
void watch(int i,float x,float y,float z){if(frames)slid+=fabsf(x-was[i][0])+fabsf(y-was[i][1])+fabsf(z-was[i][2]);was[i][0]=x;was[i][1]=y;was[i][2]=z;}
static unsigned steps=0,turnsAround=0;
struct Card{
__CARDS__
};
bool close(double a,double b,double part){return fabs(a-b)<=part*b;}
int main(){
 // A smooth box on whole lights is exactly the crisp box; between them its
 // light stays the same and its middle is where it should be.
 const TextureState t;
 for(int n=0;n<=100;++n){const float x=2+n*.05f;clearAll();Card::drawSmoothBox(x,4,7,2,t);double sum=0,mid=0;int part=0;
  for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int q=0;q<16;++q){int v=voxels[z][y][q].r;sum+=v;mid+=v*q;part+=v>0&&v<255;}
  assert(close(sum,125*255,.004)&&fabs(mid/sum-x)<.02);if(n%20==0)assert(part==0&&sum==125*255);}
 // Overlapping boxes do not leave a dark seam.
 clearAll();Card::drawSmoothBox(4,4,7,2,t);Card::drawSmoothBox(6.5f,4,7,2,t);for(int q=2;q<=8;++q)assert(voxels[7][4][q].r>=254);
 for(uint32_t ms:{17u,40u,90u}){frameMs=ms;
  seed=5;nowMs=0;frames=0;slid=0;Card::animateMovingBoxes(60000,8.5f);assert(close(slid/3,8.5*60,.06));
  seed=5;nowMs=0;frames=0;lit=0;Card::animateRain(60000,87.f,25.2f,0,0);const double drops=lit/frames;
  assert(close(drops,87*15.5/25.2,.12)); // Rate times the time a drop is in the cube, less shared lights.
  seed=5;nowMs=0;turnsAround=0;Card::animateRandomFall(120000,44.4f,88.8f,444.f);const unsigned around=turnsAround;
  seed=5;nowMs=0;turned=0;lastTurn=0;flips=0;lastSign=1;Card::animateHyperbolicParaboloidInternal(60000,0,0,69.5f,0,0,59.7f);
  assert(close(turned,69.5*60,.01)&&close(flips,59.7*60/22,.02));
  seed=5;nowMs=0;steps=0;Card::animateVerticalStreamer(60000,48,.1875f,0,0);assert(close(steps,60000/48.,.01));
  printf("%dx%dx16, %u ms frames: boxes, rain (%.0f drops), saddle and streamers keep their speed; Random Fall turns %u times in 2 min\n",CANVAS,CANVAS,ms,drops,around);
  // The step-per-frame version turned 31 times at its 18 ms frames (16x16x16).
  assert(CANVAS==16?around>=30&&around<=32:around>=56&&around<=60);
 }
}
'''


def main():
    geometry = (SOURCE / 'GeometryEngine.h').read_text()
    boxes = (SOURCE / 'Boxes.h').read_text()
    patterns = (SOURCE / 'Patterns.h').read_text()
    streamers = (SOURCE / 'Streamers.h').read_text()
    surfaces = (SOURCE / 'Surfaces.h').read_text()
    # Spies go into the host copies only.
    moving = function(boxes, 'static void animateMovingBoxes(')
    moving = moving.replace('drawSmoothBox(x[i]', 'watch(i, x[i], y[i], z[i]); drawSmoothBox(x[i]')
    fall = function(patterns, 'static void animateRandomFall(').replace('delay(600);', 'delay(600); ++turnsAround;')
    vertical = function(streamers, 'static void animateVerticalStreamer(')
    vertical = vertical.replace('const float contactDistance', '++steps; const float contactDistance')
    assert 'watch(' in moving and '++turnsAround' in fall and '++steps' in vertical
    cards = [function(boxes, 'static uint8_t boxCoverage('), function(boxes, 'static void drawSmoothBox('), moving,
             function(patterns, 'static void animateRain('), fall,
             function(surfaces, 'static void animateHyperbolicParaboloidInternal('), vertical]
    raster = 'template <typename Plot>\n' + function(geometry, 'inline void rasterFastBox(')
    code = (HARNESS.replace('__RASTER__', raster).replace('__FASTBOX__', function(geometry, 'inline void drawFastBox('))
            .replace('__THICKNESS__', function((SOURCE / 'StreamerGeometry.h').read_text(), 'inline float getThicknessFromVolume('))
            .replace('__CARDS__', '\n'.join(cards)))
    with tempfile.TemporaryDirectory(prefix='cubina-clock-') as temp:
        for canvas in (16, 10):
            compile_and_run(Path(temp), 'clock_' + str(canvas), code, '-DCANVAS=' + str(canvas))


if __name__ == '__main__':
    main()
