#pragma once

#include <Arduino.h>

namespace display {
// Initialize the panel and draw the static wiring test pattern.
void begin();
// Advance the moving marker by one frame.
void update();
// Report the result of the pixel write/read-back check.
void printResult(Print& output);
}
