#include <Arduino.h>
#include "button.h"
#include "diagnostics.h"
#include "display.h"
#include "microphone.h"
#include "psram_check.h"
#include "spectrum_source.h"
#include "view_manager.h"

namespace {
constexpr uint32_t kReportIntervalMs = 5000;
constexpr uint32_t kFrameIntervalMs = 33;  // Upper limit of about 30 frames/s.
uint32_t lastReportMs = 0;
uint32_t lastFrameMs = 0;

void report() {
    diagnostics::printReport(Serial);
    display::printResult(Serial);
    view_manager::printStats(Serial);
    microphone::printStats(Serial);
    spectrum_source::printResult(Serial);
}
}

void setup() {
    Serial.begin(115200);
    button::begin();
    delay(1000);
    psram_check::run(Serial);
    if (display::begin()) {
        view_manager::begin(display::device());
    }
    microphone::begin();
    spectrum_source::begin();
    report();
    lastReportMs = millis();
}

void loop() {
    // Timestamp comparisons let both jobs run without one long delay blocking.
    microphone::poll();
    const uint32_t now = millis();
    if (button::wasPressed(now)) {
        view_manager::next(Serial);
    }
    if (now - lastFrameMs >= kFrameIntervalMs) {
        lastFrameMs = now;
        view_manager::update(now);
    }
    if (now - lastReportMs >= kReportIntervalMs) {
        lastReportMs = now;
        report();
    }
    delay(1);  // Yield to the scheduler.
}
