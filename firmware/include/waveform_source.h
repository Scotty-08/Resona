#pragma once

#include <Arduino.h>

namespace waveform_source {
constexpr int kSampleCount = 320;  // One sample per screen column.

// Fill samples with values from -1.0 to 1.0. These are SIMULATED, not audio.
void read(uint32_t timeMs, float (&samples)[kSampleCount]);
}
