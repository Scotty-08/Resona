#include "spectrum_view.h"
#include "spectrum_source.h"

namespace {
using spectrum_source::kBandCount;

constexpr int kWidth = 320;
constexpr int kHeight = 200;
constexpr int kSlot = kWidth / kBandCount;
constexpr int kBarWidth = kSlot - 3;
// Speeds are in "full heights per second", independent of frame rate.
constexpr float kFallPerSecond = 1.8f;
constexpr float kPeakFallPerSecond = 0.5f;

float bars[kBandCount] = {};
float peaks[kBandCount] = {};
// Bars rise immediately but fall gradually, which is easier to watch.
void smooth(const float (&levels)[kBandCount], float seconds) {
    for (int i = 0; i < kBandCount; ++i) {
        bars[i] = max(levels[i], bars[i] - kFallPerSecond * seconds);
        peaks[i] = max(bars[i], peaks[i] - kPeakFallPerSecond * seconds);
    }
}

void drawBars(lgfx::LGFX_Sprite& frame) {
    for (int i = 0; i < kBandCount; ++i) {
        const int x = i * kSlot + 1;
        const int height = static_cast<int>(bars[i] * (kHeight - 4));
        // Fade from cyan (low frequencies) to magenta (high frequencies).
        const uint8_t mix = i * 255 / (kBandCount - 1);
        frame.fillRect(x, kHeight - height, kBarWidth, height,
                       frame.color565(mix, 255 - mix, 255));
        const int peakY = kHeight - static_cast<int>(peaks[i] * (kHeight - 4)) - 3;
        frame.fillRect(x, peakY, kBarWidth, 2, TFT_WHITE);
    }
}
}

namespace spectrum_view {
void draw(lgfx::LGFX_Sprite& frame, uint32_t timeMs, float seconds) {
    float levels[kBandCount];
    spectrum_source::read(timeMs, levels);
    smooth(levels, seconds);
    drawBars(frame);
}
}
