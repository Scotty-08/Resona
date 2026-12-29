#pragma once

#include <Arduino.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace display {
// Initialize the panel and run the write/read-back check.
bool begin();
// The panel, for view modules to draw on.
lgfx::LGFX_Device& device();
// Report the result of the pixel write/read-back check.
void printResult(Print& output);
}
