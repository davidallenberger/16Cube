#!/usr/bin/env python3
"""Replay Waving Cell Dark Valleys on both cubes: lit share, widths, crisp colors, motion."""
from pathlib import Path
import tempfile
from render_regression_test import function, compile_and_run, SOURCE

HARNESS = r"""
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
using std::min; using std::max;
constexpr int RNDR_X=16, RNDR_Y=16, RNDR_Z=16, LINEARBLEND=1;
// FastLED's portable sin8 (sin8_C), as the ESP32 uses.
uint8_t sin8(uint8_t theta){
    static const uint8_t t[]={0,49,49,41,90,27,117,10};
    uint8_t o=theta;if(theta&0x40)o=255-o;o&=0x3F;
    uint8_t so=o&0x0F;if(theta&0x40)++so;
    const uint8_t s=(o>>4)*2;int8_t y=int8_t(((t[s+1]*so)>>4)+t[s]);
    if(theta&0x80)y=-y;return uint8_t(y+128);
}
uint8_t cos8(uint8_t theta){return sin8(uint8_t(theta+64));}
struct CRGB{uint8_t r,g,b;CRGB(uint8_t r=0,uint8_t g=0,uint8_t b=0):r(r),g(g),b(b){}};
struct CRGBPalette16{};
CRGB ColorFromPalette(const CRGBPalette16&,uint8_t i,uint8_t,int){return CRGB(i<128?171:20,uint8_t(i/2),100);}
struct PaletteUtils{ __FULL__ };
namespace TextureDetail{ __INDEX__ }
bool lit[16][16][16],last[16][16][16];
uint32_t now_=0;unsigned frames=0;double sum=0,toggled=0;unsigned least=4096,most=0,maxToggle=0;
std::vector<double> ridge,valley;
uint32_t millis(){return now_;} void delay(uint32_t ms){now_+=ms;} void yield(){++now_;}
void clearAll(){memset(lit,0,sizeof(lit));}
void setVoxel(uint8_t x,uint8_t y,uint8_t z,CRGB c){assert(max(c.r,max(c.g,c.b))==255);lit[x][y][z]=true;}
// Local thickness: the shortest straight run through each bulb that no face cuts off.
void measure(){
    static const int dirs[][3]={{1,0,0},{0,1,0},{0,0,1},{1,1,0},{1,-1,0},{1,0,1},{1,0,-1},{0,1,1},{0,1,-1}};
    for(int x=0;x<16;++x)for(int y=0;y<16;++y)for(int z=0;z<16;++z){
        double best=99;
        for(auto &d:dirs){
            int run=1;bool cut=false;
            for(int s=-1;s<=1;s+=2)for(int k=1;;++k){
                const int a=x+s*k*d[0],b=y+s*k*d[1],c=z+s*k*d[2];
                if(a<0||b<0||c<0||a>15||b>15||c>15){cut=true;break;}
                if(lit[a][b][c]!=lit[x][y][z])break;
                ++run;
            }
            if(!cut)best=min(best,run*sqrt(double(d[0]*d[0]+d[1]*d[1]+d[2]*d[2])));
        }
        if(best<99)(lit[x][y][z]?ridge:valley).push_back(best);
    }
}
void showCube(){
    unsigned n=0,t=0;
    for(int x=0;x<16;++x)for(int y=0;y<16;++y)for(int z=0;z<16;++z){n+=lit[x][y][z];t+=lit[x][y][z]!=last[x][y][z];}
    if(frames){toggled+=t;maxToggle=max(maxToggle,t);}
    memcpy(last,lit,sizeof(lit));
    sum+=n;least=min(least,n);most=max(most,n);
    if(frames%40==0)measure();
    ++frames;now_+=17; // LED output time
}
namespace TestDemo{bool routineTimeRemaining(uint32_t t,uint32_t d){return t<d;}}
struct Boxes{ __VALLEYS__ };
double at(std::vector<double>&v,double q){std::sort(v.begin(),v.end());return v[size_t(q*(v.size()-1))];}
int main(){
    for(int i=0;i<4096;++i)for(float ms:{0.f,777.f,50000.f}){
        bool on;const uint8_t x=i&15,y=(i>>4)&15,z=i>>8;
        assert(TextureDetail::wavingCellIndex(x,y,z,ms,&on)==TextureDetail::wavingCellIndex(x,y,z,ms));
    }
    Boxes::animateWavingCellValleys(300000,CRGBPalette16(),STEP_MS);
    const double mean=sum/frames/4096,lo=least/4096.,hi=most/4096.;
    printf(CUBE " Dark Valleys, 300 s: lit %.1f%% (%.1f-%.1f%%); ridge %.1f (%.1f-%.1f), valley %.1f (%.1f-%.1f) bulbs; "
           "%.0f%% of bulbs switch per %d ms frame (most %.0f%%).\n",100*mean,100*lo,100*hi,
           at(ridge,.5),at(ridge,.25),at(ridge,.75),at(valley,.5),at(valley,.25),at(valley,.75),
           100*toggled/(frames-1)/4096,STEP_MS+17,100*maxToggle/4096.);
    assert(mean>.54&&mean<.61&&lo>.45&&hi<.70);
    assert(at(ridge,.5)>=2.8&&at(ridge,.5)<=4.5&&at(valley,.5)>=2&&at(valley,.5)<=3.5);
}
"""
texture = (SOURCE / 'TextureEngine.h').read_text()
boxes = (SOURCE / 'Boxes.h').read_text()
code = (HARNESS.replace('__FULL__', function(texture, 'static CRGB fullValue('))
        .replace('__INDEX__', function(texture, 'inline uint8_t wavingCellIndex('))
        .replace('__VALLEYS__', function(boxes, 'static void animateWavingCellValleys(')))
with tempfile.TemporaryDirectory(prefix='cubina-valleys-') as temp:
    compile_and_run(Path(temp), 'valleys', code, '-O2', '-DHARDWARE_BURNCUBE', '-DSTEP_MS=50', '-DCUBE="BurnCube"')
    compile_and_run(Path(temp), 'desktop', code, '-O2', '-DSTEP_MS=25', '-DCUBE="Desktop"')
