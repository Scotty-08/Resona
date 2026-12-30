#pragma once

#include <Arduino.h>

// INMP441 capture over I2S. Wiring: SCK=4, WS=5, SD=6, L/R=GND.
namespace microphone {
constexpr uint32_t kSampleRate = 32000;
constexpr size_t kHistory = 1024;  // Newest samples kept (32 ms).

bool begin();
// Move everything the DMA has received into the history. Never waits.
void poll();
// Copy the newest kHistory samples, oldest first, as signed 24-bit values.
void latest(int32_t (&samples)[kHistory]);
// Print signal levels measured since the previous call.
void printStats(Print& output);
}
