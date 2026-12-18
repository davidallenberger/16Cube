#!/usr/bin/env python3
"""Box's hollow Waving Cell: the real static Box path lights the outer layer only."""
from pathlib import Path
import tempfile
from render_regression_test import function, compile_and_run, SOURCE

HARNESS = r'''
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
using std::min; using std::max;
constexpr int RNDR_X=16, RNDR_Y=16, RNDR_Z=16;
constexpr float RNDR_CX=7.5f, RNDR_CY=7.5f, RNDR_CZ=7.5f;
enum RenderMode { RENDER_SOLID=0, RENDER_SHELL=1, RENDER_WIREFRAME=2 };
enum ShapeType { SHAPE_BOX, SHAPE_OCTAHEDRON };
enum ShaderMode { MODE_UNIFORM_CYCLE, MODE_LINEAR_FLOW, MODE_NOISE_FIELD, MODE_SCATTER, MODE_DISTANCE_FIELD,
    MODE_HIPHOTIC, MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL };
using CRGB=int; using CRGBPalette16=int;
bool lit[16][16][16]; unsigned clock_=0, frames=0, expected=0; bool hollow=false;
uint32_t millis(){return clock_;}
void delay(uint32_t ms){clock_+=ms;}
void yield(){++clock_;}
void clearAll(){for(auto &x:lit)for(auto &y:x)for(bool &z:y)z=false;}
void setVoxel(uint8_t x,uint8_t y,uint8_t z,CRGB){assert(x<16&&y<16&&z<16);lit[x][y][z]=true;}
void showCube(){
    unsigned count=0;
    for(int x=0;x<16;++x)for(int y=0;y<16;++y)for(int z=0;z<16;++z){
        const bool face=x==0||x==15||y==0||y==15||z==0||z==15;
        assert(lit[x][y][z]==(face||!hollow));
        count+=lit[x][y][z];
    }
    assert(count==expected);++frames;
}
namespace TestDemo { bool routineTimeRemaining(uint32_t t,uint32_t d){return t<d;} }
struct TextureState { TextureState(ShaderMode,CRGBPalette16,float){} CRGB getColor(uint8_t,uint8_t,uint8_t)const{return 1;} void advance(uint32_t){} };
namespace GeometryEngine {
template <typename Plot>
__RASTER__
__FAST__
}
typedef void (*DrawShapeFunc)(float,float,float,float,RenderMode,const TextureState&,float,float,float,bool,float);
struct ShapeConfig{DrawShapeFunc drawFunc;float staticRadius;};
ShapeConfig getShapeConfig(ShapeType){return {nullptr,0};}
CRGBPalette16 applyShapeColorHacks(ShapeType,CRGBPalette16 p,ShaderMode){return p;}
RenderMode applyShapeRenderHacks(ShapeType,RenderMode r){return r;}
__STATIC__
struct PaletteUtils { static const char *shaderName(ShaderMode) { return "full"; } };
__STEPS__
int main(){
    for(uint8_t step=0;step<boxStepCount;++step){
        if(boxStepValleys(step))continue; // waving_cell_valleys_test.py
        hollow=boxStepHollow(step);expected=hollow?1352:4096;frames=0;
        const RenderMode mode=hollow?RENDER_SHELL:RENDER_SOLID;
        animateStatic(SHAPE_BOX,200,mode,0,boxStepShader(step),50,true);
        assert(frames>2);
    }
#ifdef HARDWARE_BURNCUBE
    assert(boxStepCount==11&&!boxStepHollow(8)&&boxStepHollow(9)&&boxStepValleys(10));
    assert(boxStepShader(8)==MODE_WAVING_CELL&&boxStepShader(9)==MODE_WAVING_CELL&&boxStepShader(10)==MODE_WAVING_CELL);
    puts("BurnCube: hollow Waving Cell follows the full one; 1352 lit, outer layer only.");
#else
    assert(boxStepCount==9&&!boxStepHollow(8));
    puts("Desktop: nine full Box textures, unchanged.");
#endif
}
'''

geometry = (SOURCE / 'GeometryEngine.h').read_text()
shapes = (SOURCE / 'Shapes.h').read_text()
demo = (SOURCE / 'TestDemo.cpp').read_text()
start = demo.index('    constexpr ShaderMode boxShaders[] = {')
steps = demo[start:demo.index('    const ShapeRule SHAPE_RULES[]', start)]
code = (HARNESS.replace('__RASTER__', function(geometry, 'inline void rasterFastBox('))
        .replace('__FAST__', function(geometry, 'inline void drawFastBox('))
        .replace('__STATIC__', function(shapes, 'static void animateStatic('))
        .replace('__STEPS__', steps))
# Only the hollow step draws as a shell, in the full card's palette.
assert 'if (boxStepHollow(boxStep)) rMode = RENDER_SHELL;' in demo
assert 'if (playingBoxStep >= boxShaderCount && wavingCellPalette >= 0)' in demo
with tempfile.TemporaryDirectory(prefix='cubina-hollow-box-') as temp:
    compile_and_run(Path(temp), 'burncube', code, '-DHARDWARE_BURNCUBE')
    compile_and_run(Path(temp), 'desktop', code)
