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
 TextureState(ShaderMode sm,const CRGBPalette16 &pal):mode(sm),palette(pal){}
 CRGB getColor(int,int,int) const {return CRGB(255,255,255);}
 CRGB getFlowColor(uint8_t index) const {return ColorFromPalette(palette,uint8_t(index+phase),255,LINEARBLEND);}
 void advance(uint32_t delta){phase+=delta;}
};
struct SoapTextureState {
 static constexpr size_t ScratchBytes = 1;
 SoapTextureState(const CRGBPalette16&,uint8_t*,uint32_t){}
 void advance(uint32_t){}
 CRGB getColor(uint8_t,uint8_t,uint8_t) const {return CRGB(255,255,255);}
};

struct TexturePlan { ShaderMode sMode; CRGBPalette16 palette; };
struct PaletteUtils {
 static CRGB fullValue(CRGB c){const uint8_t p=c.r>c.g?(c.r>c.b?c.r:c.b):(c.g>c.b?c.g:c.b);if(!p)return c;return CRGB(uint8_t(unsigned(c.r)*255/p),uint8_t(unsigned(c.g)*255/p),uint8_t(unsigned(c.b)*255/p));}
 static void logTexture(const char*,const TexturePlan&){}
 struct Description {};
 static Description lastPaletteDescription(){return {};}
 static void logTexture(const char*,ShaderMode,const Description&,unsigned=0){}
 static void logPalette(const char*,unsigned=0){}
 static void logColor(const char*,const char*,unsigned=0){}
 static void describePalette(const char*,int16_t=-1){}
 static const char *shaderName(ShaderMode){return "Shader";}
 static const char *getHueName(uint8_t){return "Red";}
 static CRGBPalette16 getMerkabaPalette(bool fourColor){return fourColor ? 100 : 101;}
 static TexturePlan getRandomMovingTexturePlan(){return {MODE_LINEAR_FLOW,RainbowColors_p};}
 static const char *getPaletteNameBuffer(){return "Rainbow";}
 static CRGBPalette16 getRandomPalette(bool=false){return RainbowColors_p;}
 static CRGBPalette16 getSmartPalette(ShaderMode,bool=false,bool=false){return RainbowColors_p;}
 static TexturePlan getRandomNonSolidTexturePlan(bool=false,bool=false){return {MODE_LINEAR_FLOW,RainbowColors_p};}
};
