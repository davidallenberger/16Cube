#pragma once
#include <math.h>
#include <stdint.h>

// Render-side artistic state only. This consumes the shared audio snapshot's
// level, beat phase and event; it neither detects audio nor defines a tempo.
namespace AudioEnsembleMotion {
    constexpr float Tau=6.28318530718f;
    inline float unit(float x){return x<0?0:x>1?1:x;}
    inline float smooth(float x){x=unit(x);return x*x*(3-2*x);}
    inline float follow(float current,float target,float seconds,float response){
        return current+(target-current)*(1-expf(-seconds/response));
    }
    struct Settings {
        float volumeGain=1;
        float attackSeconds=.06f,releaseSeconds=.35f,hitRecoverySeconds=.28f;
        float formationBeats=8;
        float hoopRadiusFraction=.30f,hoopTubeFraction=.035f;
        float sheetAmplitudeFraction=.09f,sheetThicknessFraction=.025f;
    };
    struct Motion {
        float level=0,hit=0,beats=0,seconds=0;
        bool tick=false;
        float previousPhase=0;
        bool initialized=false;
        void advance(float normalizedPhase,float inputLevel,bool event,float dt,const Settings& s){
            dt=dt<0?0:dt>.1f?.1f:dt;
            seconds+=dt;inputLevel=unit(inputLevel*s.volumeGain);
            level=follow(level,inputLevel,dt,inputLevel>level?s.attackSeconds:s.releaseSeconds);
            float delta=normalizedPhase-previousPhase;
            if(delta<-.5f)delta+=1;
            if(!initialized || delta<0 || delta>.5f)delta=0;
            previousPhase=normalizedPhase;initialized=true;
            const unsigned before=unsigned(beats);
            // Silence retains a sparse, recognizable form. Do not build a
            // structure from the beat clock's deliberate quiet fallback tempo.
            if(inputLevel>.015f)beats+=delta;
            tick=unsigned(beats)!=before;
            hit*=expf(-dt/s.hitRecoverySeconds);
            if(event)hit=fmaxf(hit,.35f+.65f*level);
        }
        unsigned formation(const Settings& s)const{return unsigned(beats/s.formationBeats)%3;}
        float formationBlend(const Settings& s)const{return smooth(fmodf(beats/s.formationBeats,1));}
    };
}
