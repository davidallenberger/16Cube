#pragma once
#include "AudioSource.h"

// From converter samples to what the render board gets: volume, sixteen bands,
// kicks and hits, tempo, strong beats, phrase and voice. The same steps for
// every source. Acquisition task only.
namespace AudioProcessor {
    // Open the source's converter and start from a clean history. False if the
    // converter could not be opened (already logged).
    bool start(const AudioSource &source);
    void stop();

    // Wait for 256 new samples (8.192 ms), analyze them and publish the result
    // to CommandState.
    void processHop();

    // After a change to uiInputCorrectionHz or uiPairNew.
    void inputCorrectionChanged();
    void pairCuesChanged();
}
