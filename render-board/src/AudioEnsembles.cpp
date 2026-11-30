// Independent Apotheneum-inspired concepts, not ports of its artwork/code.
// Three isolated auditions; the shared audio pipeline and existing effects
// remain unchanged. Every distance and stroke is scaled to the active canvas.
#include "Audio.h"
#include "AudioEnsembleMotion.h"
#include "GeometryEngine.h"
#include "TestDemo.h"

namespace {
    using GeometryEngine::Point3;
    using AudioEnsembleMotion::Settings;
    using AudioEnsembleMotion::Motion;
    constexpr float Tau=AudioEnsembleMotion::Tau;
    float blendValue(float a,float b,float t){return a+(b-a)*t;}
    Point3 blendPoint(Point3 a,Point3 b,float t){return {blendValue(a.x,b.x,t),blendValue(a.y,b.y,t),blendValue(a.z,b.z,t)};}
    float shortestSpan(){return min(RNDR_X,min(RNDR_Y,RNDR_Z))-1;}
    CRGB hue(float index){return ColorFromPalette(RainbowColors_p,uint8_t(int(index)&255),255,LINEARBLEND);}

    struct Ring {Point3 center,u,v;float radius;};
    Ring hoop(unsigned member,unsigned formation,const Motion& motion,const Settings& settings){
        const float span=shortestSpan(),lane=float(member)-1;
        Point3 center{RNDR_CX,RNDR_CY,RNDR_CZ},angles{0,0,0};
        if(formation==0){
            center.z+=lane*.28f*(RNDR_Z-1);
            angles={8*lane,6*lane,0};
        }else if(formation==1){
            angles={member==1?90.f:0.f,member==2?90.f:0.f,0};
        }else{
            const float a=member*Tau/3;
            center.x+=.14f*span*cosf(a);center.y+=.14f*span*sinf(a);
            center.z+=lane*.08f*(RNDR_Z-1);
            angles={30*cosf(a),30*sinf(a),0};
        }
        // A hit opens the whole arrangement, rather than coloring random dots.
        center.x+=lane*.07f*span*motion.hit;
        const GeometryEngine::TumbleRotation rotation(angles);
        return {center,rotation.apply({1,0,0}),rotation.apply({0,1,0}),
                span*(settings.hoopRadiusFraction+.045f*motion.level+.025f*motion.hit)};
    }
    void drawHoops(const Motion& motion,const Settings& settings){
        Ring rings[3];
        const unsigned configuration=motion.formation(settings);
        const float mix=motion.formationBlend(settings);
        for(unsigned i=0;i<3;++i){
            const Ring a=hoop(i,configuration,motion,settings),b=hoop(i,(configuration+1)%3,motion,settings);
            // Interpolated bases need orthonormalizing: preserve circular tubes
            // while the group moves between stack, crossed and open formations.
            Point3 u=blendPoint(a.u,b.u,mix),v=blendPoint(a.v,b.v,mix);
            const float ul=sqrtf(u.x*u.x+u.y*u.y+u.z*u.z);u={u.x/ul,u.y/ul,u.z/ul};
            const float dot=u.x*v.x+u.y*v.y+u.z*v.z;v={v.x-dot*u.x,v.y-dot*u.y,v.z-dot*u.z};
            const float vl=sqrtf(v.x*v.x+v.y*v.y+v.z*v.z);v={v.x/vl,v.y/vl,v.z/vl};
            rings[i]={blendPoint(a.center,b.center,mix),u,v,blendValue(a.radius,b.radius,mix)};
            // Keep the tube inside every canvas face through all formations,
            // including the narrower desktop cuboid and a full-strength kick.
            const float center[3]={rings[i].center.x,rings[i].center.y,rings[i].center.z};
            const float axisU[3]={u.x,u.y,u.z},axisV[3]={v.x,v.y,v.z};
            const unsigned dims[3]={RNDR_X,RNDR_Y,RNDR_Z};
            for(unsigned axis=0;axis<3;++axis){
                const float reach=sqrtf(axisU[axis]*axisU[axis]+axisV[axis]*axisV[axis]);
                if(reach>.001f){const float available=min(center[axis],dims[axis]-1-center[axis])-settings.hoopTubeFraction*shortestSpan();
                    rings[i].radius=min(rings[i].radius,max(.1f,available/reach));}
            }
        }
        GeometryEngine::rasterFractalVolume(1,.65f,[&](Point3 p){
            p.x+=RNDR_CX;p.y+=RNDR_CY;p.z+=RNDR_CZ;
            float distance=1e9f;unsigned nearest=0;
            for(unsigned i=0;i<3;++i){const auto& r=rings[i];
                const float d=GeometryEngine::torusDistance(p,r.center,r.u,r.v,r.radius,settings.hoopTubeFraction*shortestSpan());
                if(d<distance){distance=d;nearest=i;}}
            return GeometryEngine::FractalSample{distance,float(nearest)};
        },[&](GeometryEngine::FractalSample sample,Point3 p){
            // A coherent family of hues drifts slowly. Strongest geometry wins
            // at crossings; additive RGB cannot bleach the overlap white.
            return hue(motion.seconds*7+sample.orbitTrap*38+p.z*2);
        });
    }

    void drawSheets(const Motion& motion,const Settings& settings,const TextureState& texture){
        Point3 centers[3],u[3],v[3];
        const float span=shortestSpan();
        const float journey=motion.beats/settings.formationBeats;
        const float angle=24*sinf(journey*Tau/3);
        for(unsigned i=0;i<3;++i){
            const float lane=float(i)-1;
            centers[i]={RNDR_CX,RNDR_CY+lane*span*(.12f+.15f*motion.level+.04f*motion.hit),RNDR_CZ};
            const GeometryEngine::TumbleRotation rotation({0,0,angle+lane*12*sinf(journey*Tau/3)});
            u[i]=rotation.apply({1,0,0});v[i]=rotation.apply({0,0,1});
        }
        GeometryEngine::rasterFractalVolume(1,.60f,[&](Point3 p){
            p.x+=RNDR_CX;p.y+=RNDR_CY;p.z+=RNDR_CZ;
            float distance=1e9f;unsigned nearest=0;
            const float phase=motion.beats*.45f+motion.seconds*.18f;
            for(unsigned i=0;i<3;++i){
                const float d=GeometryEngine::wavePatchDistance(p,centers[i],u[i],v[i],.43f*(RNDR_X-1),.42f*(RNDR_Z-1),
                    span*settings.sheetAmplitudeFraction*(.35f+.65f*motion.level+motion.hit),phase+i*.6f,settings.sheetThicknessFraction*span);
                if(d<distance){distance=d;nearest=i;}}
            return GeometryEngine::FractalSample{distance,float(nearest)};
        },[&](GeometryEngine::FractalSample,Point3 p){
            return texture.getColor(uint8_t(constrain(lroundf(p.x+RNDR_CX),0L,long(RNDR_X-1))),
                                    uint8_t(constrain(lroundf(p.y+RNDR_CY),0L,long(RNDR_Y-1))),
                                    uint8_t(constrain(lroundf(p.z+RNDR_CZ),0L,long(RNDR_Z-1))));
        });
    }

    void line(Point3 a,Point3 b,CRGB color){
        GeometryEngine::drawWuLine3D(lroundf(a.x*256),lroundf(a.y*256),lroundf(a.z*256),
                                    lroundf(b.x*256),lroundf(b.y*256),lroundf(b.z*256),color);
    }
    struct Architecture {
        float height[8]={};float reveal[8]={};
        unsigned step=0;
        Architecture(){height[0]=.35f;reveal[0]=1;}
        void draw(const Motion& motion,float dt){
            const unsigned next=unsigned(motion.beats)%24;
            if(next!=step && next<8)height[next]=.28f+.60f*motion.level;
            step=next;
            const unsigned count=step<8?step+1:step<16?8:24-step;
            // Build eight tangent portals; retain them, sway as one structure,
            // then dismantle one per beat. This is a counted cycle, not a claim
            // that the shared beat clock knows the song's bar boundaries.
            const float span=shortestSpan(),radius=.33f*span,halfWidth=.10f*span;
            const float sway=step>=8&&step<16?.08f*span*sinf(motion.beats*.6f):0;
            for(unsigned i=0;i<8;++i){
                reveal[i]=AudioEnsembleMotion::follow(reveal[i],i<count?1:0,dt,.12f);
                if(reveal[i]<.005f)continue;
                const float angle=i*Tau/8,c=cosf(angle),s=sinf(angle);
                const float x=RNDR_CX+radius*c,y=RNDR_CY+radius*s;
                const float z=.06f*(RNDR_Z-1),top=min(.94f*(RNDR_Z-1),z+reveal[i]*((height[i]?height[i]:.35f)*(RNDR_Z-1)+motion.hit*.08f*span));
                Point3 a{x-s*halfWidth,y+c*halfWidth,z},b{x+s*halfWidth,y-c*halfWidth,z};
                Point3 at{a.x+sway,a.y,top},bt{b.x+sway,b.y,top};
                const CRGB color=hue(i*30+motion.seconds*4);
                line(a,at,color);line(at,bt,color);line(bt,b,color);
            }
        }
    };

    void run(unsigned kind){
        const Settings settings;Motion motion;Architecture architecture;
        const TexturePlan plan=PaletteUtils::getRandomMovingTexturePlan();
        TextureState texture(plan.sMode,plan.palette,1);
        if(kind==1)PaletteUtils::logTexture("Ensemble Sheets",plan);
        uint32_t last=millis();
        while(TestDemo::audioRoutineRunning()){
            const uint32_t now=millis();const float dt=min(.1f,uint32_t(now-last)*.001f);last=now;
            const auto audio=RemoteInputs::audio();
            motion.advance(audio.beatAngle(1)/Tau,audio.volumeSm/100.f,audio.dedicatedBassKick||audio.bassKick,dt,settings);
            texture.advance(uint32_t(lroundf(dt*1000)));
            clearAll();
            if(kind==0)drawHoops(motion,settings);
            else if(kind==1)drawSheets(motion,settings,texture);
            else architecture.draw(motion,dt);
            showCube();
            const uint32_t spent=uint32_t(millis()-now);
            if(spent<25)delay(25-spent);else yield();
        }
    }
}

void Audio::ensoHoops(){run(0);}
void Audio::ensembleSheets(){run(1);}
void Audio::beatArchitecture(){run(2);}
