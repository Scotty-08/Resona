#pragma once

#include <Arduino.h>

namespace psram_check {
// Allocate only PSRAM, test once at startup, then release it.
void run(Print& output);
void printResult(Print& output);
}
