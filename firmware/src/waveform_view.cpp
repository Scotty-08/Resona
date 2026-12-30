#include "waveform_view.h"
#include "microphone.h"

namespace {
constexpr int kColumns = 320;
constexpr int kSamplesPerColumn = 2;  // 640 samples = 20 ms on screen.
constexpr size_t kShown = kColumns * kSamplesPerColumn;
// Smallest signal that fills the screen, so a quiet room is not magnified.
// Measured quiet-room peaks were 65k-110k, so they stay about a quarter high.
constexpr float kMinScale = 400000.0f;
float scale = kMinScale;
}

namespace waveform_view {
void draw(lgfx::LGFX_Sprite& frame) {
    static int32_t samples[microphone::kHistory];
    microphone::latest(samples);

    // The mic output has a constant (DC) offset; subtract the average.
    int64_t sum = 0;
    for (int32_t value : samples) sum += value;
    const int32_t offset = sum / static_cast<int64_t>(microphone::kHistory);

    // Trigger like an oscilloscope: start at a rising zero crossing so a
    // steady tone holds still.
    size_t start = microphone::kHistory - kShown;
    for (size_t i = start; i > 0; --i) {
        if (samples[i - 1] < offset && samples[i] >= offset) {
            start = i;
            break;
        }
    }

    int32_t peak = 0;
    for (size_t i = start; i < start + kShown; ++i) {
        peak = max(peak, static_cast<int32_t>(abs(samples[i] - offset)));
    }
    // Automatic gain: zoom out at once, zoom back in slowly.
    scale = max(max(static_cast<float>(peak), scale * 0.98f), kMinScale);

    const int middle = frame.height() / 2;
    const float pixelsPerUnit = (middle - 4) / scale;
    frame.drawFastHLine(0, middle, frame.width(), frame.color565(60, 60, 60));
    int previous = middle;
    for (int x = 0; x < kColumns; ++x) {
        int top = previous;
        int bottom = previous;
        for (int s = 0; s < kSamplesPerColumn; ++s) {
            const int32_t value = samples[start + x * kSamplesPerColumn + s] - offset;
            previous = middle - static_cast<int>(value * pixelsPerUnit);
            top = min(top, previous);
            bottom = max(bottom, previous);
        }
        frame.drawFastVLine(x, top, bottom - top + 1, TFT_CYAN);
    }
}
}
