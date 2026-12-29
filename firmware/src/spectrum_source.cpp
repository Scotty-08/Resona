#include "spectrum_source.h"

#include <math.h>

namespace {
// A smooth hump centered on one band.
float bump(int band, float center, float width) {
    const float distance = (band - center) / width;
    return expf(-distance * distance);
}
}

namespace spectrum_source {
void read(uint32_t timeMs, float (&levels)[kBandCount]) {
    const float t = timeMs / 1000.0f;
    // A fake "kick drum": jumps twice a second, then fades.
    const float beat = expf(-6.0f * fmodf(t, 0.5f));
    const float melody = 7.0f + 4.0f * sinf(t * 1.3f);
    const float treble = 15.0f + 3.0f * sinf(t * 2.1f);

    for (int band = 0; band < kBandCount; ++band) {
        float level = 0.08f + 0.05f * sinf(t * 9.0f + band * 1.7f);
        level += 0.85f * beat * bump(band, 1.0f, 2.5f);
        level += 0.60f * bump(band, melody, 2.0f);
        level += 0.40f * bump(band, treble, 1.5f);
        levels[band] = constrain(level, 0.0f, 1.0f);
    }
}
}
