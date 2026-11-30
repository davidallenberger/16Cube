#pragma once
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"

// Filled, self-similar contours: new shapes emerge at the center and existing
// ones expand off the face. Fixed orientation, no rotation or breathing reset.
class Kaleidoscope {
public:
    enum class Look { HexagonStar, HexagonDiamond };
    static constexpr unsigned LayerCount=6;
    struct Settings {
        float layerSpacing=.24f;
        float layersPerSecond=.8f;
        float boundaryFeather=1.25f;
        float colorStepsPerSecond=4;
    };
    struct Layer {float radius,hue;bool secondary;};
    struct Frame {
        Layer layers[LayerCount];
        float hueDrift=0;
        Settings settings;
    };
    static const char* name(Look look) {
        return look==Look::HexagonStar?"Hexagon + Star":"Hexagon + Diamond";
    }
    static Frame frame(float seconds,const Settings& settings) {
        Frame result;result.settings=settings;
        const float travel=seconds*settings.layersPerSecond;
        const int generation=int(floorf(travel));
        const float phase=travel-generation;
        for(unsigned i=0;i<LayerCount;++i){
            const int identity=int(i)-generation;
            const bool secondary=(identity%2)!=0;
            result.layers[i]={settings.layerSpacing*(i+phase),
                              identity*97.f,secondary};
        }
        result.hueDrift=seconds*settings.colorStepsPerSecond;
        return result;
    }
    static float paletteAt(Look look,const Frame& state,float u,float v,float scale,float hexExtent=1,float otherExtent=1) {
        const float hex=GeometryEngine::regularPolygonGauge(u,v,6,0)/hexExtent;
        const bool star=look==Look::HexagonStar;
        const float other=star?GeometryEngine::starPolygonGauge(u,v,6,.50f)
                              :GeometryEngine::regularPolygonGauge(u,v,4,0)/.72f;
        const float secondaryGauge=other/otherExtent;
        const float slope=(1-.5f*cosf(PI/6))/(.5f*sinf(PI/6));
        const float otherInverse=star?1/sqrtf(1+slope*slope):.72f*cosf(PI/4);
        float hue=state.layers[LayerCount-1].hue,hexEdge=0,otherEdge=0;
        // Paint outside to inside. Shapes may cross their neighboring contour;
        // those cuts form symmetric color patches rather than black holes.
        for(int i=int(LayerCount)-1;i>=0;--i){
            const Layer& layer=state.layers[i];
            const float gauge=layer.secondary?secondaryGauge:hex;
            const float inverse=layer.secondary?otherInverse*otherExtent:cosf(PI/6)*hexExtent;
            // New contours start at zero radius, not a suddenly appearing
            // finite outline. Six slots include the fully offscreen tail.
            const float birth=constrain(layer.radius*scale/.5f,0.f,1.f);
            const float coverage=birth*GeometryEngine::contourFillCoverage(gauge,layer.radius,scale,inverse,state.settings.boundaryFeather);
            hue+=(layer.hue-hue)*coverage;
            const float edge=birth*constrain(1-fabsf(gauge-layer.radius)*scale*inverse/.85f,0.f,1.f);
            if(layer.secondary)otherEdge=max(otherEdge,edge);else hexEdge=max(hexEdge,edge);
        }
        // Highlight crossings with a third rainbow hue. Palette-space blending
        // remains fully lit and never mixes complementary RGB toward white.
        return hue+state.hueDrift+80*hexEdge*otherEdge;
    }
    static void drawFrame(Look look,float seconds,const Settings& settings) {
        const Frame state=frame(seconds,settings);
        // Normalize both families to the face boundary before spacing them.
        // Exponential radii left a huge final band; linear spacing keeps the
        // second family cutting through the outer region throughout travel.
        float hexExtents[3]={},otherExtents[3]={};
        const unsigned dims[3]={RNDR_X,RNDR_Y,RNDR_Z};
        for(unsigned axis=0;axis<3;++axis){
            const float w=(dims[axis==0?1:0]-1)*.5f;
            const float h=(dims[axis==2?1:2]-1)*.5f;
            const float scale=min(w,h),u=w/scale,v=h/scale;
            for(unsigned edge=0;edge<4;++edge)for(unsigned sample=0;sample<=32;++sample){
                const float t=-1+sample/16.f;
                const float x=edge<2?(edge?u:-u):t*u;
                const float y=edge<2?t*v:(edge==2?-v:v);
                hexExtents[axis]=max(hexExtents[axis],GeometryEngine::regularPolygonGauge(x,y,6,0));
                const float other=look==Look::HexagonStar?GeometryEngine::starPolygonGauge(x,y,6,.5f)
                    :GeometryEngine::regularPolygonGauge(x,y,4,0)/.72f;
                otherExtents[axis]=max(otherExtents[axis],other);
            }
        }
        GeometryEngine::paintCubeSurface([&](unsigned face,float u,float v,float scale){
            return paletteAt(look,state,u,v,scale,hexExtents[face/2],otherExtents[face/2]);
        },[](float position){
            return ColorFromPalette(RainbowColors_p,uint8_t(int(lroundf(position))&255),255);
        });
    }
    static void drawFrame(Look look,float seconds){drawFrame(look,seconds,Settings{});}
    static void animate(uint32_t durationMs,Look look) {
        AmbientMotion::run(name(look),durationMs,[](float,float){},
            [&](float seconds){drawFrame(look,seconds);},sizeof(Frame),0,false);
    }
};
