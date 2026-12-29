#include <Arduino.h>
#include "diagnostics.h"
#include "display.h"
#include "psram_check.h"

namespace {
constexpr uint32_t kReportIntervalMs = 5000;
constexpr uint32_t kFrameIntervalMs = 33;  // About 30 updates per second.
uint32_t lastReportMs = 0;
uint32_t lastFrameMs = 0;

void report() {
    diagnostics::printReport(Serial);
    display::printResult(Serial);
}
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    psram_check::run(Serial);
    display::begin();
    report();
    lastReportMs = millis();
}

void loop() {
    // Timestamp comparisons let both jobs run without one long delay blocking.
    const uint32_t now = millis();
    if (now - lastFrameMs >= kFrameIntervalMs) {
        lastFrameMs = now;
        display::update();
    }
    if (now - lastReportMs >= kReportIntervalMs) {
        lastReportMs = now;
        report();
    }
    delay(1);  // Yield to the scheduler.
}
