#include "UARTReceiver.cpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

SerialStub Serial;
SerialStub Serial2;
static uint32_t clockMs = 0;
unsigned long millis() {
    return clockMs;
}

static float angleDistance(float a, float b) {
    float difference = a - b;
    const float turn = 6.283185307f;
    difference -= floorf(difference / turn + 0.5f) * turn;
    return fabsf(difference);
}

int main() {
    using namespace CubinaWire;
    using RemoteInputs::Detail::AudioFrameClock;
    RemoteInputs::begin();
    Packet packet;
    packet.mode = Mode::AudioBluetooth;
    packet.flags = SOURCE_READY;
    packet.session = 1;
    packet.modeRevision = 1;
    AudioPayload payload = {};
    payload.mode = 2;
    payload.volumeRaw = 100;
    payload.volumeSm = 80;
    payload.sampleAvg = 60;
    payload.fftResult[7] = 55;
    uint32_t kicks = 0;

    auto send = [&] {
        ++packet.sequence;
        writeAudio(packet, payload, kicks);
        accept(packet);
    };
    send();
    RemoteInputs::beginFrame();
    const auto first = RemoteInputs::audio();
    assert(first.volumeRaw == 100 && first.volumeSm == 80 && first.volumeAvg == 60);
    assert(first.fftResult[7] == 55);
    assert(!first.bassKick && !first.midAttack && !first.highAttack);

    // Every band belongs to exactly one private musical group.
    for (unsigned band = 0; band < 16; ++band) {
        ++payload.attackCount;
        payload.attackStrength = 128;
        payload.attackBands = uint16_t(1u << band);
        send();
        RemoteInputs::beginFrame();
        const auto frame = RemoteInputs::audio();
        assert(frame.bassKick == (band < 4));
        assert(!frame.dedicatedBassKick);
        assert(frame.midAttack == (band >= 4 && band <= 10));
        assert(frame.highAttack == (band >= 11));
        const auto again = RemoteInputs::audio();
        assert(frame.bassKick == again.bassKick && frame.midAttack == again.midAttack);
        RemoteInputs::beginFrame();
        assert(!RemoteInputs::audio().bassKick && !RemoteInputs::audio().midAttack);
        assert(!RemoteInputs::audio().highAttack);
    }

    // Freeze at the checkpoint; an arrival cannot change a frame being drawn.
    const auto before = RemoteInputs::audio();
    ++payload.attackCount;
    payload.attackBands = 0xFFFF;
    send();
    assert(!RemoteInputs::audio().bassKick && !RemoteInputs::audio().highAttack);
    assert(RemoteInputs::audio().beatAngle(10) == before.beatAngle(10));
    payload.attackStrength = 0;
    payload.attackBands = 0;
    send(); // Later quiet packet must not erase the pending event.
    RemoteInputs::beginFrame();
    assert(RemoteInputs::audio().bassKick && RemoteInputs::audio().midAttack);
    assert(RemoteInputs::audio().highAttack);
    RemoteInputs::beginFrame();

    // Sensitivity is a read-only artistic threshold, independent of levels.
    ++payload.attackCount;
    payload.attackBands = 0x0080;
    payload.attackStrength = 20;
    send();
    RemoteInputs::beginFrame();
    assert(!RemoteInputs::audio().midAttack);
    assert(RemoteInputs::audio(2).midAttack);
    assert(!RemoteInputs::audio(0).midAttack);
    assert(!RemoteInputs::audio(-1).midAttack);
    assert(!RemoteInputs::audio(std::numeric_limits<float>::quiet_NaN()).midAttack);
    assert(RemoteInputs::audio(2).volumeSm == 80);
    assert(RemoteInputs::audio(2).fftResult[7] == 55);

    ++kicks;
    payload.beat = 1;
    payload.attackStrength = 0;
    payload.attackBands = 0;
    send();
    RemoteInputs::beginFrame();
    assert(RemoteInputs::audio().bassKick);
    assert(RemoteInputs::audio().dedicatedBassKick);
    assert(RemoteInputs::audio(0.1f).dedicatedBassKick);
    assert(!RemoteInputs::audio(0).hasAttack() && !RemoteInputs::audio(0).dedicatedBassKick);
    RemoteInputs::beginFrame();
    assert(!RemoteInputs::audio().bassKick && !RemoteInputs::audio().dedicatedBassKick);

    // No read advances the clock, even if wall time changes during the frame.
    const float frozenAngle = RemoteInputs::audio().beatAngle(10);
    clockMs += 50;
    assert(RemoteInputs::audio().beatAngle(10) == frozenAngle);
    RemoteInputs::beginFrame();
    assert(RemoteInputs::audio().beatAngle(10) != frozenAngle);

    // Quiet packets keep audio fresh without making an old event fresh.
    ++payload.attackCount;
    payload.attackStrength = 200;
    payload.attackBands = 0x8000;
    payload.beat = 0;
    send();
    clockMs += 251;
    payload.attackStrength = 0;
    payload.attackBands = 0;
    send();
    RemoteInputs::beginFrame();
    assert(RemoteInputs::audio().volumeSm == 80);
    assert(!RemoteInputs::audio().highAttack);

    // Revision/source changes clear events and previous-source levels.
    ++payload.attackCount;
    payload.attackStrength = 200;
    payload.attackBands = 0xFFFF;
    send();
    ++packet.modeRevision;
    packet.type = Type::Status;
    packet.mode = Mode::AudioMic;
    packet.length = 0;
    ++packet.sequence;
    accept(packet);
    RemoteInputs::beginFrame();
    assert(RemoteInputs::audio().volumeSm == 0);
    assert(!RemoteInputs::audio().bassKick && !RemoteInputs::audio().midAttack);

    // Source data expires even while heartbeats keep the link alive.
    packet.mode = Mode::AudioBluetooth;
    ++packet.modeRevision;
    payload.attackStrength = 0;
    payload.attackBands = 0;
    send();
    RemoteInputs::beginFrame();
    clockMs += 251;
    packet.type = Type::Status;
    packet.length = 0;
    ++packet.sequence;
    accept(packet);
    RemoteInputs::beginFrame();
    assert(RemoteInputs::control().linked);
    assert(RemoteInputs::audio().volumeSm == 0);
    assert(RemoteInputs::audio().fftResult[7] == 0);

    // Production clock: ten beats take five seconds at 120 BPM. Once locked,
    // check the full multi-beat cycle, not ten repetitions of one beat phase.
    // v4 flag reaches the flat frame only while the audio is fresh.
    {
        AudioFrameClock flagClock;
        AudioPayload corrected = payload;
        corrected.tempoFlags = SPECTRUM_CORRECTED;
        assert(flagClock.update(corrected, true, 0, 0).spectrumCorrected);
        assert(!flagClock.update(corrected, false, 20, 20).spectrumCorrected);
        corrected.tempoFlags = 0;
        assert(!flagClock.update(corrected, true, 40, 40).spectrumCorrected);
    }
    // v6 strong beats: the render clock's strong/weak beat follows the command board's,
    // whatever this clock's own beat count is; unlocked or stale = unknown.
    {
        AudioFrameClock bar;
        AudioPayload music = payload;
        music.tempoBpm100 = 12000;
        music.tempoFlags = AUDIO_ACTIVE | TEMPO_LOCKED;
        music.pairConfidence = 200;
        music.intensity = 77;
        music.presence[1] = 140;
        unsigned checked = 0;
        for (uint32_t time = 0; time <= 8000; time += 10) {
            const uint32_t beat = time / 500;
            music.tempoPhase = uint16_t((time % 500) * 65536u / 500);
            music.beatInPair = uint8_t((beat + 1) % 2); // Odd beats are strong.
            const auto frame = bar.update(music, true, time, time);
            assert(frame.intensity == 77 && frame.presence[1] == 140 && frame.tempoLocked);
            const unsigned inBeat = time % 500;
            if (time >= 4000 && inBeat >= 100 && inBeat <= 400) { // After the rate settles.
                assert(frame.beatInPair() == music.beatInPair && frame.pairConfidence == 200);
                const float expected = (float(music.beatInPair) + inBeat / 500.0f) * 6.283185307f / 2.0f;
                assert(fabsf(frame.pairAngle() - expected) < 0.05f);
                ++checked;
            }
        }
        assert(checked > 200);
        music.beatInPair = BEAT_IN_PAIR_UNKNOWN;
        music.pairConfidence = 0;
        assert(bar.update(music, true, 8010, 8010).beatInPair() == 255);
        music.beatInPair = 1;
        music.pairConfidence = 200;
        music.tempoFlags = AUDIO_ACTIVE;
        const auto unlocked = bar.update(music, true, 8020, 8020);
        assert(unlocked.beatInPair() == 255 && !unlocked.tempoLocked); // Unlocked: BPM is only a guess.
        const auto stale = bar.update(music, false, 8030, 8030);
        assert(stale.intensity == 0 && !stale.tempoLocked);
    }
    // v7 phrase: the render clock's whole beats follow the command board's
    // beat in phrase, so beatAngle(8) starts on beat 1; a re-alignment moves
    // the count forward only (0..7 beats), and unlocked = unknown.
    {
        AudioFrameClock clock;
        AudioPayload music = payload;
        music.tempoBpm100 = 12000;
        music.tempoFlags = AUDIO_ACTIVE | TEMPO_LOCKED;
        music.phraseConfidence = 255;
        unsigned checked = 0, realigned = 0;
        float lastPosition = -1.0f, jump = 0.0f;
        for (uint32_t time = 0; time <= 16000; time += 10) {
            const uint32_t beat = time / 500;
            // Phrase origin 3 beats in, then (from 10 s) one beat later, so each
            // beat's place drops by one: the count must jump forward 7 beats,
            // not back 1.
            const uint32_t origin = time < 10000 ? 3 : 4;
            music.tempoPhase = uint16_t((time % 500) * 65536u / 500);
            music.beatInPhrase = uint8_t((beat + 8 - origin) % 8);
            music.beatInPair = music.beatInPhrase % 2;
            music.pairConfidence = 200;
            const auto frame = clock.update(music, true, time, time);
            const float position = frame.beatAngle(960) / 6.283185307f * 960.0f;
            if (lastPosition >= 0.0f) {
                float step = position - lastPosition;
                if (step < -480.0f) step += 960.0f;
                assert(step > -0.05f && step < 8.0f); // Never back; at most 7 beats + one frame.
                if (step > 0.5f) {
                    ++realigned;
                    jump = step;
                }
            }
            lastPosition = position;
            const unsigned inBeat = time % 500;
            if (time >= 4000 && inBeat >= 100 && inBeat <= 400 && (time < 10000 || time >= 11000)) {
                assert(frame.beatInPhrase() == music.beatInPhrase && frame.phraseConfidence == 255);
                assert(int(frame.beatAngle(8) / (6.283185307f / 8.0f)) == music.beatInPhrase);
                assert(frame.beatInPair() == music.beatInPhrase % 2);
                ++checked;
            }
        }
        assert(checked > 400);
        // The first alignment happens on the first locked frame; the one at
        // 10 s jumps 7 beats forward.
        assert(realigned == 1 && jump > 6.9f && jump < 7.1f);
        music.tempoFlags = AUDIO_ACTIVE;
        assert(clock.update(music, true, 16010, 16010).beatInPhrase() == 255);
    }
    // Section scale (corrected spectrum only): drops unchanged, breakdowns smaller, faint
    // levels kept, unscaled() restores what was sent, old frames untouched.
    {
        AudioFrameClock scaleClock;
        AudioPayload music = payload;
        music.tempoFlags = AUDIO_ACTIVE | SPECTRUM_CORRECTED;
        music.volumeSm = 100;
        music.fftResult[3] = 200;
        music.fftResult[4] = 10;
        music.intensity = 255;
        auto frame = scaleClock.update(music, true, 0, 0);
        assert(frame.volumeSm == 100 && frame.fftResult[3] == 200 && frame.sectionScale == 1.0f);
        music.intensity = 0;
        frame = scaleClock.update(music, true, 10, 10);
        assert(frame.volumeSm == 45 && frame.fftResult[3] == 90 && frame.fftResult[4] == 10);
        assert(frame.unscaled().volumeSm == 100 && frame.unscaled().fftResult[3] == 200);
        music.intensity = 90; // Half the knee: scale 0.725.
        frame = scaleClock.update(music, true, 20, 20);
        assert(frame.volumeSm == 73);
        music.tempoFlags = AUDIO_ACTIVE; // Old: intensity is not sent, nothing scales.
        music.intensity = 0;
        assert(scaleClock.update(music, true, 30, 30).volumeSm == 100);
        music.tempoFlags = AUDIO_ACTIVE | SPECTRUM_CORRECTED;
        RemoteInputs::Detail::sectionScale().enabled = false;
        assert(scaleClock.update(music, true, 40, 40).volumeSm == 100);
        RemoteInputs::Detail::sectionScale().enabled = true;
    }
    // New frames: the command board's unified hit detector already decided,
    // so any published group hit is admitted at every positive sensitivity
    // (no render-side re-thresholding); 0 still turns hits off. Old frames
    // keep the relative-strength threshold.
    {
        RemoteInputs::AudioFrame newFrame;
        newFrame.spectrumCorrected = true;
        const uint8_t weak[3] = {1, 0, 1};
        for (float sensitivity : {0.25f, 1.0f, 4.0f}) {
            const auto hits = AudioFrameClock::withEvents(newFrame, false, weak, sensitivity);
            assert(hits.bassKick && !hits.midAttack && hits.highAttack);
        }
        assert(!AudioFrameClock::withEvents(newFrame, false, weak, 0.0f).hasAttack());
        RemoteInputs::AudioFrame oldFrame;
        assert(!AudioFrameClock::withEvents(oldFrame, false, weak, 1.0f).hasAttack());
    }
    AudioFrameClock tempo;
    payload.tempoBpm100 = 12000;
    payload.tempoFlags = AUDIO_ACTIVE | TEMPO_LOCKED;
    float tenAtStart = 0;
    float tenAtHalf = 0;
    float tenAtEnd = 0;
    float oneAtStart = 0;
    float oneAtEnd = 0;
    for (uint32_t time = 0; time <= 25000; time += 10) {
        payload.tempoPhase = uint16_t((time % 500) * 65536u / 500);
        const auto frame = tempo.update(payload, true, time, time);
        assert(frame.beatPulse(10) >= 0 && frame.beatPulse(10) <= 1);
        assert(frame.beatAngle(0) == 0 && frame.beatPulse(0) == 0);
        if (time == 20000) {
            tenAtStart = frame.beatAngle(10);
            oneAtStart = frame.beatAngle();
            assert(fabsf(frame.bpm - 120.0f) < 0.01f);
        }
        if (time == 20500) {
            oneAtEnd = frame.beatAngle();
        }
        if (time == 22500) {
            tenAtHalf = frame.beatAngle(10);
        }
        if (time == 25000) {
            tenAtEnd = frame.beatAngle(10);
        }
    }
    assert(angleDistance(oneAtStart, oneAtEnd) < 0.01f);
    assert(angleDistance(tenAtStart, tenAtEnd) < 0.01f);
    assert(fabsf(angleDistance(tenAtHalf, tenAtStart) - 3.141592654f) < 0.01f);

    // The public pulse really rises 0 -> 1 -> 0 over the requested cycle.
    AudioFrameClock slow;
    for (uint32_t time = 0; time <= 5000; time += 50) {
        const auto frame = slow.update(payload, false, 0, time);
        if (time == 0 || time == 5000) {
            assert(frame.beatPulse() < 0.0001f);
        }
        if (time == 2500) {
            assert(frame.beatPulse() > 0.9999f);
            assert(fabsf(frame.beatAngle() - 3.141592654f) < 0.001f);
        }
    }

    // Not-ready heartbeats cannot keep restarting the idle breathing cycle.
    packet.flags = 0;
    packet.type = Type::Status;
    packet.length = 0;
    ++packet.sequence;
    accept(packet);
    RemoteInputs::beginFrame();
    const float initialIdleAngle = RemoteInputs::audio().beatAngle();
    for (unsigned i = 0; i < 10; ++i) {
        clockMs += 50;
        ++packet.sequence;
        accept(packet);
        RemoteInputs::beginFrame();
    }
    assert(angleDistance(RemoteInputs::audio().beatAngle(), initialIdleAngle) > 0.5f);

    AudioFrameClock idle;
    const auto start = idle.update(payload, false, 0, 0xFFFFFFF0u);
    const auto later = idle.update(payload, false, 0, 0x00000054u);
    assert(fabsf(later.bpm - 12.0f) < 0.001f);
    assert(later.beatAngle() > start.beatAngle());
    assert(later.volumeSm == 0);
    puts("Audio frame passed: flat API, stable reads, groups, retention/expiry, sensitivity, source reset, 120 BPM multi-beat helpers, idle and millis wrap.");
}
