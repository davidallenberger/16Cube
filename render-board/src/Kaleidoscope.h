#pragma once
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"

// Traditional mirror-sector compositions, kept coarse enough for 16x16 and
// 10x16 faces. This replaces the octant-texture audition, not the texture pool.
class Kaleidoscope {
public:
    enum class Look { Hexagons, Prisms, Diamonds, StainedHexagons, DiamondIris };
    static const char* name(Look look) {
        switch(look){
            case Look::Hexagons:return "Kaleido Hexagons";
            case Look::Prisms:return "Kaleido Prisms";
            case Look::Diamonds:return "Kaleido Diamonds";
            case Look::StainedHexagons:return "Stained Hexagons";
            default:return "Diamond Iris";
        }
    }
    struct Drawing {
        GeometryEngine::ColoredFaceSegment lines[36];
        unsigned count=0;
        void add(float ax,float ay,float bx,float by,CRGB color,float angle=0) {
            if(count>=36)return;
            const float c=cosf(angle),s=sinf(angle);
            lines[count++]={c*ax-s*ay,s*ax+c*ay,c*bx-s*by,s*bx+c*by,color};
        }
        void polygon(unsigned sides,float radius,float angle,CRGB color) {
            for(unsigned i=0;i<sides;++i){
                const float a=i*TWO_PI/sides,b=(i+1)*TWO_PI/sides;
                add(radius*cosf(a),radius*sinf(a),radius*cosf(b),radius*sinf(b),color,angle);
            }
        }
    };
    static Drawing drawing(Look look,float seconds) {
        Drawing result;
        // Distinct color families identify the line groups. The whole set
        // traverses Rainbow slowly, without per-frame random color changes.
        const uint8_t phase=uint8_t(unsigned(seconds*8)&255);
        const CRGB first=ColorFromPalette(RainbowColors_p,phase,255);
        const CRGB second=ColorFromPalette(RainbowColors_p,uint8_t(phase+85),255);
        const CRGB third=ColorFromPalette(RainbowColors_p,uint8_t(phase+170),255);
        const float turn=.26f*seconds;
        if(look==Look::Hexagons){
            // Three large concentric outlines retain common sixfold mirror
            // axes while their radii advance and retreat at staggered phases.
            const CRGB colors[3]={first,second,third};
            for(unsigned layer=0;layer<3;++layer)
                result.polygon(6,.23f+layer*.29f+.055f*sinf(seconds*1.3f-layer*.9f),turn,colors[layer]);
        }else if(look==Look::Prisms){
            // Six reflected isosceles wedges: equal-colored side rails,
            // contrasting crossbars, and one separate inner hexagon.
            const float opening=.25f+.075f*sinf(seconds*1.1f);
            const float inner=.19f+.045f*sinf(seconds*1.5f);
            const float outer=.87f+.035f*cosf(seconds*.8f);
            for(unsigned sector=0;sector<6;++sector){
                const float angle=turn+sector*TWO_PI/6;
                const float x=outer*cosf(opening),y=outer*sinf(opening);
                result.add(inner,0,x,y,first,angle);
                result.add(inner,0,x,-y,first,angle);
                result.add(x,y,x,-y,second,angle);
            }
            result.polygon(6,.28f+.035f*cosf(seconds*1.5f),turn+PI/6,third);
        }else{
            // One angular elbow is explicitly reflected in X and Y. Each
            // arm has the same mirrored bend; nested diamonds frame it.
            const float elbow=.32f+.11f*sinf(seconds*1.2f),tip=.13f+.06f*cosf(seconds*1.4f);
            for(int sx:{-1,1})for(int sy:{-1,1}){
                result.add(0,sy*.19f,sx*elbow,sy*.58f,first,-turn);
                result.add(sx*elbow,sy*.58f,sx*.83f,sy*tip,second,-turn);
            }
            result.polygon(4,.94f,-turn,third);
            result.polygon(4,.22f,-turn,third);
        }
        return result;
    }
    static void drawFrame(Look look,float seconds) {
        if(look==Look::StainedHexagons||look==Look::DiamondIris){
            const bool hex=look==Look::StainedHexagons;
            const unsigned sides=hex?6:4;
            const float angle=(hex?.21f:-.26f)*seconds;
            const float breath=.04f*sinf(seconds*1.2f);
            for(unsigned face=0;face<6;++face)GeometryEngine::paintOuterFace(face,.90f,[&](float u,float v,float scale){
                const float gauge=GeometryEngine::regularPolygonGauge(u,v,sides,angle);
                const float inner=hex?.08f:.22f+.07f*sinf(seconds*1.3f);
                const float coverage=GeometryEngine::polygonBandCoverage(gauge,sides,inner,.93f+breath,scale);
                if(coverage<=0)return CRGB(0,0,0);
                const auto ease=[](float x){x=constrain(x,0.f,1.f);return x*x*(3-2*x);};
                // Broad, solid-color bands, with short hue transitions instead
                // of RGB mixing. Reflected angular facets emphasize the sides.
                const float band=85*ease((gauge-(hex?.26f:.43f)-breath)/.09f)
                                +85*ease((gauge-(hex?.57f:.68f)+breath)/.09f);
                const float facet=(hex?22.f:34.f)*(.5f+.5f*cosf(sides*(atan2f(v,u)-angle)));
                CRGB color=ColorFromPalette(RainbowColors_p,uint8_t(unsigned(seconds*8+band+facet)&255),255);
                if(coverage<1)color.nscale8(uint8_t(lroundf(coverage*255)));
                return color;
            });
            return;
        }
        const Drawing frame=drawing(look,seconds);
        for(unsigned face=0;face<6;++face)
            GeometryEngine::drawFaceSegments(face,frame.lines,frame.count);
    }
    static void animate(uint32_t durationMs,Look look) {
        AmbientMotion::run(name(look),durationMs,[](float,float){},
            [&](float seconds){drawFrame(look,seconds);},sizeof(Drawing),0,false);
    }
};
