#include "view_manager.h"
#include "spectrum_view.h"
#include "waveform_view.h"

namespace {
constexpr int kWidth = 320;
constexpr int kHeight = 200;
constexpr int kTop = 40;  // Screen row where the frame buffer is placed.

enum class View { Spectrum, Waveform };
View view = View::Waveform;

lgfx::LGFX_Device* panel = nullptr;
lgfx::LGFX_Sprite frame;
uint32_t previousMs = 0;
uint32_t statsStartMs = 0;
uint32_t frames = 0;
uint32_t drawMicros = 0;
uint32_t pushMicros = 0;

const char* viewName() {
    return view == View::Spectrum ? "SPECTRUM" : "WAVEFORM";
}

void drawTitle() {
    panel->fillRect(0, 0, kWidth, kTop, TFT_BLACK);
    panel->setTextColor(TFT_WHITE);
    panel->setTextSize(2);
    panel->drawString("Resona", 8, 8);
    panel->setTextSize(1);
    panel->drawString(viewName(), 130, 12);
    // Only the waveform uses the microphone so far.
    panel->drawString(view == View::Waveform ? "LIVE MIC" : "SIMULATED DATA", 228, 12);
}

void resetStats() {
    statsStartMs = millis();
    frames = drawMicros = pushMicros = 0;
}
}

namespace view_manager {
bool begin(lgfx::LGFX_Device& screen) {
    frame.setColorDepth(16);
    // 320 x 200 x 2 bytes = 128,000 bytes, taken from faster internal RAM.
    if (frame.createSprite(kWidth, kHeight) == nullptr) return false;
    panel = &screen;
    panel->fillScreen(TFT_BLACK);
    drawTitle();
    previousMs = millis();
    resetStats();
    return true;
}

void next(Print& output) {
    if (panel == nullptr) return;
    view = view == View::Spectrum ? View::Waveform : View::Spectrum;
    drawTitle();
    resetStats();  // Do not average two different views together.
    output.printf("View: %s\n", viewName());
}

void update(uint32_t timeMs) {
    if (panel == nullptr) return;
    const float seconds = (timeMs - previousMs) / 1000.0f;
    previousMs = timeMs;

    const uint32_t start = micros();
    frame.fillScreen(TFT_BLACK);
    if (view == View::Spectrum) {
        spectrum_view::draw(frame, timeMs, seconds);
    } else {
        waveform_view::draw(frame);
    }
    const uint32_t drawn = micros();
    frame.pushSprite(panel, 0, kTop);
    panel->waitDisplay();
    drawMicros += drawn - start;
    pushMicros += micros() - drawn;
    ++frames;
}

void printStats(Print& output) {
    if (panel == nullptr) {
        output.println("Views: not running (no display or frame buffer)");
        return;
    }
    const uint32_t elapsed = millis() - statsStartMs;
    if (frames == 0 || elapsed == 0) return;
    output.printf("%s: %.1f frames/s, draw %lu us, push %lu us (averages)\n",
                  viewName(), frames * 1000.0f / elapsed,
                  static_cast<unsigned long>(drawMicros / frames),
                  static_cast<unsigned long>(pushMicros / frames));
    resetStats();
}
}
