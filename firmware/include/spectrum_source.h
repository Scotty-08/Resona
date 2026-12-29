#pragma once

#include <Arduino.h>

namespace spectrum_source {
constexpr int kBandCount = 20;

// Fill levels with values from 0.0 to 1.0. These are SIMULATED, not audio.
// A later milestone replaces this function with microphone + FFT results.
void read(uint32_t timeMs, float (&levels)[kBandCount]);
}
