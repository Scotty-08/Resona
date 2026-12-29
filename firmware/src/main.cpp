#include <Arduino.h>
#include "diagnostics.h"
#include "psram_check.h"

void setup() {
    Serial.begin(115200);
    delay(1000);
    psram_check::run(Serial);
}

void loop() {
    diagnostics::printReport(Serial);
    // Yield to the scheduler; repeated reports also survive a late monitor connection.
    delay(5000);
}
