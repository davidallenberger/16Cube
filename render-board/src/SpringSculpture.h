#pragma once
#include "GeometryEngine.h"
#include "AnimationStudySupport.h"

class SpringSculpture {
public:
    using Point=GeometryEngine::Point3;
    struct Settings {
        float turns=3.f,radiusFraction=.23f,wireRadius=.24f;
        float restHeightFraction=.69f,gravityHeights=2.4f;
        float stiffness=26.f,bendStiffness=8.f,damping=.85f;
        float contactBounce=.55f;
    };
    struct Body {
        Settings settings;
        Point base,top,velocity;
        float rest,gravity,radius,low,high,time=0,accumulator=0,nextKick=4;
        unsigned seed,kicks=0,contacts=0;
        Body(const Settings& controls,unsigned randomSeed=1):settings(controls),seed(randomSeed?randomSeed:1) {
            const float span=min(RNDR_X,min(RNDR_Y,RNDR_Z))-1;
            radius=span*settings.radiusFraction;
            base={RNDR_CX,RNDR_CY,.8f};
            low=base.z+max(2.8f,(RNDR_Z-1)*.20f);high=RNDR_Z-1-.9f;
            top={RNDR_CX,RNDR_CY,high};velocity={0,0,-float(RNDR_Z-1)};
            rest=(RNDR_Z-1)*settings.restHeightFraction;gravity=(RNDR_Z-1)*settings.gravityHeights;
        }
        float randomUnit(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return (seed&65535)/65535.f;}
        float energy() const {
            const float equilibrium=base.z+rest-gravity/settings.stiffness;
            const float dx=top.x-base.x,dy=top.y-base.y,dz=top.z-equilibrium;
            return .5f*(velocity.x*velocity.x+velocity.y*velocity.y+velocity.z*velocity.z)+
                .5f*settings.stiffness*dz*dz+.5f*settings.bendStiffness*(dx*dx+dy*dy);
        }
        void integrate(float dt,bool allowKicks=true) {
            time+=dt;
            if(allowKicks&&time>=nextKick&&(energy()<gravity*.8f||time>=nextKick+2)) {
                velocity.z=(randomUnit()<.65f?-1.f:1.f)*(RNDR_Z-1)*(1.2f+.6f*randomUnit());
                velocity.x=(randomUnit()-.5f)*(RNDR_X-1)*.9f;
                velocity.y=(randomUnit()-.5f)*(RNDR_Y-1)*.9f;
                nextKick=time+4+3*randomUnit();++kicks;
            }
            const float dx=top.x-base.x,dy=top.y-base.y,dz=top.z-base.z;
            const float length=max(.001f,sqrtf(dx*dx+dy*dy+dz*dz));
            const float force=-settings.stiffness*(length-rest)/length;
            velocity.x+=(force*dx-settings.bendStiffness*dx-settings.damping*velocity.x)*dt;
            velocity.y+=(force*dy-settings.bendStiffness*dy-settings.damping*velocity.y)*dt;
            velocity.z+=(force*dz-gravity-settings.damping*velocity.z)*dt;
            top.x+=velocity.x*dt;top.y+=velocity.y*dt;top.z+=velocity.z*dt;
            const float margin=radius+settings.wireRadius+.65f;
            const float lows[3]={margin,margin,low},highs[3]={RNDR_X-1-margin,RNDR_Y-1-margin,high};
            float* pos[3]={&top.x,&top.y,&top.z};float* vel[3]={&velocity.x,&velocity.y,&velocity.z};
            for(unsigned axis=0;axis<3;++axis){
                if(*pos[axis]<lows[axis]){*pos[axis]=lows[axis];if(*vel[axis]<0)*vel[axis]*=-settings.contactBounce;++contacts;}
                if(*pos[axis]>highs[axis]){*pos[axis]=highs[axis];if(*vel[axis]>0)*vel[axis]*=-settings.contactBounce;++contacts;}
            }
        }
        void step(float dt,bool allowKicks=true) {
            accumulator+=constrain(dt,0.f,.1f);
            constexpr float fixed=1.f/240;
            while(accumulator>=fixed){integrate(fixed,allowKicks);accumulator-=fixed;}
        }
        float coilRadius() const {
            const float wire=2*PI*settings.turns*radius;
            const float height=top.z-base.z;
            const float turns=2.f*float(PI)*settings.turns;
            return sqrtf(max(radius*radius*.85f,(wire*wire+rest*rest-height*height)/(turns*turns)));
        }
    };
    static void draw(const Body& body) {
        const auto material=[](float u){return ColorFromPalette(RainbowColors_p,uint8_t(lroundf(u*255)),255,LINEARBLEND);};
        GeometryEngine::drawCoiledSpring(body.base,body.top,body.coilRadius(),body.settings.turns,body.settings.wireRadius,material);
        // A weighted end cap, using the shared capsule primitive at zero length.
        GeometryEngine::drawSdfLine3D(body.top.x,body.top.y,body.top.z,body.top.x,body.top.y,body.top.z,.75f,material(1),false,true);
    }
    static void animate(uint32_t durationMs) {
        Body body(Settings{},random16());
        PaletteUtils::describePalette("Rainbow",11);PaletteUtils::logColor("Spring Sculpture","Three-turn spring / material-attached rainbow");
        AmbientMotion::run("Spring Sculpture",durationMs,[&](float,float dt){body.step(dt);},
            [&](float){draw(body);},sizeof(Body),0,false);
    }
};
