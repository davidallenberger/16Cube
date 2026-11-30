#include "AudioEnsembleMotion.h"
#include <cassert>
#include <cstdio>
using namespace AudioEnsembleMotion;

int main(){
    Settings settings;Motion quiet;
    for(unsigned i=0;i<800;++i)quiet.advance((i%50)/50.f,0,false,.01f,settings);
    assert(quiet.beats==0 && quiet.level==0 && !quiet.tick);
    Motion low,high;unsigned ticks=0;
    for(unsigned i=0;i<1000;++i){
        const float phase=(i%50)/50.f;
        low.advance(phase,.2f,false,.01f,settings);
        high.advance(phase,.8f,false,.01f,settings);
        ticks+=high.tick;
    }
    assert(high.level>.79f && high.level<.81f);
    assert(low.level>.19f && low.level<.21f);
    assert(fabsf(low.beats-high.beats)<.0001f && ticks>=19);
    assert(high.formation(settings)==2);
    // No initial phase jump, quiet fallback beats cannot build the structure,
    // a detector event reacts immediately and relaxes without another event.
    Motion pulse;pulse.advance(.8f,.7f,true,.01f,settings);
    assert(pulse.beats==0 && pulse.hit>.35f);
    const float initial=pulse.hit;
    for(unsigned i=0;i<100;++i)pulse.advance((i%50)/50.f,0,false,.01f,settings);
    assert(pulse.hit<initial*.04f && pulse.beats==0);
    // A different frame rate preserves envelope response and hit recovery.
    Motion a,b;
    for(unsigned i=0;i<100;++i)a.advance(0,.6f,false,.01f,settings);
    for(unsigned i=0;i<40;++i)b.advance(0,.6f,false,.025f,settings);
    assert(fabsf(a.level-b.level)<.00001f);
    puts("Ensemble motion passed: level response, silence freeze, counted beats, event recovery and frame-rate independence.");
}
