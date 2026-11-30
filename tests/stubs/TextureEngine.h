#pragma once
#include <FastLED.h>
constexpr int SHAPE_MERKABA=0;
enum ShaderMode { MODE_SOLID, MODE_UNIFORM_CYCLE, MODE_SPATIAL_GRADIENT,
 MODE_LINEAR_FLOW, MODE_NOISE_FIELD, MODE_SCATTER, MODE_DISTANCE_FIELD,
 MODE_HIPHOTIC, MODE_DISTORTION_WAVES, MODE_SOAP, MODE_WAVING_CELL, SHADER_MODE_COUNT };
struct TextureState {
 uint32_t phase=0;
 ShaderMode mode;
 CRGBPalette16 palette;
 const TextureState *cylinderCaps = nullptr;
 TextureState(ShaderMode sm,int pal,float=1.0f,uint8_t=64,bool=true):mode(sm),palette(pal){}
 CRGB getColor(int,int,int) const {return CRGB(255,255,255);}
 CRGB getFlowColor(uint8_t index) const {return ColorFromPalette(palette,uint8_t(index+phase),255,LINEARBLEND);}
 void advance(uint32_t delta){phase+=delta;}
 float internalPhase=0; uint8_t scale=64;
 void initMath(){}
 uint8_t patternStrength(uint8_t x,uint8_t y,uint8_t z) const {return uint8_t((x*16+y*4+z+phase)&255);}
};

struct TexturePlan { ShaderMode sMode; CRGBPalette16 palette; };
struct PaletteUtils {
 static void logTexture(const char*,const TexturePlan&){}
 static CRGBPalette16 getMerkabaPalette(bool fourColor){return fourColor ? 100 : 101;}
 static TexturePlan getRandomMovingTexturePlan(){return {MODE_LINEAR_FLOW,RainbowColors_p};}
 static const char *getPaletteNameBuffer(){return "Rainbow";}
 static CRGBPalette16 getRandomPalette(bool=false){return RainbowColors_p;}
};
