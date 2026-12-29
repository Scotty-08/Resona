#include "waveform_source.h"

#include <math.h>

namespace waveform_source {
void read(uint32_t timeMs, float (&samples)[kSampleCount]) {
    const float t = timeMs / 1000.0f;
    // Same fake beat as the spectrum: loud twice a second, then fading.
    const float loudness = 0.25f + 0.65f * expf(-5.0f * fmodf(t, 0.5f));
    for (int i = 0; i < kSampleCount; ++i) {
        const float x = i / static_cast<float>(kSampleCount);
        const float tone = 0.7f * sinf(2.0f * PI * (3.0f * x - 1.5f * t))
                         + 0.3f * sinf(2.0f * PI * (11.0f * x - 2.5f * t));
        samples[i] = loudness * tone;
    }
}
}
