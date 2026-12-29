#pragma once

#include <Arduino.h>

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

namespace spectrum_view {
// Allocate the off-screen frame buffer and draw the fixed title.
bool begin(lgfx::LGFX_Device& screen);
// Draw one frame off-screen, then send it to the panel.
void update(uint32_t timeMs);
// Print frame rate and timing measured since the previous call.
void printStats(Print& output);
}
