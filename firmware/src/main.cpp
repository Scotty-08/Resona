#include <Arduino.h>
#include "diagnostics.h"
#include "display.h"
#include "psram_check.h"
#include "spectrum_view.h"

namespace {
constexpr uint32_t kReportIntervalMs = 5000;
constexpr uint32_t kFrameIntervalMs = 33;  // Upper limit of about 30 frames/s.
uint32_t lastReportMs = 0;
uint32_t lastFrameMs = 0;

void report() {
    diagnostics::printReport(Serial);
    display::printResult(Serial);
    spectrum_view::printStats(Serial);
}
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    psram_check::run(Serial);
    if (display::begin()) {
        spectrum_view::begin(display::device());
    }
    report();
    lastReportMs = millis();
}

void loop() {
    // Timestamp comparisons let both jobs run without one long delay blocking.
    const uint32_t now = millis();
    if (now - lastFrameMs >= kFrameIntervalMs) {
        lastFrameMs = now;
        spectrum_view::update(now);
    }
    if (now - lastReportMs >= kReportIntervalMs) {
        lastReportMs = now;
        report();
    }
    delay(1);  // Yield to the scheduler.
}
