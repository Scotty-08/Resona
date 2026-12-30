#pragma once

#include <Arduino.h>

namespace spectrum_source {
constexpr int kBandCount = 20;

struct Analysis {
    float levels[kBandCount];  // 0.0 to 1.0, low to high frequency.
    float peakHz;              // Loudest frequency, or 0 when too quiet.
    bool bass;                 // True while a bass hit is detected.
};

// Build tables and run a self-test with a generated 1 kHz tone.
void begin();
// Analyze the newest microphone samples.
void read(Analysis& result);
// Report the self-test and the latest peak frequency.
void printResult(Print& output);
}
