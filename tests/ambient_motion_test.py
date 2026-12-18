#!/usr/bin/env python3
"""Production audition kernels on both canvases: isolated brushes and hinged fold/carry/unfold geometry. Hardware timing/looks remain
physical acceptance gates; the noise fixture tests controls, not FastLED aesthetics.
"""
from pathlib import Path
import os,re,subprocess,tempfile
from render_regression_test import function
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'render-board/src'
HARNESS=r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <type_traits>
using std::min;using std::max;using std::isfinite;
constexpr float PI=3.141592653589793f,TWO_PI=2*PI;
constexpr unsigned RNDR_X=CANVAS,RNDR_Y=CANVAS,RNDR_Z=16;
constexpr float RNDR_CX=(RNDR_X-1)*.5f,RNDR_CY=(RNDR_Y-1)*.5f,RNDR_CZ=7.5f;
constexpr unsigned SHARED_APP_MEMORY_BYTES=8192;
template<class A,class B,class C>typename std::common_type<A,B,C>::type constrain(A x,B lo,C hi){using T=typename std::common_type<A,B,C>::type;return min(T(hi),max(T(lo),T(x)));}
struct CRGB {uint8_t r=0,g=0,b=0;CRGB(){} CRGB(int x,int y,int z):r(x),g(y),b(z){} void nscale8(uint8_t v){r=r*v/255;g=g*v/255;b=b*v/255;}};
struct CRGBPalette16{unsigned level=255;};
CRGBPalette16 RainbowColors_p;
CRGB ColorFromPalette(const CRGBPalette16& p,uint8_t phase,uint8_t brightness=255){brightness=brightness*p.level/255;return CRGB(brightness,phase*brightness/255,0);}
CRGB blend(CRGB a,CRGB b,uint8_t f){return CRGB((a.r*(255-f)+b.r*f)/255,(a.g*(255-f)+b.g*f)/255,(a.b*(255-f)+b.b*f)/255);}
// HSV fixtures exercise the material's endpoint/order/brightness invariants;
// firmware builds use FastLED's actual color conversion and shortest-hue blend.
struct CHSV {uint8_t h,s,v;};
constexpr int SHORTEST_HUES=0;
CHSV rgb2hsv_approximate(CRGB c){
 const float r=c.r/255.f,g=c.g/255.f,b=c.b/255.f,hi=max(r,max(g,b)),lo=min(r,min(g,b)),d=hi-lo;
 float h=0;if(d>0){if(hi==r)h=fmodf((g-b)/d,6.f);else if(hi==g)h=(b-r)/d+2;else h=(r-g)/d+4;h/=6;if(h<0)h+=1;}
 return {uint8_t(h*255),uint8_t(hi?d/hi*255:0),uint8_t(hi*255)};
}
CHSV blend(CHSV a,CHSV b,uint8_t amount,int){
 int delta=int(b.h)-int(a.h);if(delta>128)delta-=256;if(delta<-128)delta+=256;
 return {uint8_t(int(a.h)+delta*amount/255),uint8_t((a.s*(255-amount)+b.s*amount)/255),uint8_t((a.v*(255-amount)+b.v*amount)/255)};
}
void hsv2rgb_rainbow(CHSV c,CRGB& out){
 const float h=c.h*6.f/256,s=c.s/255.f,v=c.v/255.f;const int i=int(h);const float f=h-i;
 const float p=v*(1-s),q=v*(1-f*s),t=v*(1-(1-f)*s);float r=0,g=0,b=0;
 switch(i%6){case 0:r=v;g=t;b=p;break;case 1:r=q;g=v;b=p;break;case 2:r=p;g=v;b=t;break;case 3:r=p;g=q;b=v;break;case 4:r=t;g=p;b=v;break;case 5:r=v;g=p;b=q;break;}
 out=CRGB(lroundf(r*255),lroundf(g*255),lroundf(b*255));
}
uint8_t inoise8(uint16_t x,uint16_t y,uint16_t z=0){return uint8_t(128+55*sinf(x/256.f)*cosf(y/256.f)*cosf(z/256.f));}
uint32_t nowMs=0,renderCostMs=0;
uint32_t micros(){return nowMs*1000;}uint32_t millis(){return nowMs;}
void delay(unsigned ms){nowMs+=ms;}void yield(){++nowMs;}void showCube(){nowMs+=17;}
CRGB voxels[RNDR_Z][RNDR_Y][RNDR_X];
void clearAll(){nowMs+=renderCostMs;memset(voxels,0,sizeof(voxels));}
CRGB getVoxel(unsigned x,unsigned y,unsigned z){assert(x<RNDR_X&&y<RNDR_Y&&z<RNDR_Z);return voxels[z][y][x];}
void setVoxel(unsigned x,unsigned y,unsigned z,CRGB c){assert(x<RNDR_X&&y<RNDR_Y&&z<RNDR_Z);voxels[z][y][x]=c;}
struct Logger{template<class... A>void printf(const char*,A...){}void println(const char*){}}Serial;
struct TestDemo{static bool routineTimeRemaining(unsigned elapsed,unsigned duration){return elapsed<duration;}};
struct TextureState{void advance(uint32_t){} CRGB getColor(uint8_t,uint8_t,uint8_t)const{return CRGB(255,0,0);}};
namespace GeometryEngine {
struct Point3{float x,y,z;};struct FractalSample{float distance,orbitTrap;};
__GEOMETRY__
}
__SUPPORT__
__TEXTURES__

float coverage(){float sum=0;for(auto& plane:voxels)for(auto& row:plane)for(auto c:row)sum+=c.r/255.f;return sum/(RNDR_X*RNDR_Y*RNDR_Z);}
uint64_t geometryHash(){uint64_t h=0;for(auto& p:voxels)for(auto& r:p)for(auto c:r)h=h*31+(c.r>64);return h;}
__HINGE__
__CLASSIFICATION__
int main(){
 assert(!isSelfManagedScene(CONCEPT_SCENE_BRUSH_XOR)&&!isSelfManagedScene(CONCEPT_SCENE_BRUSH_VORONOI));
 assert(!isSelfManagedScene(CONCEPT_SCENE_SINE_WAVE)&&!isSelfManagedScene(CONCEPT_SCENE_SINE_WAVE_SMOOTH));
 assert(!isSelfManagedScene(CONCEPT_SCENE_CHUNCHUN_LISS_SMOOTH)&&!isSelfManagedScene(CONCEPT_SCENE_CHUNCHUN_LISS_THICK));
 assert(isSelfManagedScene(CONCEPT_SCENE_KALEIDOSCOPE));
 assert(isSelfManagedScene(CONCEPT_SCENE_HINGE_DANCE)&&isSelfManagedScene(CONCEPT_SCENE_PS_FIRE));
 CRGBPalette16 palette;
 for(unsigned mode=0;mode<3;++mode){TextureStudies::Settings inputs;TextureStudies::BoxBrush texture(TextureStudies::Brush(mode),2,inputs);
   for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x){auto c=texture.sample(x-RNDR_CX,y-RNDR_CY,z-RNDR_CZ,palette);assert(c.r==255);}
   inputs.intensity=0;TextureStudies::BoxBrush off(TextureStudies::Brush(mode),2,inputs);assert(off.sample(1,2,3,palette).r==0);
 }
 // Fixed seed identity owns a constant full-value color even with an authored
 // dim palette and arbitrary moving-seed positions or palette phase input.
 CRGB baseline[8];CRGBPalette16 dim;dim.level=64;
 for(unsigned sample=0;sample<3;++sample){
   TextureStudies::Settings settings;settings.phase=sample*73;settings.cellBlendVoxels=0;
   TextureStudies::BoxBrush cells(TextureStudies::Brush::Voronoi,sample*5.5f,settings);
   for(unsigned i=0;i<8;++i){auto c=cells.sample(cells.seeds[i][0]-RNDR_CX,cells.seeds[i][1]-RNDR_CY,cells.seeds[i][2]-RNDR_CZ,dim);
     assert(max(c.r,max(c.g,c.b))==255);
     if(!sample)baseline[i]=c;else assert(c.r==baseline[i].r&&c.g==baseline[i].g&&c.b==baseline[i].b);
   }
 }
 TextureStudies::Settings inputs;
 // The preserved fractured mode restores the original analytic paths exactly.
 TextureStudies::Settings fractured;fractured.fracturedVoronoi=true;
 TextureStudies::BoxBrush previous(TextureStudies::Brush::Voronoi,4,fractured);
 for(unsigned i=0;i<8;++i){const float p=i*2.39996323f;
   assert(fabsf(previous.seeds[i][0]-(RNDR_CX+.44f*(RNDR_X-1)*sinf(4*.19f+p)))<.0001f);
   assert(fabsf(previous.seeds[i][1]-(RNDR_CY+.44f*(RNDR_Y-1)*sinf(4*.23f+p*1.7f)))<.0001f);
   assert(fabsf(previous.seeds[i][2]-(RNDR_CZ+.44f*(RNDR_Z-1)*cosf(4*.17f+p*1.3f)))<.0001f);
 }
 // Constant linear seed speed at all path phases, with one proportional dial.
 for(float time:{0.f,3.f,9.f,24.f}){
   TextureStudies::BoxBrush a(TextureStudies::Brush::Voronoi,time,inputs),b(TextureStudies::Brush::Voronoi,time+.01f,inputs);
   for(unsigned i=0;i<8;++i){float distance=0;for(unsigned axis=0;axis<3;++axis){float d=b.seeds[i][axis]-a.seeds[i][axis];distance+=d*d;}
     const float expected=.075f*(min(RNDR_X,min(RNDR_Y,RNDR_Z))-1);
     assert(fabsf(sqrtf(distance)/.01f-expected)<.003f);
   }
 }
 TextureStudies::Settings faster=inputs;faster.evolutionSpeed=2;
 TextureStudies::BoxBrush fast(TextureStudies::Brush::Voronoi,3,faster),normal(TextureStudies::Brush::Voronoi,6,inputs);
 for(unsigned i=0;i<8;++i)for(unsigned axis=0;axis<3;++axis)assert(fabsf(fast.seeds[i][axis]-normal.seeds[i][axis])<.0001f);
 TextureStudies::BoxBrush old(TextureStudies::Brush::XorLattice,.79999f,inputs),mid(TextureStudies::Brush::XorLattice,1.f,inputs),end(TextureStudies::Brush::XorLattice,1.20001f,inputs);
 bool intermediate=false;
 for(int x=-4;x<4;++x){auto a=old.sample(x,2,-4,palette),b=mid.sample(x,2,-4,palette),c=end.sample(x,2,-4,palette);intermediate|=b.g>min(a.g,c.g)&&b.g<max(a.g,c.g);}
 assert(intermediate);
 unsigned foldFrames=0;const unsigned dims[3]={RNDR_X,RNDR_Y,RNDR_Z};
 for(unsigned face=0;face<3;++face)for(unsigned pin=0;pin<3;++pin)if(face!=pin)for(unsigned corner=0;corner<4;++corner){
   const float facePosition=corner&1?dims[face]-1:0,pinPosition=corner&2?dims[pin]-1:0;
   const unsigned along=3-face-pin;
   for(unsigned phase=0;phase<3;++phase)for(unsigned tick=0;tick<=20;++tick){
     const float t=tick/20.f,quarters=phase+t;
     const auto pose=HingeMotion::at(quarters,true,dims[pin]-1,dims[face]-1);
     const float fold=pose.fold,carry=pose.carry,width=pose.width;
     GeometryEngine::PlaneFrame3D panels[2];GeometryEngine::foldedWallFrames(face,facePosition,pin,pinPosition,width,fold,carry,panels);
     clearAll();
     for(const auto& panel:panels){
       assert(fabsf(panel.u.x*panel.v.x+panel.u.y*panel.v.y+panel.u.z*panel.v.z)<.001f);
       for(int a:{-1,1})for(int b:{-1,1}){auto p=panel.point(a*float(dims[along]-1)*.5f,b*width*.25f);float coords[3]={p.x,p.y,p.z};
         for(unsigned axis=0;axis<3;++axis){if(!(coords[axis]>=-.001f&&coords[axis]<=dims[axis]-1+.001f))fprintf(stderr,"fold bounds face=%u pin=%u corner=%u phase=%u tick=%u axis=%u pos=%f\n",face,pin,corner,phase,tick,axis,coords[axis]);assert(coords[axis]>=-.001f&&coords[axis]<=dims[axis]-1+.001f);}
         if(phase==2&&tick==20)assert(fabsf(coords[pin]-pinPosition)<.001f);
       }
       GeometryEngine::drawPlanePatch(panel,(dims[along]-1)*.5f,width*.25f,[](float,float){return CRGB(255,0,0);},HingeMotion::foldThickness);
     }
     assert(coverage()>0);++foldFrames;
     // Flat on its wall, before and after the move: that layer only, all full.
     if((phase==0&&tick==0)||(phase==2&&tick==20)){
       const unsigned flat=phase?pin:face,at=phase?pinPosition:facePosition;
       for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x){
         const unsigned p[3]={x,y,z};const uint8_t light=getVoxel(x,y,z).r;
         if(p[flat]==at)assert(light>=250);else assert(light<=2);
       }
     }
     // The crisp fold: full lights only, one per light of wall length at most.
     // Each row along the hinge is lit end to end.
     TextureState whole;clearAll();
     HingeHarness::drawCrispFold(panels,along,max(dims[pin],dims[face])-1,width,whole);
     unsigned lit=0;
     for(unsigned z=0;z<RNDR_Z;++z)for(unsigned y=0;y<RNDR_Y;++y)for(unsigned x=0;x<RNDR_X;++x){
       const CRGB c=getVoxel(x,y,z);const uint8_t peak=max(c.r,max(c.g,c.b));
       if(!peak)continue;
       ++lit;assert(peak==255);
     }
     assert(lit%dims[along]==0&&lit<=dims[along]*max(dims[pin],dims[face])&&lit>=dims[along]*(min(dims[pin],dims[face])*3/8)); // A folded half-wall on a diagonal.
     if((phase==0&&tick==0)||(phase==2&&tick==20))assert(lit==dims[along]*(phase?dims[face]:dims[pin]));
   }
 }
 // Each operation has equal duration. A half-width 180-degree fold and
 // full-width 90-degree hinge have equal outer-edge path length per move.
 for(unsigned tick=0;tick<=100;++tick){const float t=tick/100.f;
   const auto folded=HingeMotion::at(t,true,15,15),hinged=HingeMotion::at(t,false,15,15);
   assert(fabsf(folded.fold*7.5f-hinged.carry*15)<.0001f);
   assert(fabsf(HingeMotion::at(1+t,true,15,15).carry-hinged.carry)<.0001f);
   float unfold=HingeMotion::at(2+t,true,15,15).fold;if(unfold>0)unfold-=TWO_PI;
   assert(fabsf((unfold+PI)*7.5f-hinged.carry*15)<.0001f);
 }
 // A two-cell boundary should be continuous, constant-value, and leave the
 // interior color unchanged. Setting other sites far away isolates that face.
 TextureStudies::Settings soft;TextureStudies::BoxBrush cells(TextureStudies::Brush::Voronoi,0,soft);
 for(unsigned i=0;i<8;++i){cells.seeds[i][0]=100+i*10;cells.seeds[i][1]=100;cells.seeds[i][2]=100;}
 cells.seeds[0][0]=RNDR_CX-2;cells.seeds[0][1]=RNDR_CY;cells.seeds[0][2]=RNDR_CZ;
 cells.seeds[1][0]=RNDR_CX+2;cells.seeds[1][1]=RNDR_CY;cells.seeds[1][2]=RNDR_CZ;
 const auto inside=cells.sample(-2,0,0,palette),outside=cells.sample(2,0,0,palette);
 auto left=cells.sample(-.0001f,0,0,palette),right=cells.sample(.0001f,0,0,palette);
 assert(abs(int(left.r)-int(right.r))+abs(int(left.g)-int(right.g))+abs(int(left.b)-int(right.b))<12);
 bool intermediateEdge=false;
 for(int i=-60;i<=60;++i){auto c=cells.sample(i/100.f,0,0,palette);assert(max(c.r,max(c.g,c.b))==255);intermediateEdge|=c.g>min(inside.g,outside.g)&&c.g<max(inside.g,outside.g);}
 assert(intermediateEdge);
 // Three-cell junction: changing the nearest pair cannot switch the material.
 cells.seeds[2][0]=RNDR_CX;cells.seeds[2][1]=RNDR_CY+2;cells.seeds[2][2]=RNDR_CZ;
 for(int axis=0;axis<2;++axis){auto a=cells.sample(axis?0:-.0001f,axis?-.0001f:0,0,palette),b=cells.sample(axis?0:.0001f,axis?.0001f:0,0,palette);
   assert(abs(int(a.r)-int(b.r))+abs(int(a.g)-int(b.g))+abs(int(a.b)-int(b.b))<12);
   assert(max(a.r,max(a.g,a.b))==255);
 }
 // Original full-brightness ordinary-wall footprint at all sampled angles.
 TextureState white;
 for(unsigned f=0;f<3;++f)for(unsigned p=0;p<3;++p)if(f!=p)for(unsigned corner=0;corner<4;++corner)for(unsigned step=0;step<=15;++step){
   const float angle=PI*.5f*step/15;const unsigned fp=corner&1?dims[f]-1:0,pp=corner&2?dims[p]-1:0;
   clearAll();LegacyWall::draw(angle,f,fp,p,pp,white);CRGB expected[RNDR_Z][RNDR_Y][RNDR_X];memcpy(expected,voxels,sizeof(expected));
   clearAll();GeometryEngine::drawHingedWall(f,fp,p,pp,angle,white);
   assert(memcmp(expected,voxels,sizeof(expected))==0);
 }
 for(unsigned cost:{0U,12U,35U})for(bool folded:{false,true})for(HingeLook look:{HingeLook::Crisp,HingeLook::Smooth})for(uint32_t start:{0U,0xfffffff0U}){
   nowMs=start;renderCostMs=cost;TextureState texture;
   const bool done=HingeHarness::animateWallAcrossCorner(start,20000,22,0,0,1,0,texture,folded,look);
   assert(done);const float expected=HingeMotion::moveDurationMs(22,max(RNDR_X-1,RNDR_Y-1),15)*(folded?3:1);
   const unsigned elapsed=uint32_t(nowMs-start);
   assert(elapsed>=expected&&elapsed-expected<2*(cost+40));
 }
 renderCostMs=0;
 printf("%ux%ux16: stable full-value seed colors; XOR fade; %u wall poses; soft full-value edges; legacy hinge brightness; equal-duration moves, render-load compensation and clock wrap pass\n",RNDR_X,RNDR_Y,foldFrames);
}
'''
def check_waiting_cards():
    """The Crisp/Smooth twins wait for Next, but never where Next is missing."""
    source=(ROOT/'render-board/src/TestDemo.cpp').read_text()
    start=source.index('    constexpr bool sineWaveCard(')
    function=source[start:source.index('\n    }\n',source.index('constexpr bool cardWaitsForNext('))+7]
    names=['SPLAT','HINGE_DANCE','HINGE_DANCE_SMOOTH','SINE_WAVE','SINE_WAVE_SMOOTH','PALETTE_AUDITION','PALETTE_REVIEW']
    enum='enum{'+','.join('CONCEPT_SCENE_'+n for n in names)+'};'
    for flags,twins in (([],1),(['-DHARDWARE_BURNCUBE'],0),
                         (['-DHARDWARE_BURNCUBE','-DCUBINA_WEB_REMOTE=1'],1),(['-DCUBINA_WEB_REMOTE=1'],1)):
        checks=''.join(f'static_assert(cardWaitsForNext({i})=={want},"{names[i]}");'
                       for i,want in enumerate([0,twins,twins,twins,twins,1,1]))
        subprocess.run(['clang++','-std=c++11','-Werror=c++14-extensions','-fsyntax-only',*flags,'-x','c++','-'],
                       input='#include <cstdint>\n'+enum+function+checks,text=True,check=True)
    print('Hinge Dance and Sine Wave twins wait for Next; the plain BurnCube build advances.')


def main():
    check_waiting_cards()
    geometry=(SRC/'GeometryEngine.h').read_text();textures=(SRC/'TextureEngine.h').read_text();planes=(SRC/'Planes.h').read_text();flows=(SRC/'Flows.h').read_text()
    parts=[function(geometry,'struct TumbleRotation')+';',function(geometry,'struct PlaneFrame3D')+';',function(geometry,'inline void drawHingedWall('),function(geometry,'inline void foldedWallFrames('),'template<class Material>\n'+function(geometry,'inline void drawPlanePatch('),'template<class Field,class Material>\n'+function(geometry,'inline unsigned rasterFractalVolume(')]
    support=(SRC/'AnimationStudySupport.h').read_text();support=support[support.index('namespace AmbientMotion {'):]
    brush=textures[textures.index('namespace TextureStudies {'):]
    code=HARNESS.replace('__GEOMETRY__','\n'.join(parts)).replace('__SUPPORT__',support).replace('__TEXTURES__',brush)
    hinge=planes[planes.index('namespace HingeMotion {'):planes.index('class Planes {')]
    hinge+='struct HingeHarness {'+function(planes,'static inline uint8_t getDimSize(')+function(planes,'static void drawCrispFold(')+function(planes,'static bool animateWallAcrossCorner(')+'};'
    code=code.replace('__HINGE__',hinge)
    legacy_loop=(ROOT/'tests/fixtures/legacy_hinge_wall.inc').read_text()
    legacy='struct LegacyWall { static void draw(float angle,uint8_t f_axis,uint8_t f_pos,uint8_t pin_axis,uint8_t pin_pos,const TextureState& tex){'
    legacy+='const uint8_t dims[3]={RNDR_X,RNDR_Y,RNDR_Z};uint8_t l_axis=3-f_axis-pin_axis,max_f=dims[f_axis]-1,max_p=dims[pin_axis]-1,max_l=dims[l_axis]-1,arm_len=max(max_f,max_p);'
    legacy+='int8_t dir_f=f_pos==0?1:-1,dir_p=pin_pos==0?1:-1;float sin_a=sin(angle),cos_a=cos(angle);'+legacy_loop+'}};'
    code=code.replace('__CLASSIFICATION__',legacy+'\n__CLASSIFICATION__')
    demo=(SRC/'TestDemo.cpp').read_text();order=demo.split('constexpr ConceptType orderedConcepts[] = {')[1].split('};')[0]
    code=code.replace('__CLASSIFICATION__',function(demo,'enum ConceptType')+';\nconstexpr int TOTAL_CONCEPTS=CONCEPT_COUNT;\n'+function(demo,'constexpr bool lissajousCard(')+'\n'+function(demo,'constexpr bool sineWaveCard(')+'\n'+function(demo,'bool isSelfManagedScene('))
    ids=re.findall(r'CONCEPT_(?:SHAPE|SCENE)_[A-Z_]+',order)
    assert len(ids)==len(set(ids))==104
    for pair in (['BLACKHOLE_SMOOTH','BLACKHOLE'],['DRIFT_ROSE_BRIGHTER','DRIFT_ROSE'],['DNA_SPIRAL_BRIGHTER','DNA_SPIRAL'],
                 ['CHUNCHUN_LISS_THICK','CHUNCHUN_LISS_SMOOTH','CHUNCHUN_LISSAJOUS'],['WOBBLING_DISH_SMOOTH','WOBBLING_DISH'],['HELIX_SMOOTH','HELIX']): # Trials right after their originals.
        cards=['CONCEPT_SCENE_'+name for name in pair];at=ids.index(cards[0])
        assert ids[at:at+len(cards)]==cards
    boxes=ids.index('CONCEPT_SCENE_MOVING_BOXES')
    assert ids[boxes+1:boxes+4]==['CONCEPT_SCENE_BRUSH_XOR','CONCEPT_SCENE_KALEIDOSCOPE','CONCEPT_SCENE_BRUSH_VORONOI']
    assert ids[ids.index('CONCEPT_SCENE_SADDLE')-2:][:2]==['CONCEPT_SCENE_SINE_WAVE_SMOOTH','CONCEPT_SCENE_SINE_WAVE']
    assert ids[ids.index('CONCEPT_SCENE_SPLAT')+1:][:2]==['CONCEPT_SCENE_HINGE_DANCE_SMOOTH','CONCEPT_SCENE_HINGE_DANCE']
    assert ids[-3:]==['CONCEPT_SCENE_SPRING_SCULPTURE','CONCEPT_SCENE_FRACTAL_SCULPTURE','CONCEPT_SCENE_PALETTE_REVIEW']
    assert ids[ids.index('CONCEPT_SCENE_PS_IMPACT')-1]=='CONCEPT_SCENE_VAPOR_BURST'
    assert '/* Spring Sculpture */ { false, 1 }' in demo
    assert '/* Current Automated Palette Review */ { false, 1 }' in demo # Off; plays first when enabled.
    assert ids[ids.index('CONCEPT_SHAPE_HOURGLASS')-1]=='CONCEPT_SCENE_SHAPE_MORPH'
    assert ids[ids.index('CONCEPT_SCENE_HULA')-1]=='CONCEPT_SCENE_FLOATING_RINGS'
    assert 'Kaleidoscope::animate(durationMs,random8(2)==0?' in demo
    assert demo.split('constexpr ShaderMode boxShaders[] = {')[1].split('};')[0].count('MODE_')==9
    hinge=function(planes,'static void animateHingeDance(')
    assert 'const bool foldingEnabled=random8(2)==0;' in hinge
    assert 'const bool folded=foldingEnabled && random8(4)==0;' in hinge
    selection=demo[demo.index('else if (concept == CONCEPT_SCENE_BRUSH_XOR)'):demo.index('else if (concept == CONCEPT_SCENE_BRUSH_VORONOI)')]
    assert 'RainbowColors_p' in selection and 'PartyColors_p' in selection and 'getRandomPalette' not in selection
    baseline=subprocess.check_output(['git','show','HEAD:render-board/src/Flows.h'],cwd=ROOT,text=True)
    signature='static void animatePSWaterfall(uint32_t durationMs, const PSWaterfallSettings&'
    assert function(baseline,signature)==function(flows,signature)
    with tempfile.TemporaryDirectory(prefix='cubina-morph-studies-') as tmp:
        source=Path(tmp)/'test.cpp';source.write_text(code)
        for size in (16,10):
            exe=Path(tmp)/f'ambient-{size}'
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++11','-O2','-fsanitize=address,undefined','-g',f'-DCANVAS={size}',str(source),'-o',str(exe)],check=True)
            subprocess.run([str(exe)],check=True)
if __name__=='__main__':main()
