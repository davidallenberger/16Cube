#pragma once
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"

// A single coherent material surface; the rainbow never cycles or scrolls.
class LiquidSculpture {
public:
    static void drawFrame(float seconds) {
        static_assert(4*((RNDR_X*RNDR_Y*RNDR_Z+7)/8)<=SHARED_APP_MEMORY_BYTES,"Connected volume masks must fit shared scratch");
        if(!SharedAppMemory)return;
        const GeometryEngine::LiquidSculptureField field(seconds,min(RNDR_CX,min(RNDR_CY,RNDR_CZ)));
        GeometryEngine::rasterFractalVolume(1.f,.65f,field,
            [](GeometryEngine::FractalSample sample,GeometryEngine::Point3) {
                return ColorFromPalette(RainbowColors_p,uint8_t(int(lroundf(sample.orbitTrap))&255),255,LINEARBLEND);
            });
        GeometryEngine::keepLargestVoxelComponent(SharedAppMemory,96);
    }
    static void animate(uint32_t durationMs) {
        PaletteUtils::describePalette("Rainbow",11);
        PaletteUtils::logColor("Liquid Sculpture","Material-attached rainbow / one connected stirred body");
        AmbientMotion::run("Liquid Sculpture",durationMs,[](float,float){},
            [](float seconds){drawFrame(seconds);},0,0,false);
    }
};
