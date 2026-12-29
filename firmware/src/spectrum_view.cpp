#include "spectrum_view.h"
#include "spectrum_source.h"

namespace {
using spectrum_source::kBandCount;

constexpr int kWidth = 320;
constexpr int kHeight = 200;
constexpr int kTop = 40;  // Screen row where the frame buffer is placed.
constexpr int kSlot = kWidth / kBandCount;
constexpr int kBarWidth = kSlot - 3;
// Speeds are in "full heights per second", independent of frame rate.
constexpr float kFallPerSecond = 1.8f;
constexpr float kPeakFallPerSecond = 0.5f;

lgfx::LGFX_Device* panel = nullptr;
lgfx::LGFX_Sprite frame;
float bars[kBandCount] = {};
float peaks[kBandCount] = {};
uint32_t previousMs = 0;

uint32_t statsStartMs = 0;
uint32_t frames = 0;
uint32_t drawMicros = 0;
uint32_t pushMicros = 0;

// Bars rise immediately but fall gradually, which is easier to watch.
void smooth(const float (&levels)[kBandCount], float seconds) {
    for (int i = 0; i < kBandCount; ++i) {
        bars[i] = max(levels[i], bars[i] - kFallPerSecond * seconds);
        peaks[i] = max(bars[i], peaks[i] - kPeakFallPerSecond * seconds);
    }
}

void draw() {
    frame.fillScreen(TFT_BLACK);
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
bool begin(lgfx::LGFX_Device& screen) {
    frame.setColorDepth(16);
    // 320 x 200 x 2 bytes = 128,000 bytes, taken from faster internal RAM.
    if (frame.createSprite(kWidth, kHeight) == nullptr) return false;
    panel = &screen;
    panel->fillScreen(TFT_BLACK);
    panel->setTextColor(TFT_WHITE);
    panel->setTextSize(2);
    panel->drawString("Resona", 8, 8);
    panel->setTextSize(1);
    panel->drawString("SIMULATED DATA", 228, 12);
    previousMs = statsStartMs = millis();
    return true;
}

void update(uint32_t timeMs) {
    if (panel == nullptr) return;
    float levels[kBandCount];
    spectrum_source::read(timeMs, levels);
    smooth(levels, (timeMs - previousMs) / 1000.0f);
    previousMs = timeMs;

    const uint32_t start = micros();
    draw();
    const uint32_t drawn = micros();
    frame.pushSprite(panel, 0, kTop);
    panel->waitDisplay();
    drawMicros += drawn - start;
    pushMicros += micros() - drawn;
    ++frames;
}

void printStats(Print& output) {
    if (panel == nullptr) {
        output.println("Spectrum: not running (no display or frame buffer)");
        return;
    }
    const uint32_t elapsed = millis() - statsStartMs;
    if (frames == 0 || elapsed == 0) return;
    output.printf("Spectrum: %.1f frames/s, draw %lu us, push %lu us (averages)\n",
                  frames * 1000.0f / elapsed,
                  static_cast<unsigned long>(drawMicros / frames),
                  static_cast<unsigned long>(pushMicros / frames));
    statsStartMs = millis();
    frames = drawMicros = pushMicros = 0;
}
}
