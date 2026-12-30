#include <Arduino.h>
#include "CommandState.cpp"
#include <assert.h>
#include <thread>
#include <stdio.h>
SerialStub Serial,Serial2;
unsigned long millis(){return 100;}uint32_t esp_random(){return 123;}
int main(){
    using CubinaWire::Mode;CommandState::begin();CommandState::selectMode(Mode::Game,CubinaWire::InputId::Cable,true);
    CommandState::setReady(true);assert(CommandState::takeForSend().ready);
    assert(CommandState::snapshot().input==CubinaWire::InputId::Cable);CommandState::selectMode(Mode::AudioLine,CubinaWire::InputId::Bluetooth,false);assert(!CommandState::snapshot().ready);
    AudioPayload live = {};
    live.mode = 2;
    live.volumeRaw = 80;
    for (auto &band : live.fftResult) {
        band = live.volumeRaw;
    }
    CommandState::publishAudio(live, 7);
    const CommandSnapshot beforeRepeat = CommandState::snapshot();
    CommandState::togglePlaybackHold();
    const CommandSnapshot held = CommandState::snapshot();
    assert(held.playbackHeld);
    assert(held.revision == beforeRepeat.revision);
    assert(held.mode == beforeRepeat.mode);
    assert(held.ready && held.audio.volumeRaw == 80);
    CommandState::togglePlaybackHold();
    assert(!CommandState::snapshot().playbackHeld);
    CommandState::repeatModeDemand();
    const CommandSnapshot afterRepeat = CommandState::snapshot();
    assert(afterRepeat.revision == beforeRepeat.revision + 1);
    assert(afterRepeat.mode == beforeRepeat.mode);
    assert(afterRepeat.ready == beforeRepeat.ready);
    assert(afterRepeat.capturedMs == beforeRepeat.capturedMs);
    assert(afterRepeat.beats == beforeRepeat.beats);
    assert(afterRepeat.audio.volumeRaw == 80);
    live.attackCount = 1;
    live.attackStrength = 180;
    live.attackBands = 4;
    CommandState::publishAudio(live, 7);
    live.attackStrength = 0;
    live.attackBands = 0;
    CommandState::publishAudio(live, 7);
    assert(CommandState::snapshot().audio.attackStrength == 180);
    assert(CommandState::takeForSend(false).audio.attackStrength == 180);
    assert(CommandState::takeForSend(true).audio.attackStrength == 180);
    assert(CommandState::snapshot().audio.attackStrength == 0);
    assert(CommandState::snapshot().audio.attackCount == 1);
    // Exercise the real CommandState mutex with concurrent publication/read.
    std::thread writer([]{for(int n=0;n<5000;++n){AudioPayload v={};v.mode=2;v.volumeRaw=n%256;
        for(auto& x:v.fftResult)x=v.volumeRaw;CommandState::publishAudio(v,n);}});
    for(int n=0;n<5000;++n){auto r=CommandState::snapshot();if(r.ready)for(auto x:r.audio.fftResult)assert(x==r.audio.volumeRaw);}
    writer.join();puts("Command state tests passed: coherent snapshots, pending attack, mode clear, concurrent publication.");
}
