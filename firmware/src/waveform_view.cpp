#include "waveform_view.h"
#include "waveform_source.h"

namespace waveform_view {
void draw(lgfx::LGFX_Sprite& frame, uint32_t timeMs) {
    static float samples[waveform_source::kSampleCount];
    waveform_source::read(timeMs, samples);

    const int middle = frame.height() / 2;
    const int amplitude = middle - 4;
    frame.drawFastHLine(0, middle, frame.width(), frame.color565(60, 60, 60));
    int previousY = middle - static_cast<int>(samples[0] * amplitude);
    for (int x = 1; x < waveform_source::kSampleCount; ++x) {
        const int y = middle - static_cast<int>(samples[x] * amplitude);
        frame.drawLine(x - 1, previousY, x, y, TFT_CYAN);
        previousY = y;
    }
}
}
